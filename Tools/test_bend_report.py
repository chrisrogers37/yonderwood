"""Synthetic traces only. These checks never launch the renderer."""
import json
import unittest

from bend_report import compare
from test_bend_route import state


def candidate(order="home-first"):
    data = state(order)
    trial = data["settlement"]
    legs = []
    for i, phase in enumerate(trial["phases"]):
        home = i % 2 == 1
        legs.append(dict(name=phase["name"], home=4 if home else 0, neighbor=0 if home else 4,
                         vertices=401 if home else 503, pool=8, voices=2, playing=0, plays=0,
                         home_rings=0, neighbor_rings=0, raised=False, pails=1, full=True,
                         pail=trial["pail"], rest=trial["rest"], stale=0, duplicates=0, gaps=0,
                         place="fixture.home" if home else "fixture.neighbor"))
    trial["bend"] = dict(legs=legs, operations=324, overruns=1, max_ms=2.3,
                         stale=0, duplicates=0, gaps=0)
    return data


class ReportTests(unittest.TestCase):
    def test_ranks_hitches_latency_and_budget(self):
        after = candidate()
        phases = after["settlement"]["phases"]
        phases[0]["ms"][:] = [20] * 300
        phases[1]["ms"][:] = [21] * 300
        phases[2]["ms"][:3] = [50, 51, 52]
        phases[39]["ms"][-1] = 53
        phases[39]["latency_ms"] = [7]
        for phase in phases:
            phase["elapsed_ms"] = sum(phase["ms"])
        report = compare(state(), after)
        json.dumps(report, allow_nan=False)
        self.assertEqual(report["after"]["hitches"], [
            dict(leg="out-02", index=1, ms=51), dict(leg="out-02", index=2, ms=52),
            dict(leg="back-20", index=299, ms=53)])
        self.assertEqual(report["after"]["detail"]["overruns"], 1)
        self.assertEqual(report["after"]["all"]["frames"], 12000)
        self.assertEqual(report["delta"]["all"]["p95_ms"], 10)
        self.assertEqual(report["delta"]["all"]["p99_ms"], 11)
        self.assertEqual(report["delta"]["warm"]["over_50"], 3)
        self.assertEqual(report["delta"]["all"]["latency_p99_ms"], 6)

    def test_endpoints_separated_by_direction_and_first_trip(self):
        after = candidate("neighbor-first")
        for i, phase in enumerate(after["settlement"]["phases"]):
            phase["components"] += i % 2
            phase["rss_bytes"] += (100 if i % 2 else 0) + i // 2
        report = compare(state("neighbor-first"), after)
        home = report["delta"]["home"]
        self.assertEqual(home["cold_rss_bytes"], 100)
        self.assertEqual(home["warm_range_bytes"], 18)
        self.assertEqual(home["warm_growth_bytes"], 18)
        self.assertEqual(home["warm_components"], 1)
        self.assertEqual(report["delta"]["neighbor"]["warm_components"], 0)
        self.assertEqual(report["after"]["detail"]["vertices"], {"neighbor": 503, "home": 401})

    def test_route_and_mode(self):
        for before, after in [(candidate(), candidate()), (state(), state()),
                              (state(), candidate("neighbor-first"))]:
            with self.assertRaises(AssertionError):
                compare(before, after)
        for field, bad in [("saved", True), ("realtime", False), ("components", 10)]:
            before = state()
            before["settlement"][field] = bad
            with self.assertRaises(AssertionError):
                compare(before, candidate())

    def test_mismatched_histories_and_lengths(self):
        for field in ["phases", "legs", "areas"]:
            after = candidate()
            trial = after["settlement"]
            if field == "phases":
                trial["phases"].pop()
            elif field == "legs":
                trial["bend"]["legs"].append(trial["bend"]["legs"][-1])
            else:
                trial["areas"]["fixture.home"]["rings"] += 1
            with self.assertRaises(AssertionError):
                compare(state(), after)

    def test_corruption(self):
        for where, fields in [
            ("phase", dict(ms=[], elapsed_ms=2999, frames=True, rss_bytes=0, components=221,
                           fixture_components=20, latency_ms=[5000], reached=False)),
            ("bend", dict(legs=[], stale=1, gaps=1, duplicates=1, operations=323,
                          overruns=-1, max_ms=float("nan"))),
            ("leg", dict(name="bad", home=4, neighbor=0, vertices=1, pool=9, voices=1,
                         playing=1, plays=True, home_rings=2, neighbor_rings=1, raised=1,
                         pails=0, full=False, pail="", rest="", place="fixture.home",
                         stale=1, gaps=1, duplicates=1)),
        ]:
            for field, bad in fields.items():
                with self.subTest(where=where, field=field):
                    after = candidate()
                    trial = after["settlement"]
                    bend = trial["bend"]
                    target = dict(phase=trial["phases"][18], bend=bend, leg=bend["legs"][18])
                    target[where][field] = bad
                    with self.assertRaises(AssertionError):
                        compare(state(), after)

    def test_invalid_control_intervals(self):
        for value in [0, -1, True, float("inf"), float("nan")]:
            before = state()
            before["settlement"]["phases"][33]["ms"][5] = value
            with self.assertRaises(AssertionError):
                compare(before, candidate())
