"""Verify the historical walk and object audio contract without running Unreal."""
import json
from pathlib import Path
import re
import runpy
import sys
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from interaction_ids import Aim, load_aim

TOOLS = Path(__file__).resolve().parent
SOURCE = TOOLS.parent / "Game/Yonderwood/Source/Yonderwood"
HEADER = SOURCE / "InteractionIds.h"
HISTORY = json.loads((TOOLS / "fixtures/interaction_ids.json").read_text(encoding="utf8"))


def source(filename):
    code = (SOURCE / filename).read_text(encoding="utf8")
    return re.sub(r"//[^\n]*|/\*.*?\*/", "", code, flags=re.S)


class InteractionIds(unittest.TestCase):
    def check_bindings(self, bindings):
        for name, (value, _) in HISTORY["actions"].items():
            self.assertEqual(bindings.get("NONE" if name == "None" else name), value, name)
        self.assertTrue(all(type(i) is int for i in bindings.values()))
        self.assertEqual(len(bindings), len(set(bindings.values())))

    def check_header(self, header, expected):
        bindings = vars(load_aim(header))
        self.assertEqual(bindings, expected)
        self.check_bindings(bindings)
        # Compile the real conversion and seed functions for each historical
        # kind. New kinds must also agree with their walk names.
        lines = ['#include "InteractionIds.h"', 'using namespace Farm;']
        for key, value in bindings.items():
            name = "None" if key == "NONE" else key
            lines.append(f"static_assert(InteractionId(Aim::{name}) == {value});")
        for name, (_, seed) in HISTORY["actions"].items():
            lines.append(f"static_assert(ObjectNoiseSeed(Aim::{name}) == {seed});")
        with tempfile.TemporaryDirectory() as tmp:
            probe = Path(tmp) / "ids.cpp"
            probe.write_text("\n".join(lines), encoding="utf8")
            compiler = shutil.which("c++") or shutil.which("clang++") or shutil.which("g++")
            if compiler:
                args = [compiler, "-std=c++17", "-fsyntax-only", "-I", header.parent]
            else:
                args = ["cl", "/std:c++17", "/Zs", "/I", header.parent]
            subprocess.run([*args, probe], cwd=tmp, check=True)

    def test_rollback_does_not_load_walks(self):
        # A broken edit to the enum must never block restoring the last app.
        with patch.dict(sys.modules, {"playtest": None, "scenarios": None, "interaction_ids": None}):
            with patch("install.Releases") as releases, patch.object(sys, "argv", ["game", "rollback"]):
                runner = runpy.run_path(str(TOOLS / "game"))
                with patch("builtins.print"):
                    self.assertEqual(runner["main"](), 0)
                releases.return_value.rollback.assert_called_once_with()

    def test_production(self):
        self.check_header(HEADER, vars(Aim))

    def fresh_id(self):
        return next(i for i in range(len(vars(Aim)) + 1) if i not in vars(Aim).values())

    def test_insert_and_reorder(self):
        text = source(HEADER.name)
        fresh = self.fresh_id()
        swap = {"Bell": "Pot = 12", "Pot": f"TestOnly = {fresh},\n    Bell = 30"}
        text = re.sub(r"\b(Bell|Pot)\s*=\s*\d+", lambda m: swap[m[1]], text)
        with tempfile.TemporaryDirectory() as tmp:
            header = Path(tmp) / HEADER.name
            header.write_text(text, encoding="utf8")
            self.check_header(header, dict(vars(Aim), TestOnly=fresh))

    def test_reject_invalid_declarations(self):
        text = source(HEADER.name)
        for declaration in ("TestOnly = 30", "TestOnly", "Bell = 9000"):
            with self.subTest(declaration=declaration), tempfile.TemporaryDirectory() as tmp:
                header = Path(tmp) / HEADER.name
                header.write_text(re.sub(r"(enum class Aim\s*\{)", rf"\1\n{declaration},\n", text),
                                  encoding="utf8")
                with self.assertRaises(ValueError):
                    load_aim(header)

    def test_reject_legacy_drift(self):
        for replacement in ("", f"Bell = {self.fresh_id()},\n"):
            with self.subTest(replacement=replacement), tempfile.TemporaryDirectory() as tmp:
                header = Path(tmp) / HEADER.name
                text = re.sub(r"\bBell\s*=\s*30\s*,[ \t]*\n", replacement, source(HEADER.name))
                header.write_text(text, encoding="utf8")
                with self.assertRaises(AssertionError):
                    self.check_bindings(vars(load_aim(header)))
        with self.assertRaises(AssertionError):
            self.check_header(HEADER, dict(vars(Aim), Bell=Aim.Pot, Pot=Aim.Bell))

    def check_consumers(self, rehearsal, sounds):
        # These Unreal-only call sites must use the functions compiled above.
        compact = re.sub(r'"[^"\n]*"|\s+', lambda m: m[0].strip(), rehearsal)
        for field, member in HISTORY["fields"].items():
            key = f'TEXT("{field}")'
            self.assertEqual(compact.count(key), 1, field)
            call = f'State->SetNumberField({key},Farm::InteractionId(Day.{member}));'
            self.assertEqual(compact.count(call), 1, field)
        samples = sounds.split("ObjectSamples(", 1)[1].split("return Audio;", 1)[0]
        self.assertEqual(re.sub(r"\s+", "", samples).count(
            "FRandomStreamGrainNoise(Farm::ObjectNoiseSeed(Item));"), 1)
        cases = re.findall(r"case\s+Aim::(\w+)\s*:", samples)
        self.assertFalse(set(HISTORY["cues"]) - set(cases))

    def test_consumers(self):
        rehearsal, sounds = source("Rehearsal.cpp"), source("Sounds.cpp")
        self.check_consumers(rehearsal, sounds)
        with self.assertRaises(AssertionError):
            self.check_consumers(re.sub(r"Day\s*\.\s*Choice", "Day.Looking", rehearsal), sounds)
        with self.assertRaises(AssertionError):
            self.check_consumers(rehearsal, sounds.replace("Farm::ObjectNoiseSeed", "int"))


if __name__ == "__main__":
    unittest.main()
