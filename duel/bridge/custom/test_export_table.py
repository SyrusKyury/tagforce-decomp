import shutil
import tempfile
import unittest
from pathlib import Path

import export_table

FIXTURE = Path(__file__).resolve().parents[2] / "content" / "fixture-card" / "sky-dragon"


def card(root, name, id_, **changes):
    folder = root / name
    folder.mkdir(parents=True)
    text = (FIXTURE / "card.toml").read_text(encoding="utf-8").replace('id = "lab.sky-dragon"', f'id = "{id_}"')
    for old, new in changes.items():
        text = text.replace(old, new)
    (folder / "card.toml").write_text(text, encoding="utf-8")
    shutil.copy(FIXTURE / "effect-dragon-power.lua", folder / "effect-dragon-power.lua")


class ExportTests(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.tmp, True)

    def test_the_fixture_card_is_exported_as_a_vanilla_monster_and_counted(self):
        card(self.tmp, "a", "lab.a")
        text, summary = export_table.export(self.tmp)
        self.assertEqual(text, "1800 1200 6\n")
        self.assertEqual(summary["cards"], 1)
        self.assertEqual(summary["effect_ignored"], 1)

    def test_order_follows_the_ids_not_the_folder_names(self):
        card(self.tmp, "z-first", "lab.aaa", **{"atk = 1800": "atk = 1000"})
        card(self.tmp, "a-last", "lab.zzz", **{"atk = 1800": "atk = 2000"})
        text, _ = export_table.export(self.tmp)
        self.assertEqual(text.split("\n")[:2], ["1000 1200 6", "2000 1200 6"])

    def test_broken_folders_and_other_types_are_left_out_and_counted(self):
        card(self.tmp, "ok", "lab.ok")
        (self.tmp / "bad").mkdir()
        (self.tmp / "bad" / "card.toml").write_bytes(b"id = [")
        _, summary = export_table.export(self.tmp)
        self.assertEqual((summary["cards"], summary["rejected_folders"]), (1, 1))

    def test_the_limits_agree_with_the_c_header(self):
        self.assertEqual(export_table._limit_from_header(), (export_table.MAX_CARDS, export_table.MAX_STAT))

    def test_more_cards_than_the_table_holds_are_counted_not_written(self):
        for i in range(export_table.MAX_CARDS + 3):
            card(self.tmp, f"c{i:03}", f"lab.c{i:03}")
        text, summary = export_table.export(self.tmp)
        self.assertEqual(len(text.splitlines()), export_table.MAX_CARDS)
        self.assertEqual(summary["too_many"], 3)

    def test_an_empty_root_gives_an_empty_table_and_exit_code_one(self):
        self.assertEqual(export_table.export(self.tmp)[0], "")
        self.assertEqual(export_table.main(["x", str(self.tmp)]), 1)


if __name__ == "__main__":
    unittest.main()
