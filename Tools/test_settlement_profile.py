"""Synthetic data only. These tests exercise the analyzer, never game performance."""
import json
import unittest

import settlement_profile as profile


def sample():
    runs = []
    matrix = profile.cases()
    for pair in range(1, 4):
        for order, count, detail in matrix[pair:] + matrix[:pair]:
            start = len(runs) * 100
            phases = []
            last = 500
            targets = ((60,), (-60,), (60, -320), (500,)) * 2
            for i, name in enumerate(("out", "entry", "reverse", "return",
                                      "warm-out", "warm-entry", "warm-reverse", "warm-return")):
                stops = []
                for target in targets[i]:
                    stops.append(dict(x=-14900+target, y=-650, z=-560, distance=abs(target-last),
                                      heading=180 if target < last else 0, pitch=-10, hud=False))
                    last = target
                intervals = (list(range(1, 101)) if i == 1 else
                             [15 + pair + count] * 100 if i == 0 else [28] * 100)
                phases.append(dict(name=name, frames=100, ms=intervals, elapsed_ms=sum(intervals),
                                   latency_ms=[0, 3] if len(stops) == 2 else [1], rss_bytes=500 + i,
                                   stops=stops, crossings=(0, 1, 3, 4, 4, 5, 7, 8)[i] if count else 0,
                                   components=100 + detail + i%4, fixture_components=detail,
                                   instances=5 if count else 3, reached=True))
            runs.append(dict(run_id=str(start), pair=pair, build="trial", package="a" * 64,
                             hardware="fixture", seed=7, width=1280, height=720, camera="road",
                             clock=16.5, mode="realtime", screenshots=0, start=start,
                             finish=start+99, order=order, count=count, detail=detail,
                             definitions=count+1, objects=count+3+int(count > 0), visible=2 if count else 1,
                             history="two" if count else "one", phases=phases))
    return runs


