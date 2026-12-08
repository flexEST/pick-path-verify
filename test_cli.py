import os
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent


class Verify(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.directory = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.directory.cleanup)
        cls.binary = Path(cls.directory.name) / "verify"
        subprocess.run([
            os.environ.get("CXX", "c++"), "-std=c++17", "-O2",
            "-Wall", "-Wextra", "-Wpedantic", "-Werror", str(ROOT / "pick.cpp"),
            "-o", str(cls.binary)
        ], check=True)

    def scenario(self, data):
        path = Path(self.directory.name) / "scenario.txt"
        path.write_text(data)
        return subprocess.run([self.binary, path], capture_output=True, text=True)

    def test_demonstration(self):
        run = subprocess.run([self.binary, ROOT / "examples/shift.txt"], capture_output=True, text=True)
        self.assertEqual(run.returncode, 1)
        self.assertIn("shortest=10 walked=19 excess=9", run.stdout)
        self.assertIn("LEG rackB -> cage unreachable walked=unknown", run.stdout)

    def test_directional_aisle(self):
        run = self.scenario("aisle a b 1\npick a\nwalk b\nwalk a\n")
        self.assertEqual(run.returncode, 1)
        self.assertIn("INVALID_EDGE b -> a", run.stdout)
        self.assertIn("unreachable walked=unknown", run.stdout)

    def test_shortest_competing_routes(self):
        run = self.scenario("aisle a b 100\naisle a c 2\naisle c b 3\npick b\nwalk a\nwalk b\n")
        self.assertEqual(run.returncode, 0)
        self.assertIn("shortest=5 walked=100 excess=95", run.stdout)

    def test_required_repeated_visits(self):
        run = self.scenario("aisle a b 3\npick b\npick b\nwalk a\nwalk b\n")
        self.assertEqual(run.returncode, 1)
        self.assertIn("MISSING_PICK b", run.stdout)

    def test_missing_does_not_consume_later_stop(self):
        run = self.scenario("aisle a b 3\naisle a c 4\naisle c b 1\npick c\npick b\nwalk a\nwalk b\n")
        self.assertEqual(run.returncode, 1)
        self.assertIn("MISSING_PICK c", run.stdout)
        self.assertIn("LEG c -> b shortest=1 walked=unknown", run.stdout)
        self.assertNotIn("MISSING_PICK b", run.stdout)

    def test_invalid_data(self):
        for data in ("aisle a b 0\n", "aisle a b 2\naisle a b 2\n", "node a\npick a\nwalk b\n"):
            with self.subTest(data=data):
                run = self.scenario(data)
                self.assertEqual(run.returncode, 2)
                self.assertEqual(run.stdout, "")

    def test_first_stop_at_start(self):
        run = self.scenario("node a\npick a\nwalk a\n")
        self.assertEqual(run.returncode, 0)
        self.assertIn("shortest=0 walked=0 excess=0", run.stdout)


if __name__ == "__main__":
    unittest.main()
