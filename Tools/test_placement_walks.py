"""Detect flashes, teleports, floating fingers and swapped yard pails."""
import unittest

from placement_walks import placement_walk
from test_homestead import samples


def trace(walk):
    states = samples(walk)
    for key, state in states.items():
        state.update(clock_seconds=1., pail_hand_x=1., pail_hand_y=0., pail_hand_z=0.,
                     bucket_u=.6, bucket_v=.55, above_rim=0., clearance=34.)
    for prefix, start, end, contact in [('pour', 35, 57, 47), ('return', 0, 23, 12)]:
        for i in range(start, end):
            drop = max(0, contact-i)*6.
            states[f'{prefix}_{i:02}'].update(clock_seconds=i/30, base_height=drop,
                base_gap=drop, right_curl=min(1., max(0., (contact+6-i)/3)))
    for i in range(35, 49):
        states[f'west_{i}']['clock_seconds'] = i/30
    for name in ('pause', 'held'):
        states[name].update(base_gap=86., right_curl=1., home_sound_left=.4)
    return states


class PlacementTests(unittest.TestCase):
    def setUp(self):
        self.walk = placement_walk()
        self.states = trace(self.walk)
        self.walk.validate(self.states, {'checks': []})

    def reject(self, *defects):
        for name, field, value in defects:
            with self.subTest(name=name, field=field):
                changed = {**self.states, name: {**self.states[name], field: value}}
                with self.assertRaises(AssertionError):
                    self.walk.validate(changed, {'checks': []})

    def test_visible_landing(self):
        self.reject(('pour_41', 'visible_pails', 0), ('pour_47', 'visible_pails', 2),
                    ('pour_40', 'bucket_u', .12), ('pour_45', 'base_height', -5.),
                    ('pour_47', 'base_gap', 1.), ('return_12', 'yard_bucket_0', False),
                    ('held', 'base_gap', 30.), ('west_44', 'clearance', 6.),
                    ('low_38', 'clearance', -5.))

    def test_grip_and_release(self):
        self.reject(('return_08', 'right_skin', 1.), ('return_12', 'right_bend', 47.),
                    ('west_41', 'pail_hand_x', -1.), ('pour_45', 'right_curl', .2),
                    ('pour_55', 'right_curl', .8), ('pour_48', 'bucket_ray_error', .3))

    def test_two_pails(self):
        self.reject(('cross_rest', 'rest_yard_0', 0), ('cross_rest', 'second_spot_0', False),
                    ('nearer', 'pail', 1), ('farther', 'pail', 0), ('both', 'yard_bucket_0', False),
                    ('west_rest', 'edge_0', 0), ('low_48', 'bucket_v', .93))


if __name__ == '__main__':
    unittest.main()
