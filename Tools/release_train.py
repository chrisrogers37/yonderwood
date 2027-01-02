"""Check one explicitly authorized release in a private local ledger.

The lead supplies live readbacks and performs checkout, Git assembly, review,
verification, installation and recovery separately. No commands from manifests.
"""
import argparse
import fcntl
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import runpy
import subprocess
import sys
from tempfile import NamedTemporaryFile
import unicodedata

import build
import build_scope as scope
from install import Releases, fingerprint
from platform_package import checked_id
from release_summary import installed_summary
import story_queue

ROOT = Path.cwd().resolve()
EVIDENCE = ROOT / 'Evidence'
ACTIONS = ('plan', 'start', 'integrate', 'before-install', 'close', 'rollback', 'hold', 'status')


def require(ok, message):
    if not ok:
        raise ValueError(message)


def fields(data, keys):
    require(isinstance(data, dict) and data.keys() == set(keys.split()), 'Expected fields: ' + keys)


def name(value):
    require(isinstance(value, str) and re.fullmatch('[a-z0-9][a-z0-9_.-]*', value)
            and not value.endswith('.'), f'Invalid identifier: {value!r}')
    return value


def digest(value, size=64):
    require(isinstance(value, str) and re.fullmatch(f'[a-f0-9]{{{size}}}', value)
            and int(value, 16), f'Expected a full {size}-digit hex digest')
    return value


def unique(values, label, required=False):
    require(isinstance(values, list) and (values or not required)
            and len(values) == len(set(values)), f'Missing or duplicate {label}')
    return values


def check_path(path, tools):
    scope.text(path, 'path')
    require(str(PurePosixPath(path)) == path and not path.startswith('/')
            and not set(path.split('/')) & {'.', '..', '.git'}
            and path.isprintable() and '\\' not in path, f'Invalid path: {path}')
    if tools:
        require((path.startswith(('Tools/', 'docs/', '.github/workflows/'))
                 or path in ('README.md', 'CHANGELOG.md'))
                and path.casefold() != 'tools/create_assets.py',
                f'Outside tools scope: {path}')


def validate(train):
    tools = train['kind'] == 'tools'
    fields(train, 'version id kind lead base combined members ' +
           ('authorization' if tools else 'build outcome'))
    require(type(train['version']) is int and train['version'] == 1
            and train['kind'] in ('playable', 'tools'), 'Unknown train version or kind')
    name(train['id'])
    scope.text(train['lead'], 'lead')
    digest(train['base'], 40)
    pages, branches, reservations, paths, ids = set(), set(), set(), set(), set()
    if not tools:
        checked_id(train['build'])
        fields(train['outcome'], 'page pin')
        pages.add(scope.page_id(train['outcome']['page']))
    checks = ['technical', 'playtest'] + unique(train['combined'], 'combined checks', True)
    members = train['members']
    require(isinstance(members, list) and members, 'Empty train')
    prerequisites = set()
    for member in members:
        extra = 'branch reservation' if tools else ('page pin' if 'page' in member else '')
        fields(member, 'id owner paths after needs_first checks ' + extra)
        key = name(member['id'])
        require(key != 'outcome' and key not in ids, f'Duplicate or reserved member: {key}')
        scope.text(member['owner'], 'owner')
        require(set(unique(member['after'], 'dependencies')) <= ids,
                f'{key} requires an earlier member')
        ids.add(key)
        if tools:
            branch = scope.text(member['branch'], 'branch')
            reservation = scope.text(member['reservation'], 'reservation')
            require(branch not in branches and reservation not in reservations,
                    'Reused branch or reservation')
            branches.add(branch)
            reservations.add(reservation)
        elif 'page' in member:
            page = scope.page_id(member['page'])
            require(page not in pages, 'Repeated approval page')
            pages.add(page)
        for uid in unique(member['needs_first'], 'prerequisites'):
            prerequisites.add(scope.page_id(uid))
        checks += unique(member['checks'], 'member checks', True)
        for path in unique(member['paths'], 'owned paths', True):
            check_path(path, tools)
            key_path = unicodedata.normalize('NFC', path).casefold()
            require(key_path not in paths, f'Overlapping ownership: {path}')
            paths.add(key_path)
    unique([name(c) for c in checks], 'check names')
    require(pages.isdisjoint(prerequisites), 'Needs first requires a previous release')
    return prerequisites


