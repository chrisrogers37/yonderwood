"""Exercise the overlap CLI against local, disposable Git histories."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


TOOL = Path(__file__).resolve().with_name('check_overlap.py')


class Overlap(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        # Never inherit a hook's pointers to a real repository or index.
        self.env = {k: v for k, v in os.environ.items() if not k.startswith('GIT_')}
        self.env.update(GIT_CONFIG_NOSYSTEM='1', GIT_CONFIG_GLOBAL=os.devnull)
        self.git('init', '-b', 'local')
        self.git('config', 'user.name', 'Test')
        self.git('config', 'user.email', 'test@example.invalid')
        self.write('.gitignore', '*.tmp\n')
        self.write('shared file', 'one\ntwo\nthree\n')
        self.commit('base')
        self.git('checkout', '-b', 'other')

    def git(self, *args):
        subprocess.run(['git', *args], cwd=self.root, env=self.env, capture_output=True, check=True)

    def write(self, name, data='changed\n'):
        (self.root / name).write_text(data, encoding='utf-8')

    def commit(self, message):
        self.git('add', '-A')
        self.git('commit', '-m', message)

    def switch_back(self):
        self.commit('other work')
        self.git('update-ref', 'refs/remotes/origin/main', 'HEAD')
        self.git('checkout', 'local')

    def check(self, code, *refs):
        result = subprocess.run([sys.executable, '-B', str(TOOL), *refs], cwd=self.root,
                                env=self.env, capture_output=True, text=True)
        self.assertEqual(result.returncode, code, result.stderr + result.stdout)
        return result.stderr if code == 2 else result.stdout

    def test_committed_different_lines_default_ref(self):
        self.write('shared file', 'one\ntwo\nlast\n')
        self.switch_back()
        self.write('shared file', 'first\ntwo\nthree\n')
        self.commit('local work')
        output = self.check(1)
        self.assertIn('origin/main', output)
        self.assertIn('shared file', output)

    def test_local_edits_and_both_ends_of_rename(self):
        self.git('mv', 'shared file', 'new name')
        self.write('ADDED')
        self.write('staged')
        self.switch_back()
        self.write('shared file')
        self.write('new name')
        self.write('added')
        self.write('staged')
        self.git('add', 'staged')
        (self.root / 'staged').unlink()  # The unstaged deletion cancels the staged addition.
        index = self.root / '.git' / 'index'
        before = index.read_bytes()
        output = self.check(1, 'HEAD', 'other')
        self.assertEqual(index.read_bytes(), before)
        for name in ('other', 'shared file', 'new name', 'added', 'ADDED', 'staged'):
            self.assertIn(name, output)

    def test_disjoint_and_ignored(self):
        self.write('other file')
        self.write('ignored.tmp')
        self.git('add', '-f', 'ignored.tmp')
        self.switch_back()
        self.write('local file')
        self.write('ignored.tmp')
        self.check(0)

    def test_missing_ref_is_an_error_even_after_overlap(self):
        self.write('shared file')
        self.switch_back()
        self.write('shared file')
        self.assertIn('missing', self.check(2, 'other', 'missing'))


if __name__ == '__main__':
    unittest.main()
