#!/usr/bin/env python3
"""Two copies of the game's wireless code and duel engine play each other over a link (link_test.c), and come from the screens before a duel into it (start_test.c). usage: test_online.py"""
import itertools
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE.parent))
import build  # noqa: E402

GAME = ["src/BOOT/net_main.c", "src/BOOT/net_ctl.c", "src/BOOT/net_match.c", "src/BOOT/netsync.c", "src/BOOT/heap.c", "platform/pc/adhoc.c"]


class Online(unittest.TestCase):
    def play(self, program, tmp, deck, first, duels, lag=0, stalls=0, person=False, scenes=None):
        """`deck`: a deck of arena_cards.js, or a number: cards made by chance from it."""
        cards = Path(tmp) / "cards.bin"
        made = ["random_cards.js", cards, deck, 60] if isinstance(deck, int) else ["arena_cards.js", cards, *([deck] if deck != "strong" else [])]
        count = subprocess.run(["node", *map(str, [build.HERE / made[0], *made[1:]])], check=True, capture_output=True, text=True).stdout.strip()
        logs = [Path(tmp) / "host.log", Path(tmp) / "guest.log"]
        args = (program, cards, 60 if isinstance(deck, int) else count, first, duels, lag, stalls, *logs, *(["person", *(scenes or ())] if person or scenes else []))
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
            for scenes in ((60, 3), (3, 60)):                    # one computer draws much slower
                with self.subTest(scenes=scenes):
                    self.assertEqual(self.play(program, tmp, "strong", 1, 2, scenes=scenes), 2)

    def test_a_lost_message_comes_again(self):
        if not shutil.which("gcc"):
            self.skipTest("no gcc")
        with tempfile.TemporaryDirectory() as tmp:
            program = self.start(tmp)
            for speed, lose in itertools.product(((100, 100), (100, 25), (25, 100)), (2, 10)):
                with self.subTest(speed=speed, lose=lose):
                    done = subprocess.run([str(x) for x in (program, *speed, 3, 200, 200, 0, 1, 0, lose)], capture_output=True, text=True, timeout=60)
                    self.assertEqual(done.returncode, 0, done.stdout)
                    self.assertIn("did not arrive, said again", done.stdout)

    def test_the_console_says_why_a_duel_waits(self):
        if not shutil.which("gcc"):
            self.skipTest("no gcc")
        with tempfile.TemporaryDirectory() as tmp:
            subprocess.run(["gcc", "-std=gnu99", "-Wall", "-iquote", ROOT / "include", HERE / "watch_test.c", ROOT / "platform/pc/online_watch.c", "-o", Path(tmp) / "watch"], check=True)
            lines = subprocess.run([Path(tmp) / "watch"], check=True, capture_output=True, text=True).stdout.splitlines()
        self.assertEqual(lines[0], "online: turn 1 took 10 s at 30 frames a second: 3 s of scenes here, 5 s until the other side was ready, 1 s to choose here, 0 s for the rest")
        self.assertIn("online: nothing has moved for 15 s. State: turn 1 phase 1 ", lines[1])
        self.assertTrue(lines[1].endswith(" flags 0 flags1 20000 flags2 0"), lines[1])
        self.assertEqual(lines[2], "online: last messages, > to the other, < from him, 20 in all:" + "".join(f" {'<>'[i % 2]}7,{i:x},2,3" for i in range(4, 19)) + " >8")
        self.assertEqual(len(lines), 3)                          # once, however long it stands still

    def start(self, tmp):
        """start_test.c with the game's screens. What these ask of the game for sound and pictures says 0."""
        flags = ["-O1", "-w", "-fcommon", "-fno-strict-aliasing", "-fno-builtin", "-ffunction-sections", "-fdata-sections"]
        run = lambda *a: subprocess.run([str(x) for x in a], capture_output=True, text=True, check=True)  # noqa: E731
        objects = []
        for source in ("src/libduel_mgr/dmgr_janken.c", "src/libduel_mgr/dmgr_partner.c", "src/BOOT/netsync.c", "platform/pc/adhoc.c", "tests/game-duel/online/start_test.c"):
            objects.append(Path(tmp) / (Path(source).stem + ".o"))
            run("gcc", *flags, *(["-std=gnu89", "-DNON_MATCHING", "-I", ROOT / "include"] if source.startswith("src") else ["-std=gnu99", "-iquote", ROOT / "include"]), "-c", ROOT / source, "-o", objects[-1])
        link = ["gcc", "-Wl,--gc-sections,-z,muldefs", *map(str, objects)]
        missing = sorted(set(re.findall(r"undefined reference to [`'](\w+)'", subprocess.run([*link, "-o", str(Path(tmp) / "none")], capture_output=True, text=True).stderr)))
        (Path(tmp) / "quiet.c").write_text("".join(f"long {name}() {{ return 0; }}\n" for name in missing))
        run(*link, "-w", Path(tmp) / "quiet.c", "-o", Path(tmp) / "start")
        return Path(tmp) / "start"

    def test_computers_of_other_speed_come_to_the_duel(self):
        if not shutil.which("gcc"):
            self.skipTest("no gcc")
        with tempfile.TemporaryDirectory() as tmp:
            program = self.start(tmp)
            for speed, lag, load, hands, hitch in itertools.product(((100, 100), (100, 40), (40, 100), (100, 20), (10, 100)), (1, 12), ((200, 200), (600, 100), (100, 900)), ((0, 1), (1, 0)), (0, 40)):
                with self.subTest(speed=speed, lag=lag, load=load, hands=hands, hitch=hitch):
                    done = subprocess.run([str(x) for x in (program, *speed, lag, *load, *hands, hitch)], capture_output=True, text=True, timeout=60)
                    self.assertEqual((done.returncode, done.stdout), (0, ""))


if __name__ == "__main__":
    unittest.main()
