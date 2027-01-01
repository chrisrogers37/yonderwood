"""Synthetic road observations only. No package, timing or rendering claims."""
import unittest

from bend_route import TRIPS, check_route, profile_script


def state(order="home-first"):
    """Build a predecessor-shaped observation independently of the driver's legs."""
    phases = []
    x = 500
    crossings = 0
    for i in range(40):
        sign = 1 if i % 2 else -1
        stops = []
        for offset in ([60, -60, 500] if i < 2 else [500]):
            target = sign*offset
            crossings += x*target < 0
            stops.append(dict(x=-14900+target, y=-650, z=-560, distance=abs(target-x),
                              heading=-180 if target < x else 360, pitch=-10, hud=False))
            x = target
        name = ("back" if i % 2 else "out") + f"-{i//2+1:02d}"
        phases.append(dict(name=name, stops=stops, crossings=crossings, reached=True,
                           latency_ms=[1.] * len(stops), frames=300, elapsed_ms=3000., ms=[10.] * 300,
                           rss_bytes=100000, components=220, fixture_components=21, instances=5))
    areas = {place: dict(rings=0, dawns=0, last="",
                         next=place+".yard.bell/dawn/111600")
             for place in ("fixture.home", "fixture.neighbor")}
    trial = dict(order=order, count=1, detail=4, definitions=2, objects=5, instances=5,
                 place="fixture.home", crossings=crossings, second=60120, full=True, copies=1,
                 pail="fixture.home.pail.0", rest="fixture.home.yard.well", areas=areas,
                 ok=True, realtime=True, screenshots=0, initial_hour=16.699999237060547,
                 saved=False, contact="", gap_cm=-1, components=21, phases=phases)
    return dict(build="synthetic", resolution="1280x720", pace=328, seed=61226,
                clock=trial["initial_hour"], blocked=0, settlement=trial)


class BendRouteTests(unittest.TestCase):
    def test_identical_input_both_orders(self):
        self.assertEqual(TRIPS, 20)
        for order in ("home-first", "neighbor-first"):
            before = profile_script(order)
            self.assertEqual(profile_script(order, True), before.replace("1 4\n", "1 4 bend\n"))
            prefix, timed = before.split("phase out-01\n")
            self.assertEqual(prefix.splitlines(), [
                "fixture -14400 -650", "down H", "wait 0.055", "up H", "wait 0.055",
                "look 180 -10", "wait 0.18", f"settlement {order} 1 4", "wait 0.5",
            ])
            self.assertNotIn("down E", before)
            expected = []
            for phase in state(order)["settlement"]["phases"]:
                expected.append("phase "+phase["name"])
                expected.extend(f"go {s['x']} -650 10" for s in phase["stops"])
            self.assertEqual(timed.splitlines(), expected[1:]+["phase end", "record measurement"])
        with self.assertRaises(ValueError):
            profile_script("host")

    def test_capture_and_replay(self):
        for order in ("home-first", "neighbor-first"):
            sample = state(order)
            sample["settlement"]["phases"][0]["stops"][0].update(x=-14953, heading=179.8)
            self.assertIs(check_route(sample, order), sample["settlement"])
            with self.assertRaises(AssertionError):
                check_route(sample, "neighbor-first" if order == "home-first" else "home-first")

    def test_corrupt_control_history_or_motion(self):
        for path, bad in [
            ("blocked", 1), ("pace", 630), ("seed", 7), ("resolution", "1920x1080"),
            ("clock", 17), ("settlement.initial_hour", float("nan")),
            ("settlement.ok", False), ("settlement.realtime", 1), ("settlement.screenshots", 1),
            ("settlement.count", True), ("settlement.detail", 1), ("settlement.definitions", 101),
            ("settlement.copies", 2), ("settlement.rest", "other"), ("settlement.full", False),
            ("settlement.crossings", 40), ("settlement.place", "fixture.neighbor"),
            ("phase.name", "back-01"), ("phase.reached", False), ("phase.stops", []),
            ("phase.latency_ms", [1]), ("phase.latency_ms", [1, -1, 0]), ("phase.crossings", 1),
            ("stop.heading", 180), ("stop.pitch", 0), ("stop.hud", True), ("stop.x", -14960),
            ("stop.distance", 560), ("stop.y", float("nan")), ("stop.z", -550),
            ("fixture.home.rings", 1), ("fixture.home.rings", True), ("fixture.neighbor.rings", 1),
            ("fixture.home.next", ""), ("fixture.home.dawns", 1),
        ]:
            with self.subTest(path=path, bad=bad):
                sample = state()
                trial = sample["settlement"]
                phase = trial["phases"][0]
                objects = {"": sample, "settlement": trial, "phase": phase,
                           "stop": phase["stops"][1], **trial["areas"]}
                obj, _, key = path.rpartition(".")
                objects[obj][key] = bad
                with self.assertRaises(AssertionError):
                    check_route(sample, "home-first")
        sample = state()
        sample["settlement"]["phases"].pop()
        with self.assertRaises(AssertionError):
            check_route(sample, "home-first")
