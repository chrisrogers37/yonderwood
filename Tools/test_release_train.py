"""Exercise the lead CLI in disposable repositories with inert app bundles."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from uuid import uuid4

import build_scope
from install import Releases, fingerprint
from release_summary import installed_summary


TOOLS = Path(__file__).resolve().parent
TUNING = 'Game/Yonderwood/Content/Tuning/farm.json'
EXE = 'Yonderwood.app/Contents/MacOS/Yonderwood'
OLD, NEW = 'sample-01', 'sample-02'


FIXTURE_RUNNER = """
import hashlib
import json
CASES = ('garden',)
RULES = ('care',)
def harness_id():
    return 'a' * 64
class Catalog:
    expected = ('fresh',)
    steps = ('shot fresh',)
    def walk(self, name):
        return self
    def validate(self, states, report):
        if states['fresh']['blocked']:
            raise AssertionError('Blocked')
    def text(self):
        return self.steps[0]
CATALOG = Catalog()
def current_pass(report, stamp, *, installed=False):
    return report.get('coverage') == {'garden': 'pass'}
def previous(directory, app, name, package):
    run = directory / (name + '-123')
    receipt = json.loads((run / '.verified.json').read_text())
    if receipt['evidence'] == hashlib.sha256((run / 'fresh.json').read_bytes()).hexdigest():
        return json.loads((run / 'result.json').read_text())