def checked_file(directory, record):
    filename = scope.text(record['file'], 'evidence file')
    path = directory / filename
    require(path.name == filename and not path.is_symlink() and path.is_file()
            and path.stat().st_size, f'Missing evidence: {filename}')
    require(hashlib.sha256(path.read_bytes()).hexdigest() == digest(record['sha256']),
            f'Changed evidence: {filename}')
    return path.stat().st_ino


def compare(directory, key, approval):
    current, blockers = scope.review(scope.read(directory / f'{key}.live.json'))
    require(not blockers and current['root'] == scope.page_id(approval['page']),
            f'{key}: wrong root or unresolved scope')
    diff = scope.compare(current, directory / f'{key}.snapshot.json', digest(approval['pin']))
    require(not any(diff[k] for k in ('changed', 'added', 'removed')), f'{key}: scope drift')
    return {p['id']: dict(p, revision=None) for p in current['pages']}


def approvals(directory, train):
    members = train['members']
    if train['kind'] == 'tools':
        fields(train['authorization'], 'file sha256')
        checked_file(directory, train['authorization'])
        return {m['id'] for m in members}
    pages = compare(directory, 'outcome', train['outcome'])
    root = pages[scope.page_id(train['outcome']['page'])]
    keys = {'outcome'}
    for member in members:
        if 'page' in member:
            child = compare(directory, member['id'], member)
            require(scope.page_id(member['page']) in root['contains']
                    and all(pages.get(uid) == page for uid, page in child.items()),
                    'Inconsistent member scope or outside approved outcome')
            keys.add(member['id'])
    lines = [line[9:] for line in root['content'].splitlines() if line.startswith('Packages ')]
    if lines or len(members) > 1 or 'page' in members[0]:
        require(len(lines) == 1 and json.loads(lines[0], object_pairs_hook=scope.unique_keys) == members,
                'Packages must match the frozen outcome')
    return keys


def release_key(value):
    key = scope.text(value, 'release').strip().casefold()
    if re.fullmatch(r'[0-9a-f]{32}|[0-9a-f]{8}(?:-[0-9a-f]{4}){3}-[0-9a-f]{12}', key):
        return scope.page_id(key)
    return key


def readback(directory, train, action, prerequisites, records):
    live = scope.read(directory / 'live.json')
    fields(live, 'at lead authorized approved prerequisites stage run_id')
    require(live['at'] == action and live['lead'] == train['lead'] and live['authorized'] is True,
            'Refresh authorization for this lead and gate')
    approved = live['approved']
    require(approved.keys() == approvals(directory, train) and all(v is True for v in approved.values()),
            'Missing approval')
    require(live['prerequisites'].keys() == prerequisites, 'Missing or unexpected prerequisite')
    withdrawn = {release_key(r['release']['id']) for r in records.values()
                 if r['phase'] == 'rollback' and 'release' in r}
    for receipt in live['prerequisites'].values():
        fields(receipt, 'stage release verified')
        require(receipt['stage'] == 'Done' and receipt['verified'] is True
                and release_key(receipt['release']) not in withdrawn, 'Unverified or withdrawn prerequisite')
    stage = 'Tools' if train['kind'] == 'tools' else {
        'plan': 'Ready', 'start': 'In progress'}.get(action, 'In review')
    require(live['stage'] == stage, f'Expected {stage}')
    if stage in ('Ready', 'Tools'):
        require(live['run_id'] is None, 'Unexpected claim')
    else:
        story_queue.run_id(live['run_id'])
    return live


def git(*args):
    data = subprocess.check_output(['git', *args], cwd=ROOT, text=True)
    return data.rstrip('\n')


