"""Offline checks for the rehearsal cut. No game, devices or codecs needed."""
from array import array
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
import wave

from contact_film import _cut, _verify


class ContactFilm(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.source = Path(temp.name) / 'sync.wav'
        self.dest = Path(temp.name) / 'cut.wav'
        self.groups = [['f0001', 'f0002'], ['f0004']]
        self.states = {name: {'clock_seconds': 7 + i / 30} for i, name in
                       enumerate(['sync', 'f0001', 'f0002', 'gap', 'f0004'])}

    def cut(self, levels):
        with wave.open(str(self.source), 'wb') as mix:
            mix.setparams((2, 2, 48000, 0, 'NONE', ''))
            for level in levels:
                mix.writeframesraw(array('h', [level, -level]) * 1600)
        _cut(self.source, self.dest, self.groups, self.states)

    def test_cuts_on_game_time_fading_only_at_take_edges(self):
        self.cut([9, 800, 950, 9999, 600])
        with wave.open(str(self.dest)) as result:
            self.assertEqual(result.getnframes(), 4800)
            data = array('h', result.readframes(4800))
        self.assertEqual(list(data[1600::3200]), [800, 950, 600])
        self.assertEqual(list(data[3198:3202]), [800, -800, 950, -950])
        for i in (0, 3199, 3200, 4799):
            self.assertEqual(list(data[i*2:i*2+2]), [0, 0])
        self.assertTrue(0 < data[100] < data[200] < 800)
        self.assertLess(max(data), 1000)

    def test_rejects_missing_audio_even_with_loud_neighbours(self):
        for tail in ([], [0]):
            with self.subTest(tail=tail), self.assertRaisesRegex(ValueError, 'f0004'):
                self.cut([900]*4 + tail)

    def test_rejects_paused_or_skipped_frames(self):
        for offset in (0, 2):
            self.states['f0002']['clock_seconds'] = 7 + (1 + offset) / 30
            with self.assertRaisesRegex(ValueError, 'f0002'):
                self.cut([500]*5)

    def test_rejects_takes_before_sync_or_reusing_previous_audio(self):
        for offset in (-1, 2):
            self.states['f0004']['clock_seconds'] = 7 + offset / 30
            with self.assertRaisesRegex(ValueError, 'f0004'):
                self.cut([500]*5)

    def test_checks_decoded_frames_and_both_stream_lengths(self):
        video = dict(codec_type='video', codec_name='h264', pix_fmt='yuv420p',
                     avg_frame_rate='30/1', duration='0.1', nb_read_frames='3')
        audio = dict(codec_type='audio', codec_name='aac', duration='0.1',
                     sample_rate='48000', nb_read_frames='5')
        _verify([video, audio], 3)
        for stream in (video, audio):
            for field, wrong in [('duration', '0.07'), ('nb_read_frames', '1')]:
                with self.subTest(stream=stream, field=field), self.assertRaises(ValueError):
                    _verify([{**s, field: wrong} if s is stream else s
                             for s in (video, audio)], 3)


if __name__ == '__main__':
    unittest.main()
