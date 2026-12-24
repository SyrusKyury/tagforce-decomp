"""The shop of the game with packs of the player, as a 32-bit program made by the runner of tests/pointer. (S01 and S03 of F434)"""
import json
import os
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tests/pointer"))
import run  # noqa: E402

NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"        # set in CI: a missing tool is a failure there


class ShopKindTests(unittest.TestCase):
    def test_the_shop_with_packs_of_the_player(self):
        if run.missing_tools():
            if NEEDED:
                self.fail(run.missing_tools())
            self.skipTest("NOT RUN: " + run.missing_tools())
        folder = HERE / "shop"
        suite = json.loads((folder / "suite.json").read_text(encoding="utf-8"))
        sources = [ROOT / s for s in suite["sources"]]
        with tempfile.TemporaryDirectory() as tmp:
            for standard in run.STANDARDS:
                self.assertEqual(run.build(suite, folder, Path(tmp), standard, sources), "")
                code, output = run.execute(Path(tmp) / "test")
                self.assertEqual(code, 0, output)
            for mutant in suite["mutants"]:
                self.assertIsNone(run.check_mutant(suite, folder, sources, Path(tmp), mutant))


if __name__ == "__main__":
    unittest.main()
