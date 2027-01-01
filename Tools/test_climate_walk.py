"""Keep the valley leg continuous and prove the crossing against the game state."""

from copy import deepcopy
from hashlib import sha1
import json
import unittest

from build import PROJECT
from climate_walk import climate_walk
from test_homestead import samples


def observations(walk):
    states = samples(walk)
    raw = (PROJECT / "Content/Tuning/climates.json").read_bytes()
    data = json.loads(raw)
    regions = {r["id"]: r["profile"] for r in data["regions"]}
    bindings = {p["id"]: p["region"] for p in data["places"]}
    profiles = {p["id"]: p for p in data["profiles"]}
    places = ("valley.farm", "valley.glenoran", "fixture.home", "fixture.neighbor", "fixture.home")
    for index, (state, place) in enumerate(zip(states.values(), places)):
        region = bindings[place]
        profile = profiles[regions[region]]
        events = [profile["events"][name] for name in ("clear", "overcast", "rain", "mist")]
        state["climate"] = dict(
            revision=data["revision"], file_sha1=sha1(raw).hexdigest(),
            place=place, region=region, profile=profile["id"],
            period_seconds=profile["period_seconds"], transition_seconds=profile["transition_seconds"],
            bins=[round(event["percent"] * 100) for event in events],
            conditions=[[event[k] for k in ("cloud", "precipitation", "mist", "wind")] for event in events])
        if index >= 2:
            state["settlement"] = dict(ok=True, place=place, crossings=index-2)
    return states


class ClimateWalkTests(unittest.TestCase):
    def test_continuous_route(self):
        walk = climate_walk()
        self.assertEqual(list(walk.expected), ["doorstep", "glenoran", "home", "neighbor", "returned"])
        self.assertFalse(any(step.startswith(("fixture ", "survey ")) for step in walk.steps))
        script = walk.text()
        self.assertEqual(script.count("settlement "), 1)
        self.assertLess(script.index("shot glenoran"), script.index("settlement "))
        self.assertLess(script.index("settlement "), script.index("shot home"))
        walk.validate(observations(walk), dict(checks=[]))

    def test_wrong_area_file_or_crossing(self):
        walk = climate_walk()
        states = observations(walk)
        for label, change in (
            ("doorstep", dict(settlement={})),
            ("glenoran", dict(climate=states["doorstep"]["climate"])),
            ("home", dict(climate={})),
            ("neighbor", dict(settlement=dict(ok=True, place="fixture.home", crossings=1))),
            ("neighbor", dict(climate={**states["neighbor"]["climate"], "file_sha1": "0"*40})),
            ("returned", dict(settlement=dict(ok=True, place="fixture.home", crossings=1))),
            ("returned", dict(x=states["neighbor"]["x"])),
        ):
            with self.subTest(label=label, change=change):
                changed = deepcopy(states)
                changed[label].update(change)
                with self.assertRaises(AssertionError):
                    walk.validate(changed, dict(checks=[]))
