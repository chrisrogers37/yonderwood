"""No Unreal or recording device required."""
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import math
import struct
import unittest
import wave

from place_sound_levels import WINDOWS, analyze, recording, _beat_phase, compare_controls
from place_sound_walk import place_sound_mix, place_sound_walk, place_sound_controls
from test_homestead import samples


def rehearsal(walk):
    states = samples(walk)
    levels = dict(far=.07, near=.10, open=.097, screened=.0291, idle=.10,
                  reduced=.0474, approach=.002, retreat=.004,
                  home_sign=.07, mill_yard=.07, miller=.08, greeting=.05,
                  mill_fork=.045, sign=.045)
    levels['return'] = levels['far']
    for name, s in states.items():
        s.setdefault('place_voices', 1)
        s.setdefault('place_queued_bytes', 10000 * s['place_voices'])
        s.update(place_starts=1, place_stops=1 - s['place_voices'])
        key = name.split('_end')[0]
        if key in levels:
            s['wheel_gain'] = levels[key]
        if name.startswith(('enter_', 'leave_')):
            trips = int(name.split('_')[1]) + 1
            s['place_starts'] += trips
            s['place_stops'] += trips
    return states


class WalkChecks(unittest.TestCase):
    def test_engine_header_order(self):
        module = Path(__file__).resolve().parents[1] / 'Game/Yonderwood/Source/Yonderwood'
        includes = (module / 'PlaceSound.cpp').read_text().splitlines()
        self.assertEqual(next(line for line in includes if line.startswith('#include')),
                         '#include "PlaceSound.h"')

    def test_traversal_before_fixtures(self):
        walk = place_sound_walk()
        route, fixtures = walk.text().split('fixture ', 1)
        events = ['shot ' + key for key in ('mill_bridge', 'wheel_sign', 'mill_fork', 'approach',
                                            'mill_yard', 'greeting', 'mill_return', 'retreat')]
        events.append('record mill_home')
        self.assertEqual(events, sorted(events, key=route.index))
        self.assertIn('fixture -4090 760', fixtures)
        self.assertIn('fixture -4540 1210', fixtures)
        self.assertIn('shot silent_sign', fixtures)
        self.assertEqual(fixtures.count('record enter_'), 20)
        self.assertEqual(fixtures.count('record leave_'), 20)

    def test_mix_commands(self):
        walk = place_sound_mix()
        capture = walk.text().split('mix begin\n')[1].split('mix end')[0]
        self.assertEqual(capture.splitlines()[0], 'record sync')
        self.assertNotIn('down ', capture)
        self.assertIn('shot sign', capture)
        self.assertEqual(list(walk.expected), ['sync'] +
                         [key for name in WINDOWS for key in (name, name + '_end')])

    def test_reject_faults(self):
        for walk, faults in (
            (place_sound_walk(), [('leave_19', 'place_queued_bytes', 4),
                                  ('enter_1', 'place_voices', 2), ('idle', 'place_starts', 3),
                                  ('paused', 'wheel_gain', .05), ('muted', 'place_voices', 1),
                                  ('wheel_sign', 'wheel_gain', .01), ('mill_fork', 'wheel_gain', 0),
                                  ('retreat', 'wheel_gain', .08), ('reduced', 'wheel_gain', .10), ('greeting', 'wheel_gain', .08),
                                  ('river', 'bend_gain', 0), ('restart', 'place_voices', 1)]),
            (place_sound_mix(), [('open', 'wheel_distance', 874.9),
                                 ('near_end', 'wheel_gain', .085), ('near', 'wheel_gain', .02),
                                 ('screened', 'wheel_gain', .07), ('return', 'wheel_gain', .09),
                                 ('far', 'place_queued_bytes', 24577)]),
        ):
            states = rehearsal(walk)
            walk.validate(states, {'checks': []})
            for name, field, bad in faults:
                with self.subTest(name=name, field=field), self.assertRaises(AssertionError):
                    changed = {**states, name: {**states[name], field: bad}}
                    walk.validate(changed, {'checks': []})


