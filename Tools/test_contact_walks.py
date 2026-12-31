import unittest

from contact_walks import validate_cloth, validate_pickup


class ContactTests(unittest.TestCase):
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
