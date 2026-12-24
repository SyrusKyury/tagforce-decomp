import copy
import tomllib
import unittest
from pathlib import Path

import pack_schema as ps

SKY = tomllib.loads((Path(__file__).parent / "fixtures" / "sky.toml").read_text(encoding="utf-8"))


def pack(**kw):
    p = copy.deepcopy(SKY)
    for k, v in kw.items():
        if v is ps:
            p.pop(k, None)
        else:
            p[k] = v
    return p


class PackSchemaTests(unittest.TestCase):
    def test_invalid_rarity_names_are_diagnosed(self):
        for name in ([], {}):
            errors = ps.validate_pack(pack(rarity=[{"name": name, "weight": 1}]))
            self.assertTrue(any("rarity[0].name" in e for e in errors))

    def test_schema_version_is_an_integer(self):
        for version in (True, 1.0):
            self.assertTrue(ps.validate_pack(pack(schema=version)))

    def test_parser_limits_are_reported(self):
        self.assertTrue(ps.validate_pack_text("price = " + "[" * 2000 + "]" * 2000))

    def test_fixture_is_valid(self):
        self.assertEqual(ps.validate_pack(SKY), [])

    def test_required_fields_and_ranges(self):
        for key in ("id", "name", "price", "slots", "rarity"):
            self.assertTrue(ps.validate_pack(pack(**{key: ps})), key)
        for bad in (-1, 1_000_001, 1.5, True):
            self.assertTrue(ps.validate_pack(pack(price=bad)), bad)
        for bad in (0, 21, "5"):
            self.assertTrue(ps.validate_pack(pack(slots=bad)), bad)
        self.assertEqual(ps.validate_pack(pack(price=0)), [])

    def test_id_name_and_unknown_fields(self):
        self.assertTrue(ps.validate_pack(pack(id="Sky")))
        self.assertTrue(ps.validate_pack(pack(name="")))
        self.assertTrue(ps.validate_pack(pack(color="blue")))
        self.assertTrue(ps.validate_pack(pack(schema=2)))
        self.assertEqual(ps.validate_pack(pack(schema=1)), [])

    def test_rarity_rules(self):
        self.assertTrue(ps.validate_pack(pack(rarity=[])))
        self.assertTrue(ps.validate_pack(pack(rarity=[{"name": "mythic", "weight": 1}])))
        self.assertTrue(ps.validate_pack(pack(rarity=[{"name": "rare", "weight": 0}])))
        self.assertTrue(ps.validate_pack(pack(rarity=[{"name": "rare", "weight": 1}, {"name": "rare", "weight": 2}])))
        self.assertTrue(ps.validate_pack(pack(rarity=[{"name": "rare", "weight": 1, "x": 1}])))
        self.assertTrue(ps.validate_pack(pack(rarity=["rare"])))

    def test_fields_for_the_shop_of_the_game(self):
        cards = [{"number": 4007, "rarity": "ultra-rare"}, {"number": 6957, "rarity": "common"}]
        self.assertEqual(ps.validate_pack(pack(message="m" * 120, look=48, game_card=cards)), [])
        for bad in ({"message": "m" * 121}, {"message": 1}, {"look": 0}, {"look": 49}, {"look": True}, {"game_card": 1}, {"game_card": [1]},
                    {"game_card": [{"number": 4006, "rarity": "rare"}]}, {"game_card": [{"number": 6958, "rarity": "rare"}]}, {"game_card": [cards[0], cards[0]]},
                    {"game_card": [{"number": 4010, "rarity": "super"}]}, {"game_card": [{"number": 4010}]}, {"game_card": [{**cards[0], "x": 1}]}):
            self.assertTrue(ps.validate_pack(pack(**bad)), bad)

    def test_a_common_card_needs_no_odds(self):
        only = {**SKY, "rarity": [{"name": "rare", "weight": 1}]}
        members, problems = ps.index_distributions(CARDS, {"lab.sky": only})
        self.assertIn(("lab.b", "common"), members["lab.sky"])
        self.assertEqual([p[0] for p in problems], ["lab.b", "lab.c"])

    def test_bad_toml(self):
        self.assertTrue(any("TOML" in p for p in ps.validate_pack_text("id = ")))
        self.assertEqual(ps.validate_pack_text((Path(__file__).parent / "fixtures" / "sky.toml").read_text()), [])


CARDS = {
    "lab.a": {"distribution": [{"pack": "lab.sky", "rarity": "rare"}]},
    "lab.b": {"distribution": [{"pack": "lab.sky", "rarity": "common"}, {"pack": "lab.gone", "rarity": "common"}]},
    "lab.c": {"distribution": [{"pack": "lab.sky", "rarity": "ultra-rare"}]},
    "lab.d": {},
}


class DistributionTests(unittest.TestCase):
    def test_bad_reference_types_keep_valid_neighbors(self):
        pid = SKY["id"]
        rarity = SKY["rarity"][0]["name"]
        rows = [42, {"pack": [], "rarity": rarity}, {"pack": pid, "rarity": {}}, {"pack": pid, "rarity": rarity}]
        cards = {"lab.card": {"distribution": rows}, "lab.other": {"distribution": 42}}
        members, problems = ps.index_distributions(cards, {pid: SKY})
        self.assertEqual(members[pid], [("lab.card", rarity)])
        self.assertEqual(len(ps.reference_diagnostics(problems)), 4)

    def test_valid_links_are_indexed_and_broken_ones_dropped_with_a_reason(self):
        membership, problems = ps.index_distributions(CARDS, {"lab.sky": SKY})
        self.assertEqual(membership["lab.sky"], [("lab.a", "rare"), ("lab.b", "common")])
        self.assertEqual(sorted(problems), [("lab.b", "lab.gone", "unknown pack"),
                                           ("lab.c", "lab.sky", "rarity 'ultra-rare' is not offered by the pack")])

    def test_the_card_with_a_broken_link_stays_in_its_other_packs(self):
        membership, _ = ps.index_distributions(CARDS, {"lab.sky": SKY})
        self.assertIn(("lab.b", "common"), membership["lab.sky"])

    def test_result_does_not_depend_on_card_order(self):
        rev = dict(reversed(list(CARDS.items())))
        self.assertEqual(ps.index_distributions(CARDS, {"lab.sky": SKY}), ps.index_distributions(rev, {"lab.sky": SKY}))

    def test_problems_become_pack_reference_warnings(self):
        _, problems = ps.index_distributions(CARDS, {"lab.sky": SKY})
        diags = ps.reference_diagnostics(problems)
        self.assertEqual({d["code"] for d in diags}, {"PACK_REFERENCE"})
        self.assertEqual({d["severity"] for d in diags}, {"warning"})
        self.assertEqual(ps.reference_diagnostics([]), [])

    def test_empty_pool_cannot_sell(self):
        membership, _ = ps.index_distributions(CARDS, {"lab.sky": SKY})
        self.assertFalse(ps.can_sell(SKY, membership["lab.sky"]))
        full = [("a", "common"), ("b", "rare"), ("c", "super-rare")]
        self.assertTrue(ps.can_sell(SKY, full))
        self.assertFalse(ps.can_sell(SKY, []))


if __name__ == "__main__":
    unittest.main()
