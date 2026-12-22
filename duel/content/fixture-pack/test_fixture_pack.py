"""The synthetic pack fixture: two good relationships, an unknown pack and a rarity the pack does not offer."""
import json
import sys
import tomllib
import unittest
from pathlib import Path

HERE = Path(__file__).parent
sys.path.insert(0, str(HERE.parent / "pack"))
sys.path.insert(0, str(HERE.parent / "schema"))
import card_schema  # noqa: E402
import pack_schema  # noqa: E402


def load():
    pack = tomllib.loads((HERE / "pack.toml").read_text(encoding="utf-8"))
    cards = {}
    for p in sorted((HERE / "cards").glob("*.toml")):
        card = tomllib.loads(p.read_text(encoding="utf-8"))
        cards[card["id"]] = card
    return pack, cards


class FixturePack(unittest.TestCase):
    def test_pack_is_valid(self):
        pack, _ = load()
        self.assertEqual(pack_schema.validate_pack(pack), [])

    def test_every_card_is_valid_even_with_a_broken_reference(self):
        _, cards = load()
        self.assertEqual(len(cards), 4)
        for cid, card in cards.items():
            self.assertEqual(card_schema.validate(card), [], cid)

    def test_membership_and_problems_match_expected(self):
        pack, cards = load()
        membership, problems = pack_schema.index_distributions(cards, {pack["id"]: pack})
        expected = json.loads((HERE / "expected.json").read_text(encoding="utf-8"))
        self.assertEqual({k: [list(x) for x in v] for k, v in membership.items()}, expected["membership"])
        self.assertEqual([list(p) for p in problems], expected["problems"])

    def test_missing_reference_keeps_the_card_and_warns(self):
        pack, cards = load()
        _, problems = pack_schema.index_distributions(cards, {pack["id"]: pack})
        diags = pack_schema.reference_diagnostics(problems)
        self.assertEqual(len(diags), 2)
        self.assertTrue(all(d["code"] == "PACK_REFERENCE" for d in diags))
        self.assertIn("lab.lost-pup", cards)

    def test_result_does_not_depend_on_card_order(self):
        pack, cards = load()
        rev = dict(reversed(list(cards.items())))
        self.assertEqual(pack_schema.index_distributions(cards, {pack["id"]: pack}),
                         pack_schema.index_distributions(rev, {pack["id"]: pack}))

    def test_pack_cannot_sell_without_a_card_per_rarity(self):
        pack, cards = load()
        membership, _ = pack_schema.index_distributions(cards, {pack["id"]: pack})
        self.assertFalse(pack_schema.can_sell(pack, membership[pack["id"]]))


if __name__ == "__main__":
    unittest.main()
