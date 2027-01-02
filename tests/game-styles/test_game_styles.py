"""What the player wears: the list the page makes, its copy for a game without patches, and the code that reads it, as a 32-bit program."""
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
MAKE = """const { S, on, header, target } = require(process.argv[1]), fs = require("fs");
S.know([{ id: "custom.cape", number: 60, name: "Cape" }, { id: "custom.mask", number: 61, name: "Mask", kind: "head" }, { id: "custom.coat", number: 62, name: "Coat", kind: "clothes" }, { id: "custom.wig", number: 63, name: "Wig", kind: "hair" }]); const made = S.build(new Map(JSON.parse(process.argv[2])), on); if (process.argv[3]) fs.writeFileSync(process.argv[3], made.bytes);
console.log(JSON.stringify({ out: made.out, same: fs.readFileSync(target, "utf8").replace(/\\r/g, "") === header, numbers: S.GAME.map((s) => s.number) }));"""


class StyleTests(unittest.TestCase):
    def need(self, why):
        if why:
            if NEEDED:
                self.fail(why)
            self.skipTest("NOT RUN: " + why)

    def made(self, changes, target=""):
        self.need(None if shutil.which("node") else "needs node")
        done = subprocess.run(["node", "-e", MAKE, str(HERE / "make.js"), json.dumps(changes), str(target)], capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stderr)
        return json.loads(done.stdout)

    def test_the_copy_in_the_game_is_this_list(self):
        made = self.made([])
        self.assertTrue(made["same"], "run: node tests/game-styles/make.js")
        self.assertEqual(made["out"], [])
        self.assertEqual(len(set(made["numbers"])), len(made["numbers"]))

    def test_the_game(self):
        self.need(run.missing_tools())
        sources = [ROOT / "platform/pc/styles.c"]
        with tempfile.TemporaryDirectory() as tmp:
            own = Path(tmp) / "styles.bin"
            self.made([["game.ra-yellow", {"id": "game.ra-yellow", "name": "Sun", "condition": [{"is": "rank-won", "rank": "yellow", "least": 3}]}], ["game.character-2", {"id": "game.character-2", "open": True}],
                       ["game.obelisk-blue", {"id": "game.obelisk-blue", "price": 500, "sale_price": 200, "sale_from": "12-24", "sale_to": "12-26", "condition": [{"is": "rank-won", "rank": "blue", "least": 20}]}],
                       ["game.head-2", {"id": "game.head-2", "price": 1000, "sale_only": True, "sale_from": "12-24", "sale_to": "12-26"}],
                       ["game.head-3", {"id": "game.head-3", "price": 1000, "condition": [{"is": "event", "event": "me.gone"}]}], ["custom.cape", {"id": "custom.cape", "name": "Cape", "open": True}], ["custom.mask", {"id": "custom.mask", "name": "Mask", "kind": "head", "open": True}], ["custom.coat", {"id": "custom.coat", "name": "Coat", "kind": "clothes", "open": True}], ["custom.wig", {"id": "custom.wig", "name": "Wig", "kind": "hair"}], ["game.shop", {"id": "game.shop", "poor": "No!"}]], own)
            good = own.read_bytes()
            for name, data, flags in (("good", good, ["-DOWN"]), ("short", good[:-1], []), ("number", good[:1040] + b"\xff" + good[1041:], []), ("version", good[:4] + b"\1" + good[5:], [])):
                folder = Path(tmp) / name
                folder.mkdir()
                (folder / "made.h").write_text("static const unsigned char made[] = {" + ",".join(map(str, data)) + "};\n")
                suite = {"sources": ["platform/pc/styles.c"], "tests": ["styles_test.c"], "flags": ["-Itests/game-cards/shim", f"-I{folder}", "-Iplatform/pc", "-Wno-unused-function", "-Wno-address", *flags]}
                for standard in run.STANDARDS:
                    with self.subTest(name + " " + standard):
                        self.assertEqual(run.build(suite, HERE, folder, standard, sources), "")
                        code, output = run.execute(folder / "test")
                        self.assertEqual(code, 0, output)

    def test_what_is_not_installed(self):
        made = self.made([["game.ra-yellow", {"id": "game.ra-yellow", "condition": [{"is": "event", "event": "me.gone"}]}]])
        self.assertEqual(made["out"], [["Ra Yellow", "the event me.gone is not installed"]])


if __name__ == "__main__":
    unittest.main()
