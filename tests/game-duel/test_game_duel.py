import os
import re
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
            for part, scenarios, lua in (([], 120, "0"), (["2"], 69, "0"), (["3"], 14, "0"), (["4"], 68, "0"), (["5"], 55, "0"), (["5"], 55, "1"), (["4"], 68, "1"), ([], 120, "1"), (["2"], 69, "1"), (["6"], 11, "0"), (["7"], 10, "0"), (["7"], 10, "1"), (["8"], 21, "0"), (["8"], 21, "1"), (["9"], 25, "0"), (["9"], 25, "1"), (["a"], 29, "0"), (["a"], 29, "1"), (["b"], 24, "0"), (["b"], 24, "1"), (["c"], 15, "0"), (["c"], 15, "1"), (["d"], 25, "0"), (["d"], 25, "1"), (["e"], 26, "0"), (["e"], 26, "1"), (["f"], 15, "0"), (["f"], 15, "1"), (["g"], 10, "0"), (["g"], 10, "1"), (["h"], 18, "0"), (["h"], 18, "1"), (["i"], 9, "0"), (["i"], 9, "1"), (["j"], 14, "0"), (["j"], 14, "1"), (["k"], 15, "0"), (["k"], 15, "1"), (["l"], 9, "0"), (["l"], 9, "1"), (["m"], 50, "0"), (["m"], 50, "1"), (["n"], 10, "0"), (["n"], 10, "1"), (["o"], 7, "0"), (["o"], 7, "1"), (["p"], 4, "0"), (["p"], 4, "1"), (["q"], 34, "0"), (["q"], 34, "1"), (["r"], 9, "0"), (["r"], 9, "1"), (["s"], 37, "0"), (["s"], 37, "1"), (["t"], 8, "0"), (["t"], 8, "1"), (["u"], 14, "0"), (["u"], 14, "1"), (["v"], 17, "0"), (["v"], 17, "1"), (["w"], 9, "0"), (["w"], 9, "1"), (["y"], 27, "0"), (["y"], 27, "1"), (["z"], 17, "0"), (["z"], 17, "1")):
                with self.subTest(part=part, lua=lua):
                    subprocess.run([node, str(HERE / "cards.js"), str(cards), *part], check=True, env={**os.environ, "CARDS_AS_LUA": lua})
                    done = subprocess.run([str(program), str(cards), *part], capture_output=True, text=True, timeout=120)
                    self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
                    self.assertNotIn("FAIL", done.stdout)
                    self.assertEqual(done.stdout.count("PASS "), scenarios, done.stdout)


    def test_the_log_of_a_duel(self):
        """The log says what happened (platform/pc/duel_log.c), watching changes nothing, and the page keeps it."""
        if not shutil.which("node"):
            self.fail("node is missing") if NEEDED else self.skipTest("NOT RUN: node is missing")
        page = subprocess.run(["node", HERE / "log_page.js"], capture_output=True, text=True)
        self.assertEqual(page.returncode, 0, page.stderr)
        with tempfile.TemporaryDirectory() as tmp:
            program, cards = Path(tmp) / "log", Path(tmp) / "cards.bin"
            if build.build(program, "log_test.c") is None:
                self.fail("gcc and ld for i386 are missing") if NEEDED else self.skipTest("NOT RUN: gcc and ld for i386 are missing")
            for deck in ("fusion", "plain"):
                count = subprocess.run(["node", HERE / "arena_cards.js", cards, *([deck] if deck != "plain" else [])], capture_output=True, text=True, check=True).stdout.strip()
                for seed in ("1", "2", "3", "4"):
                    log, bare = (subprocess.run([program, cards, count, seed, *more], capture_output=True, text=True, timeout=300).stdout for more in ((), ("bare",)))
                    text, real = log.rsplit("really: state ", 1)
                    state, really = real.split(" ", 1)
                    self.assertEqual(state, "3")
                    self.assertEqual(really, bare.rsplit("really: state 0 ", 1)[1], "watching has changed the duel")
                    turn, one, two, result = map(int, re.match(r"turn (\d+) lp (\d+) (\d+) result (\d)", really).groups())
                    life = {"You": 8000, "Opponent": 8000}
                    for who, before, after in re.findall(r"^  (You|Opponent): (\d+) -> (\d+) LP$", text, re.M):
                        self.assertEqual(int(before), life[who], text[-600:])
                        life[who] = int(after)
                    self.assertEqual(life, {"You": one, "Opponent": two})
                    self.assertEqual(re.findall(r"^=== Turn (\d+): (\w+) ===$", text, re.M), [(str(n + 1), ("You", "Opponent")[(n + int(seed)) % 2]) for n in range(turn)])
                    self.assertTrue(text.rstrip().splitlines()[-1].startswith({1: "=== You win", 2: "=== The opponent wins", 3: "=== Nobody wins"}[result]), text[-200:])
                    self.assertIn("Opponent (computer) weighs its moves:", text)
                    self.assertNotIn("You (computer)", text)
                    for weighed in re.findall(r"weighs its moves:\n((?:    [> ] .*\n)+)", text):
                        self.assertEqual(weighed.count("    > "), 1, weighed)
                    # the number of cards in a hand is that of the cards it names
                    for hand, cards_in in re.findall(r"^    Hand \((\d+)\): (.*)$", text, re.M):
                        self.assertEqual(int(hand), 0 if cards_in == "none" else sum(int((re.match(r"(\d+)x ", c) or [0, 1])[1]) for c in cards_in.split(", ")))


if __name__ == "__main__":
    unittest.main()
