"""Check the stress walk's assertions independently of a packaged game."""
import unittest

from garden_binding_walk import garden_binding_walk
from test_homestead import samples


class GardenBindings(unittest.TestCase):
    def setUp(self):
        self.walk = garden_binding_walk()
        self.states = samples(self.walk)
        for state in self.states.values():
            if state['pull_row'] >= 0:
                state['pull_section'] = 11
                if not state['contact']:
                    state['hidden_section'] = 11

    def test_walk(self):
        self.walk.validate(self.states, dict(checks=[]))
        self.assertTrue(all(label.startswith('gb_') for label in self.states))
        self.assertEqual({s['held_stem'] for s in self.states.values()}, {-1, 0, 1, 2})
        self.assertIn('record gb_lift\ndown S', self.walk.text())
        self.assertIn('record gb_before_reset\ndown Escape', self.walk.text())

    def test_rejects_stale_meshes_and_wrong_ownership(self):
        for label, changes in [
            ('partial', dict(correct_soil=False)), ('ripe', dict(correct_beds=False)),
            ('pause', dict(hidden_roots=2)), ('pause', dict(hidden_section=10)),
            ('paused', dict(pull_section=9, hidden_section=9)), ('paused', dict(hand_age=.32)),
            ('cancel', dict(hidden_roots=1)), ('cancel', dict(picked=1)),
            ('lift', dict(visible_crumbs=8)), ('lift', dict(hidden_roots=1)),
            ('lift', dict(trug_visible=False)), ('interrupted', dict(visible_crumbs=1)),
            ('interrupted', dict(held_stem=0)), ('reach_1', dict(stem_matches=False)),
            ('reach_2', dict(held_bulb=-2)), ('picked_2', dict(visible_crops=2)),
            ('turnips', dict(held_crop=2)), ('before_reset', dict(hidden_row=0)),
            ('reset', dict(garden_meshes=42)), ('reset', dict(hidden_roots=1)),
            ('regrown_1', dict(hidden_roots=0)), ('regrown_2', dict(hidden_section=14)),
            ('basket_2', dict(produce_0=1)),
        ]:
            key = 'gb_' + label
            with self.subTest(label=label, changes=changes):
                changed = {**self.states, key: {**self.states[key], **changes}}
                with self.assertRaises(AssertionError):
                    self.walk.validate(changed, dict(checks=[]))


if __name__ == '__main__':
    unittest.main()
