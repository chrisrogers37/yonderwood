"""Detect altered access, workspaces and failed visual checks before accepting the walk."""
import unittest
from test_homestead import samples
from village_walk import village_kit, village_cost, MILL, POTTERY


class VillageKit(unittest.TestCase):
    def test_walk(self):
        walk = village_kit()
        states = samples(walk)
        for state in states.values():
            state.update(inside=False, invites=0, has_jar=False, jar_returned=False,
                         mill_spoken=False, clock_seconds=1., mill_pitch=-30.)
        states['turning'].update(mill_pitch=-46., clock_seconds=1.8)
        walk.validate(states, dict(checks=[]))
        for label, key, value in (
                ('workshop_stop', 'y', -2660), ('annex_stop', 'y', 1270),
                ('loading_stop', 'y', 1265), ('hoist', 'blocked', 1),
                ('wheel_yard', 'target', -1), ('sack_yard', 'target', -1),
                ('turning', 'mill_pitch', -30.), ('paddles', 'clock_seconds', 2.),
                ('waterline', 'mill_spoken', True), ('kiln_crown', 'has_jar', True)):
            with self.subTest(label=label, key=key):
                changed = {**states, label: {**states[label], key: value}}
                with self.assertRaises(AssertionError):
                    walk.validate(changed, dict(checks=[]))

    def test_matched_samples(self):
        photos, timing = village_kit().text(), village_cost().text()
        self.assertNotIn('shot ', timing)
        for x, y, h, p in (POTTERY, MILL):
            camera = f'fixture {x} {y}\nlook {h} {p}'
            self.assertIn(camera, photos)
            self.assertIn(camera, timing)
        self.assertEqual(2, timing.count('wait 15\nrecord '))
