import shutil
import sys
import tempfile
import tomllib
import unittest
from pathlib import Path

import reset as rs
import normal as n
import card_db_reader as r

sys.path.insert(0, str(Path(__file__).resolve().parent.parent.parent / "content" / "scan"))
import scan  # noqa: E402


def rec(index, card_id, **kw):
    base = dict(index=index, card_id=card_id, prop0=0, prop1=0, atk_raw=300, def_raw=250, flag31=1, attribute=1, kind=0, level=4,
                type_=1, password=1, genre=(0, 0, 0), sort=1, name=f"Card {card_id}", description="Text.", icon=0, rarity_raw=4,
                reserved_raw=0)
    base.update(kw)
    return r.RawRecord(**base)


def database(records):
    db = r.RawDatabase(language="E", records=list(records))
    db.id_to_index = {x.card_id: x.index for x in records if x.index != 0 and x.active}
    return db


def generated(changes=None):
    changes = changes or {}
    """Normal monsters 4001..4003 through the real W13-F migration; `changes` maps card id to record overrides."""
    records = [rec(0, 0, flag31=0, name="", description="")]
    for i, cid in enumerate((4001, 4002, 4003)):
        records.append(rec(1 + i, cid, **changes.get(cid, {})))
    m = n.migrate(database(records))
    ids = {name: int(name.split("-")[1]) for name in m.folders}
    return m.folders, ids


