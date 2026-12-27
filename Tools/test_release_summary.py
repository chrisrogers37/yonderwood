"""Checks for the local facts used to update the family's playtest log."""
import json
import tempfile
import unittest
from pathlib import Path

from install import Releases, fingerprint
from release_summary import installed_summary


class ReleaseNotes(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.apps = Releases(self.root / 'releases', self.root / 'Game.app')
        self.evidence = self.root / 'Evidence'
        self.fixture('old')
        self.fixture('new')
        self.apps.switch('new', 'old')

    def fixture(self, build):
        app = self.apps.root / build / 'Yonderwood.app'
        exe = app / 'Contents/MacOS/Yonderwood'
        exe.parent.mkdir(parents=True)
        exe.write_text(build)
        folder = self.evidence / build
        folder.mkdir(parents=True)
        report = dict(build_id=build, revision=build + '-revision', result='pass', skipped=[],
                      rollback_checked=True, rules={'care': 'pass'},
                      artifact=dict(installed_build_id=build, installed_path=str(app.resolve()),
                                    sha256=fingerprint(app.parent)),
                      checks=[dict(id='installed', result='pass', observed={'fresh': 'fresh.json'},
                                   screenshots=['door.png'])])
        (folder / 'report.json').write_text(json.dumps(report))

    def read(self):
        return installed_summary(self.apps, self.evidence)

    def test_roll_back_uses_live_shortcut_and_predecessor(self):
        self.assertEqual(self.read()['build'], 'new')
        self.apps.rollback()
        self.assertEqual(self.read()['build'], 'old')
        self.assertEqual(self.read()['previous'], 'new')
        self.assertEqual(self.read()['screenshots'], 1)

    def test_stale_shortcut(self):
        self.apps.shortcut.unlink()
        self.apps.shortcut.symlink_to(self.apps.root / 'old/Yonderwood.app')
        with self.assertRaises(ValueError):
            self.read()

    def test_report_must_support_publication(self):
        path = self.evidence / 'new/report.json'
        valid = json.loads(path.read_text())
        for change in (dict(skipped=['lake']), dict(checks=[]), dict(result='fail'),
                       dict(rollback_checked=False), dict(build_id='old'), dict(rules={'care': 'fail'}),
                       dict(checks=[dict(id='installed', result='fail')])):
            with self.subTest(change=change):
                path.write_text(json.dumps({**valid, **change}))
                with self.assertRaises(ValueError):
                    self.read()

    def test_modified_app(self):
        (self.apps.shortcut / 'Contents/MacOS/Yonderwood').write_text('different')
        with self.assertRaises(ValueError):
            self.read()


if __name__ == '__main__':
    unittest.main()
