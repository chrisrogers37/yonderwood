"""Synthetic traces from the streaming route fixture, never engine measurements."""
import json
from pathlib import Path
import tempfile
import unittest

from climate_crossing_profile import CASES, compare, measured
from test_bend_report import candidate
from bend_route import profile_script


def runs():
    before = candidate()
    before["build"] = "synthetic-before"
    samples = [before]
    for order, extra in [(o, n) for o in ("first", "last") for n in (1, 10, 100)]:
        data = candidate()
        trial = data["settlement"]
        legs = [dict(name=p["name"], region="weather.home" if i % 2 else "weather.neighbor",
                     effects=3, voices=0 if i % 2 else 1, playing=0 if i % 2 else 1)
                for i, p in enumerate(trial["phases"])]
        trial["climate"] = dict(extra=extra, revision="rain-test", samples=2, presentations=1,
                                peak_samples=2, peak_presentations=1, peak_voices=1,
                                order=order, reads=12000, duplicates=0, legs=legs)
        samples.append(data)
    return samples


class ScaleTests(unittest.TestCase):
    def test_paired_origins(self):
        paths = []
        with tempfile.TemporaryDirectory() as tmp:
            for index, state in enumerate(runs()):
                path = Path(tmp) / str(index) / "measurement.json"
                paths.append(path)
                path.parent.mkdir()
                path.write_text(json.dumps(state))
                mode = "streaming" if not index else "streaming-%d-%s" % CASES[index-1]
                origin = dict(build=state["build"], mode=mode, revision="source",
                              order=state["settlement"]["order"], hardware="test",
                              package=("a" if index else "b") * 64, driver="bend_route.py")
                case = CASES[index - 1] if index else None
                script = profile_script(origin["order"], True, case, matched=True)
                walk = path.parent / "walk.txt"
                walk.write_text(script.strip() + "\nwait 0.2\nexit\n")
                pin = path.parent / "origin.json"
                pin.write_text(json.dumps(origin))
            self.assertEqual(len(measured(paths)["origins"]), 7)
            real = walk.read_text()
            walk.write_text(real.replace(" 16\n", " 10\n"))
            with self.assertRaises(AssertionError):
                measured(paths)
            walk.write_text(real)
            for key, wrong in (("mode", "streaming"), ("hardware", "elsewhere"),
                               ("revision", "unpinned"), ("package", "b"*64),
                               ("order", "wrong"), ("build", "old"), ("driver", "unknown")):
                with self.subTest(field=key), self.assertRaises(AssertionError):
                    pin.write_text(json.dumps({**origin, key:wrong}))
                    measured(paths)

    def test_nearest_rank_hitches_and_memory(self):
        samples = runs()
        phases = samples[-1]["settlement"]["phases"]
        for i, phase in enumerate(phases):
            phase["rss_bytes"] += 3 * (i // 2) if i % 2 else -i // 2
        phases[0]["ms"][:] = [30] * 300
        phases[1]["ms"][:] = [15] * 300
        phases[2]["ms"][:3] = [50, 51, 52]
        phases[-1]["ms"][-1] = 53
        for phase in phases:
            phase["elapsed_ms"] = sum(phase["ms"])
        report = compare(*samples)
        json.dumps(report, allow_nan=False)
        large = report["runs"]["100-last"]
        self.assertEqual(large["hitches"], [dict(leg="out-02", index=1, ms=51),
                                             dict(leg="out-02", index=2, ms=52),
                                             dict(leg="back-20", index=299, ms=53)])
        self.assertEqual(large["all"]["p95_ms"], 15)
        self.assertEqual(large["all"]["p99_ms"], 30)
        self.assertEqual(large["home"]["warm_growth_bytes"], 54)
        self.assertEqual(large["home"]["slope_bytes_per_trip"], 3)
        self.assertEqual(large["neighbor"]["slope_bytes_per_trip"], -1)
        self.assertEqual(report["vs_one"]["100-last"]["all"]["p99_ms"], 20)
        self.assertEqual(report["vs_before"]["100-last"]["home"]["warm_growth_bytes"], 54)
        self.assertEqual(large["climate"]["weather.neighbor"], dict(effects=3, voices=1))

    def test_fast_outbound_leg_is_not_hidden_by_slow_return(self):
        samples = runs()
        out, back = samples[-1]["settlement"]["phases"][2:4]
        for phase, interval in ((out, 4), (back, 16)):
            phase["ms"][:] = [interval] * phase["frames"]
            phase["elapsed_ms"] = sum(phase["ms"])
        with self.assertRaisesRegex(AssertionError, "100-last out-02: exceeded 120 Hz"):
            compare(*samples)

    def test_order_pairs_and_read_counts(self):
        samples = runs()
        samples[4]["settlement"]["climate"]["reads"] = 24000
        first = samples[4]["settlement"]["phases"][0]
        first["ms"][0] = 90
        first["elapsed_ms"] = sum(first["ms"])
        report = compare(*samples)
        self.assertEqual(report["runs"]["1-last"]["reads_per_frame"], 2)
        self.assertEqual(report["vs_first"]["1-last"]["all"]["over_50"], 1)
        self.assertEqual(report["vs_one"]["10-last"]["all"]["over_50"], -1)
        self.assertEqual(report["vs_one"]["10-first"]["all"]["over_50"], 0)
        with self.assertRaises(AssertionError):
            compare(*samples[:-1])
        for i in (1, 2, 3):
            with self.subTest(index=i), self.assertRaises(AssertionError):
                swapped = samples.copy()
                swapped[i], swapped[i+3] = swapped[i+3], swapped[i]
                compare(*swapped)

    def test_dry_home_and_hot_reads(self):
        samples = runs()
        trace = samples[-1]["settlement"]["climate"]
        for bad in (True, 11999, 12000.0):
            trace["reads"] = bad
            with self.subTest(reads=bad), self.assertRaises(AssertionError):
                compare(*samples)
        for state in samples[1:]:
            climate = state["settlement"]["climate"]
            climate["reads"] = 12000
            for leg in climate["legs"][1::2]:
                leg["voices"] = 1
        with self.assertRaises(AssertionError):
            compare(*samples)

    def test_stopped_bed_is_not_playback(self):
        samples = runs()
        samples[-1]["settlement"]["climate"]["legs"][0]["playing"] = 0
        with self.assertRaises(AssertionError):
            compare(*samples)

    def test_invalid_climate_trace(self):
        for field, bad in dict(extra=True, revision="", samples=1, presentations=True,
                               peak_samples=3, peak_presentations=2, peak_voices=3,
                               duplicates=1, legs=[]).items():
            with self.subTest(field=field), self.assertRaises(AssertionError):
                samples = runs()
                samples[1]["settlement"]["climate"][field] = bad
                compare(*samples)

    def test_invalid_or_growing_endpoints(self):
        for field, bad in dict(name="back-20", region="weather.home", effects=4, voices=True).items():
            with self.subTest(field=field), self.assertRaises(AssertionError):
                samples = runs()
                samples[2]["settlement"]["climate"]["legs"][38][field] = bad
                compare(*samples)

    def test_unmatched_packages_or_scaling(self):
        for change in ("order", "capture", "build", "baseline", "revision", "extra",
                       "voices", "effects", "silent", "components", "mesh", "peak"):
            with self.subTest(change=change), self.assertRaises(AssertionError):
                samples = runs()
                trial = samples[-1]["settlement"]
                trace = trial["climate"]
                if change == "order":
                    trial["order"] = "neighbor-first"
                elif change == "capture":
                    trial["screenshots"] = 1
                elif change == "build":
                    samples[-1]["build"] = "other"
                elif change == "baseline":
                    samples[0] = samples[1]
                elif change == "revision":
                    trace["revision"] = "other"
                elif change == "extra":
                    samples[2], samples[3] = samples[3], samples[2]
                elif change == "peak":
                    trace["peak_voices"] = 2
                elif change == "components":
                    for phase in trial["phases"]:
                        phase["components"] += 1
                elif change == "mesh":
                    for leg in trial["bend"]["legs"]:
                        leg["vertices"] += 1
                else:
                    for leg in trace["legs"][::2]:
                        leg.update({"voices": dict(voices=2), "effects": dict(effects=4),
                                    "silent": dict(voices=0)}[change])
                compare(*samples)

    def test_incomplete_or_corrupt_walk(self):
        for change in ("return", "invalid", "rss", "bell", "teleport"):
            with self.subTest(change=change), self.assertRaises(AssertionError):
                samples = runs()
                trial = samples[0]["settlement"]
                if change == "return":
                    trial["phases"].pop()
                elif change == "invalid":
                    trial["phases"][3]["ms"][17] = float("nan")
                elif change == "rss":
                    trial["phases"][2]["rss_bytes"] = 0
                elif change == "bell":
                    trial["bend"]["legs"][2]["plays"] = 2
                else:
                    trial["phases"][-1]["stops"][0]["distance"] = 0
                compare(*samples)
