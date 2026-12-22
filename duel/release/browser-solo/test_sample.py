import base64
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]


class SampleTests(unittest.TestCase):
    def test_the_sample_catalog_is_what_the_compiler_makes_from_the_fixture_cards(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "x.tfcards"
            subprocess.run([sys.executable, str(REPO / "duel" / "content" / "compile" / "compile_catalog.py"),
                            str(REPO / "duel" / "catalog" / "fixtures" / "cards"), str(out)], check=True, capture_output=True)
            self.assertEqual(out.read_bytes(), (HERE / "sample.tfcards").read_bytes())

    def test_the_broken_catalog_is_what_the_compiler_makes_from_its_cards(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "x.tfcards"
            subprocess.run([sys.executable, str(REPO / "duel" / "content" / "compile" / "compile_catalog.py"), str(HERE / "fixtures" / "broken"),
                            str(out)], check=True, capture_output=True)
            self.assertEqual(out.read_bytes(), (HERE / "broken.tfcards").read_bytes())

    def test_the_page_embeds_the_same_sample(self):
        page = (HERE / "index.html").read_text(encoding="utf-8")
        m = re.search(r'<script id="sample" type="text/plain">([^<]+)</script>', page)
        self.assertIsNotNone(m)
        self.assertEqual(base64.b64decode(m.group(1)), (HERE / "sample.tfcards").read_bytes())

    def test_the_sample_holds_no_game_data(self):
        data = (HERE / "sample.tfcards").read_bytes()
        self.assertTrue(data.startswith(b"TFCC"))
        self.assertLess(len(data), 16384)


if __name__ == "__main__":
    unittest.main()
