"""Exercise both validators against plausible states and single-field regressions."""
import unittest

from interaction_ids import Aim
from resident_walks import SITES, installed_residents, resident_walk
from scenarios import Walk


def samples(walk):
    states = {}
    for label, expected in walk.expected.items():
        states[label] = dict(blocked=0, **{
            key: sum(value)/2 if isinstance(value, tuple) else value
            for key, value in expected.items()
        })
    return states


def visits():
    walk = resident_walk()
    states = samples(walk)
    for who, (near, *_) in SITES.items():
        for phase in ('paused', 'held'):
            states[who + '_' + phase].update(clock_seconds=1., wheel_yaw=88., potter_arm_pitch=.1,
                baker_time=1., loaf_height=94., **{who + '_' + key: 1. for key in
                ('pitch', 'yaw', 'age', 'look', 'dip', 'starts')})
        for phase, time in (('first', 1.), ('linger', 5.), ('return', 10.), ('lift', 10.33), ('work', 11.8)):
            states[who + '_' + phase].update(x=near[0], y=near[1], clock_seconds=time, baker_time=time,
                                              potter_arm_pitch=time / 10)
        states[who + '_return'].update(wheel_yaw=170.)
        states[who + '_lift'].update(wheel_yaw=-130., **{who + '_pitch': 12.})
        states[who + '_visible'].update(clock_seconds=3.)
        states[who + '_quick_exit'].update(clock_seconds=4.5)
    for label, arm in zip(('raised', 'return', 'turning', 'lift'), (-.25, -.31, -.30, -.22)):
        states['potter_' + label]['potter_arm_pitch'] = arm
    for label, time in (('start', 5.633), ('nod', 5.867), ('lift', 6.2)):
        states['bread_' + label].update(baker_time=time, clock_seconds=time)
    return walk, states


class ResidentWalks(unittest.TestCase):
    def reject(self, walk, states, label, key, value):
        with self.subTest(label=label, key=key):
            changed = {**states, label: {**states[label], key: value}}
            with self.assertRaises(AssertionError):
                walk.validate(changed, dict(checks=[]))

    def test_both_routes_walk_across_the_edge_and_return(self):
        walk, states = visits()
        report = dict(checks=[])
        walk.validate(states, report)
        self.assertEqual(set(report['checks']), set(states))
        for who, (near, _, inner, outer, path, _) in SITES.items():
            start = walk.steps.index('record ' + who + '_outside')
            end = walk.steps.index('shot ' + who + '_work')
            route = walk.steps[start:end+1]
            self.assertFalse(any(cmd.startswith(('fixture ', 'survey ')) or cmd == 'down E' for cmd in route))
            for point, times in ((inner, 3), (outer, 3), (near, 2), (path[-1], 1)):
                self.assertEqual(route.count('go %d %d 10' % point), times)
            for phase in ('first', 'linger', 'return', 'lift', 'work'):
                self.assertIn('shot ' + who + '_' + phase, route)
            for phase, field, value in (
                ('first', 'dip', .8), ('in_2', 'starts', 2), ('out_1', 'distance', 309),
                ('dawn', 'age', -1), ('held', 'yaw', 40), ('return', 'returns', 0),
                ('work', 'pitch', 2), ('lift', 'pitch', 8), ('lost', 'tracking', True),
                ('hidden_1', 'blocked', False), ('quick_return', 'starts', 2)
            ):
                self.reject(walk, states, who + '_' + phase, who + '_' + field, value)
            for phase, field, value in (('first', 'blocked', 1), ('return', 'x', 0), ('linger', 'hint', 'Look'),
                                        ('quick_exit', 'clock_seconds', 8), ('return', 'invites', 1)):
                self.reject(walk, states, who + '_' + phase, field, value)

    def test_rejects_lost_work_dialogue_and_jar_changes(self):
        walk, states = visits()
        for label, key, value in (
            ('potter_lift', 'wheel_yaw', -179), ('baker_lift', 'baker_time', 10.),
            ('bread_up', 'loaf_height', 92.), ('bread_down', 'loaf_height', 96.),
            ('early_line', 'potter_starts', 1), ('company', 'potter_familiar', False),
            ('jar_first', 'potter_familiar', True), ('jar_return', 'has_jar', False),
            ('jar_choice', 'potter_dip', .8), ('still_reading', 'reply', Aim.NONE),
            ('decline', 'words', ''), ('thanks', 'flowers', False),
            ('after_gift', 'remembered', False), ('old_greeting', 'speaker', ''),
            ('baker_reset', 'baker_starts', 1), ('restart', 'potter_starts', 1)
        ):
            self.reject(walk, states, label, key, value)

    def test_rejects_hands_frozen_only_during_recognition(self):
        walk, states = visits()
        walk.validate(states, dict(checks=[]))
        for field, frozen, labels in (
            ('potter_arm_pitch', -.25, ('potter_raised', 'potter_return', 'potter_turning', 'potter_lift')),
            ('potter_arm_pitch', -.31, ('potter_return', 'potter_turning', 'potter_lift')),
            ('loaf_height', 92.4, ('bread_start', 'bread_nod', 'bread_lift')),
        ):
            with self.subTest(field=field):
                changed = {**states, **{label: {**states[label], field: frozen} for label in labels}}
                with self.assertRaises(AssertionError):
                    walk.validate(changed, dict(checks=[]))
        # Passing height ranges alone cannot hide a stall or a work clock
        # skipping time and catching up just after the nod.
        states['bread_start']['loaf_height'] = 92.5
        self.reject(walk, states, 'bread_nod', 'loaf_height', 92.6)
        self.reject(walk, states, 'bread_nod', 'baker_time', 5.633)
        self.reject(walk, states, 'bread_set', 'loaf_height', 93.8)

    def test_install_includes_both_without_changing_the_caller(self):
        walk = Walk().reset()
        self.assertIs(installed_residents(walk), walk)
        states = samples(walk)
        walk.validate(states, dict(checks=[]))
        for who in SITES:
            for phase in ('first', 'return', 'work'):
                self.reject(walk, states, 'installed_' + who + '_' + phase, who + '_starts', 0)


if __name__ == '__main__':
    unittest.main()
