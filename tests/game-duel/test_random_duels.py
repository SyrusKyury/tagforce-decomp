"""Whole duels with cards made by chance: the game's engine comes to the end of each with every card in one place, the Lua of an effect plays the same
duel as the choices it was made from, and the wasm module of the card editor's page plays the same duels as the i386 program.
RANDOM_DUELS=N tries N sets of cards instead of 6 (30 duels each)."""
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parents[1] / "tools")]
import build  # noqa: E402
import lab_build  # noqa: E402

NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"
SETS, CARDS, DUELS = int(os.environ.get("RANDOM_DUELS", "6")), "60", "30"


def run(*args):
    return subprocess.run([str(a) for a in args], capture_output=True, text=True, timeout=900, errors="replace")


class RandomDuelTests(unittest.TestCase):
    def test_whole_duels(self):
        with tempfile.TemporaryDirectory() as tmp:
            program, module, cards = Path(tmp) / "duel", Path(tmp) / "lab.wasm", Path(tmp) / "cards.bin"
            if not shutil.which("node") or build.build(program, "random_duel.c") is None or lab_build.build(module) is None:
                if NEEDED:
                    self.fail("node, gcc and ld for i386, or clang and wasm-ld for wasm32 is missing")
                self.skipTest("NOT RUN: node, gcc and ld for i386, or clang and wasm-ld for wasm32 is missing")
            done = run("node", HERE / "lab_phases.js", module)
            self.assertEqual(done.returncode, 0, done.stderr)
            for seed in (*range(1, SETS + 1), 540191):             # the last one: two cards that take each other back to the hand
                with self.subTest(cards=seed):
                    self.assertEqual(run("node", HERE / "random_cards.js", cards, seed, CARDS).returncode, 0)
                    native = run(program, cards, CARDS, 0, DUELS)
                    self.assertEqual(native.returncode, 0, native.stdout)
                    self.assertNotIn("no card added", native.stdout + native.stderr)
                    self.assertEqual(native.stdout.count(" duel "), int(DUELS), native.stdout)
                    wasm = run("node", HERE / "lab_trace.js", module, cards, CARDS, 0, DUELS)
                    traces = [re.findall(r"^(\w+) duel (\d+):.*?(\d+) events, trace (\d+)", text, re.M) for text in (native.stdout, wasm.stdout)]
                    # one without an end is stopped after a step here and after some there
                    traces = [[t[:2] if t[0] == "ENDLESS" else t for t in found] for found in traces]
                    self.assertEqual(traces[0], traces[1], wasm.stderr)
                    if seed == 1:
                        self.assertEqual(run("node", HERE / "random_cards.js", cards, seed, CARDS, "lua").returncode, 0)
                        self.assertEqual(run(program, cards, CARDS, 0, DUELS).stdout, native.stdout)


if __name__ == "__main__":
    unittest.main()
