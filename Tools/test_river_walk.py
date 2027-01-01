"""Check the rehearsal contract without Unreal. Synthetic states are not play evidence."""
import unittest

from river_walk import readable_river
from test_homestead import samples


def trace(walk):
    states = samples(walk)
    for i, direction in enumerate(('west', 'east')):
        start, air, end = (states[prefix + direction] for prefix in ('launch_', 'flight_', 'land_'))
        start.update(river_segments=200+i*300)
        air.update(river_segments=240+i*300)
        end.update(river_segments=290+i*300, river_airtime=.657, z=-795.1, footing_z=-795.1,
                   hit_x=start['x'] + (-1 if i == 0 else 1)*630*.657)
    for name in ('suspended', 'still_suspended'):
        states[name].update(x=-5745, y=-3440, z=-741, river_segments=245, clock_seconds=12)
    for name in ('deep_stop', 'deep_hold'):
        states[name].update(x=-5682, y=-3440, z=-849)
    return states


class RiverWalk(unittest.TestCase):
    def test_continuity(self):
        walk = readable_river()
        trip = walk.steps[:walk.steps.index('record home_bank')]
        self.assertEqual([s for s in trip if s.startswith('fixture ')], ['fixture -5290 -2960'])
        self.assertEqual(trip.count('down SpaceBar'), 2)
        self.assertNotIn('down Enter', trip)
        loaded = walk.steps[walk.steps.index('record offer_pail'):]
        self.assertIn('down E', loaded)
        self.assertFalse(any(s.startswith('fixture ') or s == 'down Enter' for s in loaded))
        report = dict(checks=[])
        walk.validate(trace(walk), report)
        self.assertEqual(set(report['river_crossings']), {'west', 'east'})

    def test_reject_faults(self):
        walk = readable_river()
        for name, key, value in (
            ('flight_west', 'depth', 39), ('gravel_east', 'depth', 42),
            ('land_west', 'hit_x', -5921), ('land_east', 'footing_z', -801),
            ('flight_east', 'river_segments', 500), ('still_suspended', 'z', -749),
            ('deep_hold', 'x', -5684), ('outside', 'river_reject', ''),
            ('short', 'takeoffs', 1), ('wide_reach', 'y', 3920),
            ('deck_home', 'foot_material', 0), ('pail_ford', 'copies_0', 2),
            ('pail_across', 'pail', -1), ('pail_flight', 'copies_0', 2),
            ('pail_landed', 'bucket_visible', False), ('pail_flight', 'pail', -1),
            ('turn_east', 'river_reject', 'depth'), ('settle_west', 'hit_y', -3437),
        ):
            with self.subTest(name=name, key=key):
                states = trace(walk)
                states[name][key] = value
                with self.assertRaises(AssertionError):
                    walk.validate(states, dict(checks=[]))


if __name__ == '__main__':
    unittest.main()
