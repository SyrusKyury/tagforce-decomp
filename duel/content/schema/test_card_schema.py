import copy
import tomllib
import unittest
from pathlib import Path

import card_schema as cs

HERE = Path(__file__).parent
SKY = tomllib.loads((HERE / "fixtures" / "sky-dragon.toml").read_text())


def card(**kw):
    c = copy.deepcopy(SKY)
    for k, v in kw.items():
        if v is cs:
            c.pop(k, None)
        else:
            c[k] = v
    return c


class CardSchemaTests(unittest.TestCase):
    def test_parser_limits_and_missing_files_are_diagnostics(self):
        import tempfile
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "card.toml"
            self.assertTrue(cs.validate_file(path))
            path.write_text("x = " + "[" * 2000 + "]" * 2000, encoding="utf-8")
            self.assertTrue(cs.validate_file(path))

    def test_malformed_pack_reference_is_a_diagnostic(self):
        for value in ([], {"id": "bad"}):
            with self.subTest(value=value):
                errors = cs.validate(card(distribution=[{"pack": value, "rarity": "rare"}]))
                self.assertTrue(any("pack" in error for error in errors))

    def test_subtype_must_match_card_family(self):
        for family, allowed, denied in (("spell", "quick-play", "counter"),
                                        ("trap", "counter", "equip")):
            item = {"type": family, "id": "lab.demo", "name": "Demo"}
            for subtype in ("normal", "continuous", allowed):
                self.assertEqual(cs.validate(dict(item, subtype=subtype)), [])
            self.assertTrue(cs.validate(dict(item, subtype=denied)))

    def test_both_fixtures_are_valid(self):
        self.assertEqual(cs.validate_file(HERE / "fixtures" / "sky-dragon.toml"), [])
        self.assertEqual(cs.validate_file(HERE / "fixtures" / "dark-hole-like.toml"), [])

    def test_the_documentation_example_is_identical_to_the_fixture(self):
        doc = HERE.parents[2] / "docs" / "duel-engine" / "examples" / "sky-dragon" / "card.toml"
        self.assertEqual(doc.read_text(), (HERE / "fixtures" / "sky-dragon.toml").read_text())

    def test_summon_table(self):
        for good in ({}, {"normal": False}, {"normal": False, "set": False, "special": "restricted"}, {"special": "standard"}):
            self.assertEqual(cs.validate(card(summon=good)), [], good)
        for bad in (5, {"normal": 0}, {"normal": False, "set": True}, {"special": "exclusive"}, {"special": "forbidden"}, {"cost": 1}):
            self.assertTrue(any(p.startswith("summon") for p in cs.validate(card(summon=bad))), bad)
        for abilities, good in ((["fusion"], True), (["fusion", "effect"], True), (["effect"], False), (["ritual"], False), ("fusion", False), (None, False)):
            problems = cs.validate({**card(summon={"special": "exclusive"}), "abilities": abilities})
            self.assertEqual('summon.special: "exclusive" is only for a Fusion Monster' not in problems, good, abilities)
        spell = {"type": "spell", "id": "lab.demo", "name": "Demo", "summon": {"normal": False}}
        self.assertTrue(any("summon" in p for p in cs.validate(spell)))

    def test_required_fields(self):
        for key in ("id", "name", "type"):
            self.assertTrue(any(key in p for p in cs.validate(card(**{key: cs}))), key)

    def test_id_grammar(self):
        for bad in ("Sky.Dragon", "nodot", "lab.", ".x", "../x.y", "lab.sky dragon"):
            self.assertTrue(cs.validate(card(id=bad)), bad)
        self.assertEqual(cs.validate(card(id="lab.sky_dragon-2")), [])

    def test_unknown_field_and_version(self):
        self.assertTrue(any("unknown" in p for p in cs.validate(card(pointer=1))))
        self.assertTrue(any("version" in p for p in cs.validate(card(schema=2))))
        self.assertEqual(cs.validate(card(schema=1)), [])

    def test_stats_ranges_and_unknown_stat(self):
        for bad in (1801, -10, 5110, 1.5, True, "high"):
            self.assertTrue(cs.validate(card(atk=bad)), bad)
        self.assertEqual(cs.validate(card(atk="?", **{"def": "?"})), [])
        self.assertEqual(cs.validate(card(atk=0)), [])
        self.assertEqual(cs.validate(card(atk=5100)), [])

    def test_level_range(self):
        for bad in (0, 13, "6"):
            self.assertTrue(cs.validate(card(level=bad)), bad)

    def test_monster_needs_its_stats(self):
        for key in ("race", "attribute", "level", "atk", "def"):
            self.assertTrue(any("required for a monster" in p for p in cs.validate(card(**{key: cs}))), key)

    def test_spell_must_not_carry_monster_fields(self):
        spell = tomllib.loads((HERE / "fixtures" / "dark-hole-like.toml").read_text())
        spell["atk"] = 0
        self.assertTrue(any("not allowed on a spell" in p for p in cs.validate(spell)))

    def test_enums_and_lists(self):
        self.assertTrue(cs.validate(card(race="Dragon")))
        self.assertTrue(cs.validate(card(abilities=["effect", "effect"])))
        self.assertTrue(cs.validate(card(abilities=["magic"])))
        self.assertTrue(cs.validate(card(archetypes="sky")))

    def test_distribution_rules(self):
        self.assertTrue(cs.validate(card(distribution=[{"pack": "lab.sky"}])))
        self.assertTrue(cs.validate(card(distribution=[{"pack": "lab.sky", "rarity": "mythic"}])))
        dup = [{"pack": "lab.sky", "rarity": "rare"}, {"pack": "lab.sky", "rarity": "common"}]
        self.assertTrue(any("second entry" in p for p in cs.validate(card(distribution=dup))))
        self.assertTrue(cs.validate(card(distribution=[{"pack": "lab.sky", "rarity": "rare", "price": 1}])))
        self.assertEqual(cs.validate(card(distribution=cs)), [])

    def test_password_and_obtain(self):
        for word in ("00000001", "12345678", "99999999"):
            self.assertEqual(cs.validate(card(password=word, obtain="found")), [], word)
        for word in ("00000000", "1234567", "123456789", "1234567a", 12345678):
            self.assertTrue(cs.validate(card(password=word)), word)
        self.assertTrue(cs.validate(card(obtain="shop")))

    def test_text_limits(self):
        self.assertTrue(cs.validate(card(name="")))
        self.assertTrue(cs.validate(card(name="x" * 65)))

    def test_bad_toml_and_main(self):
        bad = HERE / "fixtures" / "broken.toml"
        bad.write_text('id = "lab.x"\nname = ')
        try:
            self.assertTrue(any("TOML" in p for p in cs.validate_file(bad)))
        finally:
            bad.unlink()
        self.assertEqual(cs.main(["x", str(HERE / "fixtures" / "sky-dragon.toml")]), 0)
        self.assertEqual(cs.main(["x"]), 2)


if __name__ == "__main__":
    unittest.main()
