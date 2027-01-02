"""State-level failures on the crossing. These are synthetic, never packaged evidence."""
from copy import deepcopy
import unittest
from unittest.mock import patch

from climate_crossing_walk import climate_crossing, validate_crossing, SEAM


def samples():
    states = {}
    for label, n, x in (
        ('valley', 0, 500), ('edge', 1, -60), ('paused', 1, -60), ('held', 1, -60),
        ('turn', 2, 60), ('neighbor', 3, -500), ('refused', 3, -500), ('returned', 4, 500), ('away', 5, -500),
        ('tomorrow', 6, 500), ('clear', 6, 500), ('rewound', 6, 500), ('wet', 6, 500),
        ('restored', 6, 500), ('repeat', 7, -500),
        ('back', 8, 500)
    ):
        dawn = label == 'clear'
        later = label in ('tomorrow', 'away')
        second = 74520 if label == 'wet' else 198000 if dawn else 146520 if later else 60120
        place = 'fixture.' + ('home' if x > 0 else 'neighbor')
        weight = {500:0., -500:1., -60:1472/2197, 60:725/2197}[x]
        region = 'weather.' + place.split('.')[1]
        strength = 1 if label == 'wet' else weight
        wet = int(strength > 0)
        states[label] = dict(
            x=SEAM[0]+x, y=SEAM[1], seed=61226, blocked=0, hud=False, clock_seconds=n,
            menu=0 if label in ('paused','held') else -1,
            sky_region=region, sky_period=second//14400, forecast=dict(period=second//14400),
            climate=dict(place=place, region=region, revision='crossing-1'),
            crossing=dict(weight=weight, a='rain' if label == 'wet' else 'clear' if dawn else 'overcast', b='rain',
                          samples=2, channels=[.8+.2*strength, .85*strength, .08+.08*strength, 1+.35*strength]),
            restore_refusals=int(n > 3 or label == 'refused'),
            settlement=dict(saved=label != 'valley',
                            ok=True, place=place, crossings=n, second=second, pail='p',
                            rest='well', full=True, copies=1, areas={k:dict(dawns=2 if dawn else int(later))
                            for k in ('fixture.home','fixture.neighbor')}),
            storm_travel=n, storm_rain=.85*strength, storm_voices=wet, storm_starts=1,
            storm_stops=1-wet, storm_playing=0 if label in ('paused','held') else wet,
            valley_exposure=1, rain_meshes=1, rain_visible=bool(wet))
    return states


class CrossingWalk(unittest.TestCase):
    def test_driver(self):
        w = climate_crossing()
        self.assertEqual(list(w.expected), list(samples()))
        self.assertNotIn('fixture ', w.text())
        self.assertIn('down LeftShift', w.text())
        self.assertIn('trial restore\nshot restored', w.text())
        self.assertIn('trial restore\nwait 0\nrecord refused', w.text())
        self.assertEqual(w.text().count('trial save'), 1)
        with patch('climate_crossing_walk.check_scene') as scene:
            w.validate(samples(), dict(checks=[]))
            self.assertEqual(scene.call_count, 6)

    def test_rejections(self):
        good = samples()
        for label, path, value in (
            ('turn', 'crossing.weight', .5), ('paused', 'storm_playing', 1),
            ('held', 'storm_travel', 10), ('neighbor', 'storm_voices', 2),
            ('restored', 'storm_rain', .85), ('restored', 'valley_exposure', 0),
            ('returned', 'settlement.copies', 2), ('restored', 'forecast.period', 10),
            ('tomorrow', 'settlement.second', 60120), ('away', 'settlement.crossings', 3),
            ('clear', 'crossing.a', 'overcast'), ('repeat', 'crossing.b', 'mist'),
            ('neighbor', 'sky_region', 'weather.home'), ('restored', 'sky_period', 13),
            ('refused', 'settlement.restore_refusals', 1), ('refused', 'restore_refusals', 0), ('refused', 'settlement.saved', False),
            ('edge', 'storm_playing', 0), ('turn', 'crossing.b', 'clear'),
            ('back', 'settlement.full', False), ('valley', 'seed', 2)
        ):
            with self.subTest(label=label, path=path), self.assertRaises(AssertionError):
                states = deepcopy(good)
                where = states[label]
                *prefix, field = path.split('.')
                for part in prefix:
                    where = where[part]
                where[field] = value
                validate_crossing(states)
