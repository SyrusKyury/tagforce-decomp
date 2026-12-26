"""The computer player with the player's own cards: whole duels of two computers with the same deck, one that weighs what the cards do and one that has only
the game's own lists (arena.c, include/host_computer.h); and duels with cards made by chance, which all come to an end."""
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

NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"


def run(*args):
    return subprocess.run([str(a) for a in args], capture_output=True, text=True, timeout=300, errors="replace")


class ComputerTests(unittest.TestCase):
    def test_duels(self):
        with tempfile.TemporaryDirectory() as tmp:
            arena, cards = Path(tmp) / "arena", Path(tmp) / "cards.bin"
            if not shutil.which("node") or build.build(arena, "arena.c") is None:
                if NEEDED:
                    self.fail("node, or gcc and ld for i386, is missing")
                self.skipTest("NOT RUN: node, or gcc and ld for i386, is missing")
            count = run("node", HERE / "arena_cards.js", cards).stdout.strip()
            for votes, winner in (("1", 0), ("2", 1)):
                done = run(arena, cards, count, 1, 60, votes)
                self.assertEqual(done.returncode, 0, done.stdout)
                wins = [int(n) for n in re.search(r"first (\d+) second (\d+)", done.stdout).groups()]
                self.assertGreaterEqual(wins[winner], 54, done.stdout)
            for seed in range(1, 7):
                with self.subTest(cards=seed):
                    self.assertEqual(run("node", HERE / "random_cards.js", cards, seed * 31, 60).returncode, 0)
                    done = run(arena, cards, 60, 31, 8, 3)
                    self.assertEqual(done.returncode, 0, done.stdout[-400:])
                    self.assertNotIn("no card added", done.stdout)


if __name__ == "__main__":
    unittest.main()