def clean_head():
    require(not git('status', '--porcelain', '-uall'), 'Dirty working tree')
    return git('rev-parse', 'HEAD')


def changes(base, head):
    # Compare old and new blob IDs and modes as well as exact paths. Renames
    # must reserve both sides. No reliance on a successful cherry-pick alone.
    raw = git('diff', '--raw', '-z', '--no-abbrev', '--no-renames', '--no-ext-diff',
              base, head, '--').split('\0')
    return dict(zip(raw[1::2], raw[::2]))


def assembly(train, proof):
    ids = {m['id'] for m in train['members']}
    commits = proof['commits']
    sources = proof.get('sources', commits)
    require(commits.keys() == sources.keys() == ids, 'Missing or unexpected member commit')
    previous = train['base']
    for member in train['members']:
        key = member['id']
        head = digest(commits[key], 40)
        source = digest(sources[key], 40)
        require(git('rev-list', '--parents', '-1', head) == f'{head} {previous}',
                f'{key}: wrong parent or application order')
        applied = changes(previous, head)
        require(applied.keys() == set(member['paths']), f'{key}: applied paths differ')
        if train['kind'] == 'tools':
            branch = member['branch']
            git('check-ref-format', 'refs/heads/' + branch)
            require(git('rev-parse', '--verify', 'refs/heads/' + branch) == source,
                    f'{key}: source branch moved')
        if source != head:
            require(git('merge-base', train['base'], source) == train['base']
                    and changes(train['base'], source) == applied, f'{key}: source delta differs')
        previous = head
    require(previous == proof['revision'] == clean_head(), 'Combined revision differs')


def evidence(directory, train, action, record):
    proof = scope.read(directory / 'proof.json')
    tools = train['kind'] == 'tools'
    fields(proof, 'revision build commits checks' +
           (' sources' if tools or 'sources' in proof else ''))
    require(proof['build'] == train.get('build'), 'Wrong build in proof')
    assembly(train, proof)
    expected = set(train['combined']) | {'technical'}
    for member in train['members']:
        expected.update(member['checks'])
    if not tools and action != 'integrate':
        expected.add('playtest')
    require(proof['checks'].keys() == expected, 'Incomplete or unexpected check inventory')
    files = []
    for key, result in proof['checks'].items():
        fields(result, 'result file sha256')
        require(result['result'] == 'pass', f'Failed check: {key}')
        files.append(checked_file(directory, result))
    unique(files, 'evidence files')
    if 'proof' in record:
        before = record['proof']
        expected = dict(before['checks'])
        if action == 'before-install':
            expected['playtest'] = proof['checks']['playtest']
        require(proof == dict(before, checks=expected), 'Changed proof after integration')
    record['proof'] = proof


def matches_claim(common, train, run):
    expected = dict(page_id=scope.page_id(train['outcome']['page']), run_id=run) if run else None
    require(story_queue.read_owner(common / 'yonderwood-story.json') == expected,
            'Unexpected checkout or lost ownership')


def check_executable(folder):
    # The existing package fingerprint deliberately covers bytes, not modes.
    path = folder / 'Yonderwood.app/Contents/MacOS/Yonderwood'
    require(path.is_file() and path.resolve() == path and path.stat().st_size
            and os.access(path, os.X_OK), f'Missing or unusable executable: {path}')


def fallback(apps):
    summary = installed_summary(apps, EVIDENCE)
    current = summary['build']
    check_executable(apps.root / current)
    require(apps.shortcut.is_symlink(), 'Missing release shortcut')
    report = scope.read(EVIDENCE / current / 'report.json')
    return dict(build=current, revision=summary['revision'], sha256=report['artifact']['sha256'])


def unused(apps, version):
    for path in (ROOT / 'Builds' / version, EVIDENCE / version, apps.root / version):
        require(not os.path.lexists(path), f'Build ID already used at {path}')


def match_walk(check, result, walk):
    script = Path(result['script'])
    # Validators can append summary checks without writing extra states.
    observed = {k: str(script.parent / (k + '.json')) for k in walk.expected}
    frames = [str(script.parent / f['file']) for f in result['frames']]
    require(check['script'] == str(script) and check['observed'] == observed
            and check['screenshots'] == frames, f"Changed walk evidence: {check['id']}")


