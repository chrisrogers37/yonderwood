"""Compare two local packaged game reports. No game launch or release gate."""
import argparse
from decimal import Decimal
import hashlib
import json
import math
from pathlib import Path
import re
import struct


PHASES = ('outbound', 'inbound', 'doorway', 'table', 'response')
WINDOW = ('warm', 'hearth', 'yard', 'again', 'last', 'pour_end')
MARKERS = {'performance': PHASES, 'market_time': ('watch_start', 'watch'),
           'window': WINDOW, 'installed': ('doorstep',)}
COUNTS = ('frames', 'hitches')
FRAME_FIELDS = ('p50_ms', 'p95_ms', 'worst_ms', *COUNTS)
UNITS = {'frames': 'frames', 'hitches': 'hitches', 'peak_gib': 'GiB',
         'peak_memory_gib': 'GiB', 'launch_to_first_sample': 's',
         'watch_seconds': 's', 'elapsed': 's'}


def number(value, name):
    if value is None:
        return None
    if type(value) not in (int, float) or not math.isfinite(value) or value < 0:
        raise ValueError(f'{name} must be a finite nonnegative number')
    if name in COUNTS and type(value) is not int:
        raise ValueError(f'{name} must be an integer')
    if name not in COUNTS and value == 0:
        raise ValueError(f'{name} must be positive')
    return value


