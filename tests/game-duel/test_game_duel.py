import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import build  # noqa: E402

NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"        # set in CI: a missing tool is a failure there


class GameDuelTests(unittest.TestCase):
    def test_effects_in_the_games_duel_engine(self):
        node = shutil.which("node")
        with tempfile.TemporaryDirectory() as tmp:
            program, cards = Path(tmp) / "duel", Path(tmp) / "cards.bin"
            if not node or build.build(program) is None:
                if NEEDED:
                    self.fail("node, or gcc and ld for i386, is missing")
                self.skipTest("NOT RUN: node, or gcc and ld for i386, is missing")
            for part, scenarios in (([], 120), (["2"], 49), (["3"], 14)):     # two files: one has room for 120 cards
                with self.subTest(part=part):
                    subprocess.run([node, str(HERE / "cards.js"), str(cards), *part], check=True)
                    done = subprocess.run([str(program), str(cards), *part], capture_output=True, text=True, timeout=120)
                    self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
                    self.assertNotIn("FAIL", done.stdout)
                    self.assertEqual(done.stdout.count("PASS "), scenarios, done.stdout)


if __name__ == "__main__":
    unittest.main()
