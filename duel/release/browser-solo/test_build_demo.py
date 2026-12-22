import os
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import build_demo
import check_solo


class BuildDemoTests(unittest.TestCase):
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
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(check_solo, "emcc_build", side_effect=fake):
            ok, _ = build_demo.build(Path(tmp) / "demo", {})
            self.assertTrue(ok)
            self.assertEqual((Path(tmp) / "demo" / "solo.js").read_text(), "// wasm")
            self.assertIn("createSolo", (Path(tmp) / "demo" / "index.html").read_text())
            self.assertIn("TFCompile", (Path(tmp) / "demo" / "compile_catalog.js").read_text())

    def test_the_exported_functions_are_the_ones_the_page_calls(self):
        page = (Path(build_demo.HERE) / "index.html").read_text()
        for name in ("_tf1_solo_run", "_tf1_tag_run", "_tf1_catalog_run", "_malloc", "_free"):
            self.assertIn(name, ",".join(check_solo.WEB_FLAGS))
        for call in ("m._tf1_solo_run", "m._tf1_tag_run", "m._tf1_catalog_run", "tf1_custom_run"):
            self.assertIn(call, page)


if __name__ == "__main__":
    unittest.main()
