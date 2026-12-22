import io
import struct
import tempfile
import unittest
from contextlib import redirect_stderr
from pathlib import Path

import map_card as m  # sets sys.path for the reader and the schema
import card_db_reader as r
from test_card_db_reader import pack_ehp, synthetic


def rec(**kw):
    base = dict(index=1, card_id=4007, prop0=0, prop1=0, atk_raw=300, def_raw=250, flag31=1, attribute=1, kind=0, level=8,
                type_=1, password=1, genre=(0, 0, 0), sort=1, name="Alpha", description="Text.", icon=0, rarity_raw=4, reserved_raw=0)
    base.update(kw)
    return r.RawRecord(**base)


class MapTests(unittest.TestCase):
    def test_normal_monster_maps_every_field_with_its_scale(self):
        card, why = m.map_record(rec())
        self.assertIsNone(why)
        self.assertEqual(card, {"id": "original.4007", "name": "Alpha", "description": "Text.", "type": "monster", "race": "dragon",
                                "attribute": "light", "level": 8, "atk": 3000, "def": 2500, "abilities": ["normal"]})

    def test_unknown_stat_becomes_the_text_but_zero_stays_zero(self):
        self.assertEqual(m.stat_value(511), "?")
        self.assertEqual(m.stat_value(0), 0)
        self.assertEqual(m.stat_value(510), 5100)
        card, _ = m.map_record(rec(atk_raw=511, def_raw=0))
        self.assertEqual((card["atk"], card["def"]), ("?", 0))

    def test_every_kind_gives_its_abilities(self):
        for kind, want in m.KIND_ABILITIES.items():
            card, why = m.map_record(rec(kind=kind))
            self.assertEqual(card["abilities"], want, kind)

    def test_spell_and_trap_have_no_monster_fields_and_use_the_icon(self):
        spell, _ = m.map_record(rec(kind=13, icon=5, attribute=8, type_=22))
        self.assertEqual(spell, {"id": "original.4007", "name": "Alpha", "description": "Text.", "type": "spell", "subtype": "quick-play"})
        trap, _ = m.map_record(rec(kind=14, icon=1, attribute=9, type_=23))
        self.assertEqual((trap["type"], trap["subtype"]), ("trap", "counter"))

    def test_icon_incompatible_with_the_card_kind_is_skipped(self):
        card, why = m.map_record(rec(kind=14, icon=2))      # a field trap does not exist in the schema
        self.assertIsNone(card)
        self.assertIn("trap icon 2", why)
        self.assertIsNone(m.map_record(rec(kind=13, icon=1))[0])   # counter is trap-only

    def test_unmappable_values_are_skipped_with_a_reason_never_guessed(self):
        cases = [(dict(kind=9), "token"), (dict(kind=12), "kind 12"), (dict(attribute=0), "attribute 0"),
                 (dict(type_=0), "race code 0"), (dict(type_=21), "race code 21"), (dict(level=0), "level 0"),
                 (dict(level=13), "level 13"), (dict(flag31=0), "inactive")]
        for kw, text in cases:
            card, why = m.map_record(rec(**kw))
            self.assertIsNone(card, kw)
            self.assertIn(text, why)

    def test_empty_description_is_omitted(self):
        card, _ = m.map_record(rec(description=""))
        self.assertNotIn("description", card)

    def test_database_mapping_validates_against_the_schema_and_counts(self):
        db = r.RawDatabase("E", [rec(index=0, card_id=0, flag31=0), rec(), rec(index=2, card_id=4008, name=""), rec(index=3, card_id=4009, kind=9)])
        db.id_to_index = {4007: 1, 4008: 2, 4009: 3}
        res = m.map_database(db)
        self.assertEqual([c["id"] for c in res.cards], ["original.4007"])
        self.assertEqual([(i, why.split(":")[0].split(" ")[0]) for i, _, why in res.skipped], [(0, "inactive"), (2, "schema"), (3, "token")])
        for card in res.cards:
            self.assertEqual(m.card_schema.validate(card), [])

    def test_provisional_ids_do_not_depend_on_row_order(self):
        rows = [rec(), rec(index=2, card_id=4008, name="B")]
        lookup = {4007: 1, 4008: 2}
        for order in (rows, rows[::-1]):
            result = m.map_database(r.RawDatabase("E", order, lookup))
            self.assertEqual(sorted(c["id"] for c in result.cards), ["original.4007", "original.4008"])

    def test_swapped_ids_are_never_mapped(self):
        swapped = struct.pack("<9H", *([0] * 7 + [2, 1]))
        db = r.read_database(synthetic(**{"CARD_IntID.bin": swapped}))
        self.assertTrue(db.problems)
        self.assertEqual(db.id_to_index, {})
        result = m.map_database(db)
        self.assertEqual(result.cards, [])
        self.assertTrue(any(cid == 4007 and "CARD_IntID" in why for _, cid, why in result.skipped))

    def test_missing_and_conflicting_links_do_not_hide_valid_neighbors(self):
        rows = [rec(index=2, name="Wrong row"), rec(), rec(index=3, card_id=4009)]
        db = r.RawDatabase("E", rows, {4007: 1})
        result = m.map_database(db)
        self.assertEqual([c["name"] for c in result.cards], ["Alpha"])
        self.assertEqual([i for i, _, _ in result.skipped], [2, 3])
        self.assertEqual(result.invalid_links, 2)

    def test_reserved_zero_row_cannot_be_published(self):
        db = r.RawDatabase("E", [rec(index=0)], {4007: 0})
        result = m.map_database(db)
        self.assertEqual(result.invalid_links, 1)
        self.assertFalse(result.cards)

    def test_main_on_a_synthetic_pack_file(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "pack.ehp"
            path.write_bytes(pack_ehp(synthetic()))
            self.assertEqual(m.main(["reader", path]), 0)
            with redirect_stderr(io.StringIO()) as errors:
                swapped = struct.pack("<9H", *([0] * 7 + [2, 1]))
                path.write_bytes(pack_ehp(synthetic(**{"CARD_IntID.bin": swapped})))
                self.assertEqual(m.main(["reader", path]), 1)
                self.assertIn("4007", errors.getvalue())
                # Zero entries are absent from the reader index without a reader error.
                path.write_bytes(pack_ehp(synthetic(**{"CARD_IntID.bin": bytes(18)})))
                self.assertEqual(m.main(["reader", path]), 1)
                path.write_bytes(b"invalid")
                self.assertEqual(m.main(["reader", path]), 2)
                path.unlink()
                self.assertEqual(m.main(["reader", path]), 2)
                self.assertEqual(m.main(["reader"]), 2)


if __name__ == "__main__":
    unittest.main()
