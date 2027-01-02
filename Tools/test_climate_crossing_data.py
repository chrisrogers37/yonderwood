"""Run with python3 -B -m unittest discover -s Tools -p test_climate_crossing_data.py."""

from copy import deepcopy
import json
from pathlib import Path
import subprocess
import tempfile
import unittest

from climate_crossing_data import row, variant


TOOLS = Path(__file__).resolve().parent
GAME = TOOLS.parent / "Game/Yonderwood"
SOURCE = GAME / "Source/Yonderwood"
TUNING = GAME / "Content/Tuning/climates.json"


class CrossingData(unittest.TestCase):
    def setUp(self):
        self.original = json.loads(TUNING.read_text())

    def test_only_neighbor_changes_climate(self):
        before = deepcopy(self.original)
        contrast = variant(self.original, "contrast")
        shared = variant(self.original, "shared")
        third = variant(self.original, "third")
        self.assertEqual(self.original, before)
        self.assertEqual(variant(contrast, "contrast"), contrast)
        for data in (contrast, shared, third):
            self.assertEqual(row(data["profiles"], "climate.valley"),
                             row(before["profiles"], "climate.valley"))
            for region in ("weather.valley", "weather.home"):
                self.assertEqual(row(data["regions"], region), row(before["regions"], region))
        self.assertEqual(contrast["places"], before["places"])
        self.assertEqual(third["places"], before["places"])
        self.assertEqual(shared["regions"], contrast["regions"])
        self.assertEqual(shared["profiles"], contrast["profiles"])
        self.assertEqual(third["profiles"][:-1], contrast["profiles"])
        for profile in third["profiles"]:
            for event in profile["events"].values():
                event.pop("percent")
        self.assertEqual(len(third["profiles"]), 3)
        valley = row(third["profiles"], "climate.valley")
        for profile in third["profiles"]:
            self.assertEqual(dict(profile, id="climate.valley"), valley)

    def test_portable_import_and_draw(self):
        cases = [variant(self.original, mode) for mode in ("contrast", "shared", "third")]
        bad_weights = deepcopy(cases[2])
        row(bad_weights["profiles"], "climate.heath")["events"]["clear"]["percent"] = 12.49
        bad_reference = deepcopy(cases[0])
        row(bad_reference["regions"], "weather.neighbor")["profile"] = "climate.absent"
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "crossing-import"
            paths = []
            for index, data in enumerate([*cases, bad_weights, bad_reference]):
                path = Path(tmp) / f"{index}.json"
                path.write_text(json.dumps(data))
                paths.append(path)
            subprocess.run(["clang++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                            "-I", SOURCE, SOURCE / "ClimateImport.cpp",
                            TOOLS / "test_climate_crossing_import.cpp", "-o", exe], check=True)
            subprocess.run([exe, *paths], check=True)


if __name__ == "__main__":
    unittest.main()
