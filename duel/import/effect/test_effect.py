import json
import random
import shutil
import sys
import tempfile
import tomllib
import unittest
from pathlib import Path

import effect as e  # sets sys.path for the normal module and its siblings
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
    return [
        rec(0, 0, flag31=0, name="", description=""),
        rec(1, 8001, kind=1, name="Effect A"),
        rec(2, 8002, kind=3, name="Fusion with effect"),
        rec(3, 8003, kind=5, name="Ritual with effect", level=8),
        rec(4, 8004, kind=1, atk_raw=511, def_raw=511, name="Unknown stats effect"),
        rec(5, 8010, kind=0, name="Plain normal"),
        rec(6, 8011, kind=2, name="Plain fusion"),
        rec(7, 8012, kind=4, name="Plain ritual"),
        rec(8, 8013, kind=6, name="Toon"),
        rec(9, 8014, kind=7, name="Spirit"),
        rec(10, 8015, kind=8, name="Union"),
        rec(11, 8020, kind=13, icon=0, attribute=8, type_=22, name="A spell"),
        rec(12, 8021, kind=1, attribute=0, name="Dynamic attribute effect"),
        rec(13, 8022, kind=9, name="A token"),
    ]


class EffectTests(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.tmp, True)
        self.cards = self.tmp / "cards"
        self.reports = self.tmp / "reports"

    def test_only_monsters_with_the_effect_ability_are_migrated(self):
        m = e.migrate(database(sample()))
        self.assertEqual(sorted(m.folders), ["original-8001", "original-8002", "original-8003", "original-8004"])
        got = {c["id"]: c["abilities"] for c in m.cards}
        self.assertEqual(got, {"original.8001": ["effect"], "original.8002": ["fusion", "effect"],
                               "original.8003": ["ritual", "effect"], "original.8004": ["effect"]})
        for c in m.cards:
            self.assertEqual(tomllib.loads(m.folders[e.normal.folder_name(c)]), c)
        self.assertEqual(tomllib.loads(m.folders["original-8004"])["atk"], "?")

    def test_other_families_are_deferred_by_name_and_skipped_records_are_reported(self):
        m = e.migrate(database(sample()))
        self.assertEqual(m.deferred, [{"external_id": 8010, "family": "normal-monster"}, {"external_id": 8011, "family": "fusion"},
                                      {"external_id": 8012, "family": "ritual"}, {"external_id": 8013, "family": "toon"},
                                      {"external_id": 8014, "family": "spirit"}, {"external_id": 8015, "family": "union"},
                                      {"external_id": 8020, "family": "spell"}])
        reasons = {x["external_id"]: x["category"] for x in m.unsupported["entries"]}
        self.assertEqual(reasons[8021], "dynamic-or-unmapped-attribute")
        self.assertEqual(reasons[8022], "token")

    def test_no_script_is_written_and_the_behavior_stays_original_c(self):
        m = e.migrate(database(sample()))
        res = e.write(m, self.cards, self.reports)
        self.assertEqual(len(res["written"]), 4)
        for p in self.cards.iterdir():
            self.assertEqual([x.name for x in p.iterdir()], ["card.toml"])
        behavior = json.loads((self.reports / "behavior.json").read_text(encoding="utf-8"))
        self.assertEqual(behavior, m.behavior)
        self.assertTrue(all(b["behavior"] == "original-c" for b in behavior))
        self.assertEqual(behavior[1], {"abilities": ["fusion", "effect"], "behavior": "original-c", "external_id": 8002})

    def test_the_written_folders_are_found_by_the_content_scan_as_the_same_cards(self):
        m = e.migrate(database(sample()))
        e.write(m, self.cards, self.reports)
        found = scan.discover(self.cards)
        self.assertEqual(found["rejected"], [])
        self.assertEqual(sorted(c["entry"]["id"] for c in found["cards"]), sorted(c["id"] for c in m.cards))
        self.assertTrue(all("effect" in c["entry"]["abilities"] for c in found["cards"]))
        self.assertTrue(all(c["entry"]["effects"] == [] for c in found["cards"]))      # no effect script exists yet

    def test_writing_twice_changes_nothing_and_an_edited_card_is_never_overwritten(self):
        m = e.migrate(database(sample()))
        e.write(m, self.cards, self.reports)
        again = e.write(m, self.cards, self.reports)
        self.assertEqual((len(again["written"]), len(again["unchanged"]), again["conflicts"]), (0, 4, []))
        p = self.cards / "original-8001" / "card.toml"
        p.write_text(p.read_text(encoding="utf-8").replace("Effect A", "Mine"), encoding="utf-8")
        self.assertEqual(e.write(m, self.cards, self.reports)["conflicts"], ["original-8001"])
        self.assertIn("Mine", p.read_text(encoding="utf-8"))

    def test_the_result_does_not_depend_on_the_order_of_the_records_and_carries_no_game_text(self):
        a = e.migrate(database(sample()))
        shuffled = sample()
        random.Random(5).shuffle(shuffled)
        b = e.migrate(database(shuffled))
        self.assertEqual((a.folders, a.deferred, a.provenance, a.unsupported, a.behavior), (b.folders, b.deferred, b.provenance, b.unsupported, b.behavior))
        e.write(a, self.cards, self.reports)
        for name in ("provenance.json", "behavior.json", "deferred.json", "unsupported.json"):
            body = (self.reports / name).read_text(encoding="utf-8")
            for secret in ("Effect A", "Fusion with effect", "Text."):
                self.assertNotIn(secret, body)

    def test_a_database_without_effect_monsters_migrates_nothing(self):
        m = e.migrate(database([rec(0, 0, flag31=0), rec(1, 9000), rec(2, 9001, kind=13, icon=0, attribute=8, type_=22)]))
        self.assertEqual((m.folders, m.behavior), ({}, []))
        self.assertEqual([d["family"] for d in m.deferred], ["normal-monster", "spell"])

    def test_the_tool_reports_usage_and_missing_files(self):
        self.assertEqual(e.main(["effect.py"]), 2)
        self.assertEqual(e.main(["effect.py", str(self.tmp / "none.ehp"), str(self.cards), str(self.reports)]), 2)


if __name__ == "__main__":
    unittest.main()
