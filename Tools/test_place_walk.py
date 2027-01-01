import unittest

from place_walk import A, B, METRICS, MODES, SEAM, place_walk
from test_homestead import samples


class PlaceWalkTests(unittest.TestCase):
    def test_route_and_opt_in(self):
        walk = place_walk()
        script = walk.text()
        self.assertNotIn('places ', script.split('record normal')[0])
        runs = []
        for mode in MODES:
            start = f'places {mode} {SEAM[0]} {SEAM[1]}\n'
            segment = script.split(start)[1].split(f'shot {mode}_span')[0]
            self.assertNotIn('fixture ', segment)
            self.assertGreater(segment.count('go '), 20)
            runs.append(segment.replace(mode + '_gate', 'gate'))
        self.assertTrue(all(run == runs[0] for run in runs))
        self.assertEqual(script.count('places move '), 2)
        self.assertTrue(script.endswith('record fresh_again'))

    def test_measurements_are_required(self):
        walk = place_walk()
        states = samples(walk)
        for state in states.values():
            if state.get('place_trial', True):
                state.update(x=1., y=1., z=1., heading=0., distance=100., place_trial=True)
                state.update({key: 501 for key in METRICS})
        walk.validate(states, dict(checks=[]))
        for label, key, value in [
                ('home_span', 'wall_crc', 0), ('reverse_span', 'access_crc', 70),
                ('neighbor_gate', 'trail_crc', 11), ('host_span', 'blocked', 1),
                ('reverse_gate', 'x', 40), ('both_first', 'rings', 0), ('both_busy', B, 0.),
                ('reverse_moved', B, 10.), ('both_moved', B+'.x', -15220.),
                ('host_gate', A, 10.), ('reverse_cooldown', 'last_bell', A),
                ('reverse_behind_home', 'rings', 1), ('both_behind_neighbor', 'rings', 1),
                ('both_inspecting', 'rings', 1), ('reverse_inspecting', 'trial_inspecting', False),
                ('reverse_again', A, 8.), ('fresh_again', B, 10.)]:
            with self.subTest(label=label, key=key):
                with self.assertRaises(AssertionError):
                    walk.validate({**states, label: {**states[label], key: value}}, dict(checks=[]))


if __name__ == '__main__':
    unittest.main()
