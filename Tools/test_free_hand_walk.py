import unittest
from interaction_ids import Aim
from free_hand_walk import free_hand_walk, ONE_EACH
from test_homestead import samples


class FreeHand(unittest.TestCase):
    def test_crossing_and_failures(self):
        walk = free_hand_walk()
        main = walk.text().split('shot done')[0]
        self.assertNotIn('fixture ', main)
        self.assertLess(main.index('shot waiting'), main.index('shot tended'))
        self.assertLess(main.index('shot tended'), main.index('shot other_side'))
        states = samples(walk)
        for state in states.values():
            state.update(ONE_EACH)
        for label in ('pause', 'held'):
            states[label].update(clock_seconds=3., base_gap=10., home_sound_left=.5, right_curl=1.)
        walk.validate(states, dict(checks=[]))
        for label, key, value in [('lower', 'copies_0', 2), ('contact', 'rest_water_0', False),
                                  ('pause', 'base_gap', 1.), ('tended', 'stored_0', False),
                                  ('occupied', 'stored_1', False), ('manual_lift', 'pail', 0),
                                  ('dawn', 'rest_water_0', True), ('turned', 'copies_1', 0),
                                  ('missed_well', 'doing', Aim.Lake), ('after_miss', 'pail', -1),
                                  ('restart', 'rest_yard_1', 2), ('pour', 'bucket_stream', False)]:
            with self.subTest(label=label, key=key):
                changed = {**states, label: {**states[label], key: value}}
                with self.assertRaises(AssertionError):
                    walk.validate(changed, dict(checks=[]))
