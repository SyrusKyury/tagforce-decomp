#!/usr/bin/env python3
"""What the deck builder makes of an answer of the card database, with an invented one (made_up.py). The page itself: page_check.py. usage: test_deck_builder.py"""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import made_up  # noqa: E402

WRONG = (("? is a number", 'typeof n === "number" && n >= 0 ? n : -1', "Number(n)"), ("a type of two words is not known", ".replace(/[^a-z]/g, \"\")", ""), ("cards that are not in the game", "want.has(number) && ", ""),
         ("a password of another picture", "...(c.card_images || []).map((i) => i.id)", ""), ("a Fusion with an effect has none", "/effect|flip/i.test(words)", "/effect|flip/i.test(kind)"), ("a Trap is a Spell", "spell ? 2 : 3", "2"))


class FactsTests(unittest.TestCase):
    def test_the_cards_of_an_answer(self):
        if not shutil.which("node"):
            if os.environ.get("GAME_CARDS_REQUIRED") == "1":
                self.fail("needs node")
            self.skipTest("needs node")
        with tempfile.TemporaryDirectory() as tmp:
            answer, facts = Path(tmp) / "answer.json", Path(tmp) / "card_facts.js"
            made_up.make(answer)
            code = (made_up.SITE / "card_facts.js").read_text(encoding="utf-8")

            def run(text):
                facts.write_text(text, encoding="utf-8")
                return subprocess.run(["node", str(HERE / "check.js"), str(answer), str(facts)], capture_output=True, text=True, timeout=120)
            done = run(code)
            self.assertEqual((done.returncode, done.stdout), (0, "ok\n"), done.stderr)
            for name, old, new in WRONG:
                with self.subTest(name):
                    self.assertEqual(code.count(old), 1)
                    self.assertNotEqual(run(code.replace(old, new)).returncode, 0, "this wrong version passes")


if __name__ == "__main__":
    unittest.main()