"""


def write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data), encoding='utf-8')


class Train(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name).resolve()
        home = root / 'home'
        home.mkdir()
        self.repo = root / 'repo'
        self.data = root / 'private'
        self.data.mkdir()
        self.env = dict(PATH=os.environ['PATH'], HOME=str(home), GIT_CONFIG_NOSYSTEM='1',
                        GIT_CONFIG_GLOBAL=os.devnull, GIT_AUTHOR_NAME='Tester',
                        GIT_AUTHOR_EMAIL='test@example.invalid', GIT_COMMITTER_NAME='Tester',
                        GIT_COMMITTER_EMAIL='test@example.invalid')
        tools = self.repo / 'Tools'
        tools.mkdir(parents=True)
        for module in ('build', 'build_scope', 'install', 'release_summary', 'story_queue',
                       'release_train', 'platform_package'):
            shutil.copyfile(TOOLS / (module + '.py'), tools / (module + '.py'))
        (tools / 'game').write_text(FIXTURE_RUNNER)
        (self.repo / '.gitignore').write_text('/Builds/\n/Evidence/\n')
        write(self.repo / TUNING, dict(build=OLD))
        # No user Git templates, hooks or repository overrides in the fixture.
        self.git('init', '-q', '--template=')
        self.git('add', '.')
        self.git('commit', '-qm', 'base')
        self.base = self.git('rev-parse', 'HEAD')
        self.evidence = self.repo / 'Evidence'
        apps = home / 'Applications'
        self.apps = Releases(apps / 'Yonderwood Builds', apps / 'Yonderwood.app')
        self.run_id = None

    def command(self, *args, reject=False):
        result = subprocess.run(args, cwd=self.repo, env=self.env, text=True,
                                capture_output=True, timeout=15)
        if reject:
            self.assertNotEqual(result.returncode, 0, result.stdout)
            self.assertTrue(result.stderr.strip())
            self.assertNotIn('Traceback', result.stderr)
        else:
            self.assertEqual(result.returncode, 0, result.stderr)
        return result.stdout.strip()

    def git(self, *args):
        return self.command('git', *args)

    def queue(self, *args):
        return json.loads(self.command(sys.executable, '-B', 'Tools/story_queue.py', *args))

    def action(self, verb, *args, lead='sam', reject=False):
        result = self.command(sys.executable, '-B', 'Tools/release_train.py', verb,
                              self.data, '--lead', lead, *args, reject=reject)
        if not reject:
            state = json.loads(result)
            if verb != 'status':
                self.assertEqual(state['phase'], verb)
            return state

    def snapshot(self, name, children=(), content=None):
        page = dict(id=str(uuid4()), title=name, revision='r1', content=content or name,
                    contains=[child['id'] for child in children])
        export = dict(version=1, root=page['id'], pages=[page, *children])
        scope, blockers = build_scope.review(export)
        self.assertFalse(blockers)
        write(self.data / (name + '.live.json'), export)
        build_scope.freeze(scope, self.data / (name + '.snapshot.json'))
        return page, dict(page=page['id'], pin=build_scope.digest(scope))

    def output(self, name):
        path = self.data / name
        path.write_text(name + ' on ' + self.git('rev-parse', 'HEAD'))
        return dict(file=name, sha256=hashlib.sha256(path.read_bytes()).hexdigest())

    def prepare(self, count=2, tools=False, derived=False, inconsistent=False, needs=None, mixed=False):
        self.tools = tools
        self.ids = ['pond', 'fish', 'net', 'sun'][:count]
        self.members = []
        self.approved = {}
        self.prerequisites = {}
        self.train = dict(version=1, id='demo', lead='sam', base=self.base, combined=['smoke'],
                          kind='tools' if tools else 'playable', members=self.members)
        children = []
        for index, name in enumerate(self.ids):
            path = 'Tools/' + name + '.py' if tools else (
                TUNING if index == 0 else 'Game/Yonderwood/Source/' + name + '.cpp')
            member = dict(id=name, owner='owner-' + name, paths=[path],
                          after=self.ids[index-1:index] if index in (1, 2) else [],
                          needs_first=[], checks=[name + '-test'])
            if not index and needs:
                member['needs_first'] = [needs]
            self.members.append(member)
            if tools:
                member.update(branch='delivery/' + name, reservation='reserved-' + name)
                self.approved[name] = True
            elif count > 1 and not (derived or (mixed and index == 0)):
                child, pin = self.snapshot(name)
                children.append(child)
                member.update(pin)
                self.approved[name] = True
        if tools:
            self.train.update(authorization=self.output('request.txt'))
        else:
            if inconsistent:
                children[0]['content'] = 'different scope in combined approval'
            content = 'Packages ' + json.dumps(self.members) if count > 1 else None
            _, outcome = self.snapshot('outcome', children, content)
            self.train.update(outcome=outcome, build=NEW)
            self.approved['outcome'] = True
            self.package(OLD)
            self.switch(OLD, None)
        write(self.data / 'train.json', self.train)

    def gate(self, verb, reject=False, **changes):
        stage = {'plan': 'Ready', 'start': 'In progress'}.get(verb, 'In review')
        live = dict(at=verb, lead='sam', authorized=True, approved=self.approved,
                    prerequisites=self.prerequisites, stage='Tools' if self.tools else stage,
                    run_id=self.run_id)
        live.update(changes)
        write(self.data / 'live.json', live)
        return self.action(verb, reject=reject)

    def claim(self):
        self.page = self.train['outcome']['page']
        self.run_id = self.queue('claim', self.page)['run_id']

    def begin(self):
        self.gate('plan')
        self.claim()
        self.gate('start')
        self.assemble()

    def assemble(self):
        commits, sources = {}, {}
        for member in self.members:
            name = member['id']
            path, = member['paths']
            if self.tools:
                self.git('checkout', '-qb', member['branch'], self.base)
            write(self.repo / path, dict(build=NEW) if path == TUNING else name)
            self.git('add', '--', path)
            self.git('commit', '-qm', name)
            if self.tools:
                sources[name] = self.git('rev-parse', 'HEAD')
                self.git('checkout', '-q', '-')
                self.git('cherry-pick', sources[name])
            commits[name] = self.git('rev-parse', 'HEAD')
        checks = ['technical', 'smoke'] + [name + '-test' for name in self.ids]
        self.proof = dict(revision=self.git('rev-parse', 'HEAD'), commits=commits,
                          build=self.train.get('build'), checks={
                              key: dict(result='pass', **self.output(key + '.log'))
                              for key in checks})
        if self.tools:
            self.proof.update(sources=sources)
        write(self.data / 'proof.json', self.proof)

    def observation(self, build, name):
        run = self.evidence / build / (name + '-123')
        fresh = run / 'fresh.json'
        write(fresh, dict(build=build, map='Evening', blocked=0))
        script = run / 'walk.txt'
        script.write_text('shot fresh\nwait 0.2\nexit\n')
        image = run / 'fresh.png'
        image.write_bytes(b'inert screenshot')
        frame = dict(file=image.name, digest=hashlib.sha256(image.read_bytes()).hexdigest())
        app = self.repo / 'Builds' / build / 'Mac' / 'Yonderwood.app'
        if name == 'installed':
            app = self.apps.shortcut
        elif name == 'recovery':
            app = self.data / 'yw-trial-fake' / 'Yonderwood.app'
        else:
            write(run / '.verified.json', dict(evidence=hashlib.sha256(fresh.read_bytes()).hexdigest()))
        # A candidate validator can append a summary that has no state file.
        checks = ['fresh', 'Round trip verified'] if name == 'garden' else ['fresh']
        write(run / 'result.json', dict(case=run.name, build_id=build, result='pass',
                                      app=str(app), script=str(script), frames=[frame], checks=checks))
        return dict(id=name, result='pass', required=True, observed=dict(fresh=str(fresh)),
                    script=str(script), screenshots=[str(image)])

    def package(self, build):
        folder = self.repo / 'Builds' / build / 'Mac'
        evidence = self.evidence / build
        write(folder / EXE, build)
        (folder / EXE).chmod(0o755)
        inputs = self.command(sys.executable, '-B', '-c',
                              "import sys; sys.path.insert(0, 'Tools'); import build; print(build.inputs())")
        info = dict(build_id=build, revision=self.git('rev-parse', 'HEAD'), inputs=inputs, seconds=1)
        stamp = dict(inputs=inputs, sha256=fingerprint(folder))
        report = dict(build_id=build, revision=info['revision'], harness='a' * 64,
                      artifact=dict(package_path=str(folder), **stamp), rollback_checked=False,
                      rollback_fixture=True, result='pass', skipped=[], rules=dict(care='pass'),
                      coverage=dict(garden='pass'),
                      checks=[self.observation(build, 'garden')])
        write(evidence / 'build.json', info)
        write(evidence / 'package.json', stamp)
        write(evidence / 'report.json', report)
        return report

    def switch(self, build, previous):
        shutil.copytree(self.repo / 'Builds' / build / 'Mac', self.apps.root / build)
        self.apps.switch(build, previous)
        path = self.evidence / build / 'report.json'
        report = build_scope.read(path)
        self.observation(build, 'recovery')
        recovery = build_scope.read(path.parent / 'recovery-123/result.json')
        report.update(rollback_checked=True, recovery_run=recovery, previous_working_build=previous)
        report['artifact'].update(installed_build_id=build, shortcut=str(self.apps.shortcut),
                                  installed_path=str(self.apps.shortcut.resolve()))
        report['checks'].append(self.observation(build, 'installed'))
        write(path, report)
        self.assertEqual(installed_summary(self.apps, self.evidence)['build'], build)
        return report

    def verify(self):
        self.gate('integrate')
        self.proof['checks']['playtest'] = dict(result='pass', **self.output('playtest.log'))
        write(self.data / 'proof.json', self.proof)
        return self.package(NEW)

    def link(self):
        write(self.data / 'release.json', dict(id='release-02', revision=self.proof['revision'],
                                              build=NEW, members=self.ids))

    def test_status_and_id_reservation_survive_worktree_change(self):
        self.prepare(tools=True)
        planned = self.gate('plan')
        other = self.repo.parent / 'other'
        self.git('worktree', 'add', '-q', '--detach', other, self.base)
        self.repo = other
        self.assertEqual(self.action('status'), planned)
        self.gate('plan', reject=True)

    def test_tools_never_claim(self):
        self.prepare(tools=True)
        self.gate('plan')
        self.gate('start')
        self.assemble()
        self.gate('integrate')
        self.gate('before-install', reject=True)
        self.gate('close')
        self.assertEqual(self.queue('status'), {'status': 'idle'})
        self.assertFalse(self.apps.root.exists())

    def test_group_restart_close_and_rollback(self):
        self.prepare()
        self.begin()
        self.verify()
        self.assertEqual(self.action('status')['phase'], 'integrate')
        self.gate('before-install')
        self.assertEqual(self.apps.read()['current'], OLD)
        self.switch(NEW, OLD)
        self.gate('close', reject=True)
        write(self.data / 'release.json', dict(id='release-02', revision=self.proof['revision'],
                                              build=NEW, members=['pond']))
        self.gate('close', reject=True)
        self.link()
        self.gate('close')
        self.action('rollback', reject=True)
        self.assertEqual(self.apps.read()['current'], NEW)
        self.apps.rollback()
        self.action('rollback')
        self.assertEqual(installed_summary(self.apps, self.evidence)['build'], OLD)
        self.assertEqual(self.queue('status')['run_id'], self.run_id)
        self.queue('release', self.page, self.run_id)
        self.run_id = None
        self.gate('plan', reject=True)

        # A fresh lead read cannot make an explicitly withdrawn release valid.
        previous = self.page
        self.data = self.data.parent / 'next'
        _, outcome = self.snapshot('outcome')
        self.members[0].pop('page')
        self.members[0].pop('pin')
        self.members[0]['needs_first'] = [previous]
        self.prerequisites[previous] = dict(stage='Done', verified=True, release='release-02')
        self.approved = {'outcome': True}
        self.train.update(id='next', build='sample-03', base=self.git('rev-parse', 'HEAD'),
                          members=self.members[:1], outcome=outcome)
        write(self.data / 'train.json', self.train)
        self.gate('plan', reject=True)
        self.prerequisites[previous]['release'] = 'replacement'
        self.gate('plan')

    def test_release_cannot_reuse_a_prerequisite(self):
        prior = str(uuid4())
        self.prepare(needs=prior)
        self.prerequisites[prior] = dict(stage='Done', verified=True, release='release-02')
        self.begin()
        self.verify()
        self.gate('before-install')
        self.switch(NEW, OLD)
        self.link()
        self.gate('close', reject=True)
        self.assertEqual(self.action('status')['phase'], 'before-install')
        write(self.data / 'release.json', dict(id='release-03', revision=self.proof['revision'],
                                              build=NEW, members=self.ids))
        self.gate('close')

    def test_build_ids_must_work_for_packaging_and_closure(self):
        self.prepare(count=1)
        for bad in ('route_01', 'route.01', 'a' * 65, 'con', 'win64-local'):
            with self.subTest(build=bad):
                write(self.data / 'train.json', dict(self.train, build=bad))
                self.gate('plan', reject=True)
        write(self.data / 'train.json', self.train)
        self.gate('plan')

    def test_single_ready_step_one_claim(self):
        self.prepare(count=1)
        self.gate('plan')
        self.gate('start', reject=True, run_id=str(uuid4()))
        self.claim()
        self.gate('start', reject=True, run_id=str(uuid4()))
        self.gate('start')
        self.assemble()
        self.verify()
        self.gate('before-install')
        self.switch(NEW, OLD)
        self.link()
        self.gate('close')
        self.queue('release', self.page, self.run_id)

    def test_individually_valid_snapshots_disagree_about_child(self):
        self.prepare(inconsistent=True)
        self.gate('plan', reject=True)

    def test_derived_packages_cannot_expand_frozen_outcome(self):
        self.prepare(derived=True)
        write(self.data / 'train.json', dict(self.train, members=[
            self.members[0], dict(self.members[1], paths=['Game/unapproved.cpp'])]))
        self.gate('plan', reject=True)
        write(self.data / 'train.json', self.train)
        self.gate('plan')

    def test_pinned_member_may_not_be_dropped(self):
        self.prepare()
        del self.approved['fish']
        write(self.data / 'train.json', dict(self.train, members=[self.members[0]]))
        self.gate('plan', reject=True)

    def test_mixed_membership_requires_the_whole_roster(self):
        self.prepare(mixed=True)
        write(self.data / 'train.json', dict(self.train, members=[self.members[0]]))
        self.gate('plan', reject=True, approved={'outcome': True})
        write(self.data / 'train.json', self.train)
        self.gate('plan')

    def test_group_cannot_be_recast_as_single_feature(self):
        self.prepare(derived=True)
        write(self.data / 'train.json', dict(self.train, members=[self.members[0]]))
        self.gate('plan', reject=True)

    def test_hold_retires_derived_packages_and_all_dependents(self):
        self.prepare(count=4, derived=True)
        self.gate('plan')
        self.claim()
        self.gate('start')
        held = self.action('hold', '--member', 'pond', '--reason', 'source conflict')
        self.assertCountEqual(held['excluded'], ['pond', 'fish', 'net'])
        self.assertEqual(self.action('status')['phase'], 'hold')
        self.queue('release', self.page, self.run_id)
        self.run_id = None
        self.gate('plan', reject=True)
        write(self.data / 'train.json', dict(self.train, id='retry'))
        self.gate('plan', reject=True)
        write(self.data / 'train.json', dict(self.train, id='retry', build='sample-03'))
        self.gate('plan')

    def test_authority_dependencies_and_ownership(self):
        prerequisite = str(uuid4())
        self.prepare(needs=prerequisite)
        first, second = self.members
        path = self.data / 'train.json'
        write(path, self.train)
        self.gate('plan', reject=True)
        receipt = dict(stage='Done', release='earlier', verified=False)
        self.prerequisites[prerequisite] = receipt
        self.gate('plan', reject=True)
        receipt.update(verified=True)
        self.gate('plan', reject=True, stage='Draft')
        self.gate('plan', reject=True, approved={'outcome': True, 'pond': True})
        self.gate('plan', reject=True, authorized=1)
        self.gate('plan', reject=True, approved=dict(self.approved, fish=False))
        for change in (dict(paths=first['paths']), dict(after=['unknown']),
                       dict(checks=first['checks']), dict(pin=first['pin']),
                       dict(needs_first=[first['page']])):
            with self.subTest(change=change):
                write(path, dict(self.train, members=[first, dict(second, **change)]))
                self.gate('plan', reject=True)
        write(path, self.train)
        self.action('plan', lead='other', reject=True)
        self.gate('plan')
        self.claim()
        self.gate('start', reject=True, prerequisites={})
        write(path, dict(self.train, combined=['changed']))
        self.gate('start', reject=True)
        write(path, self.train)
        self.gate('start')

    def test_tools_sources_and_authorization(self):
        self.prepare(tools=True)
        request = self.data / 'request.txt'
        saved = request.read_bytes()
        request.write_text('changed')
        self.gate('plan', reject=True)
        request.write_bytes(saved)
        for path in (TUNING, 'Tools/create_assets.py', 'Tools/../outside'):
            first, second = self.members
            write(self.data / 'train.json', dict(self.train, members=[dict(first, paths=[path]), second]))
            self.gate('plan', reject=True)
        write(self.data / 'train.json', self.train)
        self.gate('plan')
        self.gate('start')
        self.assemble()
        proof = self.data / 'proof.json'
        write(proof, dict(self.proof, sources={}))
        self.gate('integrate', reject=True)
        write(proof, self.proof)
        self.gate('integrate')
        self.git('branch', '-f', self.members[0]['branch'], self.base)
        self.gate('close', reject=True)

    def test_wrong_application_and_failed_or_reused_checks(self):
        self.prepare()
        self.begin()
        path = self.data / 'proof.json'
        checks = self.proof['checks']
        for key in ('fish-test', 'technical', 'smoke'):
            with self.subTest(check=key):
                bad = {**checks, key: dict(checks[key], result='fail')}
                write(path, dict(self.proof, checks=bad))
                self.gate('integrate', reject=True)
        write(path, dict(self.proof, checks=dict(checks, technical=checks['smoke'])))
        self.gate('integrate', reject=True)
        write(path, dict(self.proof, revision=self.base))
        self.gate('integrate', reject=True)
        write(path, self.proof)
        original = self.proof['revision']
        write(self.repo / 'extra.json', 'unowned')
        self.git('add', 'extra.json')
        self.git('commit', '--amend', '--no-edit', '-q')
        amended = self.git('rev-parse', 'HEAD')
        write(path, dict(self.proof, revision=amended,
                         commits=dict(self.proof['commits'], fish=amended)))
        self.gate('integrate', reject=True)
        self.git('checkout', '-q', original)
        write(path, self.proof)
        self.gate('integrate')

    def test_before_install_compares_live_scope_frozen_proof_and_package(self):
        self.prepare()
        self.begin()
        report = self.verify()
        child = self.data / 'fish.live.json'
        original = build_scope.read(child)
        write(child, dict(original, pages=[dict(original['pages'][0], content='another feature')]))
        self.gate('before-install', reject=True)
        write(child, original)
        proof = self.data / 'proof.json'
        changed = dict(self.proof['checks'], technical=dict(result='pass', **self.output('other.log')))
        write(proof, dict(self.proof, checks=changed))
        self.gate('before-install', reject=True)
        write(proof, self.proof)
        path = self.evidence / NEW / 'report.json'
        for change in (dict(harness='b' * 64), dict(revision=self.base), dict(skipped=['garden']),
                       dict(checks=[]), dict(rules={}), dict(coverage={}),
                       dict(coverage={'garden': 'fail'}), dict(rollback_fixture=False)):
            with self.subTest(change=change):
                write(path, dict(report, **change))
                self.gate('before-install', reject=True)
        write(path, report)
        exe = self.repo / 'Builds' / NEW / 'Mac' / EXE
        write(exe, 'altered')
        self.gate('before-install', reject=True)
        write(exe, NEW)
        self.gate('before-install')

    def test_permission_loss_blocks_promotion_closure_and_recovery(self):
        self.prepare()
        self.begin()
        self.verify()

        def refuse(path, gate):
            previous = self.action('status')
            path.chmod(0o644)
            if gate == 'rollback':
                self.action(gate, reject=True)
            else:
                self.gate(gate, reject=True)
            self.assertEqual(self.action('status'), previous)
            self.assertEqual(self.queue('status')['run_id'], self.run_id)
            path.chmod(0o755)

        fallback = self.apps.root / OLD / EXE
        refuse(self.repo / 'Builds' / NEW / 'Mac' / EXE, 'before-install')
        refuse(fallback, 'before-install')
        self.gate('before-install')
        self.switch(NEW, OLD)
        self.link()
        refuse(self.apps.root / NEW / EXE, 'close')
        refuse(fallback, 'close')
        self.gate('close')
        self.apps.rollback()
        refuse(fallback, 'rollback')
        self.action('rollback')
        self.queue('release', self.page, self.run_id)

    def test_recover_after_damaged_install_before_closure(self):
        self.prepare()
        self.begin()
        self.verify()
        self.gate('before-install')
        self.switch(NEW, OLD)
        self.link()
        write(self.apps.root / NEW / EXE, 'damaged')
        self.gate('close', reject=True)
        self.assertEqual(self.action('status')['phase'], 'before-install')
        self.apps.rollback()
        self.action('rollback')
        self.assertEqual(installed_summary(self.apps, self.evidence)['build'], OLD)
        self.queue('release', self.page, self.run_id)

    def test_candidate_walk_must_still_match_at_both_gates(self):
        self.prepare()
        self.begin()
        report = self.verify()
        path = self.evidence / NEW / 'report.json'
        fresh = Path(report['checks'][0]['observed']['fresh'])
        for gate in ('before-install', 'close'):
            previous = fresh.read_bytes()
            fresh.unlink()
            self.gate(gate, reject=True)
            write(fresh, dict(build=NEW, map='Evening', blocked=1))
            self.gate(gate, reject=True)
            fresh.write_bytes(previous)
            changed = dict(report['checks'][0], observed=dict(fresh='another.json'))
            write(path, dict(report, checks=[changed, *report['checks'][1:]]))
            self.gate(gate, reject=True)
            write(path, report)
            self.gate(gate)
            if gate == 'before-install':
                report = self.switch(NEW, OLD)
                self.link()

    def test_partial_install_and_final_recheck(self):
        self.prepare()
        self.begin()
        self.verify()
        self.gate('before-install')
        self.link()
        self.gate('close', reject=True)
        report = self.switch(NEW, OLD)
        path = self.evidence / NEW / 'report.json'
        for change in (dict(checks=report['checks'][:-1]), dict(rollback_checked=False),
                       dict(coverage={}), dict(recovery_run={'result': 'fail'}),
                       dict(recovery_run={'result': 'pass'}),
                       dict(recovery_run=dict(report['recovery_run'], build_id=OLD)),
                       dict(previous_working_build=None)):
            with self.subTest(change=change):
                write(path, dict(report, **change))
                self.gate('close', reject=True)
        write(path, report)
        installed = report['checks'][-1]
        write(path, dict(report, checks=[report['checks'][0],
                          dict(installed, observed=report['checks'][0]['observed'])]))
        self.gate('close', reject=True)
        write(path, report)
        frame = Path(installed['screenshots'][0])
        original = frame.read_bytes()
        frame.unlink()
        self.gate('close', reject=True)
        frame.write_bytes(b'changed')
        self.gate('close', reject=True)
        frame.write_bytes(original)
        fresh = Path(installed['observed']['fresh'])
        write(fresh, dict(build=OLD))
        self.gate('close', reject=True)
        write(fresh, dict(build=NEW, map='Wrong', blocked=0))
        self.gate('close', reject=True)
        write(fresh, dict(build=NEW, map='Evening', blocked=1))
        self.gate('close', reject=True)
        write(fresh, dict(build=NEW, map='Evening', blocked=0))
        self.gate('close', reject=True, approved=dict(self.approved, fish=False))
        self.gate('close', reject=True, run_id=str(uuid4()))
        log = self.data / 'fish-test.log'
        original = log.read_bytes()
        log.write_text('stale')
        self.gate('close', reject=True)
        log.write_bytes(original)
        self.gate('close')


if __name__ == '__main__':
    unittest.main()
