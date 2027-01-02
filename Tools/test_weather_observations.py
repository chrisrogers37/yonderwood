"""Regressions for comparing a packaged forecast to its world endpoint."""
from pathlib import Path
import tempfile
import unittest

import weather_observations as weather


def reading():
    # Halfway from clear to overcast at the start of period four.
    return dict(seed=61226, clock=16 + 600 / 3600,
                climate=dict(place="valley.farm", region="weather.valley",
                             revision="valley-1", profile="climate.valley"),
                forecast=dict(period=4, previous=0, current=1, next=0,
                              blend=.5, cloud=.475, precipitation=0, mist=.04, wind=.925))


class WeatherObservations(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(folder.cleanup)
        cls.sampler = Path(folder.name) / "sampler"
        weather._compile(cls.sampler)

    def check(self, state):
        weather._verify("walk", state, self.sampler)

    def test_endpoints(self):
        self.check(reading())
        settled = reading()
        settled["clock"] = 60120 / 3600
        settled["climate"]["place"] = "valley.glenoran"
        settled["forecast"].update(blend=1, cloud=.8, mist=.08, wind=1)
        self.check(settled)

    def test_packaged_walk(self):
        home = reading()
        home["clock"] = 60120 / 3600
        home["climate"].update(place="fixture.home", region="weather.home")
        home["forecast"].update(next=2, blend=1, cloud=.8, mist=.08, wind=1)
        neighbor = reading()
        neighbor["clock"] = home["clock"]
        neighbor["climate"].update(place="fixture.neighbor", region="weather.neighbor")
        neighbor["forecast"].update(current=2, blend=1, cloud=1, precipitation=.85,
                                    mist=.16, wind=1.35)
        weather.verify_forecasts({"farm": reading(), "home": home, "neighbor": neighbor})

    def test_settlement_uses_committed_second_in_same_frame(self):
        # The paused host still says 16.7 hours. Trial operations can be
        # followed by a record before the next Play tick.
        state = reading()
        state.update(clock=16.7, settlement=dict(ok=True, place="fixture.home", second=111600))
        state["climate"].update(place="fixture.home", region="weather.home")
        state["forecast"].update(period=7, previous=1, current=0, next=1,
                                 blend=1, cloud=.15, mist=0, wind=.85)
        self.check(state)
        state["settlement"]["second"] = 198000
        with self.assertRaises(ValueError):
            self.check(state)
        state["forecast"].update(period=13, previous=0, current=0, next=3)
        self.check(state)
        for key, bad in (("place", "fixture.neighbor"), ("ok", False),
                         ("second", 198000.5), ("second", True), ("second", -1)):
            with self.subTest(key=key), self.assertRaises(ValueError):
                self.check(dict(state, settlement={**state["settlement"], key: bad}))

    def test_restore_at_inner_edge(self):
        from bend_route import SEAM
        dry = (.15, 0, 0, .85)
        wet = (1, .85, .16, 1.35)
        # A quarter of the width from the wet side gives smoothstep(.75).
        w = 27 / 32
        channels = [a + w * (b - a) for a, b in zip(dry, wet)]
        state = dict(x=SEAM[0] - 130, crossing=dict(weight=w, channels=channels))
        self.assertAlmostEqual(weather._local_rain("restored", state, dry, wet), w * .85)
        for bad in (dict(weight=1, channels=channels), dict(weight=w, channels=list(wet)),
                    dict(weight=w, channels=[]), dict(weight=w, channels=[None] * 4), None):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                weather._local_rain("restored", dict(state, crossing=bad), dry, wet)

    def test_required_observations(self):
        with self.assertRaises(ValueError):
            weather.verify_forecasts({})
        for key in reading():
            state = reading()
            del state[key]
            with self.subTest(key=key), self.assertRaises(ValueError):
                self.check(state)

    def test_pins_and_identity(self):
        for key, value in (("revision", "valley-2"), ("region", "weather.home"),
                           ("profile", "climate.rain"), ("place", "fixture.home"),
                           ("place", "unmapped")):
            state = reading()
            state["climate"][key] = value
            with self.subTest(key=key, value=value), self.assertRaises(ValueError):
                self.check(state)
        with self.assertRaises(ValueError):
            self.check(dict(reading(), seed=61227))

    def test_imported_neighbor_does_not_replace_the_valley_reference(self):
        import hashlib
        import json

        raw = (Path(__file__).resolve().parents[1] / "Game/Yonderwood/Content/Tuning/climates.json").read_bytes()
        data = json.loads(raw)
        profile = next(row for row in data["profiles"] if row["id"] == "climate.rain")
        rows = [profile["events"][key] for key in ("clear", "overcast", "rain", "mist")]
        state = dict(seed=61226, clock=16.7, settlement=dict(second=60120, ok=True, place="fixture.neighbor"),
                     climate=dict(place="fixture.neighbor", region="weather.neighbor",
                                  revision=data["revision"], file_sha1=hashlib.sha1(raw).hexdigest(),
                                  profile=profile["id"], bins=[0, 0, 10000, 0],
                                  period_seconds=14400, transition_seconds=1200,
                                  conditions=[[row[key] for key in ("cloud", "precipitation", "mist", "wind")]
                                              for row in rows]),
                     forecast=dict(period=4, previous=2, current=2, next=2, blend=1,
                                   cloud=1, precipitation=.85, mist=.16, wind=1.35))
        from bend_route import SEAM
        state.update(x=SEAM[0] - 130, crossing=dict(
            weight=27/32, channels=[.96875, .7171875, .1475, 1.2953125]))
        self.assertAlmostEqual(weather._verify("rain", state, self.sampler, raw), .7171875)
        with self.assertRaisesRegex(ValueError, "inconsistent local weather"):
            weather._verify("stale", dict(state, x=SEAM[0] - 320), self.sampler, raw)
        state["forecast"]["previous"] = 0
        with self.assertRaises(ValueError):
            weather._verify("stale", state, self.sampler, raw)

    def test_bad_clock(self):
        for clock in (-1, "16", True, float("nan"), float("inf"), 876001):
            with self.subTest(clock=clock), self.assertRaises(ValueError):
                self.check(dict(reading(), clock=clock))

    def test_stale_at_one_second_past_boundary(self):
        state = reading()
        state["clock"] = 16
        state["forecast"].update(blend=0, cloud=.15, mist=0, wind=.85)
        self.check(state)
        state["clock"] += 1 / 3600
        with self.assertRaises(ValueError):
            self.check(state)

    def test_discrete_fields_do_not_use_control_tolerance(self):
        for key in ("period", "previous", "current", "next"):
            state = reading()
            state["forecast"][key] += 1e-9
            with self.subTest(key=key), self.assertRaises(ValueError):
                self.check(state)

    def test_each_field(self):
        for key, value in reading()["forecast"].items():
            for bad in (None, False, str(value), value + 1e-6, float("nan"), float("inf")):
                state = reading()
                state["forecast"][key] = bad
                with self.subTest(key=key, bad=bad), self.assertRaises(ValueError):
                    self.check(state)


if __name__ == "__main__":
    unittest.main()
