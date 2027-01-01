import unittest

from portable_walk import FARM, OTHER, OLD, ONE_EACH, RIM, portable_walk
from test_homestead import samples


class PortableWalkTests(unittest.TestCase):
    def test_restore_requires_both_live_and_saved_facts(self):
        walk = portable_walk()
        states = samples(walk)
        checkpoint = None
        for label, state in states.items():
            state.update(ONE_EACH)
            if label == "v1":
                checkpoint = OLD.read_bytes().decode("ascii")
            if label == "kept":
                checkpoint = "world 2\n" + RIM
            if checkpoint and state.get("portable", True):
                state["checkpoint"] = checkpoint
        for route in ("migration", "crossing", "recovery", "return"):
            away = route in ("crossing", "recovery")
            start = states[route + "_idle"]
            for step in ("idle", "out", "back"):
                x, y = start["x"], start["y"]
                if step == "out":
                    if away:
                        y -= 55
                    else:
                        x -= 55
                z = -560 if away else 3
                states[route + "_" + step].update(x=x, y=y, z=z, feet_x=x, feet_y=y,
                                                base_z=z, footing_z=z, ground_z=z)
        walk.validate(states, dict(checks=[]))
        for label, key, bad in [
                ("ordinary", "checkpoint", ""), ("v1", "checkpoint", "unknown"),
                ("skip_guard", "dawn_events", 1), ("jump_guard", "clock", 18.),
                ("ordinary_morning", "dawn_events", 0), ("ordinary_morning", "checkpoint", ""),
                ("migration_idle", "feet_x", -500), ("crossing_idle", "z", 22),
                ("recovery_back", "base_z", 22), ("return_out", "footing_z", -560),
                ("same_dawn", "dawn_events", 1), ("restored", "next_dawn", 111600),
                ("crossing_out", "active_rate", 12), ("return_idle", "clock", 16.7),
                ("seam", "copies_0", 2), ("busy", "accepted", True),
                ("parked", "rest_water_0", False), ("corrupt", "checkpoint", "truncated"),
                ("corrupt", OTHER + ".rings", 1), ("restored", "pail", 0),
                ("restored", "hint", "outdated"), ("restored", "bucket_busy", True),
                ("restored", "offer_verb", "Set down the bucket"),
                ("same_dawn", FARM + ".dawns", 3), ("home", "quantity", 2),
                ("home", "support", RIM), ("home", "item_id", OTHER + ".pail.0"),
                ("next", OTHER + ".next", ""), ("restart", "portable", True)]:
            with self.subTest(label=label, key=key):
                changed = {**states, label: {**states[label], key: bad}}
                with self.assertRaises(AssertionError):
                    walk.validate(changed, dict(checks=[]))

    def test_controller_commands_keep_the_route_opt_in(self):
        from scenarios import first, quiet
        for normal in (first(), quiet()):
            self.assertNotIn("portable ", normal.text())
        script = portable_walk().text()
        self.assertEqual(script.count("portable begin"), 1)
        self.assertEqual(script.count("portable cross"), 2)
        self.assertNotIn("fixture ", script.split("portable record")[1])
        self.assertIn("down E", script.split("shot seam")[1].split("record busy")[0])
