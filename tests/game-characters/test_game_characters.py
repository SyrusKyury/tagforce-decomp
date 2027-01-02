"""Characters of the player: what the page makes of a patch, and the game's own code with the file the page makes, as a 32-bit program made by the runner of tests/pointer."""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tests/pointer"))
import run  # noqa: E402

NEEDED = os.environ.get("GAME_CARDS_REQUIRED") == "1"        # set in CI: a missing tool is a failure there


class CharacterTests(unittest.TestCase):
    maxDiff = None

    def need(self, why):
        if why:
            if NEEDED:
                self.fail(why)
            self.skipTest("NOT RUN: " + why)

    def test_what_the_page_makes(self):
        self.need(None if shutil.which("node") else "needs node")
        done = subprocess.run(["node", str(HERE / "check.js")], capture_output=True, text=True)
        self.assertEqual((done.returncode, done.stdout), (0, "ok\n"), done.stderr)

    def test_the_game(self):
        self.need(run.missing_tools() or (None if shutil.which("node") else "needs node"))
        folder = HERE / "game"
        suite = json.loads((folder / "suite.json").read_text(encoding="utf-8"))
        sources = [ROOT / s for s in suite["sources"]]
        with tempfile.TemporaryDirectory() as made, tempfile.TemporaryDirectory() as tmp:
            subprocess.run(["node", str(HERE / "make.js"), made], check=True)
            suite["flags"].append(f"-I{made}")
            for standard in run.STANDARDS:
                self.assertEqual(run.build(suite, folder, Path(tmp), standard, sources), "")
                code, output = run.execute(Path(tmp) / "test")
                self.assertEqual(code, 0, output)
            for mutant in suite["mutants"]:
                with self.subTest(mutant["name"]):
                    self.assertIsNone(run.check_mutant(suite, folder, sources, Path(tmp), mutant))

    def test_pictures_of_the_author(self):
        for tool in ("node", "gcc"):
            if not shutil.which(tool):
                self.fail(tool + " is missing") if os.environ.get("GAME_CARDS_REQUIRED") == "1" else self.skipTest("NOT RUN: needs " + tool)
        with tempfile.TemporaryDirectory() as tmp:
            made, program, here = Path(tmp) / "looks.bin", Path(tmp) / "test", Path(__file__).resolve().parent / "looks"
            for command in (["node", str(here / "make.js"), str(made)], ["gcc", "-std=gnu99", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined", "-iquote", str(ROOT / "include"), str(here / "test_looks.c"), str(ROOT / "platform/pc/looks.c"), str(ROOT / "platform/pc/pictures.c"), str(ROOT / "platform/pc/sharp.c"), "-lpng", "-o", str(program)], [str(program), str(made)]):
                done = subprocess.run(command, capture_output=True, text=True, env={**os.environ, "ASAN_OPTIONS": "detect_leaks=0"})
                self.assertEqual(done.returncode, 0, done.stdout + done.stderr)


if __name__ == "__main__":
    unittest.main()
