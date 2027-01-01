import unittest
from distant_walk import distant_walk, installed_distant
from scenarios import Walk
from test_homestead import samples


def example(walk):
    states = samples(walk)
    for name, state in states.items():
        at_garden = name.startswith('garden')
        if name.endswith(('_settled', '_idle')):
            state['baker_updates'] = state['garden_updates'] = 100
            if name.endswith('_idle'):
                state['garden_updates' if at_garden else 'baker_updates'] += 120
        if '_dawn_' in name:
            state['garden_updates'] = 100 + state['dawn_events']
            state['baker_updates'] = 100
        if name.endswith(('_counter', '_again', '_pause', '_held')):
            hour = (31 if '_1_' in name else 79) + .005
            state.update(clock=hour, clock_seconds=10., baker_time=(hour-walk.start_hour)*300,
                         baker_look=0., loaf_height=95., dawn_events=1 if '_1_' in name else 3,
                         baker_starts=state.get('baker_starts', 1),
                         baker_returns=state.get('baker_returns', 0))
    return states


class DistantWalk(unittest.TestCase):
    def test_mornings(self):
        walk = distant_walk()
        self.assertEqual(walk.steps.count('down N'), 8)
        self.assertEqual(walk.steps.count('down Enter'), 4)
        walk.validate(example(walk), {'checks': []})
        installed = installed_distant(Walk())
        self.assertEqual(installed.steps.count('down N'), 1)
        self.assertEqual(installed.expected['trip_back']['bed_0'], 'ripe')

    def test_rejects_missed_and_repeated_changes(self):
        walk = distant_walk()
        states = example(walk)
        for name, field, value in (
                ('garden_3_dawn_2', 'baker_updates', 101), ('market_3_dawn_3', 'garden_updates', 104),
                ('market_1_dawn_1', 'garden_updates', 100),
                ('garden_1_idle', 'baker_updates', 101), ('market_3_idle', 'garden_updates', 101),
                ('garden_3_idle', 'garden_updates', 100), ('garden_3_counter', 'baker_time', 0.),
                ('market_1_held', 'clock_seconds', 11.), ('garden_1_again', 'baker_returns', 3),
                ('market_3_counter', 'loaf_height', 96.), ('market_1_dawn_1', 'picked', 1),
                ('garden_3_dawn_2', 'baker_starts', 2), ('market_3_crop', 'bed_1', 'ripe'),
                ('garden_3_revisit', 'bunches', 2), ('garden_1_crop', 'bed_0', 'wet'),
                ('market_3_crop', 'next_dawn', 284400), ('fresh_time', 'dawn_events', 3)):
            with self.subTest(name=name, field=field):
                changed = {**states, name: {**states[name], field: value}}
                with self.assertRaises(AssertionError):
                    walk.validate(changed, {'checks': []})
