"""The fixed-step rehearsal must reject a single bad stop, even after a good return."""
import unittest
from copy import deepcopy

from bend_walk import AWAY, HOME, bend_walk, verify


def observations():
    areas = {side: dict(rings=1, dawns=1, last=side + ".yard.bell/dawn/111600")
             for side in (HOME, AWAY)}
    b = dict(home=0, neighbor=4, pails=1, pool=8, vertices=1750,
             stale=0, duplicates=0, gaps=0, paused=False, plays=2, playing=0,
             raised=True, voices=2, support_error_cm=0, rest=AWAY + ".yard.well", pail=HOME + ".pail.0")
    trial = dict(ok=True, instances=5, full=True, areas=areas, saved=True, copies=1,
                 rest=b["rest"], pail=b["pail"], place=AWAY, crossings=3, second=111600, bend=b)
    record = dict(settlement=trial, place_voices=0, place_starts=1, place_stops=1,
                  place_queued_bytes=0, x=-15400, y=-650, z=-560, distance=15000, elapsed=60.)
    states = {}

    def add(key, **fields):
        states[key] = deepcopy(record)
        state = states[key]["settlement"]
        state["bend"].update(fields)
        state["rest"] = state["bend"]["rest"]
        return state

    for suffix in ("", "_held"):
        add("preparing"+suffix, home=2, neighbor=0, paused=True)
        add("retiring"+suffix, home=1, paused=True)
    for key in ("lifted", "crossing"):
        add(key, rest="")
    for key in ("left", "neighbor_bell", "saved", "restored", "depart", "still_here"):
        add(key)
    add("home_bell", plays=1)
    add("changed", rest="")["second"] = 198000
    for i in range(20):
        for home in (True, False):
            record["distance"] += 1000
            record["elapsed"] += 1.9 if i == 0 else 3.3
            record["x"] = -14400 if home else -15400
            trial["crossings"] += 1
            trial["place"] = HOME if home else AWAY
            name = ("home" if home else "neighbor") + f"_{i+1:02}"
            add(name, home=4 if home else 0, neighbor=0 if home else 4)
    for side, sign in (("home", -1), ("neighbor", 1)):
        for view, x, n in (("outside", 150, 0), ("inside", 70, 4), ("turn", 150, 4), ("clear", 260, 0)):
            key = f"{side}_{view}"
            add(key, home=n if sign == -1 else 4, neighbor=n if sign == 1 else 4)
            states[key].update(x=-14900+sign*x, heading=21 if sign == -1 else -148, pitch=-12, hud=False)
    add("restart", rest=HOME+".yard.well", plays=0, pool=0, neighbor=0).update(crossings=0, saved=False)
    return states


class BendWalkTests(unittest.TestCase):
    def test_script(self):
        walk = bend_walk()
        commands = walk.text().splitlines()
        self.assertFalse(any(c.startswith("fixture ") for c in commands))
        self.assertEqual(commands.count("settlement neighbor-first 1 4 bend"), 1)
        self.assertEqual(commands.count("down E"), 5)
        self.assertEqual(commands.count("down LeftShift"), 1)
        self.assertLess(commands.index("trial save"), commands.index("trial restore"))
        self.assertEqual(set(observations()) | {"road"}, set(walk.expected))

    def test_return_evidence(self):
        verify(observations())
        for label, field, bad in (("home_04", "plays", 3), ("neighbor_11", "home", 1),
                                  ("home_13", "support_error_cm", 2), ("neighbor_20", "raised", False),
                                  ("preparing_held", "home", 4), ("retiring", "paused", False),
                                  ("lifted", "rest", HOME + ".yard.well"), ("home_19", "voices", 1),
                                  ("neighbor_07", "stale", 1), ("home_09", "duplicates", 1),
                                  ("home_turn", "home", 0), ("neighbor_clear", "neighbor", 4),
                                  ("home_09", "gaps", 1), ("restored", "pails", 2)):
            with self.subTest(label=label, field=field):
                states = observations()
                states[label]["settlement"]["bend"][field] = bad
                with self.assertRaises(AssertionError):
                    verify(states)

    def test_sprint_and_sound_limits(self):
        for start, finish in (("depart", "home_01"), ("home_01", "neighbor_01")):
            states = observations()
            states[finish]["elapsed"] = states[start]["elapsed"] + 1000 / 328
            with self.assertRaisesRegex(AssertionError, "missed sprint"):
                verify(states)
        states = observations()
        states["crossing"].update(place_stops=0, place_voices=1, place_queued_bytes=11520)
        verify(states)
        states["crossing"]["place_queued_bytes"] += 1
        with self.assertRaisesRegex(AssertionError, "sound"):
            verify(states)

    def test_movement_history_and_ambient_voice(self):
        for label, key, value in (("neighbor_12", "distance", 1), ("home_05", "x", -15400),
                                  ("home_outside", "heading", -20), ("neighbor_inside", "hud", True),
                                  ("left", "place_starts", 2), ("crossing", "place_queued_bytes", 1)):
            states = observations()
            states[label][key] = value
            with self.assertRaises(AssertionError):
                verify(states)
        states = observations()
        states["restored"]["settlement"]["areas"][HOME]["dawns"] = 2
        with self.assertRaises(AssertionError):
            verify(states)


if __name__ == "__main__":
    unittest.main()
