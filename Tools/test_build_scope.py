"""Exercise build review with fictional pages in a private temporary directory."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from uuid import UUID


TOOL = Path(__file__).resolve().with_name('build_scope.py')
TOWN, SHOP, VISIT, FIA, CUE, STORY, OTHER = [str(UUID(int=n)) for n in range(1, 8)]


def page(uid, title, **links):
    return dict(id=uid, title=title, revision='r1', content=f'Design for {title}', **links)


class BuildScope(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.live = Path(directory.name) / 'live.json'
        self.frozen = self.live.with_name('frozen.json')
        self.town = page(TOWN, 'Glenoran', contains=[VISIT, SHOP])
        self.shop = page(SHOP, 'Shop', requires=[FIA], references=[STORY])
        self.visit = page(VISIT, 'A visit', requires=[FIA, FIA], references=[STORY, OTHER])
        self.fia = page(FIA, 'Fia', requires=[CUE])
        self.cue = page(CUE, 'Bell')
        self.story = page(STORY, 'Another chapter', requires=[OTHER], unresolved=['Later'])
        self.pages = [self.fia, self.shop, self.visit, self.cue, self.story, self.town]
        self.export = dict(version=1, root=TOWN, pages=self.pages)

    def command(self, action, code=0, target=None, raw=None, tool=TOOL, pin=None):
        source = json.dumps(self.export) if raw is None else raw
        self.live.write_text(source, encoding='utf-8')
        args = [sys.executable, '-B', tool, action, self.live]
        if action != 'review':
            args.append(target or self.frozen)
        if pin is not None:
            args.extend(['--expected-sha256', pin])
        result = subprocess.run(args, cwd=self.live.parent, text=True, capture_output=True,
                                timeout=10)
        self.assertEqual(result.returncode, code, result.stdout + result.stderr)
        self.assertEqual(self.live.read_text(encoding='utf-8'), source)
        self.assertNotIn('Traceback', result.stderr)
        if code == 2:
            self.assertIn('error:', result.stderr)
            return result.stderr
        return json.loads(result.stdout)

    def test_review_follows_only_explicit_scope_once(self):
        report = self.command('review')
        self.assertEqual(report['blockers'], [])
        self.assertEqual([p['id'] for p in report['pages']], [TOWN, SHOP, VISIT, FIA, CUE])
        self.assertEqual(report['pages'][2]['references'], [STORY, OTHER])
        self.assertEqual(report['pages'][2]['requires'], [FIA])
        self.assertEqual(report['pages'][3]['revision'], 'r1')
        self.assertNotIn('Design for', json.dumps(report))
        self.assertFalse(self.frozen.exists())
        self.pages.reverse()
        self.town['contains'].reverse()
        self.fia['id'] = FIA.replace('-', '')
        self.visit['requires'] = [FIA]
        self.story['content'] = 'Unrelated edit'
        self.assertEqual(report, self.command('review'))

    def test_freeze_exclusive_private_snapshot_and_compare(self):
        report = self.command('freeze')
        pin = report['sha256']
        original = self.frozen.read_bytes()
        self.assertEqual(self.frozen.stat().st_mode & 0o777, 0o400)
        snapshot = json.loads(original)
        self.assertEqual(snapshot['sha256'], report['sha256'])
        self.assertEqual(snapshot['scope']['pages'][3]['content'], 'Design for Fia')
        self.assertNotIn('Another chapter', original.decode())
        self.assertEqual(self.command('compare', pin=pin)['revision_only'], [])
        self.story['content'] = 'Someone is still writing'
        self.fia['revision'] = 'r2'
        self.assertEqual(self.command('compare', pin=pin)['revision_only'], [FIA])
        self.fia['content'] = 'A different greeting'
        self.shop['title'] = 'Workshop'
        self.town['contains'] = [SHOP, OTHER]
        self.pages.append(page(OTHER, 'Sign'))
        changes = self.command('compare', code=1, pin=pin)
        self.assertEqual(changes['snapshot_sha256'], snapshot['sha256'])
        self.assertEqual(changes['changed'], [TOWN, SHOP, FIA])
        self.assertEqual(changes['added'], [OTHER])
        self.assertEqual(changes['removed'], [VISIT])
        self.assertEqual(changes['revision_only'], [])
        self.command('freeze', code=2)
        self.assertEqual(original, self.frozen.read_bytes())

    def test_changed_relation_even_when_membership_is_unchanged(self):
        pin = self.command('freeze')['sha256']
        self.shop['references'] = [OTHER]
        self.visit['requires'] = []
        self.assertEqual(self.command('compare', code=1, pin=pin)['changed'], [SHOP, VISIT])

    def test_step_snapshot_excludes_unapproved_sibling_work(self):
        # Discovery covers the town. Approval covers the visit and its needs.
        self.shop['unresolved'] = ['Shop opening hours']
        self.command('review', code=1)
        self.export['root'] = VISIT
        self.visit['requires'] = [FIA, TOWN]
        self.town['contains'] = []
        self.town['references'] = [SHOP]
        step = self.command('freeze')
        self.assertEqual([p['id'] for p in step['pages']], [TOWN, VISIT, FIA, CUE])
        self.shop['content'] = 'The shop now opens at six.'
        self.assertEqual(self.command('compare', pin=step['sha256'])['changed'], [])
        self.town['content'] = 'The street no longer reaches the inn.'
        self.assertEqual(self.command('compare', code=1, pin=step['sha256'])['changed'], [TOWN])

    def test_blockers_are_visible_and_prevent_freeze(self):
        self.shop['contains'] = [TOWN, OTHER]
        self.fia['unresolved'] = ['Which bell?']
        self.cue['requires'] = [OTHER]
        report = self.command('review', code=1)
        issues = ' '.join(report['blockers'])
        for token in ('cycle', TOWN, SHOP, OTHER, 'contains', 'requires', FIA, 'Which bell?'):
            self.assertIn(token, issues)
        self.assertEqual(report, self.command('freeze', code=1))
        self.assertFalse(self.frozen.exists())
        self.export['root'] = OTHER
        self.assertIn(OTHER, ' '.join(self.command('review', code=1)['blockers']))

    def test_new_unresolved_need_after_freeze(self):
        pin = self.command('freeze')['sha256']
        self.cue['unresolved'] = ['Need a sound']
        report = self.command('compare', code=1, pin=pin)
        self.assertEqual(report['changed'], [CUE])
        self.assertIn('Need a sound', ' '.join(report['blockers']))

    def test_keep_snapshots_out_of_project_sources(self):
        project = self.live.parent / 'project'
        tool = project / 'Tools' / TOOL.name
        tool.parent.mkdir(parents=True)
        tool.write_bytes(TOOL.read_bytes())
        wrong = project / 'private-draft.json'
        self.command('freeze', code=2, target=wrong, tool=tool)
        self.assertFalse(wrong.exists())
        private = project / 'Evidence' / 'build-plans' / 'v1.json'
        private.parent.mkdir(parents=True)
        self.command('freeze', target=private, tool=tool)
        self.assertTrue(private.exists())

    def test_compare_requires_independent_pin_for_exact_approved_version(self):
        approved = self.command('review')['sha256']
        self.command('freeze')
        self.assertIn('--expected-sha256', self.command('compare', code=2))
        self.fia['content'] = 'A different greeting'
        later = self.frozen.with_name('later.json')
        later_pin = self.command('freeze', target=later)['sha256']
        self.assertNotEqual(approved, later_pin)
        self.assertEqual(self.command('compare', target=later, pin=later_pin)['changed'], [])
        error = self.command('compare', code=2, target=later, pin=approved)
        self.assertIn('digest', error)
        self.assertEqual(self.command('compare', code=1, pin=approved)['changed'], [FIA])

    def test_reject_wrong_root_and_damaged_snapshot(self):
        pin = self.command('freeze')['sha256']
        self.export['root'] = SHOP
        self.command('compare', code=2, pin=pin)
        self.export['root'] = TOWN
        damaged = self.frozen.with_name('damaged.json')
        damaged.write_bytes(self.frozen.read_bytes().replace(b'Design', b'Change'))
        self.command('compare', code=2, target=damaged, pin=pin)
        self.command('compare', code=2, target=self.live, pin=pin)

    def test_reject_ambiguous_or_malformed_input(self):
        for raw in ('{', 'null', '{"version":1,' + json.dumps(self.export)[1:],
                    json.dumps(dict(self.export, version=True)),
                    json.dumps(dict(self.export, version=2)),
                    json.dumps(dict(self.export, root='Glenoran'))):
            with self.subTest(raw=raw):
                self.command('freeze', code=2, raw=raw)
        for change in (dict(id=SHOP.replace('-', '')), dict(id=None), dict(revision=' '),
                       dict(content=''), dict(contains=SHOP), dict(requires=[0]),
                       dict(contains_first=[FIA]), dict(unresolved=[None])):
            with self.subTest(change=change):
                self.pages[-1] = dict(self.town, **change)
                self.command('freeze', code=2)
        self.assertFalse(self.frozen.exists())


if __name__ == '__main__':
    unittest.main()
