import unittest

from nearby_walk import nearby_walk
from test_homestead import samples


class NearbyWalk(unittest.TestCase):
    def test_one_crossing_each_way(self):
        walk = nearby_walk()
        script = walk.text()
        self.assertEqual(script.count('nearby start'), 1)
        self.assertNotIn('fixture ', script)
        self.assertIn('down E', script)
        self.assertIn('down LeftMouseButton', script)
        for before, after in [('home_back', 'home_ready'), ('home_ready', 'away_ready'),
                              ('away_ready', 'both'), ('both', 'away_back'),
                              ('bank', 'deck'), ('returned', 'removed')]:
            self.assertLess(script.index(before), script.index(after))
        self.assertIn('go ', script[script.index('home_strike'):script.index('away_ready')])
        self.assertIn('go ', script[script.index('deck'):script.index('returned')])

    def test_rejects_wrong_identity_ground_and_audio(self):
        walk = nearby_walk()
        states = samples(walk)
        walk.validate(states, dict(checks=[]))
        for name, field, wrong in [
                ('home_ready', 'near_differences', 1),
                ('home_back', 'near_focus', 'fixture.home.yard.bell'),
                ('away_ready', 'near_home_age', 2.9),
                ('home_strike', 'near_home_sounding', False),
                ('both', 'near_home_sounding', False),
                ('pending', 'near_home_age', 10.),
                ('both', 'near_away_plays', 0),
                ('removed', 'near_home_plays', 2),
                ('both', 'near_away_strikes', 0),
                ('both', 'near_home_strikes', 2),
                ('both', 'near_away_roll', 0.),
                ('bank', 'near_depth', 0.),
                ('deck', 'near_gap', 2.),
                ('returned', 'near_focus', 'fixture.neighbor.yard.bell'),
                ('removed', 'near_home_strikes', 2),
                ('restart', 'near_active', True)]:
            with self.subTest(name=name, field=field):
                changed = {**states, name: {**states[name], field: wrong}}
                with self.assertRaises(AssertionError):
                    walk.validate(changed, dict(checks=[]))
