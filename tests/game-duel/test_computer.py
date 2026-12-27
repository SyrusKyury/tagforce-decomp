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
    return subprocess.run([str(a) for a in args], capture_output=True, text=True, timeout=600, errors="replace")


class ComputerTests(unittest.TestCase):
    def test_positions(self):
        """One turn of the computer from positions that it once played badly (turn_scenes.h)."""
        with tempfile.TemporaryDirectory() as tmp:
            turn = Path(tmp) / "turn"
            if build.build(turn, "turn_test.c") is None:
                self.skipTest("gcc and ld for i386 are missing")
            run("node", HERE / "arena_cards.js", Path(tmp) / "cards.bin", "turn")
            done = run(turn, Path(tmp) / "cards.bin")
            self.assertEqual(done.returncode, 0, done.stdout)

    def test_duels(self):
        with tempfile.TemporaryDirectory() as tmp:
            arena, cards = Path(tmp) / "arena", Path(tmp) / "cards.bin"
            if not shutil.which("node") or build.build(arena, "arena.c") is None:
                if NEEDED:
                    self.fail("node, or gcc and ld for i386, is missing")
                self.skipTest("NOT RUN: node, or gcc and ld for i386, is missing")
            count = run("node", HERE / "arena_cards.js", cards).stdout.strip()
            for votes, winner in (("1", 0), ("2", 1)):
                done = run(arena, cards, count, 1, 60, votes)       # nobody tries his moves: only what a card's effect is worth
                self.assertEqual(done.returncode, 0, done.stdout)
                wins = [int(n) for n in re.search(r"first (\d+) second (\d+)", done.stdout).groups()]
                self.assertGreaterEqual(wins[winner], 54, done.stdout)
            # the one that tries its moves (include/host_think.h): a deck of weak monsters with strong effects, and the first one
            self.assertEqual(run("node", HERE / "arena_cards.js", cards, "weak").stdout.strip(), count)
            for thinks, winner in (("1", 0), ("2", 1)):
                done = run(arena, cards, count, 1, 24, 3, thinks)
                self.assertEqual(done.returncode, 0, done.stdout)
                wins = [int(n) for n in re.search(r"first (\d+) second (\d+)", done.stdout).groups()]
                self.assertGreaterEqual(wins[winner], 15, done.stdout)
            # the one that plans his attacks (include/host_battle.h), with monsters that are better left alone
            self.assertEqual(run("node", HERE / "arena_cards.js", Path(tmp) / "traps.bin", "traps").stdout.strip(), count)
            for battle, winner in (("1", 0), ("2", 1)):
                done = run(arena, Path(tmp) / "traps.bin", count, 1, 100, 3, 0, "n", 90, battle)
                self.assertEqual(done.returncode, 0, done.stdout)
                wins = [int(n) for n in re.search(r"first (\d+) second (\d+)", done.stdout).groups()]
                self.assertGreaterEqual(wins[winner], 53, done.stdout)
            plain, tried = (re.sub(r" trials.*", "", run(arena, cards, count, 1, 12, 3, t, "x").stdout) for t in (0, 7))
            self.assertEqual(plain, tried, "a trial leaves something behind in the duel")
            played = run(arena, cards, count, 1, 12, 3, 3, "x").stdout
            number = {int(a): b for a, b in re.findall(r"^slot (\d+) (\d+)", played, re.M)}
            life, who, comes = [8000, 8000], 0, {0: [], 1: []}
            for kind, *n in (line.split() for line in played.splitlines()):
                if kind == "lp":
                    life[int(n[0])] = int(n[2])
                elif kind == "duel":
                    life = [8000, 8000]
                elif kind == "turn":
                    who = int(n[0])
                elif kind == "move" and n[0] in (number[0], number[1]) and n[1] in ("11", "27") and int(n[2]) % 16 < 5:
                    comes[n[0] == number[1]].append((n[3], life[who]))
            # one gives itself up for two others, the other pays 5000 life points for a strong one: Summoned in attack position and used, when that can be paid
            self.assertLessEqual(sum(look != "1" for look, _ in comes[0]) * 8, len(comes[0]), comes)       # now and then it is better Set
            self.assertEqual({look for look, lp in comes[1] if lp > 5000}, {"1"}, comes)
            for slot, times in ((0, sum(look == "1" for look, _ in comes[0])), (1, sum(lp > 5000 for _, lp in comes[1]))):
                self.assertGreater(times, 5)
                self.assertGreaterEqual(len(re.findall(rf"^use {number[slot]} ", played, re.M)), times)
            for seed in range(1, 7):
                with self.subTest(cards=seed):
                    self.assertEqual(run("node", HERE / "random_cards.js", cards, seed * 31, 60).returncode, 0)
                    done = run(arena, cards, 60, 31, 3, 3, 3)
                    self.assertEqual(done.returncode, 0, done.stdout[-400:])
                    self.assertNotIn("no card added", done.stdout)


if __name__ == "__main__":
    unittest.main()
