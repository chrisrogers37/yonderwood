"""Keep the outing continuous and make sure the failure cases fail validation."""
import unittest

from homestead_walks import homestead_walk, homestead_details, homestead_views


class Homestead(unittest.TestCase):
    def test_on_foot_and_hud_free(self):
        walk = homestead_walk()
        self.assertFalse(any(step.startswith(('fixture ', 'survey ')) for step in walk.steps))
        shots = [step.split()[1] for step in walk.steps if step.startswith('shot ')]
        self.assertEqual([name for name in shots if name in ('carry', 'draw', 'filled', 'pour', 'done')],
                         ['carry', 'draw', 'filled', 'pour', 'done'])
        for name in shots:
            self.assertFalse(walk.expected[name]['hud'])
        views = homestead_views()
        self.assertTrue({'cottage', 'barnyard', 'woods'} <= views.expected.keys())
        for name, props in views.expected.items():
            self.assertIn('shot ' + name, views.steps)
            self.assertFalse(props['hud'])

    def test_rejects_stale_state(self):
        walk = homestead_details()
        states = {name: dict(blocked=0, **{
            key: sum(value)/2 if isinstance(value, tuple) else value
            for key, value in props.items()
        }) for name, props in walk.expected.items()}
        walk.validate(states, {'checks': []})
        for name, field, wrong in (('returned', 'pail_full', True), ('blanket', 'carry_wool', False),
                                   ('remap', 'hint', 'E / Click   Close shutters'),
                                   ('restart', 'bedroom_left', 0), ('restart', 'bedroom_right', 0)):
            with self.subTest(name=name, field=field):
                changed = {**states, name: {**states[name], field: wrong}}
                with self.assertRaisesRegex(AssertionError, name + r'\.' + field):
                    walk.validate(changed, {'checks': []})


if __name__ == '__main__':
    unittest.main()
