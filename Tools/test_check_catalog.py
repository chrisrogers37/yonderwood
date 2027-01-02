"""Offline checks of the real catalog, runner and per-walk resume boundary."""
import hashlib
import io
import json
from contextlib import redirect_stdout
from pathlib import Path
import runpy
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch

import playtest
from check_catalog import catalog
from test_homestead import samples

TOOLS = Path(__file__).resolve().parent
GAME = runpy.run_path(str(TOOLS / 'game'))


class Inventory(unittest.TestCase):
    def test_production_legacy_inventory_keeps_its_order(self):
        for filename in ('regions.py', 'legacy.py'):
            module = runpy.run_path(str(TOOLS / 'checks' / filename))
            feature = module['FEATURE']
            cases = tuple(case.factory.__name__ for case in feature.cases)
            for actual, declared in ((GAME['CASES'], cases), (GAME['RULES'], feature.rules),
                                     (catalog().coverage, module['COVERAGE'])):
                self.assertEqual(tuple(name for name in actual if name in declared), declared)

    def test_runner_uses_registered_cases_rules_and_installed_checks(self):
        checks = catalog()
        checks.validate()
        self.assertEqual(GAME['CASES'], tuple(checks.cases))
        self.assertEqual(GAME['RULES'], checks.rules)
        self.assertIn('free_hand_walk', checks.coverage)
        self.assertIn('test_free_hand_walk.py', checks.tests)
        self.assertIn('pail_weight', checks.rules)
        self.assertNotIn('installed', checks.cases)
        installed = checks.walk('installed')
        self.assertIn('shot well_pail', installed.steps)
        self.assertIn('same_pail', installed.expected)
        self.assertEqual(list(installed.expected)[-1], 'fresh')
        for name in (*checks.cases, 'installed'):
            probe = Mock(return_value={'result': 'fail'})
            with self.subTest(name=name), patch.object(playtest, 'run', probe), redirect_stdout(io.StringIO()):
                playtest.test(name, TOOLS / 'Fixture.app', TOOLS / 'unused', shortcut=name == 'installed')
                args, flags = probe.call_args
                self.assertEqual(args[2], checks.walk(name).text())
                self.assertEqual(flags['fixed'], checks.case(name).fixed)
                self.assertEqual(flags['fps'], getattr(checks.walk(name), 'fps', 30))
                self.assertEqual(flags['native_window'], checks.case(name).native_window)
                self.assertEqual(flags['shortcut'], name == 'installed')
                self.assertEqual(flags['detail'], checks.case(name).detail)
                self.assertEqual(flags['seconds'], 600)
        for name in ('performance', 'market_time', 'window'):
            self.assertFalse(checks.case(name).fixed)
        self.assertTrue(checks.case('window').native_window)
        self.assertTrue(checks.case('market_time').detail)
        self.assertTrue(checks.case('installed').detail)
        self.assertTrue(checks.case('free_hand_walk').detail)

    def test_village_cost_is_a_standalone_wall_clock_probe(self):
        import scenarios
        self.assertNotIn('village_cost', GAME['CASES'])
        self.assertNotIn('village_cost', catalog().coverage)
        with patch.object(playtest, 'run', return_value={'result': 'fail'}) as probe, redirect_stdout(io.StringIO()):
            playtest.test('village_cost', TOOLS / 'Fixture.app', TOOLS / 'unused')
        args, flags = probe.call_args
        self.assertEqual(args[2], scenarios.village_cost().text())
        for key in ('fixed', 'detail', 'native_window', 'shortcut'):
            self.assertIs(flags[key], False)

    def passing_report(self):
        stamp = dict(inputs='inputs', sha256='digest')
        checks = [dict(id=k, result='pass', required=True) for k in GAME['CASES']]
        report = dict(build_id=GAME['version'](), result='pass', harness=GAME['harness_id'](),
                      checks=checks, skipped=[], artifact=stamp.copy(), rollback_fixture=True,
                      rollback_checked=False, timings_seconds={}, rules=dict.fromkeys(GAME['RULES'], 'pass'),
                      coverage=dict.fromkeys(catalog().coverage, 'pass'))
        return stamp, report

    def test_cached_pass_requires_current_complete_inventory(self):
        stamp, report = self.passing_report()
        checks = report['checks']
        match = GAME['current_pass']
        self.assertTrue(match(report, stamp))
        for invalid in (dict(harness='old'), dict(build_id='old'), dict(rules={}), dict(coverage={}), dict(checks=None),
                        dict(artifact={}), dict(rollback_fixture=False), dict(skipped=['first']), dict(checks=checks[1:]),
                        dict(checks=checks + checks[:1]), dict(checks=checks[::-1])):
            with self.subTest(change=list(invalid)):
                self.assertFalse(match({**report, **invalid}, stamp))
        self.assertFalse(match(report, stamp, installed=True))
        installed = dict(id='installed', required=True, result='pass')
        report.update(checks=checks + [installed], rollback_checked=True, recovery_run=dict(result='pass'),
                      artifact={**stamp, 'installed_build_id': report['build_id']})
        self.assertTrue(match(report, stamp, installed=True))
        for recovery in (None, [], 'pass', 1, {}, {'result': 'fail'}):
            with self.subTest(recovery=recovery):
                invalid = {**report, 'recovery_run': recovery}
                self.assertFalse(match(invalid, stamp))
                self.assertFalse(match(invalid, stamp, installed=True))
        installed['result'] = 'fail'
        self.assertFalse(match(report, stamp, installed=True))

    def test_recovery_flag_must_be_boolean_before_promotion(self):
        stamp, report = self.passing_report()
        report.update(rollback_checked=True, recovery_run=dict(result='pass'))
        self.assertTrue(GAME['current_pass'](report, stamp))
        del report['rollback_checked']
        with self.subTest(flag='missing'):
            self.assertFalse(GAME['current_pass'](report, stamp))
        for flag in (0, 1, 'false', 'true', None, [], {}):
            with self.subTest(flag=flag):
                self.assertFalse(GAME['current_pass']({**report, 'rollback_checked': flag}, stamp))

        install = GAME['install']
        manager = Mock()
        manager.promote.side_effect = AssertionError('Reached promotion')
        recovery = Mock(side_effect=AssertionError('Reached recovery'))
        with tempfile.TemporaryDirectory() as tmp, patch.dict(
                install.__globals__, Releases=lambda: manager, recovery=recovery):
            with self.assertRaisesRegex(AssertionError, 'Candidate has not passed'):
                install(Path(tmp), Path(tmp), stamp, {**report, 'rollback_checked': 1})
        recovery.assert_not_called()
        manager.promote.assert_not_called()

    def test_install_exercises_recovery_and_the_separate_shortcut_walk(self):
        stamp, report = self.passing_report()
        install = GAME['install']
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            manager = Mock()
            manager.read.return_value = dict(current='old', previous='old')
            manager.promote.return_value = root / 'Fixture.app'
            launch = Mock(return_value=dict(result='pass', script=str(root / 'walk.txt'), frames=[], seconds=1))
            recovery = Mock(return_value=dict(result='pass'))
            (root / 'fresh.json').write_text(json.dumps(dict(build=report['build_id'])))
            (root / 'doorstep.json').write_text('{"startup_s": 1}')
            with patch.dict(install.__globals__, Releases=lambda: manager, recovery=recovery,
                            fingerprint=lambda _: stamp['sha256']), patch.object(playtest, 'test', launch):
                installed = install(root, root, stamp, report)
            recovery.assert_called_once_with(root, root, stamp['sha256'])
            launch.assert_called_once_with('installed', manager.promote.return_value, shortcut=True)
            self.assertTrue(GAME['current_pass'](installed, stamp, installed=True))


