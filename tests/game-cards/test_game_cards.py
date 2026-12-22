import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(ROOT / "tools"))
import build  # noqa: E402
import free_card_ids  # noqa: E402

NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"        # set in CI: a missing tool is a failure there


class GameCardTests(unittest.TestCase):
    def test_no_free_number_is_mentioned_by_the_game(self):
        self.assertEqual(free_card_ids.main(["x"]), 0)
        self.assertEqual(len(free_card_ids.table()), 828)      # entries may become 0, never go away

    def test_the_game_reads_the_cards_the_page_makes(self):
        node = shutil.which("node")
        with tempfile.TemporaryDirectory() as tmp:
            wasm = build.build(Path(tmp) / "game.wasm") if node else None
            if wasm is None:
                if NEEDED:
                    self.fail("node, clang or wasm-ld is missing")
                self.skipTest("NOT RUN: node, clang or wasm-ld is missing")
            done = subprocess.run([node, str(HERE / "check.js"), str(wasm)], capture_output=True, text=True)
            self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
            self.assertEqual(done.stdout.count("PASS "), 12, done.stdout)


if __name__ == "__main__":
    unittest.main()
