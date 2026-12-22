import json
import random
import shutil
import sys
import tempfile
import tomllib
import unittest
from pathlib import Path

import normal as n  # sets sys.path for the sibling modules
import card_db_reader as r
import provenance
from test_card_db_reader import pack_ehp, synthetic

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
        rec(1, 4007, name='Alpha "the" Dragon', description="Line one\nLine two \\ back\tslash \u0007 bell"),
        rec(2, 4008, atk_raw=511, def_raw=0, name="Beta \u00e9\u4e16\U0001f409", description=""),
        rec(3, 4009, kind=1, name="Effect One"),
        rec(4, 4010, kind=13, icon=5, attribute=8, type_=22, name="Spell One"),
        rec(5, 4011, kind=9, name="Token"),
        rec(6, 4012, kind=2, name="Fusion One"),
        rec(7, 4013, flag31=0, name="Gone"),
        rec(8, 4014, level=0, name="Bad level"),
        rec(9, 4015, attribute=2, type_=15, level=1, atk_raw=0, def_raw=0, name="Gamma"),
    ]


class NormalTests(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.tmp, True)
        self.cards = self.tmp / "cards"
        self.reports = self.tmp / "reports"

    def test_only_normal_monsters_become_folders_and_the_other_families_are_deferred_by_name(self):
        m = n.migrate(database(sample()))
        self.assertEqual(sorted(m.folders), ["original-4007", "original-4008", "original-4015"])
        self.assertEqual([c["id"] for c in m.cards], ["original.4007", "original.4008", "original.4015"])
        self.assertEqual(m.deferred, [{"external_id": 4009, "family": "effect-monster"}, {"external_id": 4010, "family": "spell"},
                                      {"external_id": 4012, "family": "fusion"}])
        self.assertEqual(m.unsupported["counts"], {"inactive": 2, "level-out-of-range": 1, "token": 1})
        self.assertEqual(m.unsupported["total"], 4)

    def test_card_toml_round_trips_exactly_including_quotes_controls_and_unicode(self):
        m = n.migrate(database(sample()))
        for card in m.cards:
            text = m.folders[n.folder_name(card)]
            self.assertEqual(tomllib.loads(text), card)
        self.assertIn("\\u0007", m.folders["original-4007"])
        self.assertEqual(tomllib.loads(m.folders["original-4008"])["atk"], "?")
        self.assertEqual(tomllib.loads(m.folders["original-4015"])["atk"], 0)

    def test_written_folders_are_found_by_the_content_scan_as_the_same_cards(self):
        m = n.migrate(database(sample()))
        res = n.write(m, self.cards, self.reports)
        self.assertEqual(res, {"written": ["original-4007", "original-4008", "original-4015"], "unchanged": [], "conflicts": []})
        found = scan.discover(self.cards)
        self.assertEqual([c["entry"]["id"] for c in found["cards"]], ["original.4007", "original.4008", "original.4015"])
        self.assertEqual(found["rejected"], [])
        self.assertEqual(found["claims"], {})
        self.assertEqual(sorted(p.name for p in self.cards.iterdir()), ["original-4007", "original-4008", "original-4015"])
        for p in self.cards.iterdir():
            self.assertEqual([x.name for x in p.iterdir()], ["card.toml"])

    def test_writing_twice_changes_nothing_and_never_overwrites_an_edited_card(self):
        m = n.migrate(database(sample()))
        n.write(m, self.cards, self.reports)
        again = n.write(m, self.cards, self.reports)
        self.assertEqual(again, {"written": [], "unchanged": ["original-4007", "original-4008", "original-4015"], "conflicts": []})
        edited = self.cards / "original-4007" / "card.toml"
        edited.write_text(edited.read_text(encoding="utf-8").replace("Alpha", "Mine"), encoding="utf-8")
        before = edited.read_bytes()
        third = n.write(m, self.cards, self.reports)
        self.assertEqual(third["conflicts"], ["original-4007"])
        self.assertEqual(edited.read_bytes(), before)

    def test_the_result_does_not_depend_on_the_order_of_the_records(self):
        a = n.migrate(database(sample()))
        shuffled = sample()
        random.Random(7).shuffle(shuffled)
        b = n.migrate(database(shuffled))
        self.assertEqual(a.folders, b.folders)
        self.assertEqual(a.deferred, b.deferred)
        self.assertEqual(a.provenance, b.provenance)
        self.assertEqual(a.unsupported, b.unsupported)

    def test_provenance_names_the_source_row_and_carries_no_game_text(self):
        m = n.migrate(database(sample()))
        self.assertEqual([p["external_id"] for p in m.provenance], [4007, 4008, 4015])
        for p in m.provenance:
            self.assertEqual(provenance.validate(p), [])
        self.n_check_no_text(m)
        n.write(m, self.cards, self.reports)
        text = (self.reports / "provenance.json").read_text(encoding="utf-8")
        for secret in ("Alpha", "Beta", "Gamma", "Text."):
            self.assertNotIn(secret, text)
        for name in ("deferred.json", "unsupported.json"):
            body = (self.reports / name).read_text(encoding="utf-8")
            self.assertNotIn("Effect One", body)
            self.assertNotIn("Spell One", body)
            json.loads(body)

    def n_check_no_text(self, m):
        for p in m.provenance:
            self.assertFalse(provenance.carries_game_data(p, ["Alpha", "Beta", "Gamma", "Text."]))

    def test_a_database_with_no_normal_monster_migrates_nothing_and_says_why(self):
        m = n.migrate(database([rec(0, 0, flag31=0), rec(1, 5000, kind=1)]))
        self.assertEqual(m.folders, {})
        self.assertEqual(m.deferred, [{"external_id": 5000, "family": "effect-monster"}])
        res = n.write(m, self.cards, self.reports)
        self.assertEqual(res, {"written": [], "unchanged": [], "conflicts": []})
        self.assertEqual(list(self.cards.iterdir()), [])

    def test_unsafe_values_are_refused_by_the_writer(self):
        with self.assertRaises(ValueError):
            n.toml_value(True)
        with self.assertRaises(ValueError):
            n.toml_value(1.5)
        with self.assertRaises(ValueError):
            n.card_toml({"id": "original.1", "mystery": 1})

    def test_the_tool_migrates_a_packed_database_end_to_end_and_a_second_run_changes_nothing(self):
        ehp = self.tmp / "cardinfo_e.ehp"
        ehp.write_bytes(pack_ehp(synthetic()))
        argv = ["normal.py", str(ehp), str(self.cards), str(self.reports)]
        self.assertEqual(n.main(argv), 0)
        self.assertEqual(sorted(p.name for p in self.cards.iterdir()), ["original-4007"])
        skipped = json.loads((self.reports / "unsupported.json").read_text(encoding="utf-8"))
        self.assertEqual([e["external_id"] for e in skipped["entries"] if e["external_id"] != 0], [4008])   # the second row maps to nothing
        first = {p.name: p.read_bytes() for p in self.cards.glob("*/card.toml")}
        self.assertEqual(n.main(argv), 0)
        self.assertEqual({p.name: p.read_bytes() for p in self.cards.glob("*/card.toml")}, first)
        self.assertEqual(tomllib.loads((self.cards / "original-4007" / "card.toml").read_text(encoding="utf-8"))["atk"], 3000)

    def test_the_tool_prints_a_summary_and_fails_on_a_missing_file(self):
        self.assertEqual(n.main(["normal.py"]), 2)
        self.assertEqual(n.main(["normal.py", str(self.tmp / "none.ehp"), str(self.cards), str(self.reports)]), 2)


if __name__ == "__main__":
    unittest.main()
