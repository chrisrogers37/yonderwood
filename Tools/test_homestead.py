"""Keep the outing continuous and make sure the failure cases fail validation."""
import unittest

from homestead_motion import CLIMB_FRAMES, homestead_motion
from homestead_walks import WATERED, homestead_walk, homestead_details, homestead_views


def samples(walk):
    return {name: dict(blocked=0, **{
        key: sum(value)/2 if isinstance(value, tuple) else value
        for key, value in props.items()
    }) for name, props in walk.expected.items()}


def motion_samples(walk):
    states = samples(walk)
    # Use a linear path independent of the game's easing and heading wrap.
    for state in states.values():
        phase = max(0, state.get('ladder_phase', 0))
        if state.get('z') == 344:
            phase = 1
        state.update(clock_seconds=1, eye_x=234 * phase, eye_y=17 * phase,
                     eye_z=state.get('eye_z', 193 + 322 * phase), heading=(95 - 183 * phase) % 360,
                     pitch=-3 - 16 * phase, bucket_tilt=37)
    for frame in range(14, 28):
        states[f'pour_{frame:02}']['bucket_fill'] = (frame - 13) / 15
    return states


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
        self.assertTrue({'cottage', 'barnyard', 'woods', 'threshold', 'barn_straw', 'herb_bench',
                         'kitchen_herbs'} <= views.expected.keys())
        for name, props in views.expected.items():
            self.assertIn('shot ' + name, views.steps)
            self.assertFalse(props['hud'])

    def test_rejects_stale_state(self):
        walk = homestead_details()
        states = samples(walk)
        walk.validate(states, {'checks': []})
        for name, field, wrong in (('returned', 'pail_full', True), ('blanket', 'carry_wool', False),
                                   ('blanket', 'left_grip', 'empty'), ('remap', 'hint', 'E / Click   Close shutters'),
                                   ('reach', 'shutter_reach', False), ('reach', 'bedroom_right', 90),
                                   ('restart', 'bedroom_left', 0), ('restart', 'bedroom_right', 0),
                                   ('step_away', 'pasture_full', True), ('step_away', 'hint', WATERED),
                                   ('step_away', 'yard_bucket_0', True), ('first_result', 'pasture_full', False),
                                   ('second_tip', 'yard_bucket_1', True), ('second_tip', 'barn_full', True),
                                   ('second_result', 'barn_full', False), ('lowering', 'hint', 'Bucket returned.')):
            with self.subTest(name=name, field=field):
                changed = {**states, name: {**states[name], field: wrong}}
                with self.assertRaisesRegex(AssertionError, name + r'\.' + field):
                    walk.validate(changed, {'checks': []})

    def test_frame_sequence(self):
        walk = homestead_motion()
        for direction, length in (('up', CLIMB_FRAMES), ('down', CLIMB_FRAMES), ('pour', 38)):
            for i in range(length):
                name = f'{direction}_{i:02}'
                if 'shot ' + name in walk.steps:
                    index = walk.steps.index('shot ' + name)
                    self.assertFalse(walk.steps[index + 1].startswith('wait '))
                else:
                    index = walk.steps.index('record ' + name)
                    self.assertEqual(walk.steps[index + 1], 'wait 0.01')
        for step in walk.steps:
            if step.startswith('shot '):
                self.assertFalse(walk.expected[step.split()[1]]['hud'])

    def test_rejects_motion_regressions(self):
        walk = homestead_motion()
        states = motion_samples(walk)
        walk.validate(states, {'checks': []})
        for name, field, wrong, error in (
                ('up_04', 'eye_z', 390, 'camera jumped'),
                ('down_31', 'heading', 90, 'camera jumped'),
                ('up_18', 'left_rung_error', 3, 'left_rung_error'),
                ('down_56', 'right_curl', 0, 'right_curl'),
                ('climb_held', 'home_sound_left', .4, 'changed home_sound_left'),
                ('shutter_held', 'bedroom_right', 23, 'changed bedroom_right'),
                ('turned', 'shutter_reach', True, 'shutter_reach'),
                ('pour_held', 'bucket_tilt', 53, 'changed bucket_tilt'),
                ('pour_12', 'bucket_fill', .1, 'bucket_fill'),
                ('pour_21', 'bucket_fill', .2, 'water stopped rising'),
                ('pour_37', 'hint', WATERED, 'hint'),
                ('pour_37', 'barn_full', True, 'barn_full'),
                ('settled', 'bucket_busy', True, 'bucket_busy'),
                ('still_empty', 'barn_full', True, 'barn_full')):
            with self.subTest(name=name, field=field):
                changed = {**states, name: {**states[name], field: wrong}}
                with self.assertRaisesRegex(AssertionError, error):
                    walk.validate(changed, {'checks': []})


if __name__ == '__main__':
    unittest.main()
