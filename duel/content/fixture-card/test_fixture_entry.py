import json
import shutil
import tempfile
import unittest
from pathlib import Path

import fixture_entry as fe

HERE = Path(__file__).parent
FOLDER = HERE / "sky-dragon"
EXPECTED = json.loads((HERE / "expected-catalog-entry.json").read_text(encoding="utf-8"))


class FixtureTests(unittest.TestCase):
    def test_the_folder_produces_exactly_the_expected_entry(self):
        entry, errors = fe.catalog_entry(FOLDER)
        self.assertEqual(errors, [])
        self.assertEqual(entry, EXPECTED)

    def test_folder_is_the_documentation_example(self):
        doc = HERE.parents[2] / "docs" / "duel-engine" / "examples" / "sky-dragon"
        for name in ("card.toml", "effect-dragon-power.lua"):
            self.assertEqual((FOLDER / name).read_bytes(), (doc / name).read_bytes(), name)

    def test_folder_name_is_only_a_label(self):
        with tempfile.TemporaryDirectory() as d:
            copy = Path(d) / "anything at all"
            shutil.copytree(FOLDER, copy)
            self.assertEqual(fe.catalog_entry(copy)[0], EXPECTED)

    def test_renaming_the_effect_changes_the_entry_key(self):
        with tempfile.TemporaryDirectory() as d:
            copy = Path(d) / "c"
            shutil.copytree(FOLDER, copy)
            (copy / "effect-dragon-power.lua").rename(copy / "effect-other.lua")
            self.assertEqual(fe.catalog_entry(copy)[0]["effects"], ["other"])

    def test_missing_card_toml_is_an_error_not_an_entry(self):
        with tempfile.TemporaryDirectory() as d:
            copy = Path(d) / "c"
            shutil.copytree(FOLDER, copy)
            (copy / "card.toml").unlink()
            entry, errors = fe.catalog_entry(copy)
            self.assertIsNone(entry)
            self.assertIn("card.toml is missing", errors)

    def test_invalid_card_is_an_error_not_an_entry(self):
        with tempfile.TemporaryDirectory() as d:
            copy = Path(d) / "c"
            shutil.copytree(FOLDER, copy)
            text = (copy / "card.toml").read_text().replace("level = 6", "level = 99")
            (copy / "card.toml").write_text(text)
            entry, errors = fe.catalog_entry(copy)
            self.assertIsNone(entry)
            self.assertTrue(any("level" in e for e in errors))

    def test_symlink_in_the_folder_is_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            copy = Path(d) / "c"
            shutil.copytree(FOLDER, copy)
            (copy / "artwork.png").symlink_to("/etc/hostname")
            entry, errors = fe.catalog_entry(copy)
            self.assertIsNone(entry)
            self.assertTrue(any("links" in e for e in errors))

    def test_listing_is_sorted_and_marks_kinds(self):
        self.assertEqual(fe.list_folder(FOLDER), [("card.toml", "file"), ("effect-dragon-power.lua", "file")])


if __name__ == "__main__":
    unittest.main()
