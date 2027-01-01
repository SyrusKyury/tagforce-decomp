"""How the skins of a card look in the game: platform/pc/foils.c on a made-up picture, drawn by a small GE of the test, with the address and undefined behavior sanitizers."""
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"        # set in CI: a missing tool is a failure there


class FoilTests(unittest.TestCase):
    def test_every_skin(self):
        if not shutil.which("gcc"):
            self.fail("gcc is missing") if NEEDED else self.skipTest("NOT RUN: gcc is missing")
        with tempfile.TemporaryDirectory() as tmp:
            program = Path(tmp) / "foils"
            subprocess.run(["gcc", "-std=gnu11", "-g", "-O1", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-iquote", str(ROOT / "include"),
                            str(ROOT / "platform/pc/foils.c"), str(HERE / "foils_test.c"), "-o", str(program)], check=True)
            done = subprocess.run([str(program)], capture_output=True, text=True, timeout=120, env={"PATH": os.environ["PATH"], "ASAN_OPTIONS": "detect_leaks=0"})
            self.assertEqual((done.returncode, done.stdout), (0, "0 failed\n"), done.stderr[-2000:])


if __name__ == "__main__":
    unittest.main()
