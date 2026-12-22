import json
import random
import shutil
import sys
import tempfile
import tomllib
import unittest
from pathlib import Path

import spell_trap as s  # sets sys.path for the normal module and its siblings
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


def sample():
    spells = [rec(1 + i, 6000 + i, kind=13, icon=icon, attribute=8, type_=22, name=f"Spell {icon}") for i, icon in enumerate((0, 2, 3, 4, 5, 6))]
    traps = [rec(7 + i, 6100 + i, kind=14, icon=icon, attribute=9, type_=23, name=f"Trap {icon}") for i, icon in enumerate((0, 1, 4))]
    return ([rec(0, 0, flag31=0, name="", description="")] + spells + traps + [
        rec(10, 6200, kind=13, icon=1, attribute=8, type_=22, name="Counter spell"),
        rec(11, 6201, kind=14, icon=2, attribute=9, type_=23, name="Field trap"),
        rec(12, 6300, name="A normal monster"),
        rec(13, 6301, kind=1, name="An effect monster"),
        rec(14, 6302, kind=9, name="A token"),
    ])


class SpellTrapTests(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.tmp, True)
        self.cards = self.tmp / "cards"
        self.reports = self.tmp / "reports"

    def test_every_supported_subtype_becomes_a_folder_with_its_subtype(self):
        m = s.migrate(database(sample()))
        self.assertEqual(len(m.folders), 9)
        got = {c["id"]: (c["type"], c["subtype"]) for c in m.cards}
        self.assertEqual(got["original.6000"], ("spell", "normal"))
        self.assertEqual(got["original.6001"], ("spell", "field"))
        self.assertEqual(got["original.6002"], ("spell", "equip"))
        self.assertEqual(got["original.6003"], ("spell", "continuous"))
        self.assertEqual(got["original.6004"], ("spell", "quick-play"))
        self.assertEqual(got["original.6005"], ("spell", "ritual"))
        self.assertEqual(got["original.6100"], ("trap", "normal"))
        self.assertEqual(got["original.6101"], ("trap", "counter"))
        self.assertEqual(got["original.6102"], ("trap", "continuous"))
        for c in m.cards:
            self.assertNotIn("atk", c)
            self.assertNotIn("level", c)
            self.assertEqual(tomllib.loads(m.folders[s.normal.folder_name(c)]), c)

    def test_icons_without_a_schema_subtype_are_reported_not_guessed(self):
        m = s.migrate(database(sample()))
        reasons = {e["external_id"]: e["reason"] for e in m.unsupported["entries"]}
        self.assertIn("spell icon 1", reasons[6200])
        self.assertIn("trap icon 2", reasons[6201])
        self.assertEqual(m.unsupported["counts"]["spell-trap-icon"], 2)
        self.assertNotIn("original-6200", m.folders)
        self.assertNotIn("original-6201", m.folders)

    def test_monsters_are_deferred_by_family_and_no_behavior_is_claimed(self):
        m = s.migrate(database(sample()))
        self.assertEqual(m.deferred, [{"external_id": 6300, "family": "normal-monster"}, {"external_id": 6301, "family": "effect-monster"}])
        self.assertEqual(len(m.behavior), 9)
        self.assertTrue(all(b["behavior"] == "original-c" for b in m.behavior))
        self.assertEqual(m.behavior[0], {"behavior": "original-c", "external_id": 6000, "subtype": "normal"})

    def test_the_written_folders_are_found_by_the_content_scan_as_the_same_cards(self):
        m = s.migrate(database(sample()))
        res = s.write(m, self.cards, self.reports)
        self.assertEqual(len(res["written"]), 9)
        found = scan.discover(self.cards)
        self.assertEqual(found["rejected"], [])
        self.assertEqual(found["claims"], {})
        self.assertEqual(sorted(c["entry"]["id"] for c in found["cards"]), sorted(c["id"] for c in m.cards))
        for p in self.cards.iterdir():
            self.assertEqual([x.name for x in p.iterdir()], ["card.toml"])
        self.assertEqual(json.loads((self.reports / "behavior.json").read_text(encoding="utf-8")), m.behavior)

    def test_writing_twice_changes_nothing_and_an_edited_card_is_never_overwritten(self):
        m = s.migrate(database(sample()))
        s.write(m, self.cards, self.reports)
        again = s.write(m, self.cards, self.reports)
        self.assertEqual((len(again["written"]), len(again["unchanged"]), again["conflicts"]), (0, 9, []))
        edited = self.cards / "original-6000" / "card.toml"
        edited.write_text(edited.read_text(encoding="utf-8").replace("Spell 0", "Mine"), encoding="utf-8")
        before = edited.read_bytes()
        third = s.write(m, self.cards, self.reports)
        self.assertEqual(third["conflicts"], ["original-6000"])
        self.assertEqual(edited.read_bytes(), before)

    def test_the_result_does_not_depend_on_the_order_of_the_records(self):
        a = s.migrate(database(sample()))
        shuffled = sample()
        random.Random(3).shuffle(shuffled)
        b = s.migrate(database(shuffled))
        self.assertEqual((a.folders, a.deferred, a.provenance, a.unsupported, a.behavior), (b.folders, b.deferred, b.provenance, b.unsupported, b.behavior))

    def test_provenance_carries_no_game_text(self):
        m = s.migrate(database(sample()))
        self.assertEqual(len(m.provenance), 9)
        s.write(m, self.cards, self.reports)
        text = (self.reports / "provenance.json").read_text(encoding="utf-8")
        for secret in ("Spell 0", "Trap 1", "Text."):
            self.assertNotIn(secret, text)

    def test_a_database_without_spells_or_traps_migrates_nothing(self):
        m = s.migrate(database([rec(0, 0, flag31=0), rec(1, 7000)]))
        self.assertEqual((m.folders, m.behavior), ({}, []))
        self.assertEqual(m.deferred, [{"external_id": 7000, "family": "normal-monster"}])

    def test_the_tool_reports_usage_and_missing_files(self):
        self.assertEqual(s.main(["spell_trap.py"]), 2)
        self.assertEqual(s.main(["spell_trap.py", str(self.tmp / "none.ehp"), str(self.cards), str(self.reports)]), 2)


if __name__ == "__main__":
    unittest.main()
