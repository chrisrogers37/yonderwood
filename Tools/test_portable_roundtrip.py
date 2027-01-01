"""Independent checks on the historical input to the C++ migration journey."""

import unittest
from pathlib import Path


FIXTURE = Path(__file__).parent / "fixtures" / "portable-world-v1.txt"


class PortableFixtureTests(unittest.TestCase):
    def test_canonical_wire_bytes(self):
        raw = FIXTURE.read_bytes()
        body, separator, footer = raw.rpartition(b"check ")
        self.assertEqual(separator, b"check ")
        self.assertLessEqual(len(raw), 1024)
        self.assertNotIn(b"\r", raw)
        checksum = 2166136261
        for byte in body:
            checksum = ((checksum ^ byte) * 16777619) % (1 << 32)
        self.assertEqual(footer, f"{checksum}\n".encode("ascii"))

    def test_only_durable_farm_facts(self):
        version, time, player, pail, area, _ = FIXTURE.read_text(encoding="ascii").splitlines()
        self.assertEqual(version, "world 1")
        self.assertEqual(time, "second 60120")
        self.assertEqual(player, "player fixture.home 3")
        self.assertEqual(pail, "pail fixture.home.pail.0 / 1")
        tag, place, rings, dawns, last, pending = area.split(" ")
        self.assertEqual((tag, place, rings, dawns), ("area", "fixture.home", "2", "1"))
        self.assertEqual(last, "fixture.home.yard.bell/dawn/25200")
        self.assertEqual(pending, "fixture.home.yard.bell/dawn/111600")


if __name__ == "__main__":
    unittest.main()
