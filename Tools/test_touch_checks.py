"""Check the packaged walk's actual range comparisons for both hands."""
import unittest

from scenarios import Walk
from touch_checks import held


class TouchTests(unittest.TestCase):
    def test_closed_hand(self):
        for side in ('left', 'right'):
            for profile in ('bail', 'upright', 'rung'):
                walk = Walk().shot('closed', **held(side, profile))
                pose = dict(wrist_width=6.85, wrist_depth=4.65, palm_width=9.65, skin=.04,
                            nail_out=.92, thumb_height=3.55, thumb_drop=.33)
                defects = [('wrist_width', 6.35), ('wrist_width', 7.61),
                           ('wrist_depth', 4.20), ('wrist_depth', 5.41),
                           ('palm_width', 9.12), ('palm_width', 10.81),
                           ('skin', -.01), ('skin', .081), ('nail_out', .65)]
                if profile == 'upright':
                    defects.extend([('thumb_height', 2.99), ('thumb_height', 4.51),
                                    ('thumb_drop', .5), ('nail_out', .85)])
                else:
                    pose.update(nail_out=.75, thumb_height=2.6 if profile == 'rung' else 1.94)
                    defects.append(('thumb_height', 1.94 if profile == 'rung' else 2.6))
                    del pose['thumb_drop']
                state = dict(blocked=0, **{side + '_' + k: v for k, v in pose.items()})
                walk.validate({'closed': state}, {'checks': []})
                for field, value in defects:
                    key = side + '_' + field
                    with self.subTest(profile=profile, key=key, value=value):
                        with self.assertRaisesRegex(AssertionError, key):
                            walk.validate({'closed': {**state, key: value}}, {'checks': []})

    def test_invalid_names(self):
        with self.assertRaises(ValueError):
            held('rigth', 'bail')
        with self.assertRaises(ValueError):
            held('left', 'upight')
