"""Keep the weather comparison repeatable at player height."""
import unittest

from weather_walk import VIEWS, weather_views


class WeatherViews(unittest.TestCase):
    def test_complete_route_under_each_sky(self):
        walk = weather_views()
        places = {'valley', 'meadow', 'lake', 'lilies', 'bridge', 'wheel',
                  'roofs', 'cloth', 'lane', 'willows', 'perch', 'current'}
        self.assertEqual({view[0] for view in VIEWS}, places)
        self.assertEqual(len(VIEWS), len(places))
        self.assertEqual([s.split()[1] for s in walk.steps if s.startswith('shot ')],
                         list(walk.expected))
        self.assertEqual(len(walk.expected), len(places)*3)
        for name in places:
            noon = walk.expected[name + '_day']
            self.assertEqual(noon['preview'], 12)
            self.assertEqual(noon['resolution'], '1920x1080')
            self.assertFalse(noon['hud'] or noon['inside'])
            self.assertEqual(walk.expected[name + '_sunset'], dict(noon, preview=19))
            self.assertEqual(walk.expected[name + '_night'], dict(noon, preview=22))

    def test_turns_keep_the_recorded_heading(self):
        # Rehearsal rotates by the shortest arc, including between lighting passes.
        last = 180.
        for view in VIEWS*3:
            self.assertLess(abs(view[4]-last), 180, view[0])
            last = view[4]

    def test_shifted_camera_fails_validation(self):
        walk = weather_views()
        states = {name: dict(blocked=0, **{
            key: sum(value)/2 if isinstance(value, tuple) else value
            for key, value in props.items()
        }) for name, props in walk.expected.items()}
        walk.validate(states, {'checks': []})
        states['bridge_night']['view_height'] += 2
        with self.assertRaisesRegex(AssertionError, 'bridge_night.view_height'):
            walk.validate(states, {'checks': []})


if __name__ == '__main__':
    unittest.main()