def candidate_walks(runner, directory, folder, checks, package_id):
    receipts = {}
    for check in checks:
        key = check['id']
        result = runner['previous'](directory, folder / 'Yonderwood.app', key, package_id)
        require(result is not None, f'Missing or changed walk: {key}')
        match_walk(check, result, runner['CATALOG'].walk(key))
        receipt = Path(result['script']).parent / '.verified.json'
        receipts[key] = scope.read(receipt)
    return scope.digest(receipts)


def shortcut_walk(directory, check, walk, shortcut=None):
    # Recovery uses its own temporary shortcut, removed by the native runner.
    prefix = 'installed' if shortcut else 'recovery'
    script = Path(check['script'])
    run = script.parent
    require(run.parent == directory and re.fullmatch(prefix + '-[0-9]+', run.name)
            and not run.is_symlink() and script == run / 'walk.txt' and not script.is_symlink()
            and script.read_text() == walk.text().strip() + '\nwait 0.2\nexit\n',
            f'Wrong {prefix} walk or script')
    result = scope.read(run / 'result.json')
    require(not (run / 'result.json').is_symlink() and result['case'] == run.name
            and result['script'] == str(script) and result['build_id'] == directory.name
            and result['result'] == 'pass' and result['checks'] == list(walk.expected),
            f'Missing {prefix} launch result')
    if shortcut:
        require(result['app'] == str(shortcut) and 'fresh' in walk.expected, 'Wrong installed launch')
        match_walk(check, result, walk)
    else:
        app = Path(result['app'])
        require(result == check and app.name == 'Yonderwood.app'
                and app.parent.name.startswith('yw-trial-'), 'Wrong recovery launch')
    states = {}
    for label in walk.expected:
        path = run / (label + '.json')
        require(not path.is_symlink(), f'Linked {prefix} observation')
        state = scope.read(path)
        require(state['build'] == directory.name and 'Evening' in state['map'],
                f'Changed {prefix} observation: {label}')
        states[label] = state
    walk.validate(states, {'checks': []})
    frames = [step.split()[1] + '.png' for step in walk.steps if step.startswith('shot ')]
    require(frames and [frame['file'] for frame in result['frames']] == frames,
            f'Missing {prefix} frames')
    for image in result['frames']:
        checked_file(run, dict(file=image['file'], sha256=image['digest']))


def package(record, closing):
    version = record['train']['build']
    revision = record['proof']['revision']
    folder = ROOT / 'Builds' / version / 'Mac'
    directory = EVIDENCE / version
    info = scope.read(directory / 'build.json')
    stamp = scope.read(directory / 'package.json')
    report = scope.read(directory / 'report.json')
    require(info['build_id'] == report['build_id'] == version
            and info['revision'] == report['revision'] == revision,
            'Wrong package revision or build')
    artifact = report['artifact']
    check_executable(folder)
    require(Path(artifact['package_path']).resolve() == folder
            and info['inputs'] == stamp['inputs'] == artifact['inputs'] == build.inputs()
            and stamp['sha256'] == artifact['sha256'] == fingerprint(folder),
            'Package or game inputs changed')
    # Import the trusted runner only at the playable gates. Never invoke main.
    runner = runpy.run_path(str(ROOT / 'Tools/game'))
    cases = list(runner['CASES'])
    rules = list(runner['RULES'])
    checks = report['checks']
    required = cases + (['installed'] if closing else [])
    require(runner['current_pass'](report, stamp, installed=closing)
            and cases and rules and report['harness'] == runner['harness_id']()
            and report['result'] == 'pass' and report['skipped'] == []
            and report['rollback_fixture'] is True
            and report['rules'] == dict.fromkeys(rules, 'pass')
            and [c['id'] for c in checks] == required
            and all(c['result'] == 'pass' and c['required'] is True for c in checks),
            'Incomplete checks, failed recovery fixture or changed harness')
    walks = checks[:len(cases)]
    candidate = dict(stamp=stamp, harness=report['harness'], checks=scope.digest(walks),
                     rules=report['rules'], coverage=report['coverage'],
                     receipts=candidate_walks(runner, directory, folder, walks, stamp['sha256']))
    if not closing:
        require(report['rollback_checked'] is False and 'installed_build_id' not in artifact,
                'Already installed or attempted recovery')
        record['candidate'] = candidate
        return
    require(record['candidate'] == candidate, 'Candidate changed since review')
    apps = Releases()
    summary = installed_summary(apps, EVIDENCE)
    prior = record['fallback']
    check_executable(apps.root / version)
    check_executable(apps.root / prior['build'])
    require(summary['build'] == version and summary['revision'] == revision
            and summary['previous'] == report['previous_working_build'] == prior['build']
            and fingerprint(apps.root / prior['build']) == prior['sha256']
            and artifact['shortcut'] == str(apps.shortcut) and apps.shortcut.is_symlink()
            and report['rollback_checked'] is True and report['recovery_run']['result'] == 'pass',
            'Installed app, recovery or fallback differs')
    shortcut_walk(directory, report['recovery_run'], runner['CATALOG'].walk('first'))
    shortcut_walk(directory, checks[-1], runner['CATALOG'].walk('installed'), apps.shortcut)
    record['installed'] = summary


