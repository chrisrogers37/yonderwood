"""No game launch. Use synthetic observations to exercise recorder admission."""
import unittest
from copy import deepcopy

from run_settlement_profile import observe, schedule
from settlement_profile import summarize
from settlement_walk import LEGS, point
from test_settlement_history import walk


def state(config):
    order, count, detail = config
    sample = walk()["start"]
    sample.update(build="fixture", resolution="1280x720", pace=328, seed=61226, clock=16.7)
    t = sample["settlement"]
    if not count:
        del t["areas"]["fixture.neighbor"]
    t.update(count=count, detail=detail, order=order, definitions=count+1,
             objects=count+4 if count else 3, crossings=8 if count else 0,
             realtime=True, screenshots=0, initial_hour=16.7, phases=[])
    x = 500
    for i, (name, targets) in enumerate(LEGS*2):
        stops = []
        for target in targets:
            a, b = point(target)
            stops.append(dict(x=a, y=b, z=-560, distance=abs(target-x),
                              heading=-180 if target < x else 0, pitch=-10, hud=False))
            x = target
        frames = 2 + int(sum(s["distance"] for s in stops) / (328*.016))
        t["phases"].append(dict(name=("warm-" if i >= 4 else "")+name, stops=stops,
                                crossings=[0, 1, 3, 4, 4, 5, 7, 8][i] if count else 0,
                                reached=True, latency_ms=[.04]*len(stops), frames=frames,
                                elapsed_ms=frames*16, ms=[16]*frames, rss_bytes=1200000, components=110+detail,
                                fixture_components=6+detail, instances=5 if count else 3))
    return sample


class MeasurementTests(unittest.TestCase):
    def test_full_matrix(self):
        launches = []
        for i, (pair, config) in enumerate(schedule()):
            result = observe(state(config), config)
            launches.append(dict(result, pair=pair, run_id=str(i), start=i*20,
                                 finish=i*20+19, package="0"*64, hardware="synthetic"))
        self.assertEqual(len(launches), 24)
        self.assertEqual(summarize(launches)["pairs"], 3)

    def test_exclude_bad_routes(self):
        config = ("neighbor-first", 10, 1)
        reference = state(config)
        for path, field, value in [
                ([], "resolution", "720x480"), ([], "clock", 16.9),
                ([], "pace", 452), ([], "blocked", 1), ([], "seed", 9),
                (["settlement"], "copies", 2), (["settlement"], "full", False),
                (["settlement"], "screenshots", 1), (["settlement"], "realtime", False),
                (["settlement"], "second", 60121), (["settlement"], "place", "fixture.neighbor"),
                (["settlement", "areas", "fixture.home"], "dawns", 1),
                (["settlement", "phases", 2], "latency_ms", [1]),
                (["settlement", "phases", 7], "elapsed_ms", 5),
                (["settlement", "phases", 5], "latency_ms", [2000]),
                (["settlement", "phases", 7], "crossings", 6),
                (["settlement", "phases", 1, "stops", 0], "distance", 0),
                (["settlement", "phases", 5, "stops", 0], "heading", 0),
                (["settlement", "phases", 2, "stops", 1], "pitch", -5),
                (["settlement", "phases", 4, "stops", 0], "hud", True),
                (["settlement", "phases", 5, "stops", 0], "x", -14840)]:
            sample = deepcopy(reference)
            parent = sample
            for key in path:
                parent = parent[key]
            parent[field] = value
            with self.subTest(field=field), self.assertRaises(AssertionError):
                observe(sample, config)
