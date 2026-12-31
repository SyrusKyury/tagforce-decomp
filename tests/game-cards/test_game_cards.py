import os
import re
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


WINDOW = """const m = new WebAssembly.Module(require('fs').readFileSync(process.argv[1])), asked = [], env = {};
for (const i of WebAssembly.Module.imports(m)) env[i.name] = (...a) => { if (i.name === 'func_08822838') asked.push(...a.slice(1)); return 0; };
const e = new WebAssembly.Instance(m, { env }).exports;
e.dd_ev_49(7, 0xF7, 1 << 16 | 37);
process.stdout.write(JSON.stringify(asked));"""


class GameCardTests(unittest.TestCase):
    def test_no_free_number_is_mentioned_by_the_game(self):
        self.assertEqual(free_card_ids.main(["x"]), 0)
        self.assertEqual(len(free_card_ids.table()), 828 + 1231)      # entries may become 0, never go away

    def test_the_position_window_shows_the_card_it_is_asked_for(self):
        """The engine packs the card and a flag in one word. In wasm a function trusts its caller to cut a 16-bit argument."""
        node, clang, linker = shutil.which("node"), build.tool("clang"), build.tool("wasm-ld")
        if not (node and clang and linker):
            if NEEDED:
                self.fail("node, clang or wasm-ld is missing")
            self.skipTest("NOT RUN: node, clang or wasm-ld is missing")
        with tempfile.TemporaryDirectory() as tmp:
            unit = f"{tmp}/unit.o"
            subprocess.run([clang, "--target=wasm32", "-O1", "-ffreestanding", "-fno-builtin", "-std=gnu89", "-w", "-Wno-int-conversion", "-DNON_MATCHING",
                            f"-I{ROOT / 'include'}", "-c", str(ROOT / "src/libduel_draw/dd_event_cmd.c"), "-o", unit], check=True, capture_output=True)
            link = [linker, "--no-entry", "--export=dd_ev_49", "--import-undefined", "--error-limit=0", unit, "-o", f"{tmp}/w.wasm"]
            # the other files of the module: their functions come from the script, their variables are zeros
            data = sorted(set(re.findall(r"undefined symbol: (\w+)", subprocess.run(link, capture_output=True, text=True).stderr)))
            Path(f"{tmp}/data.c").write_text("".join(f"int {n}[1024];\n" for n in data), encoding="ascii")
            subprocess.run([clang, "--target=wasm32", "-w", "-c", f"{tmp}/data.c", "-o", f"{tmp}/data.o"], check=True)
            subprocess.run([*link, f"{tmp}/data.o"], check=True, capture_output=True)
            done = subprocess.run([node, "-e", WINDOW, f"{tmp}/w.wasm"], capture_output=True, text=True)
            self.assertEqual(done.stdout, "[37,1]", done.stderr)

    def test_the_lua_of_the_game_runs_the_examples_of_the_reference(self):
        done = subprocess.run([sys.executable, str(HERE / "script_test.py")], capture_output=True, text=True)
        if done.returncode == 2 and not NEEDED:
            self.skipTest(done.stdout)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)

    def test_the_records_of_cards_without_a_place_go_at_the_end_of_the_file_of_a_save(self):
        compiler = shutil.which("gcc") or shutil.which("clang")
        if compiler is None or sys.platform == "win32":
            self.skipTest("NOT RUN: no C compiler")
        with tempfile.TemporaryDirectory() as tmp:
            subprocess.run([compiler, "-std=gnu11", str(HERE / "save_tail.c"), "-o", f"{tmp}/save_tail"], check=True, capture_output=True)
            done = subprocess.run([f"{tmp}/save_tail", tmp], capture_output=True, text=True)
            self.assertEqual((done.returncode, done.stdout), (0, "ok\n"), done.stderr)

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
            self.assertEqual(done.stdout.count("PASS "), 20, done.stdout)


if __name__ == "__main__":
    unittest.main()
