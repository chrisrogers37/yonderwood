"""Replay known air vectors and make sure a broken consumer fails the walk."""
import unittest
from interaction_ids import Aim
from test_homestead import samples
from world_reacts_walk import world_reacts_walk, _motion


def _states(walk):
    states = samples(walk)
    # Reference frame from the standalone rule at 39.8 seconds.
    for name, s in states.items():
        s.update(clock_seconds=39.8, gust=.800907845, linen_rod=0., rose_pitch=-3.640714,
                 rose_roll=.873379, eye_x=-82., eye_y=-2650., eye_z=515., home_sound_left=0.)
        for n in range(2):
            for key, value in dict(x=5.796433, y=1.491041, width=.864617, z=1.22, attached=True).items():
                s[f'ripple_{n}_{key}'] = value
        s.update(foot_sounds=9, weight_contacts=0,
                 home_starts=1 + {'latch': 1, 'held': 1, 'again': 2}.get(name, 0))
        s.setdefault('volume', .76)
        s.setdefault('inside', True)
        s.setdefault('loft_left', 45.)
        s.setdefault('loft_right', s['loft_left'])
        travel = s['loft_left']/90.
        exposure = {0.: 0., .5: .5, 1.: 1.}[travel]
        s.setdefault('linen_left', exposure * 9.804169)
        s.setdefault('linen_right', exposure * 9.068648)
        if name in ('neighbor', 'other_closed'):
            travel = 0.
        wind = .069091 + .835345*travel if s['inside'] else .328886
        birds = .19 + .81*travel if s['inside'] else 1.
        s.setdefault('wind_gain', s['volume'] * wind)
        s.setdefault('day_birds_gain', s['volume'] * birds)
    return states


class WorldReacts(unittest.TestCase):
    def test_route(self):
        w = world_reacts_walk()
        main, rest = w.text().split('shot water_later')
        self.assertNotIn('fixture ', main)
        self.assertNotIn('survey ', main)
        self.assertIn('shot garden', main)
        self.assertLess(main.index('go -82 -3090 '), main.index('record ready'))
        self.assertLess(main.index('shot settled'), main.index('shot again'))
        self.assertLess(main.index('shot again'), main.index('shot water'))
        self.assertEqual(rest.count('fixture -338 -2765'), 5)
        states = _states(w)
        w.validate(states, dict(checks=[]))
        for label, key, value in (
                ('lost_pointer', 'shutter_starts', 2), ('locked', 'shutter_hint', 'Open shutters'),
                ('ready', 'foot_sounds', 0), ('latch', 'foot_sounds', 10),
                ('settled', 'weight_contacts', 1), ('again', 'home_starts', 4),
                ('side_offer', 'hint', 'E / Click   Open shutters'), ('side_key', 'shutter_starts', 3),
                ('side_key', 'climbing', True), ('side_key', 'target', Aim.LeaveLoft), ('side_key', 'ladder_phase', .98),
                ('side_click', 'z', 22), ('side_click', 'climbing', True), ('side_click', 'shutter_starts', 2),
                ('hatch_pointer', 'target', Aim.NONE), ('hatch_key', 'climbing', True),
                ('hatch_key', 'z', 22), ('hatch_click', 'z', 344),
                ('prompt', 'hud', False), ('outside', 'shutters_closed', 1), ('reverse', 'prompts', False),
                ('reach', 'left_grip', 'free'), ('latch', 'loft_left', 83.),
                ('held', 'clock_seconds', 39.9), ('held', 'home_sound_left', .2),
                ('paused', 'wind_paused', False), ('too_soon', 'shutter_hint', 'Open'),
                ('again', 'shutter_starts', 3), ('again', 'linen_rod', .5),
                ('open', 'day_birds_gain', .1444), ('other_closed', 'day_birds_gain', .76),
                ('closed', 'linen_left', 2.), ('closed', 'wind_gain', .5),
                ('reopened', 'linen_right', 0.), ('reclosed', 'eye_z', 512.),
                ('repeat', 'gust', .79), ('water', 'ripple_0_attached', False),
                ('water_later', 'ripple_1_z', .1), ('water', 'ripple_1_x', -5.8),
                ('garden_later', 'rose_roll', 0.), ('muted', 'wind_gain', .2),
                ('recovered', 'wind_gain', 0.), ('other_closed', 'wind_gain', .52),
                ('other_closed', 'loft_right', 0.), ('miss', 'shutter_starts', 1)):
            with self.subTest(label=label, key=key):
                changed = {**states, label: {**states[label], key: value}}
                with self.assertRaises(AssertionError):
                    w.validate(changed, dict(checks=[]))

    def test_second_direction(self):
        s = _states(world_reacts_walk())['open']
        s.update(clock_seconds=46.7, gust=.990930, linen_left=12.149027, linen_right=12.324427,
                 rose_roll=-.288535, rose_pitch=.291259, wind_gain=.995646*.76)
        for n in range(2):
            s.update({f'ripple_{n}_x': -1.149275, f'ripple_{n}_y': -.893820,
                      f'ripple_{n}_width': .993832})
        _motion('reverse', s, True, True)
        s['ripple_0_x'] *= -1
        with self.assertRaises(AssertionError):
            _motion('reverse', s, True, True)
