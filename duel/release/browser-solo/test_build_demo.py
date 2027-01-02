import json
import struct
import base64
import os
import re
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import build_demo
import check_solo


class BuildDemoTests(unittest.TestCase):
    def test_the_sheet_of_icons_has_a_place_for_every_name(self):
        """A name that is added without tools/choice_icons.py moves the pictures of all others."""
        here = Path(__file__).resolve().parent
        count = len(set(json.loads((here / "choice_icons.json").read_text(encoding="utf-8")).values()))
        width, height = struct.unpack(">II", (here / "choice_icons.png").read_bytes()[16:24])
        self.assertEqual((width, height), (12 * 51, -(-count // 12) * 51))

    def test_without_emcc_nothing_is_written_and_the_exit_code_is_two(self):
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(build_demo, "find_env", return_value=None):
            out = Path(tmp) / "demo"
            self.assertEqual(build_demo.main(["x", str(out)]), 2)
            self.assertFalse(out.exists())

    def test_usage_is_refused_with_two(self):
        self.assertEqual(build_demo.main(["x"]), 2)

    def test_a_failed_compile_is_reported_and_leaves_no_page(self):
        class Bad:
            returncode = 1
            stderr = "boom"
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(check_solo, "emcc_build", return_value=Bad()):
            ok, err = build_demo.build(Path(tmp) / "demo", {})
            self.assertFalse(ok)
            self.assertIn("boom", err)
            self.assertFalse((Path(tmp) / "demo" / "index.html").exists())

    def test_a_good_compile_copies_the_script_and_the_page(self):
        class Good:
            returncode = 0
            stderr = ""

        def fake(env, js, flags):
            Path(js).write_text("// wasm")
            return Good()

        def fake_lab(out):                                   # the engine of the game needs clang: tests/game-duel builds it
            (out / "lab_wasm.js").write_text('var TF_LAB = "";\n')
            return True
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(check_solo, "emcc_build", side_effect=fake), mock.patch.object(build_demo, "build_lab", side_effect=fake_lab), mock.patch.object(build_demo, "build_at3", return_value=False):
            ok, _ = build_demo.build(Path(tmp) / "demo", {})
            self.assertTrue(ok)
            self.assertEqual((Path(tmp) / "demo" / "solo.js").read_text(), "// wasm")
            self.assertIn("createSolo", (Path(tmp) / "demo" / "index.html").read_text())
            self.assertIn("TFCompile", (Path(tmp) / "demo" / "compile_catalog.js").read_text())
            page = (Path(tmp) / "demo" / "cards.html").read_text()
            for script in re.findall(r'<script src="([^"]+)"', page):
                name, version = script.split("?v=")
                self.assertTrue((Path(tmp) / "demo" / name).exists(), script)
                self.assertRegex(version, r"^[0-9a-f]{12}$")

            def address():
                return re.search(r'"(editor\.js[^"]*)"', (Path(tmp) / "demo" / "cards.html").read_text()).group(1)
            before = address()
            build_demo.build(Path(tmp) / "demo", {})
            self.assertEqual(address(), before)                      # the same script keeps its address
            build_demo.copy_pages(Path(tmp) / "demo")
            with (Path(tmp) / "demo" / "editor.js").open("a") as f:
                f.write("// changed")
            build_demo.stamp_scripts(Path(tmp) / "demo")
            self.assertNotEqual(address(), before)
            self.assertEqual(base64.b64decode(re.search(r'"([^"]+)"', (Path(tmp) / "demo" / "card_sheet.js").read_text()).group(1)), (build_demo.HERE / "card_sheet.png").read_bytes())
            sample = re.search(r'"([^"]+)"', (Path(tmp) / "demo" / "sample_cards.js").read_text()).group(1)
            self.assertEqual(base64.b64decode(sample), (build_demo.HERE / "sample.tfcards").read_bytes())

    def test_without_the_engine_of_the_game_the_build_fails(self):
        def fake(env, js, flags):
            Path(js).write_text("// wasm")
            return mock.Mock(returncode=0, stderr="")
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(check_solo, "emcc_build", side_effect=fake), mock.patch.object(build_demo, "build_lab", return_value=False):
            ok, err = build_demo.build(Path(tmp) / "demo", {})
            self.assertFalse(ok)
            self.assertIn("clang", err)

    def test_the_exported_functions_are_the_ones_the_page_calls(self):
        page = (Path(build_demo.HERE) / "index.html").read_text()
        for name in ("_tf1_solo_run", "_tf1_tag_run", "_tf1_catalog_run", "_malloc", "_free"):
            self.assertIn(name, ",".join(check_solo.WEB_FLAGS))
        for call in ("m._tf1_solo_run", "m._tf1_tag_run", "m._tf1_catalog_run", "tf1_custom_run"):
            self.assertIn(call, page)

    def test_the_functions_of_the_card_page_are_exported(self):
        script = (Path(build_demo.HERE) / "cards.js").read_text()
        for name in ("tf1_catalog_check", "tf1_deck_run"):
            self.assertIn("_" + name, ",".join(check_solo.WEB_FLAGS))
            self.assertIn(name, script)

    def test_the_icons_of_the_filters_come_from_a_disc(self):
        import subprocess
        import sys
        done = subprocess.run([sys.executable, str(build_demo.HERE.parents[2] / "tools" / "filter_icons.py"), "selftest"], capture_output=True, text=True)
        self.assertEqual((done.returncode, done.stdout), (0, "ok\n"), done.stderr)


if __name__ == "__main__":
    unittest.main()
