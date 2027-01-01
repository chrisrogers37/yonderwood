"""Host data and source contracts. The playable walk checks actual scene blockers."""
import hashlib
import json
import math
import re
import unittest
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1] / "Game/Yonderwood"
TUNING = PROJECT / "Content/Tuning"
SOURCE = PROJECT / "Source/Yonderwood"
VALLEY = (SOURCE / "Valley.cpp").read_text()
GROVE = (SOURCE / "Grove.cpp").read_text()
TRACES = json.loads((TUNING / "trails.json").read_text(), object_pairs_hook=list)
FARM = json.loads((TUNING / "farm.json").read_text())


def text_keys(source):
    return re.findall(r'TEXT\("([^"]+)"\)', source)


def ordered_traces(pairs):
    """Apply the game's fixed host manifest before comparing authoring samples."""
    manifest = text_keys(VALLEY.split("TracedTrails[]{", 1)[1].split("};", 1)[0])
    traces = dict(pairs)
    if len(traces) != len(pairs) or set(traces) != set(manifest):
        raise ValueError("unexpected, duplicate or missing host trace")
    return [(key, traces[key]) for key in manifest]


def distance(point, line):
    best = math.inf
    for (x, y), (u, v) in zip(line, line[1:]):
        dx, dy = u-x, v-y
        a, b = point[0]-x, point[1]-y
        t = max(0., min(1., (a*dx+b*dy)/max(1., dx*dx+dy*dy)))
        best = min(best, math.hypot(a-t*dx, b-t*dy))
    return best


class PlaceRoutes(unittest.TestCase):
    def test_original_samples_in_authored_pass_order(self):
        self.assertIn("for(const TCHAR* Key:TracedTrails)AddTrail(Key,MoveTemp(Traces.FindChecked(Key)))", VALLEY)
        for pairs in (TRACES, TRACES[::-1], sorted(TRACES)):
            ordered = ordered_traces(pairs)
            data = json.dumps(ordered, separators=(",", ":")).encode()
            # All 198 source points and their route order at the original farm.
            self.assertEqual(hashlib.sha256(data).hexdigest(),
                             "9b67461dcf709d309eac114d2f1bea47ae87a16b7b60ea606c229aa9399c31c0")
        self.assertEqual(re.findall(r'AddTrail\(TEXT\("([^"]+)"\)', VALLEY),
                         ["bridge", "steps", "gate", "stray", "berry",
                          "villageRoad", "pottersSpur", "millRoute", "riverLane"])

    def test_invalid_manifest(self):
        wrong_case = [(key.upper(), route) for key, route in TRACES]
        for bad in (TRACES[:-1], TRACES + [TRACES[0]], TRACES[1:] + [("missing", [])], wrong_case):
            with self.assertRaises(ValueError):
                ordered_traces(bad)

    def test_controls_and_cottage_bend(self):
        for name, route in TRACES:
            self.assertGreaterEqual(len(route), 5 if name == "toLake" else 2)
            for u, v in route:
                self.assertTrue(0 <= u <= 1536 and 0 <= v <= 1024)
            self.assertTrue(all(a != b for a, b in zip(route, route[1:])))
        self.assertEqual(re.findall(r'Route\[(\d+)\]=\{(-?\d+),(-?\d+)\}', VALLEY),
                         [("1", "-583", "-2720"), ("2", "-570", "-2420"),
                          ("3", "-543", "-2016"), ("4", "-471", "-1580")])
        self.assertEqual(FARM["gate"], [-665, -215])
        self.assertEqual(FARM["bridge"], [-5344, -1016])

    def test_seed_and_named_clearances(self):
        self.assertEqual(FARM["seed"], 61226)
        self.assertEqual(re.findall(r"FRandomStream (\w+)\(Map.Seed\+(\d+)\)", GROVE),
                         [("G", "3"), ("Fringe", "676"), ("South", "85"), ("Hills", "611"),
                          ("Copse", "851"), ("Shelter", "852"), ("LaneSeed", "338"),
                          ("MillSeed", "419"), ("Yard", "72")])
        self.assertNotIn("Trails.Pop", GROVE)
        for name, key in (("Road", "villageRoad"), ("Spur", "pottersSpur"),
                          ("MillRoute", "millRoute"), ("RiverLane", "riverLane")):
            self.assertIn(f'{name}=Map.Trail(TEXT("{key}"))', GROVE)
        mask = VALLEY.split("Valley::MeadowTrails()const", 1)[1].split("return Mask;", 1)[0]
        self.assertIn("Layout.Trails=Map.MeadowTrails()", GROVE)
        self.assertIn("for(const TCHAR* Key:TracedTrails)Mask.Add(Trail(Key))", mask)
        self.assertEqual(text_keys(mask), ["bridge", "steps", "gate", "stray", "berry", "villageRoad"])
        self.assertIn('Mask.Add({Trail(TEXT("villageRoad"))[0],Point(-9300,-342)})', mask)
        village = VALLEY.split("VillageRoad{", 1)[1].split("};", 1)[0]
        road = [tuple(map(int, p)) for p in re.findall(r"\{(-?\d+),(-?\d+)\}", village)]
        self.assertEqual(road[0], (-7300, -610))
        historic = [road[0], (-9300, -342)]
        # A probe on the newer road must stay outside the old 445 cm mask.
        self.assertEqual(distance((-10460, 60), road), 0)
        self.assertGreater(distance((-10460, 60), historic), 445)
        self.assertEqual(distance((-9300, -342), historic), 0)
        self.assertIn("Layout.Path(P)<445", GROVE)
        self.assertIn("Valley::TrailDistance(P,Road)<315", GROVE)
        self.assertIn("Valley::TrailDistance(P,MillRoute)<110", GROVE)
        self.assertIn("Valley::TrailDistance(P,RiverLane)<430", GROVE)


if __name__ == "__main__":
    unittest.main()
