"""Guard the continuous household route separately from comparison cameras."""
import unittest

from cottage_walk import cottage_walk, installed_cottage
from test_homestead import samples


class CottageWalk(unittest.TestCase):
    def test_release_checks_run_both_routes(self):
        from check_catalog import catalog
        checks = catalog()
        self.assertIn('cottage_walk', checks.coverage)
        self.assertTrue(checks.case('cottage_walk').detail)
        self.assertIn('test_cottage_walk.py', checks.tests)
        installed = checks.walk('installed')
        self.assertIn('shot cottage_open', installed.steps)
        self.assertIn('shot cottage_shut', installed.steps)
        self.assertEqual(installed.expected['cottage_down']['z'], 22)

    def test_shortcut(self):
        from scenarios import Walk
        w = installed_cottage(Walk())
        self.assertNotIn('fixture ', w.text())
        self.assertEqual(w.text().count('down H\n'), 2)
        self.assertEqual(w.expected['cottage_open']['loft_left'], 90)
        self.assertEqual(w.expected['cottage_shut']['loft_right'], 0)
        self.assertEqual(w.expected['cottage_down']['z'], 22)

    def test_cross_the_house_before_comparing_views(self):
        w = cottage_walk()
        journey, comparisons = w.text().split('shot supper', 1)
        self.assertNotIn('fixture ', journey)
        self.assertNotIn('survey ', w.text())
        stops = ['shot entry', 'shot patio', 'shot wardrobe', 'shot shutter',
                 'shot closed', 'record down', 'shot outside_closed']
        positions = [journey.index(stop) for stop in stops]
        self.assertEqual(positions, sorted(positions))
        self.assertIn('fixture ', comparisons)
        for name in ('room', 'rear', 'bedroom', 'gable', 'ridge', 'herbs', 'loft',
                     'desk', 'boots', 'sword', 'quilt', 'flue', 'ceiling', 'window'):
            for time, hour in (('day', 12), ('dusk', 19)):
                key = time + '_' + name
                self.assertIn('shot ' + key, comparisons)
                self.assertEqual(w.expected[key]['preview'], hour)
        states = samples(w)
        w.validate(states, {'checks': []})
        for name, field, value in (
                ('patio', 'inside', True), ('wardrobe', 'y', -3740), ('wardrobe', 'blocked', 1),
                ('shutter', 'z', 22), ('closed', 'loft_right', 90), ('down', 'climbing', True),
                ('outside_closed', 'loft_left', 90), ('supper', 'at_supper', False),
                ('day_desk', 'hud', True), ('dusk_gable', 'preview', 12)):
            with self.subTest(name=name, field=field):
                changed = {**states, name: {**states[name], field: value}}
                with self.assertRaises(AssertionError):
                    w.validate(changed, {'checks': []})
