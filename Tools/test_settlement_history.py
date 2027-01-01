"""Synthetic rehearsal observations. No Unreal process or saved game needed."""
import json
import unittest

from settlement_history import compare_histories, validate_history


HOME = "fixture.home"
NEIGHBOR = "fixture.neighbor"


def walk(order="home-first", components=93):
    # Absolute coordinates and rounded odometer readings from an ideal walk.
    points = [
        ("start", -14400, -650, 17000),
        ("home_ring", -14580, -680, 17182),
        ("entry", -14960, -650, 17563),
        ("neighbor_ring", -15220, -680, 17825),
        ("turn_home", -14840, -650, 18206),
        ("turn_back", -14960, -650, 18326),
        ("returned", -14580, -680, 18707),
        ("saved", -14580, -680, 18707),
        ("changed", -14580, -680, 18707),
        ("restored", -14580, -680, 18707),
        ("again", -15220, -680, 19347),
        ("back", -14400, -650, 20168),
        ("restart", -500, -2984, 0),
    ]
    states = {}
    crossings = 0
    previous = HOME
    for label, x, y, distance in points:
        place = HOME if x > -14900 else NEIGHBOR
        crossings += int(place != previous)
        previous = place
        if label == "restart":
            crossings = 0
        contact = place + ".yard.bell" if label.endswith("_ring") else ""
        dawns = 2 if label == "changed" else int("returned" in states and label != "restart")
        second = [60120, 111600, 198000][dawns]
        areas = {}
        for side, first in [(HOME, "home_ring"), (NEIGHBOR, "neighbor_ring")]:
            rings = int((label == first or first in states) and label != "restart")
            rings += int(label == "changed" and side == HOME)
            last = f"{side}.yard.bell/dawn/{second}" if dawns else ""
            areas[side] = dict(rings=rings, dawns=dawns, last=last,
                               next=f"{side}.yard.bell/dawn/{111600 + dawns * 86400}")
        trial = dict(order=order, ok=True, place=place, crossings=crossings,
                     second=second, pail=HOME + ".pail.0", rest=HOME + ".yard.well",
                     full=True, copies=1, instances=5, components=components,
                     contact=contact, gap_cm=8 if contact else -1,
                     saved=bool(dawns), areas=areas)
        states[label] = dict(x=x, y=y, z=0 if label == "restart" else -560,
                             distance=distance, blocked=0, settlement=trial)
    return states


class HistoryTests(unittest.TestCase):
    def test_load_order_and_measurement_noise(self):
        first = walk()
        second = dict(reversed(list(walk("neighbor-first", 93.0).items())))
        second["unrelated"] = {}
        second["neighbor_ring"]["settlement"]["gap_cm"] = 0.1
        second["entry"]["x"] += 16
        second["start"]["distance"] += 5
        result = compare_histories(first, second)
        self.assertEqual(result, validate_history(first, "home-first"))
        self.assertEqual(result, json.loads(json.dumps(result, allow_nan=False)))
        self.assertEqual(result["changed"]["areas"][HOME]["rings"], 2)
        self.assertEqual(result["restored"]["areas"][HOME]["rings"], 1)
        self.assertNotIn("order", result["start"])
        self.assertNotIn("gap_cm", result["home_ring"])
        self.assertEqual(first, walk())

    def test_order_and_component_disagreement(self):
        with self.assertRaises(AssertionError):
            compare_histories(walk(), walk())
        with self.assertRaises(AssertionError):
            compare_histories(walk(), walk("neighbor-first", 94))
        with self.assertRaises(AssertionError):
            validate_history(walk("random"), "random")

    def reject(self, cases, nested=False):
        for label, key, value in cases:
            with self.subTest(label=label, key=key, value=value):
                states = walk()
                target = states[label]
                if nested:
                    target = target["settlement"]
                target[key] = value
                with self.assertRaises(AssertionError):
                    validate_history(states, "home-first")

    def test_route(self):
        self.reject([
            ("start", "distance", -1), ("entry", "blocked", 1),
            ("home_ring", "z", -558), ("turn_home", "x", -14960),
            ("turn_back", "distance", 18206), ("back", "distance", 20210),
            ("changed", "distance", 18706.9), ("saved", "distance", 18709),
            ("restored", "x", -14582), ("again", "y", -697),
            ("restart", "x", -14400), ("restart", "distance", 1),
        ])

    def test_identity_contact_and_lifetime(self):
        self.reject([
            ("entry", "ok", False), ("entry", "place", HOME),
            ("turn_back", "crossings", 1), ("again", "copies", 2),
            ("again", "pail", NEIGHBOR + ".pail.0"), ("back", "full", False),
            ("restored", "rest", ""), ("home_ring", "gap_cm", -1),
            ("neighbor_ring", "gap_cm", 8.01), ("entry", "gap_cm", 0),
            ("neighbor_ring", "contact", HOME + ".yard.bell"),
            ("returned", "contact", HOME + ".yard.bell"),
            ("restart", "instances", 4), ("restart", "components", 94),
            ("restart", "saved", True), ("restart", "crossings", 6),
            ("changed", "second", 111600), ("saved", "saved", False),
        ], nested=True)

    def test_events(self):
        for label, side, key, value in [
            ("home_ring", NEIGHBOR, "rings", 1), ("changed", HOME, "rings", 1),
            ("saved", HOME, "dawns", 2), ("restored", HOME, "rings", 2),
            ("again", NEIGHBOR, "last", HOME + ".yard.bell/dawn/111600"),
            ("back", NEIGHBOR, "next", 284400), ("restart", HOME, "dawns", 1),
        ]:
            with self.subTest(label=label, key=key):
                states = walk()
                states[label]["settlement"]["areas"][side][key] = value
                with self.assertRaises(AssertionError):
                    validate_history(states, "home-first")

    def test_invalid_values(self):
        self.reject([("entry", "x", float("nan")), ("entry", "blocked", False),
                     ("restart", "z", float("inf")), ("start", "y", 10**400)])
        self.reject([("saved", "saved", 1), ("home_ring", "gap_cm", True),
                     ("home_ring", "gap_cm", float("nan")), ("start", "copies", True),
                     ("start", "areas", []), ("entry", "order", "neighbor-first")], True)
        for count in (0, -1, 3.5, True, float("inf"), "3"):
            with self.assertRaises(AssertionError):
                validate_history(walk(components=count), "home-first")

    def test_missing_or_extra_evidence(self):
        for path in [("turn_back",), ("restart", "settlement"),
                     ("entry", "settlement", "areas", HOME, "last")]:
            states = walk()
            target = states
            for key in path[:-1]:
                target = target[key]
            del target[path[-1]]
            with self.assertRaises(AssertionError):
                validate_history(states, "home-first")
        states = walk()
        states["again"]["settlement"]["areas"]["fixture.extra"] = {}
        with self.assertRaises(AssertionError):
            validate_history(states, "home-first")


if __name__ == "__main__":
    unittest.main()
