"""Exercise local story ownership in disposable Git repositories."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from uuid import UUID, uuid4


class StoryQueue(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.repo = Path(temp.name) / 'project'
        self.repo.mkdir()
        # Isolate Git hooks, configuration and repository overrides from the fixture.
        self.env = {k: v for k, v in os.environ.items() if not k.startswith('GIT_')}
        self.env.update(GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM='1')
        self.git('init', '-q', '--template=')
        self.tool = self.repo / 'Tools' / 'story_queue.py'
        self.tool.parent.mkdir()
        shutil.copyfile(Path(__file__).with_name(self.tool.name), self.tool)
        self.record = self.repo / '.git' / 'yonderwood-story.json'
        self.page = str(uuid4())

    def git(self, *args):
        subprocess.run(['git', *args], cwd=self.repo, env=self.env, check=True)

    def start(self, *args, tool=None):
        return subprocess.Popen([sys.executable, '-B', tool or self.tool, *args],
                                cwd=self.repo.parent, env=self.env, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE)

    def command(self, *args, code=0, tool=None):
        process = self.start(*args, tool=tool)
        out, err = process.communicate(timeout=10)
        self.assertEqual(process.returncode, code, (out, err))
        if code:
            self.assertTrue(err)
            return
        return json.loads(out)

    def test_ownership(self):
        self.assertEqual(self.command('status'), {'status': 'idle'})
        claim = self.command('claim', self.page.replace('-', '').upper())
        run = claim['run_id']
        self.assertEqual(UUID(run).version, 4)
        self.assertEqual(claim, dict(status='claimed', page_id=self.page, run_id=run))
        self.command('claim', self.page, code=3)
        self.command('release', str(uuid4()), run, code=4)
        self.command('release', self.page, str(uuid4()), code=4)
        self.assertEqual(self.command('status'), dict(claim, status='active'))
        self.assertEqual(self.command('release', self.page, run), dict(claim, status='released'))
        self.command('release', self.page, run, code=4)
        next_run = self.command('claim', self.page)['run_id']
        self.assertNotEqual(run, next_run)
        self.command('release', self.page, run, code=4)
        self.assertEqual(self.command('status')['run_id'], next_run)

    def test_invalid_ids(self):
        for value in ('', 'bad', self.page + '/', self.page.replace('-', '', 1), '0' * 32):
            self.command('claim', value, code=2)
        self.command('release', self.page, 'bad', code=2)
        self.assertFalse(self.record.exists())

    def test_corrupt_record_preserved(self):
        run = str(uuid4())
        for value in ('', '{', 'null', '{}', json.dumps(dict(page_id=self.page, run_id=123))):
            self.record.write_text(value)
            self.command('status', code=1)
            self.command('claim', self.page, code=1)
            self.command('release', self.page, run, code=1)
            self.assertEqual(self.record.read_text(), value)

    def test_concurrent_claims(self):
        claims = [self.start('claim', str(uuid4())) for _ in range(8)]
        results = [process.communicate(timeout=10) for process in claims]
        codes = [process.returncode for process in claims]
        self.assertCountEqual(codes, [0] + [3] * 7, results)
        winner = json.loads(results[codes.index(0)][0])
        self.assertEqual(self.command('status'), dict(winner, status='active'))

    def test_linked_worktree(self):
        other = self.repo.parent / 'other'
        # Older Git needs a HEAD for worktree add. Only the disposable repo gets one.
        self.git('-c', 'user.name=Fixture', '-c', 'user.email=fixture@example.invalid',
                 'commit', '-q', '--allow-empty', '-m', 'Fixture')
        self.git('worktree', 'add', '--detach', '--no-checkout', '-q', other)
        linked = other / 'Tools' / self.tool.name
        linked.parent.mkdir()
        shutil.copyfile(self.tool, linked)
        claim = self.command('claim', self.page, tool=linked)
        self.command('claim', str(uuid4()), code=3)
        self.command('release', self.page, claim['run_id'])
        self.assertEqual(self.command('status', tool=linked), {'status': 'idle'})


if __name__ == '__main__':
    unittest.main()
