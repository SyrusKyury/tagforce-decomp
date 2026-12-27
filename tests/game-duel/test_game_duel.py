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
            # two files: one has room for 120 cards. "1": the same duels with the Lua of the effects instead of the editor's choices
            for part, scenarios, lua in (([], 120, "0"), (["2"], 69, "0"), (["3"], 14, "0"), (["4"], 68, "0"), (["5"], 55, "0"), (["5"], 55, "1"), (["4"], 68, "1"), ([], 120, "1"), (["2"], 69, "1"), (["6"], 11, "0"), (["7"], 10, "0"), (["7"], 10, "1"), (["8"], 21, "0"), (["8"], 21, "1"), (["9"], 25, "0"), (["9"], 25, "1"), (["a"], 29, "0"), (["a"], 29, "1"), (["b"], 24, "0"), (["b"], 24, "1"), (["c"], 15, "0"), (["c"], 15, "1"), (["d"], 25, "0"), (["d"], 25, "1"), (["e"], 26, "0"), (["e"], 26, "1"), (["f"], 15, "0"), (["f"], 15, "1"), (["g"], 10, "0"), (["g"], 10, "1"), (["h"], 18, "0"), (["h"], 18, "1"), (["i"], 9, "0"), (["i"], 9, "1"), (["j"], 14, "0"), (["j"], 14, "1"), (["k"], 12, "0"), (["k"], 12, "1"), (["l"], 9, "0"), (["l"], 9, "1"), (["m"], 50, "0"), (["m"], 50, "1"), (["n"], 7, "0"), (["n"], 7, "1"), (["o"], 7, "0"), (["o"], 7, "1"), (["p"], 4, "0"), (["p"], 4, "1"), (["q"], 34, "0"), (["q"], 34, "1"), (["r"], 9, "0"), (["r"], 9, "1"), (["s"], 37, "0"), (["s"], 37, "1"), (["t"], 8, "0"), (["t"], 8, "1"), (["u"], 14, "0"), (["u"], 14, "1"), (["v"], 17, "0"), (["v"], 17, "1"), (["w"], 9, "0"), (["w"], 9, "1")):
                with self.subTest(part=part, lua=lua):
                    subprocess.run([node, str(HERE / "cards.js"), str(cards), *part], check=True, env={**os.environ, "CARDS_AS_LUA": lua})
                    done = subprocess.run([str(program), str(cards), *part], capture_output=True, text=True, timeout=120)
                    self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
                    self.assertNotIn("FAIL", done.stdout)
                    self.assertEqual(done.stdout.count("PASS "), scenarios, done.stdout)


if __name__ == "__main__":
    unittest.main()
