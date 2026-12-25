"""The videos of the cards in a duel, with the game's own duel engine and its own queue of scenes (no disc): when each video is shown, that nothing of the
duel moves before it is over, and that a duel is the same with and without videos. See scenes_test.c and random_scenes.c."""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
GAME = HERE.parents[1] / "game-duel"
sys.path.insert(0, str(GAME))
import build  # noqa: E402

NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"        # set in CI: a missing tool is a failure there


def run(*args):
    return subprocess.run([str(a) for a in args], capture_output=True, text=True, timeout=900, errors="replace")


class SceneTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.tmp = Path(folder.name)
        self.cards = self.tmp / "cards.bin"

    def program(self, source):
        out = self.tmp / Path(source).stem
        if not shutil.which("node") or build.build(out, source) is None:
            if NEEDED:
                self.fail("node, or gcc and ld for i386, is missing")
            self.skipTest("NOT RUN: node, or gcc and ld for i386, is missing")
        return out

    def test_moments_and_rules(self):
        program = self.program(HERE / "scenes_test.c")
        for maker, part, scenarios in ((HERE / "cards.js", [], 18), (GAME / "cards.js", ["all"], 120)):
            with self.subTest(part=part):
                self.assertEqual(run("node", maker, self.cards).returncode, 0)
                done = run(program, self.cards, *part)
                self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
                self.assertNotIn("FAIL", done.stdout)
                self.assertEqual(done.stdout.count("PASS "), scenarios, done.stdout)

    def test_whole_duels_are_the_same_with_and_without_videos(self):
        plain, scenes = self.program("random_duel.c"), self.program(HERE / "random_scenes.c")
        for seed in (1, 2, 3):
            with self.subTest(cards=seed):
                self.assertEqual(run("node", GAME / "random_cards.js", self.cards, seed, 60).returncode, 0)
                without, done = (run(p, self.cards, 60, 0, 30) for p in (plain, scenes))
                videos = [line for line in done.stdout.splitlines() if line.startswith("videos ")]
                self.assertEqual(without.stdout.count(" duel "), 30, without.stdout)
                self.assertEqual("".join(line + "\n" for line in done.stdout.splitlines() if line not in videos), without.stdout)
                self.assertGreater(int(videos[-1].split()[1]), 500)


if __name__ == "__main__":
    unittest.main()
