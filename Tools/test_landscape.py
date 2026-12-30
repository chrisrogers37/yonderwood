"""Regression checks for the framing and lighting of landscape comparisons."""
import unittest
import scenarios


class LandscapeViews(unittest.TestCase):
    def setUp(self):
        self.walk = scenarios.landscape_views()

    def test_each_camera_matches_across_lighting_changes(self):
        views = self.walk.expected
        shots = [s.split()[1] for s in self.walk.steps if s.startswith('shot ')]
        self.assertEqual(list(views), shots)
        self.assertEqual(len(shots), 30)
        for hour, suffix in ((12, 'day'), (19, 'sunset'), (22, 'night')):
            series = {k.removesuffix('_' + suffix): v for k, v in views.items()
                      if k.endswith('_' + suffix)}
            self.assertEqual(len(series), 10)
            for spot, fields in series.items():
                self.assertEqual(fields, dict(views[spot + '_day'], preview=hour))
                self.assertFalse(fields['hud'])
                self.assertFalse(fields['inside'])

    def test_unmatched_heading_is_rejected(self):
        states = {name: dict(blocked=0, **{
            key: sum(value)/2 if isinstance(value, tuple) else value
            for key, value in props.items()
        }) for name, props in self.walk.expected.items()}
        self.walk.validate(states, {'checks': []})
        states['turnoff_sunset']['heading'] += 1.
        with self.assertRaisesRegex(AssertionError, 'turnoff_sunset.heading'):
            self.walk.validate(states, {'checks': []})


if __name__ == '__main__':
    unittest.main()