class MixChecks(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.directory = Path(tmp.name)
        self.source = self.directory / 'sync.wav'
        self.clock('sync', 12)
        for i, name in enumerate(WINDOWS):
            self.clock(name, 12 + 3*i)
            self.clock(name + '_end', 15 + 3*i)

    def clock(self, name, time):
        (self.directory / (name + '.json')).write_text(json.dumps(dict(clock_seconds=time)))

    def record(self, width=2, silent=False):
        with wave.open(str(self.source), 'wb') as audio:
            audio.setparams((2, width, 2000, 0, 'NONE', ''))
            for i, _ in enumerate(WINDOWS):
                # Opposite phase in L/R must not cancel. One 150 ms strike per paddle.
                value = 0 if silent else 1000 * (i + 1)
                beat = struct.pack('<hh', value, -value)*300
                beat += struct.pack('<hh', value//2, -value//2)*1200
                audio.writeframesraw(beat*4)

    def test_phase_and_offset(self):
        self.record()
        levels = analyze(self.directory)
        for i, name in enumerate(WINDOWS):
            s = levels[name]
            self.assertEqual(s['offset'], i*3)
            self.assertEqual(s['peak'], 1000*(i+1)/32768)
            self.assertEqual(s['impact_rms'], s['peak'])
            self.assertEqual(s['tail_rms'], s['peak']/2)
            self.assertAlmostEqual(s['rms'], s['peak'] * .4**.5)

    def test_require_recorded_change(self):
        w = place_sound_mix()
        with self.assertRaisesRegex(ValueError, 'Missing or unreadable'):
            w.validate(rehearsal(w), {'checks': [], 'script': self.directory / 'walk.txt'})
        self.record()
        with self.assertRaisesRegex(ValueError, 'No clear level change'):
            recording(self.directory)
        def write(skip=None):
            # The original stream already rises on approach and drops behind stone.
            # Its seven RMS levels alone must never establish that the wheel plays.
            with wave.open(str(self.source), 'wb') as audio:
                audio.setparams((2, 2, 2000, 0, 'NONE', ''))
                for key, value in zip(WINDOWS, [102, 350, 308, 153, 103, 405, 86, 95]):
                    wash = struct.pack('<hh', value, -value)
                    hit = wash*120
                    if key != skip and skip != 'all' and key not in ('farm', 'river'):
                        hit = b''.join(struct.pack('<hh', x, -x) for x in (
                            round(value*3*math.sin(math.tau*150*i/2000)) for i in range(120)))
                    # A louder whistle halfway between contacts must not move the wheel.
                    bird = b''.join(struct.pack('<hh', x, -x) for x in (
                        round(value*5*math.sin(math.tau*700*i/2000)) for i in range(120)))
                    audio.writeframesraw((hit + wash*600 + bird + wash*660)*4)
        for skip in ('all', 'near', 'far', 'open', 'screened', 'return', 'sign'):
            write(skip)
            with self.subTest(skip=skip), self.assertRaisesRegex(ValueError, 'impacts'):
                recording(self.directory)
        write()
        report = {'checks': [], 'script': self.directory / 'walk.txt'}
        w.validate(rehearsal(w), report)
        self.assertEqual(len(report['place_mix']['sha256']), 64)
        self.assertEqual(list(report['place_mix']['levels']), list(WINDOWS))

    def test_invalid_wav(self):
        with self.assertRaises(FileNotFoundError):
            analyze(self.directory)
        self.record(width=1)
        with self.assertRaisesRegex(ValueError, '16-bit'):
            analyze(self.directory)
        self.record(silent=True)
        with self.assertRaisesRegex(ValueError, 'Silent'):
            analyze(self.directory)
        self.record()
        self.source.write_bytes(self.source.read_bytes()[:-16])
        with self.assertRaisesRegex(ValueError, 'truncated'):
            analyze(self.directory)

    def test_bad_timing(self):
        self.record()
        self.clock('near', 14.95)
        with self.assertRaisesRegex(ValueError, 'overlap'):
            analyze(self.directory)
        self.clock('near', 15)
        self.clock('sign_end', 36.1)
        with self.assertRaisesRegex(ValueError, 'outside'):
            analyze(self.directory)


class ControlChecks(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.directory = Path(tmp.name)
        self.walk = place_sound_controls()
        self.states = samples(self.walk)
        self.report = {'checks': [], 'script': self.directory / 'walk.txt'}
        times = [0., 0., 4.5, 5., 6., 12., 16.5, 17., 18.]
        for (key, state), elapsed in zip(self.states.items(), times):
            state.update(elapsed=elapsed, clock_seconds=4.5 if key.startswith('paused') else elapsed,
                         place_starts=1)
            (self.directory/(key+'.json')).write_text(json.dumps(state))

    def record(self, leak=None, shift=0, strength=1600):
        with wave.open(str(self.directory/'sync.wav'), 'wb') as pcm:
            pcm.setparams((1, 2, 2000, 0, 'NONE', ''))
            for i in range(36000):
                active = i < 9000 or 24000 <= i < 33000
                phase = (i if i < 24000 else i-shift) % 1500
                sound = strength if active and phase < 100 else 0
                if i == leak:
                    sound = 140
                pcm.writeframesraw(struct.pack('<h', sound))

    def test_require_several_on_time_impacts(self):
        with self.assertRaisesRegex(ValueError, 'Missing repeated'):
            _beat_phase([0]*1500 + [1000]*100 + [0]*7400, 2000, 1, 0.)
        delayed = ([0]*600 + [1000]*100 + [0]*800) * 6
        with self.assertRaisesRegex(ValueError, 'drifted from visible'):
            _beat_phase(delayed, 2000, 1, 0.)
        beat = ([0]*80 + [1000]*100 + [0]*1320) * 6
        self.assertAlmostEqual(_beat_phase(beat, 2000, 1, 0.), .04, delta=.011)

    def test_reject_shallow_periodic_wash(self):
        wash = [round((1300 if i%1500 < 120 else 1000) * math.sin(math.tau*150*i/2000))
                for i in range(6000)]
        with self.assertRaisesRegex(ValueError, 'clear timber'):
            _beat_phase(wash, 2000, 1, 0., required=2, timber=True)

    def test_pause_and_mute(self):
        segment = self.walk.text().split('mix begin')[1].split('mix end')[0]
        self.assertEqual(segment.split('record resumed')[0].count('down Escape'), 24)
        self.record()
        self.walk.validate(self.states, self.report)
        self.assertLess(abs(self.report['place_mix']['shift']), .02)
        for leak in (10100, 34100):
            self.record(leak=leak)
            with self.assertRaisesRegex(ValueError, 'residual'):
                self.walk.validate(self.states, self.report)
        self.record(shift=800)
        with self.assertRaisesRegex(ValueError, 'drifted'):
            self.walk.validate(self.states, self.report)

    def test_control_levels(self):
        self.record(strength=1)
        with self.assertRaisesRegex(ValueError, 'quiet'):
            self.walk.validate(self.states, self.report)
        self.record()
        self.walk.validate(self.states, self.report)
        levels = self.report['place_mix']['levels']
        compare_controls(.013, levels)
        for key in ('turning', 'resumed'):
            with self.assertRaisesRegex(ValueError, key):
                compare_controls(.013, {**levels, key: {'rms': .004}})


if __name__ == '__main__':
    unittest.main()
