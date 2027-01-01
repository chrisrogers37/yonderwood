"""Keep the authored grove footprint, eligibility order and shared wind contract."""
from pathlib import Path
import re
import unittest

from canopy_walk import ANCHORS, TRAILS
from test_canopy_walk import segment_distance, bank


SOURCE = Path(__file__).resolve().parents[1] / 'Game/Yonderwood/Source/Yonderwood'


class CanopyBindings(unittest.TestCase):
    def test_threshold(self):
        source = (SOURCE / 'Grove.cpp').read_text()
        edge = source.split('const EdgeTree Threshold[]=', 1)[1].split('};', 1)[0]
        rows = re.findall(r'\{"([a-z0-9-]+)",\{(-?\d+),(-?\d+)\},(true|false)\}', edge)
        self.assertEqual(len({name for name, *_ in rows}), 12)
        sites = [(int(x), int(y)) for _, x, y, _ in rows]
        self.assertEqual(sites, [
            (-2160, -4230), (-2270, -4765), (-2300, -5410), (-2460, -6000),
            (-1980, -6630), (-1210, -4540), (-920, -4790), (-580, -4830),
            (-230, -5020), (-110, -5450), (65, -5880), (280, -5530)])
        self.assertEqual([p for p, row in zip(sites, rows) if row[-1] == 'true'],
                         [p for p in sites if p[0] < -2000 or p[0] > 0])
        trail = TRAILS['cut']
        skip = [p for p in sites if min(segment_distance(p, a, b)
                                       for a, b in zip(trail, trail[1:])) < 165]
        self.assertEqual(skip, [(-1980, -6630)])
        self.assertEqual(('farm.threshold.' + rows[1][0], sites[1]), ANCHORS['pine'])
        self.assertIn('Map.Block({-3460,-5380},120,120)', source)
        self.assertIn('Map.Path(P)<165||!Map.CanStand(P,42)', source)

    def test_both_banks(self):
        source = (SOURCE / 'Riverside.cpp').read_text()
        rows = re.findall(r'Tree\("([a-z0-9-]+)",(-?\d+),(-?\d+),(\d+)\)', source)
        self.assertEqual(len({name for name, *_ in rows}), 12)
        self.assertEqual([tuple(map(int, numbers)) for _, *numbers in rows], [
            (-15820, 106, 730), (-15960, -121, 860), (-15300, -272, 550),
            (-14545, 257, 620), (-14335, -167, 690), (-14117, -303, 420),
            (-13271, -142, 535), (-13041, -214, 805), (-13234, 217, 566),
            (-11975, 139, 718), (-11725, -114, 647), (-12064, -258, 490)])
        name, x, inland, _ = rows[3]
        self.assertEqual('glenoran.oran.' + name, ANCHORS['willow'][0])
        self.assertAlmostEqual(bank(int(x))-int(inland), ANCHORS['willow'][1][1])
        self.assertIn('Map.Block(P,.13*Height,.16*Height)', source)

    def test_single_wind_driver(self):
        source = (SOURCE / 'LivingCanopy.cpp').read_text()
        self.assertNotIn('Day.Time', source)
        self.assertNotIn('SetVectorParameterValue', source)
        self.assertIn('CanopyDetail.Bind(Land,Wind)', (SOURCE / 'Grove.cpp').read_text())
        self.assertIn('CanopyDetail.Update(Position)', (SOURCE / 'Landscape.cpp').read_text())
        self.assertIn('CanopyDetail.Record(*State)', (SOURCE / 'Rehearsal.cpp').read_text())


if __name__ == '__main__':
    unittest.main()
