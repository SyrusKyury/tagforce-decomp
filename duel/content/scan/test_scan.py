import shutil
import sys
import tempfile
import unittest
from unittest.mock import patch
from pathlib import Path

import scan

FIXTURE = Path(__file__).resolve().parent.parent / "fixture-card" / "sky-dragon"


def make_card(folder, id_, name="Sky Dragon"):
    folder.mkdir(parents=True)
    text = (FIXTURE / "card.toml").read_text(encoding="utf-8").replace('id = "lab.sky-dragon"', f'id = "{id_}"').replace(
        'name = "Sky Dragon"', f'name = "{name}"')
    (folder / "card.toml").write_text(text, encoding="utf-8")
    shutil.copy(FIXTURE / "effect-dragon-power.lua", folder / "effect-dragon-power.lua")


class ScanTests(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.tmp, True)

    def ids(self, res):
        return [c["entry"]["id"] for c in res["cards"]]

    def test_invalid_files_do_not_hide_valid_neighbors(self):
        make_card(self.tmp / "z", "lab.valid")
        for folder, data in [("a", b"id = ["), ("b", b"\xff"), ("c", b"id = " + b"1" * 4500)]:
            path = self.tmp / folder
            path.mkdir()
            (path / "card.toml").write_bytes(data)
        result = scan.discover(self.tmp)
        self.assertEqual(self.ids(result), ["lab.valid"])
        self.assertEqual([name for name, _ in result["rejected"]], ["a", "b", "c"])
        for _, errors in result["rejected"]:
            self.assertEqual(errors[0]["code"], "CARD_SCHEMA")

    @patch("scan.fixture_entry.list_folder", side_effect=PermissionError)
    def test_unreadable_folder_is_a_local_diagnostic(self, _list_folder):
        entry, errors, _ = scan.read_stage(self.tmp, "gone")
        self.assertIsNone(entry)
        self.assertEqual(errors[0]["code"], "CARD_SCHEMA")

    def test_finds_cards_and_builds_entries(self):
        make_card(self.tmp / "a" / "one", "lab.one")
        make_card(self.tmp / "b", "lab.two")
        res = scan.discover(self.tmp)
        self.assertEqual(self.ids(res), ["lab.one", "lab.two"])
        self.assertEqual([c["folder"] for c in res["cards"]], ["a/one", "b"])
        self.assertEqual(res["rejected"], [])
        self.assertIsNone(res["truncated"])

    def test_identity_comes_from_the_file_not_the_directory(self):
        root_a, root_b = self.tmp / "A", self.tmp / "B"
        make_card(root_a / "zzz", "lab.one")
        make_card(root_a / "aaa", "lab.two")
        make_card(root_b / "Q" / "x", "lab.two")
        make_card(root_b / "q2", "lab.one")
        a, b = scan.discover(root_a), scan.discover(root_b)
        self.assertEqual([c["entry"] for c in a["cards"]], [c["entry"] for c in b["cards"]])

    def test_creation_order_does_not_matter(self):
        for i, order in enumerate((("x", "y", "z"), ("z", "y", "x"))):
            root = self.tmp / f"r{i}"
            for n in order:
                make_card(root / n, f"lab.{n}")
        r0, r1 = scan.discover(self.tmp / "r0"), scan.discover(self.tmp / "r1")
        self.assertEqual(r0["cards"], r1["cards"])

    def test_two_folders_claiming_one_id_are_both_reported_not_resolved(self):
        make_card(self.tmp / "m", "lab.dup")
        make_card(self.tmp / "n", "lab.dup")
        res = scan.discover(self.tmp)
        self.assertEqual(res["claims"], {"lab.dup": ["m", "n"]})
        self.assertEqual(len(res["cards"]), 2)

    def test_a_bad_folder_is_rejected_and_the_rest_survive(self):
        make_card(self.tmp / "good", "lab.good")
        bad = self.tmp / "bad"
        bad.mkdir()
        (bad / "card.toml").write_text("id = 'x'\n", encoding="utf-8")
        res = scan.discover(self.tmp)
        self.assertEqual(self.ids(res), ["lab.good"])
        self.assertEqual([f for f, _ in res["rejected"]], ["bad"])
        self.assertTrue(res["rejected"][0][1][0]["code"] == "CARD_SCHEMA")

    def test_unknown_files_are_warnings_only(self):
        make_card(self.tmp / "c", "lab.c")
        (self.tmp / "c" / "notes.txt").write_text("hi", encoding="utf-8")
        res = scan.discover(self.tmp)
        self.assertEqual(self.ids(res), ["lab.c"])
        self.assertTrue(any("notes.txt" in w for _, w in res["warnings"]))

    def test_links_are_not_followed(self):
        make_card(self.tmp / "real", "lab.real")
        (self.tmp / "alias").symlink_to(self.tmp / "real", target_is_directory=True)
        res = scan.discover(self.tmp)
        self.assertEqual(self.ids(res), ["lab.real"])
        self.assertIn(("alias", "link: not followed"), res["ignored"])

    def test_depth_limit(self):
        deep = self.tmp
        for n in range(scan.MAX_DEPTH + 1):
            deep = deep / f"d{n}"
        make_card(deep, "lab.deep")
        res = scan.discover(self.tmp)
        self.assertEqual(res["cards"], [])
        self.assertTrue(res["ignored"])

    def test_folder_limit_truncates_visibly(self):
        old = scan.MAX_CARD_FOLDERS
        scan.MAX_CARD_FOLDERS = 2
        try:
            for n in "abc":
                make_card(self.tmp / n, f"lab.{n}")
            res = scan.discover(self.tmp)
        finally:
            scan.MAX_CARD_FOLDERS = old
        self.assertIn("card folders", res["truncated"])
        self.assertEqual(len(res["cards"]), 2)

    def test_empty_and_missing_roots(self):
        self.assertEqual(scan.discover(self.tmp)["cards"], [])
        res = scan.discover(self.tmp / "nope")
        self.assertEqual(res["cards"], [])
        self.assertTrue(res["ignored"])

    def test_card_folder_is_not_searched_inside(self):
        make_card(self.tmp / "outer", "lab.outer")
        make_card(self.tmp / "outer" / "inner", "lab.inner")
        res = scan.discover(self.tmp)
        self.assertEqual(self.ids(res), ["lab.outer"])

    def test_main_usage(self):
        self.assertEqual(scan.main(["scan.py"]), 2)
        self.assertEqual(scan.main(["scan.py", str(self.tmp)]), 0)


if __name__ == "__main__":
    unittest.main()
