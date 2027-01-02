from pathlib import Path
import runpy
import tempfile
import unittest
from unittest.mock import Mock, patch

from forecast_walk import forecast_walk
from test_homestead import samples


class ForecastWalk(unittest.TestCase):
    def test_resume_launches_first_unrecorded_walk(self):
        # Run the real verification loop without starting a game. The rule
        # suite must leave the playtest function available after discovery.
        verify = runpy.run_path(str(Path(__file__).with_name("game")))["verify"]
        cached = Mock(side_effect=[{"seconds": 1}, None])
        with tempfile.TemporaryDirectory() as tmp, patch("playtest.test") as launch, patch.dict(
            verify.__globals__, CASES=("forecast_walk", "market_time"), previous=cached,
            sp=Mock(), host=dict, check_rules=lambda log: {},
            recovery_trial=dict, add_check=Mock(side_effect=[True, False])
        ):
            folder = Path(tmp)
            verify(folder, folder, {"revision": "test", "seconds": 0}, {"sha256": "package"}, True)
        launch.assert_called_once_with("market_time", folder / "Yonderwood.app", package="package")

    def test_controller_and_restore(self):
        walk = forecast_walk()
        script = walk.text()
        self.assertIn("down W", script)
        self.assertIn("down N", script)
        self.assertIn("settlement home-first 2 1", script)
        self.assertIn("record rain_period", script)
        self.assertEqual(script.count("portable restore"), 2)
        self.assertLess(script.index("portable keep"), script.index("portable tomorrow"))
        self.assertLess(script.index("portable tomorrow"), script.rindex("portable restore"))
        self.assertNotIn("fixture ", script.split("portable begin")[0])
        for second in (71999, 72001, 72600):
            self.assertIn(f"world_second {second}\n", script)

    @patch("forecast_walk.verify_forecasts")
    def test_negative_controls(self, verify):
        walk = forecast_walk()
        states = samples(walk)
        for state in states.values():
            state.update(climate={"place": "valley.farm"}, clock_seconds=5., forecast={"period": 7}, lake_ripple=0., checkpoint="saved")
        states["walked"].update(clock_seconds=7., lake_ripple=5.)
        states["edge"]["forecast"] = dict(period=5, blend=0., cloud=.8)
        states["before"]["forecast"] = dict(period=4, blend=1., cloud=.8)
        states["after"]["forecast"] = dict(period=5, blend=.000002, cloud=.799999)
        states["middle"]["forecast"] = dict(period=5, blend=.5, cloud=.475)
        states["tomorrow"]["forecast"] = dict(period=13)
        states["live"]["forecast"] = states["sky"]["forecast"] = states["middle"]["forecast"]
        walk.validate(states, dict(checks=[]))
        verify.assert_called_once_with(states)
        for label, key, value in [
            ("rejected", "settlement", {"ok": False}), ("rain_period", "clock", 48.),
            ("held", "clock_seconds", 5.1), ("before", "clock", 20.), ("after", "clock", 20.),
            ("walked", "distance", 0.), ("walked", "lake_ripple", 0.),
            ("walked", "forecast", {}), ("restored", "checkpoint", "another"),
            ("restored", "forecast", {}), ("restored", "world_second", 198000),
            ("tomorrow", "forecast", {"period": 7}), ("sky", "forecast", {}),
            ("live", "climate", {"place": "valley.glenoran"}), ("live", "preview", 7), ("restart", "portable", True),
        ]:
            with self.subTest(label=label, key=key):
                broken = {**states, label: {**states[label], key: value}}
                with self.assertRaises(AssertionError):
                    walk.validate(broken, dict(checks=[]))
