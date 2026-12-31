import unittest

from contact_walks import contact_walk, validate_cloth, validate_pickup
from scenarios import Walk
from test_homestead import samples


class ContactTests(unittest.TestCase):
    def test_both_yards(self):
        walk = contact_walk()
        states = samples(walk)
        Walk.validate(walk, states, {'checks': []})
        for yard in ('barn', 'pen'):
            self.assertIn('shot ' + yard + '_03', walk.steps)
            self.assertNotIn('right_skin', states[yard + '_07'])
            # The first two defects reproduce the edge-on barn_03 in setting-down-02.
            for frame, field, bad in [('03', 'pail_hand_y', -.2021), ('03', 'right_back_z', .0652),
                                      ('03', 'right_curl', .25), ('06', 'right_curl', 1.),
                                      ('08', 'right_wrist_width', 6.3), ('08', 'right_curl', .9),
                                      ('15', 'right_bend', 23.), ('20', 'right_skin', .1),
                                      ('carried', 'right_nail_out', -.1), ('down', 'right_grip', 'handle'),
                                      ('returned', 'bucket_visible', True)]:
                name = yard + '_' + frame
                changed = {**states, name: {**states[name], field: bad}}
                with self.subTest(name=name, field=field), self.assertRaisesRegex(AssertionError, field):
                    Walk.validate(walk, changed, {'checks': []})

    def test_turn_into_handle(self):
        # Adjacent axes from the old barn_01 and barn_02. Dot ~.842 passed the flip check.
        a = dict(pail_hand_x=.0449, pail_hand_y=-.9658, pail_hand_z=-.2553)
        b = dict(pail_hand_x=.2125, pail_hand_y=-.6755, pail_hand_z=-.7060)
        for frame in range(1, 8):
            rows = [dict(a if i < frame else b, clock_seconds=i/30, pail_scale=1.,
                         right_curl=0., bucket_u=.5, bucket_v=.6) for i in range(8)]
            if frame <= 6:
                with self.subTest(frame=frame), self.assertRaises(AssertionError):
                    validate_pickup(rows)
            else:
                validate_pickup(rows)

    def test_reject_pops_and_slips(self):
        rows = [dict(clock_seconds=i/30, right_curl=i/5, pail_scale=1.-i/20,
                     bucket_u=.5+i/36, bucket_v=.6,
                     pail_hand_x=0., pail_hand_y=-1., pail_hand_z=0.) for i in range(6)]
        validate_pickup(rows)
        for field, bad in (('bucket_u', .42), ('bucket_v', .48), ('clock_seconds', .2),
                           ('pail_hand_y', 1.), ('right_curl', .05), ('pail_scale', 1.)):
            with self.subTest(field=field), self.assertRaises(AssertionError):
                validate_pickup(rows[:3]+[dict(rows[3], **{field: bad})]+rows[4:])

    def test_reject_rigid_carry(self):
        rise = [dict(carry_wool=True, folded=False, wool_drop=i/4, wool_left=0.,
                     wool_right=0., right_pad_u=.2, left_pad_u=-.2,
                     wool_elevation=-.2, wool_span=.32) for i in range(10)]
        rise.insert(0, dict(rise[0], carry_wool=False, folded=True))
        step = [dict(wool_sway=.8, wool_drop=1.65), dict(wool_sway=-.4, wool_drop=2.12)]
        validate_cloth(rise, step)
        for field, bad in (('right_pad_u', -.3), ('folded', False), ('wool_span', .48), ('wool_elevation', -.4)):
            with self.subTest(field=field), self.assertRaises(AssertionError):
                validate_cloth([dict(rise[0], **{field: bad})]+rise[1:], step)
        with self.assertRaises(AssertionError):
            validate_cloth(rise, step[:1]*3)
        with self.assertRaises(AssertionError):
            validate_cloth(rise[:8], step)
