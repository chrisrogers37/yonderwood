"""Preflight the authored walk without starting a game."""

from math import dist, hypot, sin
import unittest

from canopy_walk import (ANCHORS, BANK_ARC, EXPECTED_SITES, OAK, OAK_ROAD, PERMANENT,
                         PINE, PINE_ROAD, RIVER_LANE,
                         WILLOW, WILLOW_ROAD, canopy_walk, detail_band)
from test_homestead import samples


def segment_distance(p, a, b):
    dx, dy = b[0]-a[0], b[1]-a[1]
    t = ((p[0]-a[0])*dx + (p[1]-a[1])*dy) / (dx*dx + dy*dy)
    t = max(0, min(1, t))
    return dist(p, (a[0]+t*dx, a[1]+t*dy))


def bank(x):
    d = x + 13850
    return 3750 + 118*sin(.0023*d) - 65*sin(.0043*d)


class CanopyTests(unittest.TestCase):
    def setUp(self):
        self.walk = canopy_walk()

    def test_both_lights_and_return(self):
        for light, hour in [('noon', 12), ('dusk', 19)]:
            for site in ('oak', 'pine', 'willow'):
                prefix = f'{light}_{site}_'
                for name in ('stand', 'stand_side', 'crouch', 'crouch_side', 'level',
                             'lane', 'near', 'fade', 'far', 'distant', 'return'):
                    self.assertIn('shot ' + prefix + name, self.walk.steps)
                    self.assertEqual(self.walk.expected[prefix + name]['preview'], hour)
                for a, b in [('stand', 'return'), ('near', 'back_near'), ('fade', 'back_fade')]:
                    self.assertEqual(self.walk.expected[prefix+a], self.walk.expected[prefix+b])
                    self.assertEqual(self.walk.yaws[prefix+a], self.walk.yaws[prefix+b])
            for direction in ('porch', 'village'):
                self.assertIn(f'shot {light}_screen_{direction}', self.walk.steps)

    def test_cross_fade_band(self):
        for trunk, road in [(OAK, OAK_ROAD), (PINE, PINE_ROAD), (WILLOW, WILLOW_ROAD)]:
            radii = [dist(trunk, point) for _, point in road]
            self.assertEqual(radii, sorted(radii))
            self.assertLess(dist(trunk, dict(road)['near']), 640)
            self.assertGreater(dist(trunk, dict(road)['far']), 1460)
            self.assertGreaterEqual(sum(660 < r < 1440 for r in radii), 2)

    def test_routes_avoid_trunks(self):
        starts = 0
        for command in self.walk.steps:
            op, *args = command.split()
            if op == 'fixture':
                starts += 1
                point = tuple(map(float, args))
            elif op == 'go':
                dest = tuple(map(float, args[:2]))
                # Circumscribe rectangular blockers and add the player's
                # 26 cm radius plus the controller's 10 cm stop tolerance.
                for tree, radius in [(OAK, 85), (PINE, 39), ((-2300, -5410), 39),
                                     ((-2160, -4230), 39), (WILLOW, 64)]:
                    self.assertGreater(segment_distance(tree, point, dest), radius + 36)
                point = dest
        self.assertEqual(starts, 10)

    def test_willow_on_walkable_side(self):
        self.assertEqual(round(bank(WILLOW[0]) - 257), WILLOW[1])
        route = BANK_ARC + [p for _, p in WILLOW_ROAD]
        for a, b in zip(route, route[1:]):
            for step in range(101):
                x, y = (u+(v-u)*step/100 for u, v in zip(a, b))
                t = max(0, min(1, (y-2600)/880))
                width = 310 + 310*t*t*(3-2*t)
                lane = min(segment_distance((x, y), p, q)
                           for p, q in zip(RIVER_LANE, RIVER_LANE[1:]))
                self.assertLess(lane + 15, width)
                self.assertLess(y + 15, bank(x))
                for sx, inland, r in [(-14183, 164, 91), (-14251, 78, 43)]:
                    sy = bank(sx)-inland
                    self.assertGreater(hypot(max(0, abs(x-sx)-r),
                                             max(0, abs(y-sy)-.73*r)), 36)

    def sample_views(self, *, candidate=True):
        states = samples(self.walk)
        for name, row in states.items():
            row.update(heading=self.walk.yaws[name]+360, z=-500, view_height=row['stance']-500)
            if candidate:
                sites = {}
                for site, (x, y, height) in EXPECTED_SITES.items():
                    radius = dist((row['x'], row['y']), (x, y))
                    t = min(1, max(0, (1450-radius)/800))
                    level = round(24*t*t*(3-2*t))
                    sites[site] = dict(x=x, y=y, z=-400, height=height,
                                       level=level, vertices=70 if level else 0)
                live = sum(d['level'] > 0 for d in sites.values())
                row.update(canopy_sites=sites, canopy_vertices=live*70, canopy_tips=live,
                           canopy_triangles=live*60, canopy_owner_bytes=1024,
                           **dict.fromkeys(PERMANENT, 100))
        return states

    def test_baseline_skips_only_telemetry(self):
        baseline = canopy_walk(baseline=True)
        self.assertEqual(baseline.text(), self.walk.text())
        states = self.sample_views(candidate=False)
        baseline.validate(states, {'checks': []})
        with self.assertRaisesRegex(AssertionError, 'missing canopy_sites'):
            self.walk.validate(states, {'checks': []})
        states['noon_oak_stand']['heading'] += 1
        with self.assertRaisesRegex(AssertionError, 'heading'):
            baseline.validate(states, {'checks': []})

    def test_reject_stale_or_missing_sections(self):
        self.assertEqual(detail_band(650), (24, 24))
        self.assertEqual(detail_band(1050), (12, 12))
        self.assertEqual(detail_band(1450), (0, 0))
        self.assertEqual(detail_band(1040), (12, 13))
        oak = ANCHORS['oak'][0]
        for view, field, value in [('stand', 'x', -3465), ('stand', 'z', -300),
                                   ('fade', 'level', 24), ('far', 'level', 1),
                                   ('far', 'vertices', 70), ('return', 'vertices', 0),
                                   ('return', 'vertices', 77)]:
            states = self.sample_views()
            states['dusk_oak_' + view]['canopy_sites'][oak][field] = value
            with self.subTest(view=view, field=field, value=value), self.assertRaises(AssertionError):
                self.walk.validate(states, {'checks': []})
        states = self.sample_views()
        del states['noon_oak_stand']['canopy_sites'][oak]
        with self.assertRaisesRegex(AssertionError, 'missing sites'):
            self.walk.validate(states, {'checks': []})

    def test_reject_balanced_missing_tree_and_resized_tree(self):
        self.assertEqual(len(EXPECTED_SITES), 24)
        states = self.sample_views()
        for row in states.values():
            removed = row['canopy_sites'].pop('farm.threshold.east-1')
            vertices = removed['vertices']
            row['canopy_tips'] -= int(vertices > 0)
            row['canopy_vertices'] -= vertices
            row['canopy_triangles'] -= vertices // 7 * 6
        with self.assertRaisesRegex(AssertionError, 'missing sites.*east-1'):
            self.walk.validate(states, {'checks': []})

        states = self.sample_views()
        for row in states.values():
            row['canopy_sites']['glenoran.oran.reach-3']['height'] += 1
        with self.assertRaisesRegex(AssertionError, 'reach-3 changed height'):
            self.walk.validate(states, {'checks': []})

    def test_reject_inconsistent_totals(self):
        for field in ('canopy_tips', 'canopy_vertices', 'canopy_triangles',
                      'canopy_owner_bytes', *PERMANENT):
            states = self.sample_views()
            states['noon_oak_stand'][field] = 0
            with self.subTest(field=field), self.assertRaises(AssertionError):
                self.walk.validate(states, {'checks': []})

    def test_reject_drift(self):
        states = self.sample_views()
        self.assertGreater(states['noon_oak_far']['canopy_tips'], 0)
        self.walk.validate(states, {'checks': []})
        name = 'dusk_pine_crouch'
        for field in ('blocked', 'x', 'stance', 'preview', 'heading', 'view_height'):
            changed = dict(states[name])
            changed[field] += 20
            with self.subTest(field=field), self.assertRaises(AssertionError):
                self.walk.validate({**states, name: changed}, {'checks': []})


if __name__ == '__main__':
    unittest.main()
