import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent.parent / "map"))
import map_card  # noqa: E402,F401  (sets the reader path)
import card_db_reader as r  # noqa: E402
import provenance as p  # noqa: E402


def rec(i, cid, name="Alpha"):
    return r.RawRecord(index=i, card_id=cid, prop0=0, prop1=0, atk_raw=1, def_raw=1, flag31=1, attribute=1, kind=0, level=4,
                       type_=1, password=1, genre=(0, 0, 0), sort=1, name=name, description="Text.", icon=0, rarity_raw=1,
                       reserved_raw=0)


class ProvenanceTests(unittest.TestCase):
    def test_make_and_validate(self):
        e = p.make("original.4007", 4007, 7)
        self.assertEqual(p.validate(e), [])
        self.assertEqual(e["source"], "original-card-db")

    def test_definition_must_match_external_id(self):
        with self.assertRaises(ValueError):
            p.make("original.4008", 4007, 7)
        with self.assertRaises(ValueError):
            p.make("lab.sky-dragon", 1, 1)

    def test_validate_reports_each_problem(self):
        e = p.make("original.4007", 4007, 7)
        self.assertIn("extra: unknown field", p.validate({**e, "extra": 1}))
        bad = dict(e)
        del bad["language"]
        self.assertIn("language: missing", p.validate(bad))
        self.assertTrue(any("external_id" in x for x in p.validate({**e, "external_id": -1})))
        self.assertTrue(any("external_id" in x for x in p.validate({**e, "external_id": True})))
        self.assertTrue(any("source" in x for x in p.validate({**e, "source": "x"})))
        self.assertTrue(any("language" in x for x in p.validate({**e, "language": "en"})))
        self.assertTrue(any("does not match" in x for x in p.validate({**e, "external_id": 4008})))
        self.assertEqual(p.validate([]), ["entry: expected a table"])

    def test_provenance_follows_the_verified_row_in_either_order(self):
        rows = [rec(1, 4007, "Wrong"), rec(2, 4007)]
        for records in (rows, rows[::-1]):
            db = r.RawDatabase("E", records, {4007: 2})
            result = map_card.map_database(db)
            self.assertEqual([card["name"] for card in result.cards], ["Alpha"])
            entries = p.for_cards(result.cards, records, id_to_index=db.id_to_index)
            self.assertEqual([entry["record_index"] for entry in entries], [2])

    def test_unresolved_sources_warn_without_losing_valid_neighbors(self):
        records = [rec(1, 4007), rec(2, 4007), rec(3, 4008)]
        cards = [{"id": f"original.{cid}"} for cid in (4007, 4008, 4009)]
        for links in (None, {4007: 0, 4008: 3}, {4008: 3}):
            with self.assertWarns(UserWarning):
                entries = p.for_cards(cards, records, id_to_index=links)
            self.assertEqual([entry["record_index"] for entry in entries], [3])

    def test_for_cards_is_sorted_and_carries_no_text(self):
        recs = [rec(2, 4009, "Zeta Name"), rec(1, 4007, "Alpha")]
        cards = [{"id": "original.4009", "name": "Zeta Name"}, {"id": "original.4007", "name": "Alpha"}]
        out = p.for_cards(cards, recs)
        self.assertEqual([e["external_id"] for e in out], [4007, 4009])
        self.assertEqual(out[0]["record_index"], 1)
        for e in out:
            self.assertEqual(p.validate(e), [])
            self.assertFalse(p.carries_game_data(e, {"Alpha", "Zeta Name", "Text."}))

    def test_carries_game_data_detects_a_leak(self):
        e = p.make("original.4007", 4007, 7)
        self.assertTrue(p.carries_game_data({**e, "language": "Alpha"}, {"Alpha"}))


if __name__ == "__main__":
    unittest.main()
