#!/usr/bin/env python3
"""Two copies of the game's wireless code and duel engine play each other over a link (link_test.c). usage: test_online.py"""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import build  # noqa: E402

GAME = ["src/BOOT/net_main.c", "src/BOOT/net_ctl.c", "src/BOOT/net_match.c", "src/BOOT/netsync.c", "src/BOOT/heap.c", "platform/pc/adhoc.c"]


class Online(unittest.TestCase):
    def play(self, program, tmp, deck, first, duels, lag=0, stalls=0, person=False):
        """`deck`: a deck of arena_cards.js, or a number: cards made by chance from it."""
        cards = Path(tmp) / "cards.bin"
        made = ["random_cards.js", cards, deck, 60] if isinstance(deck, int) else ["arena_cards.js", cards, *([deck] if deck != "strong" else [])]
        count = subprocess.run(["node", *map(str, [build.HERE / made[0], *made[1:]])], check=True, capture_output=True, text=True).stdout.strip()
        logs = [Path(tmp) / "host.log", Path(tmp) / "guest.log"]
        args = (program, cards, 60 if isinstance(deck, int) else count, first, duels, lag, stalls, *logs, *(["person"] if person else []))
        done = subprocess.run([str(x) for x in args], capture_output=True, text=True, timeout=900)
        host, guest = (p.read_text().splitlines() for p in logs)
        for a, b in zip(host, guest):
            self.assertEqual(a, b, done.stdout[-500:])
        self.assertEqual((done.returncode, len(host)), (0, len(guest)), done.stdout[-1500:])
        return sum(" end 1:" in line for line in host)

    def test_two_games_stay_the_same(self):
        with tempfile.TemporaryDirectory() as tmp:
            program = Path(tmp) / "link"
            if build.build(program, HERE / "link_test.c", GAME) is None:
                self.skipTest("no i386 linker")
            for deck, duels, more in (("strong", 6, {}), ("strong", 2, {"lag": 12, "stalls": 200}), ("strong", 6, {"person": True}), ("fusion", 4, {"person": True}), ("gifts", 4, {}), (31, 2, {}), (93, 1, {"person": True}), (155, 1, {"person": True, "first": 157})):      # the last: 40 messages at once
                more = dict(more)
                with self.subTest(deck=deck, **more):
                    self.assertEqual(self.play(program, tmp, deck, more.pop("first", 1), duels, **more), duels)
            for n in range(12):              # the blocks before a duel, on a slow line: a step of them could be missed, once in 16 times
                with self.subTest(slow=n):
                    self.assertEqual(self.play(program, tmp, "strong", 1, 1, lag=12, stalls=200), 1)


if __name__ == "__main__":
    unittest.main()