class TestProfile(unittest.TestCase):
    def test_rotated_complete_blocks(self):
        self.assertEqual(len(profile.cases()), 8)
        runs = sample()
        report = profile.summarize(runs)
        json.dumps(report, allow_nan=False)
        self.assertEqual(report["pairs"], 3)
        home = report["cases"]["home-first/1/1"]
        self.assertEqual(report["cases"]["host/0/1"]["instances"], 3)
        self.assertEqual(report["cases"]["neighbor-first/100/1"]["objects"], 104)
        self.assertEqual(report["cases"]["neighbor-first/100/1"]["instances"], 5)
        self.assertEqual(home["entry"]["p95_ms"], [95, 95, 95])
        self.assertEqual(home["entry"]["p99_ms"], [99, 99, 99])
        self.assertEqual(home["entry"]["over_50"], [50, 50, 50])
        self.assertEqual(report["warm_minus_fresh"]["home-first/1/1"]["entry"]["p95_ms"],
                         [-67, -67, -67, 0, True])
        self.assertEqual(home["fresh"]["frames"], [400, 400, 400])
        self.assertEqual(home["fresh"]["latency_ms"], [1, 1, 1])
        self.assertEqual(home["warm"]["rss_bytes"], [507, 507, 507])
        self.assertEqual(home["warm-return"]["ambient_components"], [103, 103, 103])
        self.assertEqual(report["comparisons"]["home-first/10/1 - home-first/1/1"]
                         ["out"]["p95_ms"], [9, 9, 9, 2, True])
        self.assertEqual(report["comparisons"]["neighbor-first/1/1 - home-first/1/1"]
                         ["out"]["p95_ms"], [0, 0, 0, 2, False])

    def test_compare_within_each_pair_before_taking_median(self):
        runs = sample()
        for run in runs:
            if run["order"] == "home-first" and run["detail"] == 1 and run["count"] == 10:
                run["phases"][0]["ms"] = [[25, 26, 20][run["pair"]-1]] * 100
                run["phases"][0]["elapsed_ms"] = sum(run["phases"][0]["ms"])
        report = profile.summarize(runs)
        self.assertEqual(report["comparisons"]["home-first/10/1 - home-first/1/1"]
                         ["out"]["p95_ms"], [8, 1, 8, 6, True])

    def test_incomplete_or_duplicate(self):
        runs = sample()
        for bad in (None, [], runs[:16], runs[:-1], runs + runs, runs[1:] + runs[:1]):
            with self.assertRaises(ValueError):
                profile.summarize(bad)
        runs[0].update(order=runs[1]["order"], count=runs[1]["count"])
        with self.assertRaises(ValueError):
            profile.summarize(runs)

    def test_consistent_corruption(self):
        for key, value in (("clock", 24), ("package", "a"), ("clock", float("nan")),
                           ("history", "identical"), ("seed", 2**32)):
            with self.subTest(key=key), self.assertRaises(ValueError):
                runs = sample()
                for run in runs:
                    run[key] = value
                profile.summarize(runs)
        runs = sample()
        for run in runs:
            run["objects"] += 1
            for phase in run["phases"]:
                phase["instances"] += 1
        with self.assertRaises(ValueError):
            profile.summarize(runs)

    def test_run_corruption(self):
        for key, bad in dict(pair=True, run_id="100", package="z"*64, build="", hardware="other",
                             seed=False, width=0, height=1, camera=None, clock=15, mode="scripted",
                             screenshots=1, finish=1, start=-1, order=[], detail=False,
                             count=1.0, definitions=1, objects=6, visible=1, history="one",
                             phases=[]).items():
            with self.subTest(key=key), self.assertRaises(ValueError):
                runs = sample()
                runs[0][key] = bad
                profile.summarize(runs)
        runs = sample()
        runs[0]["finish"] = 101
        with self.assertRaises(ValueError):
            profile.summarize(runs)

    def test_phase_corruption(self):
        errors = dict(name=["reverse"], frames=[99, True], ms=[[x]*100 for x in
                      (0, -1, None, float("inf"), float("nan"), True)], reached=[1, False],
                      latency_ms=[[], [-1], [float("nan")]], rss_bytes=[0], components=[0],
                      fixture_components=[2, 1024], instances=[3, 6])
        for key, values in errors.items():
            for value in values:
                with self.subTest(key=key, value=value), self.assertRaises(ValueError):
                    runs = sample()
                    runs[0]["phases"][1][key] = value
                    profile.summarize(runs)

    def test_offline_route_corruption(self):
        for mutate in (
                lambda p: p.pop("stops"),
                lambda p: p["stops"].pop(),
                lambda p: p["latency_ms"].pop(),
                lambda p: p.update(crossings=1),
                lambda p: p["stops"][0].update(x=-15100),
                lambda p: p["stops"][0].update(distance=0),
                lambda p: p["stops"][1].update(hud=True),
                lambda p: p["stops"][1].update(pitch=-45),
                lambda p: p["stops"][1].update(heading=0)):
            runs = sample()
            mutate(runs[0]["phases"][2])
            with self.assertRaises(ValueError):
                profile.summarize(runs)

    def test_intervals_bounds_and_unmarked_leaks(self):
        for mutate in (
                lambda p: p.update(ms=[10, 15, 20], frames=3, elapsed_ms=45),
                lambda p: p.update(ms=p["ms"][1:], frames=p["frames"]-1),
                lambda p: p.update(elapsed_ms=p["elapsed_ms"]+1),
                lambda p: p.update(latency_ms=[p["elapsed_ms"]+1]),
                lambda p: p.update(components=p["components"]+1)):
            runs = sample()
            mutate(runs[0]["phases"][7])
            with self.assertRaises(ValueError):
                profile.summarize(runs)
        runs = sample()
        for run in runs:
            if run["pair"] == 2:
                for phase in run["phases"]:
                    phase["components"] += 1
        with self.assertRaises(ValueError):
            profile.summarize(runs)

    def test_consistent_duplication_and_missing_detail(self):
        for key, value in (("instances", 6), ("fixture_components", 1), ("objects", 2)):
            with self.subTest(key=key), self.assertRaises(ValueError):
                runs = sample()
                for run in runs:
                    if run["count"]:
                        for phase in run["phases"]:
                            (run if key == "objects" else phase)[key] = value
                profile.summarize(runs)