class ResetTests(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.tmp, True)
        self.cards = self.tmp / "cards"
        self.store = self.tmp / "importer"
        self.folders, self.ids = generated()
        n.write(n.Migration(folders=self.folders), self.cards, self.tmp / "reports")
        self.assertEqual(rs.record_originals(self.store, self.cards, self.folders, self.ids), sorted(self.folders))

    def card(self, name):
        return self.cards / name / "card.toml"

    def edit(self, name, old, new):
        p = self.card(name)
        text = p.read_text(encoding="utf-8")
        self.assertIn(old, text)
        p.write_text(text.replace(old, new), encoding="utf-8")

    def test_status_tells_pristine_edited_missing_and_untracked_apart(self):
        self.edit("original-4002", "atk = 3000", "atk = 3100")
        shutil.rmtree(self.cards / "original-4003")
        (self.cards / "mine").mkdir()
        (self.cards / "mine" / "card.toml").write_text('id = "lab.mine"\n', encoding="utf-8")
        self.assertEqual(rs.status(self.store, self.cards),
                         {"mine": "untracked", "original-4001": "pristine", "original-4002": "edited", "original-4003": "missing"})

    def test_the_store_lives_outside_the_cards_directory_and_discovery_never_sees_it(self):
        self.assertFalse(str(self.store).startswith(str(self.cards)))
        found = scan.discover(self.cards)
        self.assertEqual(len(found["cards"]), 3)
        self.assertEqual(found["rejected"], [])

    def test_the_preview_lists_restored_fields_and_the_files_the_player_added(self):
        self.edit("original-4001", "atk = 3000", "atk = 3100")
        (self.cards / "original-4001" / "artwork.png").write_bytes(b"png")
        (self.cards / "original-4001" / "effect-mine.lua").write_text("-- mine\n", encoding="utf-8")
        plan = rs.plan_reset(self.store, self.cards, "original-4001")
        self.assertEqual(plan, [{"file": "artwork.png", "action": "remove", "fields": []},
                                {"file": "card.toml", "action": "restore", "fields": ["atk"]},
                                {"file": "effect-mine.lua", "action": "remove", "fields": []}])
        self.assertEqual(rs.plan_reset(self.store, self.cards, "original-4002"),
                         [{"file": "card.toml", "action": "keep", "fields": []}])

    def test_reset_backs_everything_up_then_restores_the_original_and_removes_extras(self):
        self.edit("original-4001", "atk = 3000", "atk = 3100")
        (self.cards / "original-4001" / "artwork.png").write_bytes(b"png")
        edited = self.card("original-4001").read_bytes()
        res = rs.reset(self.store, self.cards, "original-4001")
        self.assertEqual((res["backup"] / "card.toml").read_bytes(), edited)
        self.assertEqual((res["backup"] / "artwork.png").read_bytes(), b"png")
        self.assertEqual(self.card("original-4001").read_text(encoding="utf-8"), self.folders["original-4001"])
        self.assertEqual([p.name for p in (self.cards / "original-4001").iterdir()], ["card.toml"])
        self.assertEqual(rs.status(self.store, self.cards)["original-4001"], "pristine")

    def test_resetting_a_pristine_card_makes_no_backup_and_changes_nothing(self):
        res = rs.reset(self.store, self.cards, "original-4002")
        self.assertIsNone(res["backup"])
        self.assertFalse((self.store / "backups").exists())
        self.assertEqual(self.card("original-4002").read_text(encoding="utf-8"), self.folders["original-4002"])

    def test_reset_brings_back_a_removed_folder(self):
        shutil.rmtree(self.cards / "original-4003")
        res = rs.reset(self.store, self.cards, "original-4003")
        self.assertIsNone(res["backup"])
        self.assertEqual(self.card("original-4003").read_text(encoding="utf-8"), self.folders["original-4003"])

    def test_reset_refuses_an_unknown_card_and_a_damaged_original(self):
        with self.assertRaises(rs.ResetError):
            rs.reset(self.store, self.cards, "original-9999")
        (self.store / "originals" / "original-4001" / "card.toml").write_text("damaged", encoding="utf-8")
        self.edit("original-4001", "atk = 3000", "atk = 3100")
        before = self.card("original-4001").read_bytes()
        with self.assertRaises(rs.ResetError):
            rs.reset(self.store, self.cards, "original-4001")
        self.assertEqual(self.card("original-4001").read_bytes(), before)

    def test_a_crash_after_the_backup_leaves_the_edit_and_a_backup_and_a_retry_finishes(self):
        self.edit("original-4001", "atk = 3000", "atk = 3100")
        edited = self.card("original-4001").read_bytes()

        def crash(stage):
            if stage == "backed_up":
                raise RuntimeError("power cut")
        with self.assertRaises(RuntimeError):
            rs.reset(self.store, self.cards, "original-4001", fault=crash)
        self.assertEqual(self.card("original-4001").read_bytes(), edited)
        self.assertEqual((self.store / "backups" / "original-4001" / "0001" / "card.toml").read_bytes(), edited)
        rs.reset(self.store, self.cards, "original-4001")
        self.assertEqual(self.card("original-4001").read_text(encoding="utf-8"), self.folders["original-4001"])
        self.assertTrue((self.store / "backups" / "original-4001" / "0002").is_dir())

    def test_merge3_takes_one_sided_changes_and_keeps_the_players_value_on_a_real_conflict(self):
        base = {"a": 1, "b": 2, "c": 3, "d": 4}
        ours = {"a": 10, "b": 2, "c": 30, "e": 5}
        theirs = {"a": 1, "b": 20, "c": 31, "d": 4}
        merged, conflicts = rs.merge3(base, ours, theirs)
        self.assertEqual(merged, {"a": 10, "b": 20, "c": 30, "e": 5})        # "d" was deleted by the player, untouched upstream
        self.assertEqual(conflicts, ["c"])
        merged, _ = rs.merge3({"x": 1}, {}, {"x": 1})            # the player deleted a field the update did not touch
        self.assertEqual(merged, {})

    def test_reimport_updates_pristine_adds_new_and_merges_unrelated_edits(self):
        self.edit("original-4002", "atk = 3000", "atk = 3100")                       # the player's edit
        new_folders, ids = generated({4001: {"description": "Reworded."}, 4002: {"description": "Reworded."}})
        newer = {k: v for k, v in new_folders.items()}
        extra = generated()[0]["original-4003"].replace("4003", "4004")
        newer["original-4004"] = extra
        ids["original-4004"] = 4004
        report = rs.reimport(self.store, self.cards, newer, ids)
        self.assertEqual({k: v["result"] for k, v in report.items()},
                         {"original-4001": "updated", "original-4002": "merged", "original-4003": "unchanged", "original-4004": "added"})
        merged = tomllib.loads(self.card("original-4002").read_text(encoding="utf-8"))
        self.assertEqual((merged["atk"], merged["description"]), (3100, "Reworded."))        # both changes survive
        self.assertEqual(tomllib.loads(self.card("original-4001").read_text(encoding="utf-8"))["description"], "Reworded.")
        self.assertTrue(self.card("original-4004").is_file())
        self.assertEqual(len(list((self.store / "backups" / "original-4002").iterdir())), 1)
        self.assertFalse((self.store / "backups" / "original-4001").exists())
        found = scan.discover(self.cards)
        self.assertEqual(found["rejected"], [])
        self.assertEqual(len(found["cards"]), 4)

    def test_reimport_keeps_the_players_value_when_both_sides_changed_the_same_field(self):
        self.edit("original-4001", "atk = 3000", "atk = 3100")
        new_folders, ids = generated({4001: {"atk_raw": 320}})
        report = rs.reimport(self.store, self.cards, {"original-4001": new_folders["original-4001"]}, ids)
        self.assertEqual(report["original-4001"], {"result": "conflict", "conflicts": ["atk"]})
        self.assertEqual(tomllib.loads(self.card("original-4001").read_text(encoding="utf-8"))["atk"], 3100)
        self.assertEqual(rs.status(self.store, self.cards)["original-4001"], "edited")

    def test_reimport_with_nothing_new_leaves_an_edited_card_alone_without_a_backup(self):
        self.edit("original-4001", "atk = 3000", "atk = 3100")
        report = rs.reimport(self.store, self.cards, {"original-4001": self.folders["original-4001"]}, self.ids)
        self.assertEqual(report["original-4001"]["result"], "kept-edited")
        self.assertFalse((self.store / "backups").exists())

    def test_reimport_never_recreates_a_removed_folder_never_touches_untracked_or_unreadable_cards_or_other_files(self):
        shutil.rmtree(self.cards / "original-4003")
        (self.cards / "original-4001" / "artwork.png").write_bytes(b"art")
        self.card("original-4002").write_bytes(b"\xff\xfe not toml")
        untracked = self.folders["original-4001"].replace("4001", "4010")
        (self.cards / "original-4010").mkdir()
        self.card("original-4010").write_text("id = \"original.4010\"\n", encoding="utf-8")
        new_folders, ids = generated({4001: {"description": "Reworded."}})
        new_folders["original-4010"] = untracked
        ids["original-4010"] = 4010
        report = rs.reimport(self.store, self.cards, new_folders, ids)
        self.assertEqual(report["original-4003"]["result"], "missing")
        self.assertFalse((self.cards / "original-4003").exists())
        self.assertEqual(report["original-4002"]["result"], "unreadable")
        self.assertEqual(self.card("original-4002").read_bytes(), b"\xff\xfe not toml")
        self.assertEqual(report["original-4010"]["result"], "untracked")
        self.assertEqual(self.card("original-4010").read_text(encoding="utf-8"), 'id = "original.4010"\n')
        self.assertEqual(report["original-4001"]["result"], "updated")
        self.assertEqual((self.cards / "original-4001" / "artwork.png").read_bytes(), b"art")

    def test_dump_toml_writes_every_schema_shape_and_round_trips(self):
        table = {"id": "lab.x", "name": 'Q"uote', "level": 4, "atk": "?", "abilities": ["normal"],
                 "distribution": [{"pack": "lab.p", "rarity": "rare"}, {"pack": "lab.q", "rarity": "common"}]}
        self.assertEqual(tomllib.loads(rs.dump_toml(table)), table)
        with self.assertRaises(ValueError):
            rs.dump_toml({"x": 1.5})
        with self.assertRaises(ValueError):
            rs.dump_toml({"x": {"nested": 1}})

    def test_a_lost_or_foreign_index_is_a_clear_error_not_a_guess(self):
        (self.store / "index.json").write_text("{not json", encoding="utf-8")
        with self.assertRaises(rs.ResetError):
            rs.status(self.store, self.cards)
        (self.store / "index.json").write_text('{"version":99,"cards":{}}', encoding="utf-8")
        with self.assertRaises(rs.ResetError):
            rs.reset(self.store, self.cards, "original-4001")

    def test_record_originals_skips_folders_whose_bytes_are_not_the_generated_ones(self):
        store2 = self.tmp / "other"
        self.edit("original-4001", "atk = 3000", "atk = 3100")
        done = rs.record_originals(store2, self.cards, self.folders, self.ids)
        self.assertEqual(done, ["original-4002", "original-4003"])


if __name__ == "__main__":
    unittest.main()
