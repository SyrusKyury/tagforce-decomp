#!/usr/bin/env python3
"""What the deck builder reads from a disc, with an invented one (make_disc.py). The page itself: page_check.py. usage: test_deck_builder.py"""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import make_disc  # noqa: E402

SITE = make_disc.SITE
WRONG = (("the readings stay in the names", "if (c === 82) { ruby = true; continue; }", ""), ("the first color for the second", "colors[bits >>> 2 * k & 3]", "colors[1 - (bits >>> 2 * k & 1)]"),
         ("a list of pictures is taken for a picture", "if (chunk >>> 31)", "if (false)"), ("cards that are not in the game", "if (!(a >>> 31) || !frame)", "if (!frame)"), ("? is a number", "n === 0x1FF ? -1 :", ""),
         ("the lower part of the picture is missing", "[0, 60, 48, 18, 80, 0], ", ""))


class DiscTests(unittest.TestCase):
    def test_the_cards_of_a_disc(self):
        if not shutil.which("node"):
            if os.environ.get("GAME_CARDS_REQUIRED") == "1":
                self.fail("needs node")
            self.skipTest("needs node")
        with tempfile.TemporaryDirectory() as tmp:
            disc = Path(tmp) / "game.iso"
            make_disc.make(disc)
            code = (SITE / "disc_cards.js").read_text(encoding="utf-8")
            check = (HERE / "check.js").read_text(encoding="utf-8").replace('path.join(__dirname, "../../duel/release/browser-solo")', "process.argv[3]")
            (Path(tmp) / "check.js").write_text(check, encoding="utf-8")
            shutil.copy(SITE / "game_cards.json", tmp)

            def run(text):
                (Path(tmp) / "disc_cards.js").write_text(text, encoding="utf-8")
                return subprocess.run(["node", str(Path(tmp) / "check.js"), str(disc), tmp], capture_output=True, text=True, timeout=120)
            done = run(code)
            self.assertEqual((done.returncode, done.stdout), (0, "ok\n"), done.stderr)
            for name, old, new in WRONG:
                with self.subTest(name):
                    self.assertEqual(code.count(old), 1)
                    self.assertNotEqual(run(code.replace(old, new)).returncode, 0, "this wrong version passes")


if __name__ == "__main__":
    unittest.main()
