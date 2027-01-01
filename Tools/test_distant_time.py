"""Run the portable fixture against independently computed world seconds."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest


class DistantTime(unittest.TestCase):
    def test_event_cost_and_work(self):
        source = Path(__file__).with_suffix(".cpp")
        with tempfile.TemporaryDirectory() as scratch:
            binary = Path(scratch) / "distant_time"
            subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-Wall",
                            "-Wextra", "-Werror", source, "-o", binary], check=True)
            for zone in ("UTC", "Pacific/Auckland"):
                with self.subTest(zone=zone):
                    result = subprocess.check_output(
                        [binary], env=dict(os.environ, TZ=zone), text=True, timeout=15
                    )
                    rows = [tuple(map(int, line.split())) for line in result.splitlines()]
                    expected = []
                    for days in (1, 3, 3650):
                        end = days * 86400 + 7 * 3600
                        expected.append((days, days * 4, end + 86400, (end - 60120) // 12))
                    self.assertEqual(rows, expected)


if __name__ == "__main__":
    unittest.main()
