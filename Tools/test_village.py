"""The visual walk must catch incorrect contact even if the well still works."""
import unittest

from village_walks import village_motion, village_views


class VillageTests(unittest.TestCase):
    def test_two_sides_and_return(self):
        w = village_motion()
        states = {name: dict(blocked=0, **{
            key: sum(v) / 2 if isinstance(v, tuple) else v for key, v in expected.items()
        }) for name, expected in w.expected.items()}
        for key in ('paused', 'held'):
            states[key].update(well_age=.36, pail_z=-550., right_curl=1., crank_aim_error=0.)
        w.validate(states, {'checks': []})
        for key, field, bad in (('other_side', 'crank_wrist_bend', 50.),
                                ('caught', 'right_curl', .1), ('sweep', 'crank_aim_error', .2),
                                ('let_go', 'visible_arms', 1), ('held', 'well_age', .4),
                                ('other_side', 'right_grip', 'reach'),
                                ('bead', 'well_drops', 0), ('raised', 'water', 1),
                                ('splash', 'well_splash', False), ('fresh', 'pail', 0)):
            with self.subTest(key=key, field=field):
                broken = {**states, key: {**states[key], field: bad}}
                with self.assertRaises(AssertionError):
                    w.validate(broken, {'checks': []})

    def test_daylight_and_dusk(self):
        w = village_views()
        self.assertTrue(all(p['hud'] is False for p in w.expected.values()))
        self.assertEqual(set(k for k, p in w.expected.items() if p.get('preview') == 20),
                         {'square_dusk', 'bank_dusk'})