class Resume(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.app = self.root / 'Mac/Yonderwood.app'
        self.app.mkdir(parents=True)
        self.exe = self.app / 'sample'
        self.exe.write_text('package')
        self.out = self.root / 'free_hand_walk-1'
        with patch.object(playtest, 'run', self.probe), redirect_stdout(io.StringIO()):
            playtest.test('free_hand_walk', self.app, self.out)
        self.package = playtest.fingerprint(self.app.parent)

    def probe(self, app, out, commands, validate, **flags):
        out.mkdir()
        walk = validate.__self__
        states = samples(walk)
        for label, state in states.items():
            state.update(build=GAME['version'](), map='Evening', copies_0=1, copies_1=1)
            if label in ('pause', 'held'):
                state.update(clock_seconds=3., base_gap=10., home_sound_left=.5, right_curl=1.)
            (out / (label + '.json')).write_text(json.dumps(state))
        script = out / 'walk.txt'
        script.write_text(commands.strip() + '\nwait 0.2\nexit\n')
        (out / 'game.log').touch()
        report = dict(result='pass', app=str(app), build_id=GAME['version'](), case=out.name,
                      script=str(script), checks=[], frames=[], seconds=1)
        validate(states, report)
        for line in walk.steps:
            if line.startswith('shot '):
                file = line.split()[1] + '.png'
                (out / file).write_bytes(b'image')
                report['frames'].append(dict(file=file, digest=hashlib.sha256(b'image').hexdigest()))
        (out / 'result.json').write_text(json.dumps(report))
        return report

    def previous(self, package=None):
        return GAME['previous'](self.root, self.app, 'free_hand_walk', package or self.package)

    def test_only_identical_standalone_runs_resume(self):
        self.assertEqual(self.previous()['result'], 'pass')
        self.exe.write_text('changed')
        self.assertIsNone(self.previous(playtest.fingerprint(self.app.parent)))
        for filename in ('walk.txt', 'result.json', 'tended.json', 'waiting.png', '.verified.json'):
            with self.subTest(filename=filename):
                file = self.out / filename
                original = file.read_bytes()
                file.write_bytes(original + b' ')
                if filename == '.verified.json':
                    file.write_text(json.dumps({**json.loads(original), 'harness': 'stale'}))
                self.assertIsNone(self.previous())
                file.write_bytes(original)
        (self.out / '.verified.json').unlink()
        self.assertIsNone(self.previous())

    def test_newest_completed_failure_prevents_older_reuse(self):
        failed = self.root / 'free_hand_walk-2'
        failed.mkdir()
        (failed / 'result.json').write_text('{"result": "fail"}')
        self.assertIsNone(self.previous())

    def test_verify_resumes_only_matching_walk_and_reports_skips(self):
        verify = GAME['verify']
        failed = Mock(return_value=dict(script=str(self.root / 'walk.txt'), result='fail', frames=[], seconds=1))
        stamp = dict(sha256=self.package, inputs='inputs')
        cases = ('free_hand_walk', 'first', 'performance')
        with patch.dict(verify.__globals__, host=dict, CASES=cases, check_rules=lambda _: {},
                        recovery_trial=lambda: True), patch.object(playtest, 'test', failed), \
                patch.object(subprocess, 'run') as run:
            with redirect_stdout(io.StringIO()):
                report = verify(self.app.parent, self.root, dict(revision='check', seconds=0), stamp, True)
        failed.assert_called_once_with('first', self.app, package=self.package)
        self.assertEqual([c['result'] for c in report['checks']], ['pass', 'fail'])
        self.assertEqual(report['skipped'], ['performance'])
        self.assertIn('test_free_hand_walk.py', [call.args[0][-1] for call in run.call_args_list])

    def test_resume_revalidates_even_with_matching_receipt(self):
        for field, value in [('app', 'different'), ('script', 'other/walk.txt'), ('checks', []),
                             ('build_id', 'old'), ('frames', []), ('case', 'other-1')]:
            with self.subTest(field=field):
                path = self.out / 'result.json'
                original = path.read_text()
                path.write_text(json.dumps({**json.loads(original), field: value}))
                self.reseal()
                self.assertIsNone(self.previous())
                path.write_text(original)
        changed = self.out / 'tended.json'
        changed.write_text(json.dumps({**json.loads(changed.read_text()), 'stored_0': False}))
        self.reseal()
        self.assertIsNone(self.previous())

    def reseal(self):
        name = 'free_hand_walk'
        receipt = playtest.receipt(self.out, name, catalog().walk(name), self.package)
        (self.out / '.verified.json').write_text(json.dumps(receipt))


class ModuleFixture(unittest.TestCase):
    """Use a fresh interpreter so imports and the on-disk manifest match."""
    definition = """from check_catalog import Case, Feature
from pond_walk import pond, extra
FEATURE = Feature(order=5, cases=(Case(pond, detail=True, evidence=('reed',)),),
                  tests=('test_pond.py',), rules=('pond_rule',), depends=('reed.py',), installed=extra)
"""

    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.tools = self.root / 'Tools'
        # The runner is real. Give this fixture its own declarations so no
        # production feature has to leave a name or ordering slot free.
        shutil.copytree(TOOLS, self.tools, ignore=shutil.ignore_patterns('__pycache__', 'MacLauncher', 'checks'))
        tuning = 'Game/Yonderwood/Content/Tuning'
        shutil.copytree(TOOLS.parent / tuning, self.root / tuning)
        header = Path('Game/Yonderwood/Source/Yonderwood/InteractionIds.h')
        (self.root / header).parent.mkdir(parents=True)
        shutil.copyfile(TOOLS.parent / header, self.root / header)
        (self.tools / 'checks').mkdir()
        (self.tools / 'checks/legacy.py').write_text(
            "from check_catalog import Case, Feature\nfrom scenarios import first\n"
            "FEATURE = Feature(order=0, cases=(Case(first),), rules=('pail_weight',), "
            "tests=('test_free_hand_walk.py',))\nCOVERAGE = ('outdoor_only',)\n")
        self.module = self.tools / 'checks/pond.py'
        self.module.write_text(self.definition)
        (self.tools / 'pond_walk.py').write_text(
            "from scenarios import Walk\ndef pond(): return Walk().shot('reed')\n"
            "def extra(w): return w.mark('pond_visit')\n")
        (self.tools / 'test_pond_rule.cpp').write_text('int main() {}\n')
        (self.tools / 'test_pond.py').write_text(
            "import unittest\nclass Pond(unittest.TestCase):\n    def test_reed(self): pass\n")
        (self.tools / 'reed.py').write_text('REED = 1\n')

    def load(self, valid=True):
        result = subprocess.run([sys.executable, '-B', 'Tools/check_catalog.py'], cwd=self.root,
                                capture_output=True, text=True, timeout=15)
        if not valid:
            self.assertNotEqual(result.returncode, 0, result.stdout)
            return
        self.assertEqual(result.returncode, 0, result.stderr)
        return json.loads(result.stdout)

    def test_second_feature_registers_without_shared_lists(self):
        current = self.load()
        self.assertEqual(current['cases'], ['first', 'pond'])
        self.assertEqual(current['rules'], ['pail_weight', 'pond_rule'])
        self.assertEqual(current['coverage'], ['outdoor_only', 'pond'])
        self.assertIn('test_pond.py', current['tests'])
        source = """import runpy, sys
from unittest.mock import patch
sys.path.insert(0, 'Tools')
game = runpy.run_path('Tools/game')
import playtest, scenarios
assert game['CASES'] == ('first', 'pond') and game['RULES'] == ('pail_weight', 'pond_rule')
assert 'pond_visit' in scenarios.installed().expected
with patch.object(playtest, 'run', return_value={'result': 'fail'}) as probe:
    playtest.test('pond')
    assert probe.call_args.args[2] == 'shot reed' and probe.call_args.kwargs['detail']
"""
        subprocess.run([sys.executable, '-B', '-c', source], cwd=self.root, check=True, timeout=15,
                       stdout=subprocess.DEVNULL)
        for filename in ('checks/pond.py', 'pond_walk.py', 'reed.py', 'test_pond.py',
                         'test_pond_rule.cpp', 'checks/legacy.py', 'check_catalog.py'):
            with self.subTest(filename=filename):
                path = self.tools / filename
                original = path.read_bytes()
                path.write_bytes(original + b'\n')
                self.assertNotEqual(current['harness'], self.load()['harness'])
                path.write_bytes(original)
        self.module.unlink()
        self.assertNotEqual(current['harness'], self.load()['harness'])

    def test_reject_bad_registrations(self):
        for before, after in (
            ('order=5', 'order=0'), ('pond_rule', 'pail_weight'),
            ("('pond_rule',)", "{'pond_rule'}"), ("('reed',)", "('reed', 'reed')"),
            ('test_pond.py', 'test_free_hand_walk.py'),
            ("tests=('test_pond.py',), rules=('pond_rule',)", 'tests=(), rules=()'),
            ('reed.py', '../reed.py'), ('reed.py', '/tmp/reed.py'),
            ('reed.py', 'checks/../reed.py'), ('reed.py', 'reed.py\\\\bad'),
            ("'reed',", "'missing',"), ('Case(pond', 'Case(pond), Case(pond'),
            ('Case(pond', 'Case(None'), ('pond_rule', '../escape'),
        ):
            with self.subTest(replacement=after):
                self.module.write_text(self.definition.replace(before, after))
                self.load(valid=False)

    def test_missing_registration_input_never_blocks_rollback(self):
        for name in ('test_pond_rule.cpp', 'reed.py'):
            with self.subTest(missing=name):
                path = self.tools / name
                data = path.read_bytes()
                path.unlink()
                self.load(valid=False)
                path.write_bytes(data)
        (self.tools / 'test_pond.py').unlink()
        self.load(valid=False)
        source = """import runpy, sys
from unittest.mock import patch
sys.path.insert(0, 'Tools')
sys.argv = ['Tools/game', 'rollback']
with patch('install.Releases') as releases:
    try:
        runpy.run_path('Tools/game', run_name='__main__')
    except SystemExit as stop:
        assert stop.code == 0
    releases.return_value.rollback.assert_called_once_with()
"""
        subprocess.run([sys.executable, '-B', '-c', source], cwd=self.root, check=True, timeout=15,
                       stdout=subprocess.DEVNULL)

    def test_candidate_walks_cannot_share_the_runner_evidence_directories(self):
        path = self.tools / 'pond_walk.py'
        original = path.read_text()
        for name in ('installed', 'recovery', 'proof', 'village_cost', 'recovery_walk'):
            with self.subTest(name=name):
                path.write_text(original + f'pond.__name__ = {name!r}\n')
                self.load(valid=name == 'recovery_walk')

    def test_reject_path_aliases_empty_tests_and_evidence_collisions(self):
        for file, old, new in (
            ('pond_walk.py', "'reed'", "'../escape'"), ('pond_walk.py', "'pond_visit'", "'doorstep'"),
            ('pond_walk.py', "'pond_visit'", "'result'"), ('pond_walk.py', "'pond_visit'", "'../bad'"),
            ('test_pond.py', 'test_reed', 'helper'),
        ):
            with self.subTest(change=new):
                path = self.tools / file
                original = path.read_text()
                path.write_text(original.replace(old, new))
                self.load(valid=False)
                path.write_text(original)
        dep = self.tools / 'reed.py'
        dep.unlink()
        dep.symlink_to('test_pond.py')
        self.load(valid=False)


if __name__ == '__main__':
    unittest.main()
