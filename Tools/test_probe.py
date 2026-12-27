"""Contract tests of failure reporting. No game data or real player profiles."""
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import unittest
from probe import run

class ProbeResults(unittest.TestCase):
    def test_distinguishes_failures(self):
        with TemporaryDirectory() as d:
            root=Path(d)
            app=root/'Fixture.app'
            exe=app/'Contents/MacOS/Yonderwood'
            exe.parent.mkdir(parents=True)
            def attempt(name,body):
                if body:
                    exe.write_text('#!/bin/sh\n'+body+'\n')
                    exe.chmod(0o700)
                report=run(app,root/name,'record state',lambda s,r:None,seconds=0.45)
                self.assertEqual(report['result'],name)
                self.assertEqual(json.loads((root/name/'result.json').read_text()),report)
            attempt('missing_prerequisite',None)
            attempt('fail','exit 0')
            attempt('timeout','exec /bin/sleep 5')
            attempt('crash','exit 21')

if __name__=='__main__':
    unittest.main()
