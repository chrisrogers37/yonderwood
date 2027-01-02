"""Ephemeral unit fixtures only. Packaged candidate evidence is captured by probe."""
import hashlib
import json
from pathlib import Path
import struct
import tempfile
import unittest
import wave

import storm_recording as pcm
import storm_walk as storm


def write(folder, name, data):
    (folder / (name + '.json')).write_text(json.dumps(data))


class StormTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def test_immediate_dawn_and_restore(self):
        dry = dict(forecast=dict(precipitation=0), storm_rain=0, storm_outside=0, storm_roof=0,
                   volume=.76, menu=-1, storm_voices=0, storm_playing=0, storm_queued_bytes=0)
        wet = dict(dry, forecast=dict(precipitation=.85), storm_rain=.85, storm_outside=.85,
                   storm_voices=1, storm_playing=1, storm_queued_bytes=5632)
        storm.verify_storm_audio({'saved': dry, 'changed': wet, 'restored': dry})
        with self.assertRaisesRegex(AssertionError, 'stale rain voice'):
            storm.verify_storm_audio({'saved': dict(wet, forecast=dry['forecast'], storm_rain=0)})
        with self.assertRaisesRegex(AssertionError, 'missing rain voice'):
            storm.verify_storm_audio({'restored': dict(dry, forecast=wet['forecast'], storm_rain=.85)})

    def test_restore_uses_local_rain_on_the_road(self):
        sample = dict(forecast=dict(precipitation=.85), storm_rain=.82873, volume=.76,
                      menu=-1, storm_voices=1, storm_playing=1, storm_queued_bytes=5632)
        expected = {'restored': .82873}
        storm.verify_storm_audio({'restored': sample}, expected)
        for change in (dict(storm_rain=.85), dict(storm_rain=0), dict(storm_voices=2),
                       dict(storm_playing=0)):
            with self.subTest(change=change), self.assertRaises(AssertionError):
                storm.verify_storm_audio({'restored': dict(sample, **change)}, expected)

    def test_commands(self):
        route = storm.storm_walk()
        self.assertIn('shot half', route.steps)
        main = route.steps[route.steps.index('shot trees'):route.steps.index('shot outside')]
        self.assertFalse(any(line.startswith('fixture ') for line in main))
        self.assertIn('go -5344 -1016 10', main)
        self.assertIn('go -5270 -60 17', main)
        self.assertIn('go -338 -2765 10', main)
        self.assertIn('record away_2', route.steps)
        wet, dry = storm.storm_mix().text(), storm.storm_mix(False).text()
        self.assertIn('world_second 320400', wet)
        self.assertIn('world_second 234000', dry)
        self.assertEqual(wet.count('down Enter'), 3)
        self.assertEqual(dry.count('down Enter'), 2)
        self.assertEqual(wet[wet.index('mix begin'):], dry[dry.index('mix begin'):])
        self.assertNotIn('shot ', wet)
        self.assertLess(wet.index('mix begin'), wet.index('record yard'))
        self.assertLess(wet.index('record return_end'), wet.index('mix end'))
        self.assertIn('wait 10', storm.storm_cost().steps)

    def test_loft_route_and_recordings(self):
        for walk, wet in ((storm.storm_walk(), True), (storm.storm_mix(), True),
                          (storm.storm_mix(False), False)):
            with self.subTest(wet=wet, route='half' in walk.expected):
                script = walk.text()
                self.assertIn('go -82 -2650 10\nlook 90 -16', script)
                self.assertIn('go -126 -2720 10\naim -265 -2650 395', script)
                for mark in ('open', 'closed'):
                    expected = walk.expected[mark]
                    self.assertEqual(expected['bearing'], 90.)
                    self.assertEqual(expected['pitch'], -16.)
                    self.assertFalse(expected['climbing'])
                    self.assertEqual(expected['loft_left'], expected['loft_right'])
                    if 'half' not in walk.expected:
                        self.assertEqual(expected, walk.expected[mark + '_end'])
        self.assertTrue(storm.storm_walk().expected['half']['shutter_reach'])

    def test_loft_aperture_and_orientation(self):
        # Half open at yaw 180. Across and inward both reverse in local space.
        s = dict(loft_left=45., loft_right=45., storm_bend_x=4., storm_bend_y=2., gust=.5,
                 linen_rod=0., linen_left=3.332, linen_right=3.22,
                 storm_rain=.85, storm_roof=.85, storm_outside=.289)
        storm._loft_response('half', s)
        storm._loft_response('dry', dict(s, storm_rain=0., storm_roof=0., storm_outside=0.))
        # A quarter of the travel transmits 15.625% of the open response.
        storm._loft_response('quarter', dict(s, loft_left=22.5, loft_right=22.5,
                                             linen_left=1.04125, linen_right=1.00625,
                                             storm_outside=.0903125))
        for field in ('loft_right', 'linen_left', 'linen_right', 'linen_rod',
                      'storm_roof', 'storm_outside'):
            with self.subTest(field=field), self.assertRaises(AssertionError):
                storm._loft_response('half', dict(s, **{field: s[field] + .05}))

    def test_rate_script_endpoints(self):
        # Simulate only the command types in storm_sync. In Rehearse,
        # look/fixture/world_second consume one tick. A key changes state
        # on the following wait tick. An Escape tick cannot advance play.
        import math
        for hz in (30, 60):
            ticks = hz//2  # BeginPlay wait
            paused = False
            closing = False
            observed = {}
            for command in storm.storm_sync(hz).steps:
                op, arg, *_ = command.split()
                if op == 'down' and arg == 'Escape':
                    closing = paused
                    paused = not paused
                elif op == 'wait':
                    if not paused:
                        ticks += math.ceil(float(arg)*hz) - int(closing)
                    closing = False
                elif op in ('fixture', 'look', 'world_second'):
                    self.assertFalse(paused)
                    ticks += 1
                elif op in ('record', 'shot'):
                    observed[arg] = ticks/hz
                else:
                    self.assertIn(op, ('down', 'up'))
            self.assertEqual(observed, dict(onset=2., middle=3., rain=4., late=12.))

    def test_pause_opening_and_retirement(self):
        states = {}
        for name in storm.storm_walk().expected:
            states[name] = dict(storm_travel=5, storm_trail=3, depth=0, fill_level=0,
                                water=0, storm_water_z=15, clock_seconds=10, loft_left=0,
                                loft_right=0, linen_left=0, linen_right=0, storm_roof=0,
                                storm_bend_x=.5, storm_bend_y=.1, storm_starts=1,
                                storm_impacts=0, storm_playing=0, storm_outside=0, storm_writes=10,
                                place_starts=1, place_voices=0)
        for label in ('barn', 'paddock'):
            states[label].update(ripple_0_attached=True, ripple_1_attached=True,
                                 storm_rain=.85, ripple_0_z=1.22, ripple_1_z=1.22,
                                 ripple_0_x=1.065, ripple_1_x=2., ripple_0_y=.5325, ripple_1_y=1.)
        states['mill']['place_starts'] = 0  # The return path can cross the audible boundary.
        for name, travel in (('open', 1.), ('half', .5), ('closed', 0.)):
            states[name].update(storm_rain=.85, storm_roof=.85, storm_outside=.578*travel,
                                gust=.5, storm_bend_x=4., storm_bend_y=2., linen_rod=0.,
                                linen_left=6.664*travel, linen_right=6.44*travel,
                                loft_left=90.*travel, loft_right=90.*travel)
        for i in range(3):
            states[f'back_{i}']['place_starts'] = 2 + i
        storm._route(states, {})
        for label, field in (('held', 'storm_playing'), ('held', 'storm_bend_x'),
                             ('held', 'loft_right'), ('held', 'linen_right'), ('held', 'storm_outside'),
                             ('away_1', 'place_voices'), ('away_2', 'storm_impacts'),
                             ('back_0', 'place_starts'), ('outside', 'storm_starts'),
                             ('half', 'storm_outside'), ('held_away', 'storm_writes'),
                             ('barn', 'ripple_0_x'), ('paddock', 'ripple_1_z')):
            with self.subTest(label=label, field=field), self.assertRaises(AssertionError):
                storm._route(dict(states, **{label: dict(states[label], **{field: 9})}), {})

    def rates(self, hz):
        folder = self.root / str(hz)
        folder.mkdir()
        frame = b'unit frame'
        (folder / 'late.png').write_bytes(frame)
        write(folder, 'result', dict(result='pass', frames=[dict(file='late.png',
              size=[1280, 720], digest=hashlib.sha256(frame).hexdigest())]))
        for label, t, rain, clock, wind in zip(storm.SYNC, (2, 3, 4, 12), (0, .425, .85, .85),
                                                 (88, 317400/3600, 89, 89), (.85, 1.1, 1.35, 1.35)):
            live = int(rain > 0)
            state = dict(build='unit', seed=61226, frames=hz*8, clock_seconds=t, clock=clock,
                         blocked=0, storm_starts=live, storm_stops=0, storm_voices=live,
                         storm_playing=live, storm_gain=live*.76, storm_queued_bytes=live*7680,
                         place_starts=2, place_stops=2, x=0, y=0, z=0, heading=50, pitch=-25,
                         storm_sections=live, storm_visible=bool(live), storm_impacts=live*4,
                         storm_travel=t*32, storm_trail=t*28, storm_water_z=15,
                         storm_bend_x=.5, storm_bend_y=.1, storm_rain=rain, forecast=dict(precipitation=rain, wind=wind),
                         storm_wind=wind, storm_outside=rain, storm_roof=0, depth=0,
                         fill_level=0, water=0, **storm.OFF)
            write(folder, label, state)
        return folder

    def test_actual_rates_and_frames(self):
        a, b = self.rates(30), self.rates(60)
        self.assertEqual(storm.compare_rates(a, b)['storm_trail'], 0)
        with self.assertRaisesRegex(AssertionError, 'Wrong fixed rate'):
            storm.compare_rates(a, a)
        (b / 'late.png').write_bytes(b'changed')
        with self.assertRaisesRegex(AssertionError, 'Frame replaced'):
            storm.compare_rates(a, b)

    def test_state_failures(self):
        a, b = self.rates(30), self.rates(60)
        base = json.loads((a/'late.json').read_text())
        for field, value in (('storm_water_z', 13), ('storm_trail', 0), ('storm_voices', 2),
                             ('storm_starts', 2), ('storm_queued_bytes', 7681),
                             ('storm_sections', 2), ('storm_visible', False),
                             ('place_queued_bytes', 1), ('clock_seconds', 10), ('storm_bend_x', 1),
                             ('forecast', dict(precipitation=.2, wind=1.35)), ('storm_impacts', 129)):
            with self.subTest(field=field), self.assertRaises(AssertionError):
                write(a, 'late', dict(base, **{field: value}))
                storm.compare_rates(a, b)

    def recording(self, wet, amplitudes):
        folder = self.root / str(wet)
        folder.mkdir()
        (folder/'walk.txt').write_text(storm.storm_mix(wet).text())
        states = {}
        rate = 24000

        def mark(label, seconds):
            state = dict(clock_seconds=seconds, elapsed=seconds, menu=-1, storm_playing=int(wet),
                         storm_rain=.85 if wet else 0, seed=61226, volume=.76,
                         x=0, y=0, z=0, heading=0, pitch=0)
            states[label] = state
            write(folder, label, state)

        mark('sync', 0)
        with wave.open(str(folder/'sync.wav'), 'wb') as audio:
            audio.setparams((2, 2, rate, 0, 'NONE', ''))
            for i, (name, amp) in enumerate(zip(pcm.WINDOWS, amplitudes)):
                mark(name, i*5 + 2)
                mark(name + '_end', i*5 + 5)
                audio.writeframesraw(struct.pack('<hhhh', amp, amp, -amp, -amp) * (5*rate//2))
            audio.writeframesraw(bytes(rate))
        report = dict(result='pass', app='unit', build_id='unit')
        pcm.bind_recording(folder, states, report, wet)
        write(folder, 'result', report)
        return folder

    def test_pcm_levels_and_tampering(self):
        a = self.recording(True, [1000, 750, 80, 990])
        b = self.recording(False, [60, 61, 62, 63])
        result = pcm.analyze(a, b)
        self.assertAlmostEqual(result['wet']['windows']['open']['rms'], 750/32768)
        (a/'sync.wav').write_bytes((b/'sync.wav').read_bytes())
        with self.assertRaisesRegex(ValueError, 'replaced'):
            pcm.analyze(a, b)

    def test_paused_and_muted_master(self):
        self.assertIn('mix begin', storm.storm_quiet().steps)
        marks = ('sync', 'playing', 'paused', 'resumed', 'muted', 'back')
        states = {name: dict(elapsed=i) for i, name in enumerate(marks)}
        for leak in (0, 50):
            with wave.open(str(self.root / 'sync.wav'), 'wb') as audio:
                audio.setparams((2, 2, 24000, 0, 'NONE', ''))
                for value in (120, leak, 130, 0, 140):
                    audio.writeframesraw(struct.pack('<hh', value, -value)*24000)
            if leak:
                with self.assertRaisesRegex(ValueError, 'paused'):
                    pcm.check_quiet(self.root, states)
            else:
                self.assertEqual(pcm.check_quiet(self.root, states)['muted'], 0)

    def test_missing_roof(self):
        a = self.recording(True, [1000, 750, 30, 990])
        b = self.recording(False, [60, 61, 62, 63])
        with self.assertRaisesRegex(ValueError, 'roof'):
            pcm.analyze(a, b)

    def test_missing_contrast(self):
        a = self.recording(True, [400, 500, 800, 900])
        b = self.recording(False, [60, 61, 62, 63])
        with self.assertRaisesRegex(ValueError, 'contrast'):
            pcm.analyze(a, b)

    def test_silent_and_repeated_audio(self):
        with self.assertRaisesRegex(ValueError, 'Silent'):
            self.recording(False, [0, 12, 13, 14])
        with self.assertRaisesRegex(ValueError, 'Repeated PCM'):
            self.recording(True, [400, 401, 402, 400])


if __name__ == '__main__':
    unittest.main()