def frame_summary(samples_ms, threshold_ms):
    """Use the engine's zero-based order statistics on one raw interval."""
    if not isinstance(samples_ms, list) or not samples_ms or None in samples_ms:
        raise ValueError('samples_ms must be a nonempty array of frame times')
    ordered = sorted(number(t, 'samples_ms') for t in samples_ms)
    n = len(ordered)
    limit = number(threshold_ms, 'hitch_threshold_ms')
    return dict(p50_ms=ordered[n // 2], p95_ms=ordered[int(n * .95)], worst_ms=ordered[-1],
                frames=n, hitches=None if limit is None else sum(t > limit for t in ordered))


def section(data, key):
    value = data.get(key)
    if value is None:
        return {}
    if not isinstance(value, dict):
        raise ValueError(f'{key} must be an object')
    return value


def interval(data, limit):
    """Validate reported counters without reconstructing missing distributions."""
    values = {k: number(data.get(k), k) for k in FRAME_FIELDS}
    if 'samples_ms' in data:
        raw = frame_summary(data['samples_ms'], limit)
        for key, value in raw.items():
            if value is not None:
                if values[key] not in (None, value):
                    raise ValueError(f'{key} disagrees with samples_ms')
                values[key] = value
    times = [values[k] for k in FRAME_FIELDS[:3] if values[k] is not None]
    frames, hitches = values['frames'], values['hitches']
    if times != sorted(times) or (frames == 0 and times):
        raise ValueError('inconsistent frame times')
    if frames is not None and hitches is not None and hitches > frames:
        raise ValueError('more hitches than frames')
    worst = values['worst_ms']
    # A rounded 50.000 ms maximum can land on either side of the cutoff.
    if worst and limit and hitches is not None and worst != limit and (worst > limit) != bool(hitches):
        raise ValueError('hitch count disagrees with worst frame')
    return values


def check_map(report):
    checks = report.get('checks', [])
    if not isinstance(checks, list) or any(not isinstance(c, dict) for c in checks):
        raise ValueError('checks must be a list of objects')
    result = {}
    for check in checks:
        name = check.get('id')
        if isinstance(name, str) and name in MARKERS:
            if name in result:
                raise ValueError(f'duplicate check {name}')
            result[name] = check
    return result


def walk_digests(report, folder):
    """Only inspect the producer's local check directories when explicitly asked."""
    digests = {}
    for name, check in check_map(report).items():
        script = check.get('script')
        if not isinstance(script, str):
            continue
        path = Path(script)
        if (path.name != 'walk.txt' or not re.fullmatch(name + r'-[0-9]+', path.parent.name)
                or path.parent.parent != folder or path.parent.is_symlink() or path.is_symlink()
                or not path.is_file()):
            continue
        data = path.read_bytes()
        if data.strip():
            digests[name] = hashlib.sha256(data).hexdigest()
    return digests


def digest(value):
    return isinstance(value, str) and bool(re.fullmatch('[0-9a-f]{64}', value))


def common_issues(pair):
    issues = []
    a, b = pair
    for key in ('scenario', 'seed', 'host'):
        if a.get(key) != b.get(key):
            issues.append(f'{key} differs')
    settings = [dict(section(r, 'settings')) for r in pair]
    for r, tuning in zip(pair, settings):
        build = r.get('build_id')
        if not digest(section(r, 'artifact').get('sha256')):
            issues.append('missing package identity')
        if r.get('result') != 'pass' or r.get('skipped') != []:
            issues.append('report incomplete or failed')
        if not isinstance(r.get('scenario'), str) or not r['scenario'].strip() or type(r.get('seed')) is not int:
            issues.append('missing scenario or seed')
        host = section(r, 'host')
        if (not all(isinstance(host.get(k), str) and host[k].strip() for k in ('chip', 'macos', 'unreal'))
                or not number(host.get('memory_gib'), 'memory_gib')):
            issues.append('missing host profile')
        if tuning.pop('build', None) != build or tuning.get('seed') != r.get('seed') or len(tuning) < 2:
            issues.append('incomplete or inconsistent settings')
    if json.dumps(settings[0], sort_keys=True) != json.dumps(settings[1], sort_keys=True):
        issues.append('settings differ')
    return list(dict.fromkeys(issues))


def check_issues(checks, name, same_harness, walks):
    problems = []
    for check in (c.get(name, {}) for c in checks):
        if check.get('result') != 'pass':
            problems.append(f'{name} check missing or failed')
            break
        observed = section(check, 'observed')
        if not all(observed.get(k) for k in MARKERS[name]):
            problems.append(f'{name} check missing observations')
            break
    if walks is not None:
        left, right = (w.get(name) for w in walks)
        if not left or left != right:
            problems.append(f'{name} walks missing or different')
    elif not same_harness:
        problems.append('harness changed or unknown and walks unchecked')
    return problems


def resolution_issues(a, b):
    for value in (a.get('resolution'), b.get('resolution')):
        if not isinstance(value, str) or not re.fullmatch('[1-9][0-9]*x[1-9][0-9]*', value):
            return ['missing or invalid resolution']
    return [] if a['resolution'] == b['resolution'] else ['resolution differs']


def metric(source, left, right, issues, threshold_pct):
    field = source.split('.')[-1]
    a, b = number(left, field), number(right, field)
    row = dict(source=source, unit=UNITS.get(field, 'ms'), baseline=a, candidate=b,
               delta=None, percent=None, status='unknown')
    if a is None or b is None:
        return row
    if issues:
        row.update(status='incomparable', reasons=issues)
    elif field in (*COUNTS, 'elapsed', 'watch_seconds'):
        row['status'] = 'observed'
    else:
        delta = Decimal(str(b)) - Decimal(str(a))
        percent = 100 * delta / Decimal(str(a))
        row.update(delta=float(delta), percent=float(percent), status='observed')
        if delta > 0 and threshold_pct is None:
            row['status'] = 'increase'
        elif threshold_pct is not None and percent >= Decimal(str(threshold_pct)):
            row['status'] = 'regression'
    return row


def describe(report):
    performance = section(report, 'performance')
    phases = section(performance, 'frame_time_ms')
    window = section(report, 'window')
    market = section(report, 'market_watch')
    return dict(build_id=report.get('build_id'), revision=report.get('revision'),
                package_sha256=section(report, 'artifact').get('sha256'),
                host=report.get('host'), harness=report.get('harness'),
                scenario=report.get('scenario'), seed=report.get('seed'),
                route=performance.get('route'), resolution=performance.get('resolution'),
                hitch_threshold_ms=number(performance.get('hitch_threshold_ms'), 'hitch_threshold_ms'),
                phases=list(phases), market_resolution=market.get('resolution'),
                window_resolutions={k: section(window, k).get('resolution') for k in window},
                raw_samples={k: v['samples_ms'] for k in phases
                             if (v := section(phases, k)) and 'samples_ms' in v})


def watch_issue(watch):
    frames = interval(watch, None)['frames']
    seconds = number(watch.get('watch_seconds'), 'watch_seconds')
    elapsed = number(watch.get('elapsed'), 'elapsed')
    # Evening.cpp accumulates 0.08f ticks in doubles. Even 375 capped ticks
    # fall just short of 30 seconds. Rehearsal records one frame per tick.
    tick_cap = struct.unpack('f', struct.pack('f', 0.08))[0]
    end = 30 + tick_cap + 1e-9
    if not frames or not seconds or not elapsed or not 30 - 1e-9 <= seconds <= min(end, elapsed):
        return 'missing or incomplete 30 s watch'
    if seconds > frames * tick_cap + 1e-9:
        return f'too few frames ({frames}) for a {seconds} s watch'
    return None


def compare(baseline, candidate, threshold_pct=None, *, walks=None):
    threshold_pct = number(threshold_pct, 'threshold_pct')
    pair = baseline, candidate
    if any(not isinstance(r, dict) or not isinstance(r.get('build_id'), str)
           or not r['build_id'].strip() for r in pair):
        raise ValueError('expected two packaged report objects with build_id')
    meta = [describe(r) for r in pair]
    checks = [check_map(r) for r in pair]
    same_harness = digest(baseline.get('harness')) and baseline['harness'] == candidate.get('harness')
    common = common_issues(pair)
    warnings = common.copy()
    if not same_harness:
        warnings.append('Harness changed or unknown. Threshold alerts disabled.')
    if walks is not None:
        for item, digests in zip(meta, walks):
            item['walk_sha256'] = digests
    rows = []

    def problems(name):
        return check_issues(checks, name, same_harness, walks)

    def add(prefix, samples, fields, issues, *, alerts=True):
        if issues:
            location = prefix + '.' + fields[0] if len(fields) == 1 else prefix
            warnings.append(location + ' — ' + ', '.join(issues))
        threshold = threshold_pct if alerts and same_harness else None
        for field in fields:
            left, right = (s.get(field) for s in samples)
            rows.append(metric(prefix + '.' + field, left, right, common + issues, threshold))

    performance = [section(r, 'performance') for r in pair]
    phases = [section(p, 'frame_time_ms') for p in performance]
    issues = problems('performance') + resolution_issues(*performance)
    route = meta[0]['route']
    if not isinstance(route, str) or not route.strip() or route != meta[1]['route']:
        issues.append('route missing or different')
    if any(set(p) != set(PHASES) for p in phases):
        issues.append('incomplete or different phases')
    limits = [m['hitch_threshold_ms'] for m in meta]
    if not limits[0] or limits[0] != limits[1]:
        issues.append('hitch threshold missing or different')
    complete = True
    for label in PHASES:
        samples = [interval(section(p, label), limit) for p, limit in zip(phases, limits)]
        coverage = [] if all(s['frames'] for s in samples) else ['missing frame count']
        measured = all(None not in s.values() for s in samples)
        complete = complete and measured
        add('performance.frame_time_ms.' + label, samples, FRAME_FIELDS, issues + coverage,
            alerts=measured)
    add('performance', performance, ['peak_memory_gib'], issues, alerts=complete)

    market = [section(r, 'market_watch') for r in pair]
    issues = problems('market_time') + resolution_issues(*market)
    for side, watch in zip(('baseline', 'candidate'), market):
        problem = watch_issue(watch)
        if problem:
            issues.append(f'{side} has {problem}')
    add('market_watch', market, ['watch_seconds', 'elapsed', *FRAME_FIELDS[1:], 'peak_gib'],
        issues, alerts=all(s.get(k) is not None for s in market for k in FRAME_FIELDS[1:]))

    windows = [section(r, 'window') for r in pair]
    issues = problems('window')
    if any(set(w) != set(WINDOW) for w in windows):
        issues.append('incomplete or different window checkpoints')
    peak_issues = issues.copy()
    for label in WINDOW:
        samples = [section(w, label) for w in windows]
        for sample in samples:
            interval(sample, None)
        resolution = resolution_issues(*samples)
        # Frames reset at each checkpoint. PeakUsedPhysical retains earlier work.
        if resolution and not peak_issues:
            peak_issues.append('process peak includes unmatched resolution at ' + label)
        # The producer omits window frame counts. Keep descriptive changes only.
        counted = all(s.get('frames') for s in samples)
        add('window.' + label, samples, ['elapsed', *FRAME_FIELDS[1:]], issues + resolution, alerts=counted)
        add('window.' + label, samples, ['peak_gib'], peak_issues, alerts=counted)

    issues = problems('installed')
    if any(section(r, 'artifact').get('installed_build_id') != r['build_id'] for r in pair):
        issues.append('installed build missing or different')
    add('timings_seconds', [section(r, 'timings_seconds') for r in pair],
        ['launch_to_first_sample'], issues)
    for key, item in zip(('baseline', 'candidate'), meta):
        item['coverage'] = dict(present=sum(r[key] is not None for r in rows), expected=len(rows))
    return dict(schema_version=1, baseline=meta[0], candidate=meta[1], threshold_pct=threshold_pct,
                warnings=warnings, rows=rows)


def markdown(result):
    def display(n):
        return 'unknown' if n is None else f'{n:.6g}'

    def change(n):
        return '—' if n is None else f'{n:+.3f}'

    def literal(value):
        return '`' + str(value or 'unknown').replace('`', "'").replace('\n', ' ') + '`'

    rows = result['rows']
    lines = ['# Packaged performance', '']
    for key in ('baseline', 'candidate'):
        run = result[key]
        coverage = run['coverage']
        lines += [f"- {key.title()} {literal(run['build_id'])} from {literal(run['file'])}",
                  f"  - {coverage['present']}/{coverage['expected']} fields recorded. "
                  f"{len(set(PHASES).intersection(run['phases']))}/{len(PHASES)} phases at {literal(run['resolution'])}, "
                  f"hitches above {display(run['hitch_threshold_ms'])} ms. Route {literal(run['route'])}.",
                  f"  - Market {literal(run['market_resolution'])}. Window "
                  + (', '.join(dict.fromkeys(map(literal, run['window_resolutions'].values()))) or 'unknown') + '.']
    if 'walk_sha256' in result['baseline']:
        a, b = (result[k]['walk_sha256'] for k in ('baseline', 'candidate'))
        matches = [k for k in MARKERS if a.get(k) and a[k] == b.get(k)]
        lines += ['', 'Matching recorded walks — ' + (', '.join(matches) or 'none') + '.']
    unknown = sum(r['status'] == 'unknown' for r in rows)
    blocked = sum(r['status'] == 'incomparable' for r in rows)
    lines += ['', f'{len(rows)} measurements, {unknown} missing on one or both sides, '
              f'{blocked} incomparable. Counts and elapsed time describe coverage.',
              '', 'Confirm the same physical machine, power mode and graphics settings. '
              'A matching host profile alone cannot establish them.', '']
    threshold = result['threshold_pct']
    if threshold is not None:
        lines.append(f'Advisory regressions at or above +{threshold:g}% on eligible metrics only.')
    else:
        lines.append('No threshold set. Increases are descriptive.')
    lines += ['Window intervals without frame counts have no threshold alerts. '
              'Launch measures engine start to the scripted doorstep sample.', '']
    if result['warnings']:
        lines += ['## Comparison limits', ''] + ['- ' + w for w in result['warnings']] + ['']
    route = [r for r in rows if r['source'].startswith('performance.frame_time_ms.')
             and r['delta'] is not None and r['delta'] > 0]
    for field, name in (('p95_ms', 'p95 frame time'), ('worst_ms', 'worst frame time')):
        rises = [r for r in route if r['source'].endswith('.' + field)]
        if rises:
            r = max(rises, key=lambda row: row['delta'])
            lines += [f"The largest rise in {name} occurred at {literal(r['source'])}, "
                      f"from {display(r['baseline'])} to {display(r['candidate'])} ms.", '']
    alerts = [r for r in rows if r['status'] == 'regression']
    if alerts:
        lines += ['## Advisory regressions', '']
        for r in alerts:
            lines.append(f"- {literal(r['source'])} rose from {display(r['baseline'])} to "
                         f"{display(r['candidate'])} {r['unit']} ({change(r['percent'])}%).")
        lines.append('')
    lines += ['## Source measurements', '', 'Changes are candidate minus baseline.', '',
              '| Source field | Unit | Baseline | Candidate | Change | Change % | Status |',
              '| --- | --- | ---: | ---: | ---: | ---: | --- |']
    for r in rows:
        lines.append(f"| {literal(r['source'])} | {r['unit']} | {display(r['baseline'])} | "
                     f"{display(r['candidate'])} | {change(r['delta'])} | "
                     f"{change(r['percent'])} | {r['status']} |")
    return '\n'.join(lines) + '\n'


def unique_object(items):
    result = dict(items)
    if len(result) != len(items):
        raise ValueError('duplicate JSON field')
    return result


def load(path):
    data = path.read_bytes()
    report = json.loads(data, object_pairs_hook=unique_object)
    # Reject non-finite JSON values, including overflows such as 1e400.
    json.dumps(report, allow_nan=False)
    if not isinstance(report, dict):
        raise ValueError(f'{path} must contain a report object')
    return report, hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline', type=Path)
    parser.add_argument('candidate', type=Path)
    parser.add_argument('--out', type=Path, required=True, help='new private output directory')
    parser.add_argument('--threshold-pct', type=float, help='inclusive advisory increase in percent')
    parser.add_argument('--check-walks', action='store_true',
                        help='compare the recorded walk.txt files under each report directory')
    args = parser.parse_args()
    try:
        paths = [p.resolve(strict=True) for p in (args.baseline, args.candidate)]
        reports, digests = zip(*(load(p) for p in paths))
        walks = None
        if args.check_walks:
            walks = [walk_digests(r, p.parent) for r, p in zip(reports, paths)]
        result = compare(*reports, args.threshold_pct, walks=walks)
        for key, path, digest in zip(('baseline', 'candidate'), paths, digests):
            result[key].update(file=str(path), report_sha256=digest)
        encoded = json.dumps(result, indent=2, allow_nan=False) + '\n'
        summary = markdown(result)
        args.out.mkdir(mode=0o700)
        (args.out / 'comparison.json').write_text(encoded, encoding='utf-8')
        (args.out / 'comparison.md').write_text(summary, encoding='utf-8')
    except (ValueError, OSError, OverflowError, RecursionError) as error:
        parser.error(str(error))
    print(args.out / 'comparison.md')
    print(args.out / 'comparison.json')


if __name__ == '__main__':
    main()