def link_release(directory, record, records):
    release = scope.read(directory / 'release.json')
    fields(release, 'id revision build members')
    uid = release_key(release['id'])
    known = {release_key(r['release']['id']) for r in records.values() if 'release' in r}
    known.update(release_key(receipt['release']) for r in records.values()
                 for receipt in r['gates']['plan']['prerequisites'].values())
    require(uid not in known, 'Release ID already linked or used by a prerequisite')
    require(release['revision'] == record['proof']['revision']
            and release['build'] == record['train']['build']
            and release['members'] == [m['id'] for m in record['train']['members']],
            'Release must cover exactly this train')
    record['release'] = release


def exclusions(members, member):
    excluded = []
    for item in members:
        if item['id'] == member or set(item['after']).intersection(excluded):
            excluded.append(item['id'])
    require(excluded, 'Hold requires a known member')
    return excluded


def advance(args, common, records):
    directory, action = args.directory, args.action
    train = scope.read(directory / 'train.json')
    key = name(train['id'])
    # A tools-only pilot can use the reviewed CLI before its first commit.
    if train['kind'] != 'tools':
        require(ROOT == build.ROOT, 'Use the playable checkout’s own train CLI')
    if action == 'plan':
        require(key not in records, 'Train ID already used')
        if train['kind'] == 'playable':
            for other in records.values():
                if other['train']['kind'] == 'playable':
                    require(other['train']['build'] != train['build'], 'Reserved build ID')
                    require(other['phase'] in ('hold', 'close', 'rollback'), 'Another active train')
        records[key] = dict(train=train, phase=None, gates={})
    record = records[key]
    phase = record['phase']
    require(record['train']['lead'] == args.lead, 'Wrong lead')
    if action == 'status':
        return record
    if action == 'hold':
        require(phase in ('plan', 'start', 'integrate', 'before-install'), 'Cannot hold this phase')
        if phase == 'before-install':
            require(fallback(Releases()) == record['fallback'], 'Reconcile installation first')
        record.update(excluded=exclusions(record['train']['members'], args.member),
                      reason=scope.text(args.reason, 'hold reason'), phase=action)
        return record
    require(scope.digest(train) == scope.digest(record['train']), 'Changed manifest')
    playable = train['kind'] == 'playable'
    if action == 'rollback':
        require(playable and phase in ('before-install', 'close'), 'No candidate to recover')
        require(fallback(Releases()) == record['fallback'], 'Previous installation not restored')
        record.update(phase=action, withdrawn=[m['id'] for m in train['members']])
        return record
    flow = [None, 'plan', 'start', 'integrate'] + (['before-install'] if playable else []) + ['close']
    require(phase in flow[:-1] and flow[flow.index(phase) + 1] == action,
            f'Cannot advance from {phase} to {action}')
    prerequisites = validate(train)
    live = readback(directory, train, action, prerequisites, records)
    if phase:
        require(live['prerequisites'] == record['gates']['plan']['prerequisites'],
                'Prerequisite release changed')
    if playable:
        matches_claim(common, train, live['run_id'])
        if action == 'start':
            require(all(row['gates'].get('start', {}).get('run_id') != live['run_id']
                        for row in records.values()), 'Checkout run ID already used')
        if action not in ('plan', 'start'):
            require(live['run_id'] == record['gates']['start']['run_id'], 'Run ID changed')
    if action in ('plan', 'start'):
        require(clean_head() == train['base'], 'Base revision moved')
    else:
        evidence(directory, train, action, record)
    if playable:
        apps = Releases()
        if action in ('plan', 'start', 'integrate'):
            unused(apps, train['build'])
        if action == 'plan':
            record['fallback'] = fallback(apps)
        elif action != 'close':
            require(fallback(apps) == record['fallback'], 'Current installation changed')
        if action not in ('plan', 'start'):
            require(build.version() == train['build'], 'Wrong tuning build ID')
        if action in ('before-install', 'close'):
            package(record, action == 'close')
        if action == 'close':
            link_release(directory, record, records)
        matches_claim(common, train, live['run_id'])
    record['gates'][action] = live
    record['phase'] = action
    return record


