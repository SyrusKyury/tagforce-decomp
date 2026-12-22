import shutil
import tempfile
import unittest
from pathlib import Path

import check_cards

CARDS = Path(__file__).resolve().parent.parent / "fixtures" / "cards"


class CheckTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name) / "cards"
        shutil.copytree(CARDS, self.root)

    def test_the_example_cards_have_no_problem(self):
        status, text = check_cards.check(self.root, 10)
        self.assertEqual(status, 0, text)
        self.assertIn("10 duels played, 0 problems", text)

    def test_every_kind_of_mistake_is_reported_together(self):
        (self.root / "surge" / "card.toml").write_text("id = 5")                      # shape
        p = self.root / "trade" / "effect-trade.lua"
        p.write_text(p.read_text().replace("Cost.discard(1)", "Cost.discard(9)"))     # refused when it loads
        p = self.root / "greeter" / "effect-welcome.lua"
        p.write_text(p.read_text().replace("ctx:gain_lp(ctx.controller, 300)", "ctx:gain_lp(ctx.controller, nil)"))    # fails in a duel
        status, text = check_cards.check(self.root, 40)
        self.assertEqual(status, 1)
        self.assertRegex(text, r"surge: .*id")
        self.assertRegex(text, r"lab\.trade: .*Cost\.discard")
        self.assertRegex(text, r"effects failed, the last: .*gain_lp")


if __name__ == "__main__":
    unittest.main()
