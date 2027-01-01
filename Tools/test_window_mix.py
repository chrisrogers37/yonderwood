"""Exercise the listening comparison without an audio device."""
import json
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest
import wave

from window_mix import compare


class WindowMix(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.out = self.root / 'listening'
        self.source = self.record('mix.wav', [1000, 2000, 0, 0, 2000])
        self.takes = {name: (self.source, i) for i, name in
                      enumerate(('closed', 'open', 'paused', 'muted', 'recovered'))}

    def record(self, name, levels, rate=8000, channels=2, width=2):
        path = self.root / name
        with wave.open(str(path), 'wb') as wav:
            wav.setparams((channels, width, rate, 0, 'NONE', 'not compressed'))
            for level in levels:
                # Opposite phase channels detect accidental summing before RMS.
                frame = struct.pack('<hh', level, -level)[:channels * width]
                wav.writeframes(frame * rate)
        return path

    def test_blind_pair(self):
        self.takes['repeat'] = (self.record('repeat.wav', [1000]), 0)
        report = compare(self.takes, self.out, seed=12)
        self.assertEqual(report, json.loads((self.out / 'report.json').read_text()))
        self.assertAlmostEqual(report['open_minus_closed_db'], 6.0206, places=4)
        self.assertAlmostEqual(report['difference_dbfs'], -30.309, places=3)
        self.assertIsNone(report['levels']['paused']['rms_dbfs'])
        self.assertTrue(report['closed_repeat_exact'])
        second = compare(self.takes, self.root / 'second', seed=12)
        self.assertEqual(report, second)
        for label, name in report['key'].items():
            with wave.open(str(self.out / (label + '.wav')), 'rb') as wav:
                self.assertEqual(wav.getnframes(), 8000)
                self.assertEqual(wav.readframes(1), bytes(4))
                wav.setpos(4000)
                self.assertEqual(struct.unpack('<h', wav.readframes(1)[:2])[0],
                                 1000 if name == 'closed' else 2000)
        with self.assertRaises(FileExistsError):
            compare(self.takes, self.out)

    def test_drift(self):
        self.takes['repeat'] = (self.record('repeat.wav', [1001]), 0)
        report = compare(self.takes, self.out)
        self.assertFalse(report['closed_repeat_exact'])
        self.assertNotIn('difference_dbfs', report)

    def test_reject_bad_levels(self):
        for name, value in [('paused', 100), ('muted', 50), ('recovered', 0),
                            ('recovered', 500), ('open', 1000), ('closed', 32767)]:
            with self.subTest(name=name, value=value), self.assertRaises(ValueError):
                compare(dict(self.takes, **{name: (self.record('bad.wav', [value]), 0)}), self.out)

    def test_reject_invalid_recordings(self):
        for opts in (dict(channels=1), dict(width=1), dict(rate=44100)):
            with self.subTest(opts=opts), self.assertRaises(ValueError):
                compare(dict(self.takes, open=(self.record('fmt.wav', [2000], **opts), 0)), self.out)
        for offset in (-1, float('nan'), 4.01):
            with self.assertRaises(ValueError):
                compare(dict(self.takes, open=(self.source, offset)), self.out)
        self.source.write_bytes(self.source.read_bytes()[:-2])
        with self.assertRaisesRegex(ValueError, 'Truncated'):
            compare(self.takes, self.out)


if __name__ == '__main__':
    unittest.main()
