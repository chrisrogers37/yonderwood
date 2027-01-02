"""Synthetic packaged reports only. No game or local evidence required."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

import performance_report as report


PHASES = ('outbound', 'inbound', 'doorway', 'table', 'response')
WINDOW = ('warm', 'hearth', 'yard', 'again', 'last', 'pour_end')
P95 = 'performance.frame_time_ms.inbound.p95_ms'
PEAK = 'performance.peak_memory_gib'
LAUNCH = 'timings_seconds.launch_to_first_sample'


def packaged(build):
    phases = {k: dict(frames=100, p50_ms=16, p95_ms=20, worst_ms=32, hitches=0)
              for k in PHASES}
    markers = {'performance': PHASES, 'market_time': ('watch_start', 'watch'),
               'window': WINDOW, 'installed': ('doorstep',)}
    checks = [dict(id=k, required=True, result='pass', observed={name: name + '.json' for name in labels})
              for k, labels in markers.items()]
    return dict(
        build_id=build, harness='f' * 64, scenario='farm', seed=42,
        host=dict(chip='test', memory_gib=16, macos='15', xcode='16', sdk='15', unreal='5.5.0'),
        settings=dict(build=build, seed=42, steps=[10, 20]),
        artifact=dict(sha256=build * 64, installed_build_id=build),
        result='pass', checks=checks, skipped=[],
        performance=dict(resolution='1280x720', route='bridge and back', frame_time_ms=phases,
                         peak_memory_gib=4, hitch_threshold_ms=50),
        market_watch=dict(resolution='1920x1080', frames=1000, elapsed=32, watch_seconds=30.01,
                          p95_ms=22, worst_ms=40, hitches=0, peak_gib=3),
        window={k: dict(resolution='2560x1440', elapsed=t, peak_gib=4,
                        p95_ms=30, worst_ms=48, hitches=0) for t, k in enumerate(WINDOW, 1)},
        timings_seconds=dict(build=111, launch_to_first_sample=2))


def rows(result):
    return {row['source']: row for row in result['rows']}


class PerformanceTests(unittest.TestCase):
    def test_engine_quantiles_and_strict_hitch_boundary(self):
        # Rehearsal indexes sorted samples at n/2 and floor(.95*n).
        summary = report.frame_summary(list(range(60, 0, -1)), 50)
        self.assertEqual([summary[k] for k in ('p50_ms', 'p95_ms', 'worst_ms', 'hitches', 'frames')],
                         [31, 58, 60, 10, 60])
        self.assertEqual(report.frame_summary([20, 21], 20)['hitches'], 1)

    def test_slow_frames_and_advisory_threshold(self):
        candidate = packaged('b')
        candidate['performance']['frame_time_ms']['inbound'] = {
            'samples_ms': [16] * 94 + [25] * 5 + [85]}
        candidate['performance']['peak_memory_gib'] = 4.5
        candidate['timings_seconds']['launch_to_first_sample'] = 1
        baseline = packaged('a')
        self.assertEqual(rows(report.compare(baseline, candidate))[P95]['status'], 'increase')
        result = report.compare(baseline, candidate, threshold_pct=25)
        data = rows(result)
        self.assertEqual(result['candidate']['raw_samples']['inbound'][-1], 85)
        self.assertEqual([data[P95][k] for k in ('baseline', 'candidate', 'delta', 'percent', 'unit')],
                         [20, 25, 5, 25, 'ms'])
        self.assertEqual(data[P95]['status'], 'regression')
        self.assertEqual(data[PEAK]['status'], 'observed')
        self.assertEqual(data[PEAK]['unit'], 'GiB')
        self.assertEqual(data[LAUNCH]['delta'], -1)
        self.assertEqual(data[LAUNCH]['unit'], 's')
        self.assertEqual(data['market_watch.worst_ms']['candidate'], 40)
        self.assertEqual(data['window.yard.frames']['status'], 'unknown')
        self.assertIsNone(data['window.yard.frames']['candidate'])
        hitches = data['performance.frame_time_ms.inbound.hitches']
        self.assertEqual(hitches['candidate'], 1)
        self.assertNotEqual(hitches['status'], 'regression')

    def test_corrupt_measurements(self):
        for extra in (dict(p95_ms=True), dict(p50_ms=21), dict(frames=1.5),
                      dict(hitches=-1), dict(hitches=101), dict(hitches=1),
                      dict(worst_ms=float('nan')), dict(samples_ms=[16, 20, 32])):
            with self.subTest(extra=extra):
                bad = packaged('b')
                bad['performance']['frame_time_ms']['inbound'].update(extra)
                with self.assertRaises(ValueError):
                    report.compare(packaged('a'), bad)
        for samples in ([], [True], [0], [None], [float('inf')], '16'):
            with self.subTest(samples=samples), self.assertRaises(ValueError):
                report.frame_summary(samples, 50)

    def test_missing_counters_and_failed_checks_are_local_to_the_route(self):
        candidate = packaged('b')
        candidate['checks'][0]['result'] = 'timeout'
        candidate['window']['yard']['worst_ms'] = 49
        candidate['market_watch']['p95_ms'] = 33
        del candidate['market_watch']['hitches']
        candidate['timings_seconds']['launch_to_first_sample'] = 2.1
        data = rows(report.compare(packaged('a'), candidate, threshold_pct=5))
        self.assertEqual(data[PEAK]['status'], 'incomparable')
        self.assertIsNone(data[P95]['delta'])
        self.assertIsNone(data['market_watch.hitches']['candidate'])
        self.assertEqual(data['market_watch.p95_ms']['status'], 'increase')
        self.assertEqual(data['window.yard.worst_ms']['status'], 'increase')
        self.assertEqual(data[LAUNCH]['status'], 'regression')

    def test_sample_identity_and_resolution(self):
        candidate = packaged('b')
        candidate['checks'][0]['observed'] = {'outbound': 'outbound.json'}
        candidate['market_watch']['watch_seconds'] = 5
        candidate['window']['yard']['resolution'] = '800x600'
        candidate['artifact']['installed_build_id'] = 'a'
        data = rows(report.compare(packaged('a'), candidate))
        for key in (P95, 'market_watch.peak_gib', 'window.yard.p95_ms', LAUNCH):
            self.assertEqual(data[key]['status'], 'incomparable')
            self.assertIsNone(data[key]['delta'])
        self.assertEqual(data['window.warm.p95_ms']['delta'], 0)

    def test_partial_report_preserves_unknowns(self):
        partial = packaged('b')
        del partial['performance']['frame_time_ms']['inbound']
        del partial['performance']['peak_memory_gib']
        del partial['timings_seconds']['launch_to_first_sample']
        data = rows(report.compare(packaged('a'), partial, threshold_pct=1))
        for key in (P95, PEAK, LAUNCH):
            with self.subTest(key=key):
                self.assertEqual(data[key]['status'], 'unknown')
                self.assertIsNotNone(data[key]['baseline'])
                for field in ('candidate', 'delta', 'percent'):
                    self.assertIsNone(data[key][field])

    def test_window_peak_remembers_prior_resolution_mismatch(self):
        candidate = packaged('b')
        candidate['window']['yard']['resolution'] = '3840x2160'
        for label in ('yard', 'again', 'last', 'pour_end'):
            candidate['window'][label]['peak_gib'] = 6
        data = rows(report.compare(packaged('a'), candidate, threshold_pct=10))
        self.assertEqual(data['window.hearth.peak_gib']['delta'], 0)
        self.assertIsNone(data['window.yard.p95_ms']['delta'])
        self.assertEqual(data['window.again.p95_ms']['delta'], 0)
        for label in ('yard', 'again', 'last', 'pour_end'):
            row = data['window.' + label + '.peak_gib']
            self.assertEqual(row['candidate'], 6)
            self.assertEqual(row['status'], 'incomparable')
            self.assertIsNone(row['percent'])

    def test_market_overrun_uses_simulation_clock(self):
        candidate = packaged('b')
        candidate['market_watch'].update(watch_seconds=31, elapsed=33, worst_ms=1001, hitches=1)
        data = rows(report.compare(packaged('a'), candidate, threshold_pct=10))
        self.assertIsNone(data['market_watch.worst_ms']['delta'])
        self.assertEqual(data['market_watch.peak_gib']['status'], 'incomparable')
        candidate['market_watch'].update(watch_seconds=30.079)
        data = rows(report.compare(packaged('a'), candidate, threshold_pct=10))
        self.assertEqual(data['market_watch.worst_ms']['status'], 'regression')

    def test_impossible_market_frame_count_excludes_only_the_watch(self):
        for side, frames, seconds in (('candidate', 100, 30.01), ('baseline', 375, 30.01),
                                      ('candidate', 375, 30.0), ('baseline', 375, 30.0)):
            with self.subTest(side=side, frames=frames, seconds=seconds):
                a, b = packaged('a'), packaged('b')
                b['market_watch']['p95_ms'] = 33
                bad = b if side == 'candidate' else a
                bad['market_watch'].update(frames=frames, watch_seconds=seconds)
                result = report.compare(a, b, threshold_pct=10)
                data = rows(result)
                self.assertEqual(data['market_watch.frames'][side], frames)
                self.assertEqual(data['market_watch.p95_ms']['candidate'], 33)
                for key, row in data.items():
                    if key.startswith('market_watch.'):
                        self.assertEqual(row['status'], 'incomparable')
                        self.assertIsNone(row['delta'])
                        self.assertIsNone(row['percent'])
                self.assertTrue(any(side in w and 'too few frames' in w for w in result['warnings']))
                self.assertEqual(data[P95]['delta'], 0)

    def test_low_frame_rate_can_cover_market_watch(self):
        candidate = packaged('b')
        candidate['market_watch'].update(frames=376, watch_seconds=30.079,
                                         p95_ms=95, worst_ms=120, hitches=376)
        data = rows(report.compare(packaged('a'), candidate, threshold_pct=10))
        self.assertEqual(data['market_watch.p95_ms']['status'], 'regression')
        self.assertEqual(data['market_watch.p95_ms']['delta'], 73)

    def test_changed_or_missing_context_suppresses_deltas(self):
        for section, key, value in [('host', 'chip', 'other'), ('host', 'memory_gib', None),
                                    ('settings', 'steps', [1, 2]), ('performance', 'route', 'short'),
                                    ('performance', 'hitch_threshold_ms', 40), ('', 'harness', 'e' * 64),
                                    ('performance', 'resolution', '800x600'), ('', 'scenario', 'other'),
                                    ('', 'seed', 7), ('', 'result', 'fail')]:
            with self.subTest(section=section, key=key):
                candidate = packaged('b')
                target = candidate[section] if section else candidate
                if value is None:
                    del target[key]
                else:
                    target[key] = value
                candidate['performance']['frame_time_ms']['inbound']['p95_ms'] = 30
                result = report.compare(packaged('a'), candidate, threshold_pct=1)
                self.assertTrue(result['warnings'])
                row = rows(result)[P95]
                self.assertEqual(row['status'], 'incomparable')
                self.assertEqual(row['candidate'], 30)
                self.assertIsNone(row['delta'])
                self.assertIsNone(row['percent'])


class CommandTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.base, self.new, self.out = (Path(temp.name) / name for name in
                                         ('before.json', 'after.json', 'comparison'))
        self.base.write_text(json.dumps(packaged('a')), encoding='utf-8')
        self.new.write_text(json.dumps(packaged('b')), encoding='utf-8')

    def cli(self, code, *args):
        run = subprocess.run([sys.executable, '-B', report.__file__, self.base, self.new,
                              '--out', self.out, *args], capture_output=True, text=True)
        self.assertEqual(run.returncode, code, run.stderr)
        self.assertNotIn('Traceback', run.stderr)

    def test_exports_and_no_overwrite(self):
        candidate = packaged('b')
        candidate['performance']['peak_memory_gib'] = 6
        self.new.write_text(json.dumps(candidate), encoding='utf-8')
        self.cli(0, '--threshold-pct', '10')
        markdown = (self.out / 'comparison.md').read_text(encoding='utf-8')
        for label in ('before.json', 'after.json', 'inbound', 'GiB', 'ms'):
            self.assertIn(label, markdown)
        output = self.out / 'comparison.json'
        original = output.read_bytes()
        self.assertEqual(rows(json.loads(original))[PEAK]['status'], 'regression')
        self.cli(2)
        self.assertEqual(output.read_bytes(), original)

    def test_walk_check_scopes_harness_drift_to_matching_scripts(self):
        for i, (path, build) in enumerate(((self.base, 'a'), (self.new, 'b'))):
            data = packaged(build)
            data['harness'] = build * 64
            data['performance']['peak_memory_gib'] += i
            for check in data['checks']:
                walk = path.resolve().parent / (check['id'] + '-' + str(i)) / 'walk.txt'
                walk.parent.mkdir()
                script = 'record outbound' if check['id'] == 'performance' else 'wait ' + str(i)
                walk.write_text(script, encoding='utf-8')
                check['script'] = str(walk)
            path.write_text(json.dumps(data), encoding='utf-8')
        self.cli(0, '--threshold-pct', '5', '--check-walks')
        compared = json.loads((self.out / 'comparison.json').read_bytes())
        self.assertEqual(rows(compared)[PEAK]['status'], 'increase')
        self.assertEqual(rows(compared)[LAUNCH]['status'], 'incomparable')
        self.assertIsNone(rows(compared)['market_watch.p95_ms']['delta'])
        self.assertTrue(compared['warnings'])

    def test_unrelated_script_is_ignored(self):
        walk = self.base.parent / 'outside' / 'performance-0' / 'walk.txt'
        walk.parent.mkdir(parents=True)
        walk.write_text('record unrelated', encoding='utf-8')
        data = packaged('a')
        data['checks'][0]['script'] = str(walk)
        self.assertEqual(report.walk_digests(data, self.base.parent), {})

    def test_invalid_threshold_and_corrupt_input(self):
        for threshold in ('0', '-1', 'nan', 'inf'):
            with self.subTest(threshold=threshold):
                self.cli(2, '--threshold-pct', threshold)
                self.assertFalse(self.out.exists())
        for text in ('{"performance":', '[]', '{}', '{"build_id":"a","build_id":"b"}',
                     '{"build_id":"a","x":NaN}', '{"build_id":"a","x":1e400}'):
            with self.subTest(text=text):
                self.new.write_text(text, encoding='utf-8')
                self.cli(2)
                self.assertFalse(self.out.exists())


if __name__ == '__main__':
    unittest.main()
