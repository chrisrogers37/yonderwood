import unittest
from settlement_walk import settlement_walk, settlement_reverse, profile_script
from test_settlement_history import walk


class SettlementWalkTests(unittest.TestCase):
    def test_checkpoint_and_return(self):
        for create, order in [(settlement_walk, "home-first"), (settlement_reverse, "neighbor-first")]:
            route = create()
            script = route.text()
            self.assertNotIn("fixture ", script)
            self.assertEqual(script.count("trial dawn"), 2)
            self.assertEqual(script.count("down E\n"), 3)
            self.assertLess(script.index("trial save"), script.index("trial restore"))
            self.assertLess(script.index("trial restore"), script.index("go -15220", script.index("trial restore")))
            self.assertEqual(script.count("shot "), 9 if create == settlement_walk else 0)
            states = walk(order)
            states["start"]["hud"] = False
            states["restart"].update(inside=False, invites=0)
            self.assertEqual(list(states), list(route.expected))
            route.validate(states, {"checks": []})
            states["changed"]["settlement"]["areas"]["fixture.home"]["rings"] = 1
            with self.assertRaises(AssertionError):
                route.validate(states, {"checks": []})

    def test_measurement_is_a_single_continuous_script(self):
        reference = profile_script("host", 0, 1)
        self.assertNotIn("shot ", reference)
        self.assertEqual(reference.count("record "), 1)
        self.assertEqual(reference.count("fixture "), 1)
        self.assertTrue(reference.startswith("fixture "))
        self.assertEqual(reference.count("go "), 10)
        self.assertEqual(reference.count("phase "), 9)
        variant = profile_script("neighbor-first", 100, 1)
        self.assertEqual(variant.replace("neighbor-first 100", "host 0"), reference)