def run(args):
    directory = args.directory.resolve(strict=True)
    require(not directory.is_relative_to(ROOT) or directory.is_relative_to(EVIDENCE / 'build-plans'),
            'Use private inputs outside the tree or under Evidence/build-plans')
    args.directory = directory
    require(Path(git('rev-parse', '--show-toplevel')).resolve() == ROOT, 'Wrong repository')
    common = (ROOT / git('rev-parse', '--git-common-dir')).resolve(strict=True)
    ledger = common / 'yonderwood-trains.json'
    # One lock for worktrees, ID reservation and the atomic phase transition.
    with (common / 'yonderwood-trains.lock').open('a') as guard:
        fcntl.flock(guard, fcntl.LOCK_EX)
        records = {}
        if os.path.lexists(ledger):
            saved = scope.read(ledger)
            fields(saved, 'records sha256')
            records = saved['records']
            require(saved['sha256'] == scope.digest(records), 'Damaged train ledger')
        result = advance(args, common, records)
        if args.action != 'status':
            output = NamedTemporaryFile('w', dir=common, encoding='utf-8', delete=False)
            try:
                with output:
                    json.dump(dict(records=records, sha256=scope.digest(records)), output, indent=2)
                    output.flush()
                    os.fsync(output.fileno())
                os.replace(output.name, ledger)
            finally:
                Path(output.name).unlink(missing_ok=True)
            fd = os.open(common, os.O_RDONLY)
            try:
                os.fsync(fd)
            finally:
                os.close(fd)
        return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=ACTIONS)
    parser.add_argument('directory', type=Path)
    parser.add_argument('--lead', required=True)
    parser.add_argument('--member', help='member to hold')
    parser.add_argument('--reason', help='why this member is on hold')
    args = parser.parse_args()
    if args.action != 'hold' and (args.member is not None or args.reason is not None):
        parser.error('Only hold accepts --reason and --member')
    for key in list(os.environ):
        if key.startswith('GIT_') and key not in ('GIT_CONFIG_GLOBAL', 'GIT_CONFIG_NOSYSTEM'):
            del os.environ[key]
    os.environ.update(GIT_OPTIONAL_LOCKS='0', GIT_NO_LAZY_FETCH='1', GIT_ALLOW_PROTOCOL='')
    try:
        print(json.dumps(run(args), indent=2))
    except (ValueError, KeyError, TypeError, AttributeError, OSError, RecursionError,
            ImportError, AssertionError, subprocess.CalledProcessError) as error:
        print(f'Train stopped: {error}', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
