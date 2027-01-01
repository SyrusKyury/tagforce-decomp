import json
import re
import shutil
import subprocess
import sys
import tempfile
import tomllib
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
DUEL = HERE.parents[1]
sys.path.insert(0, str(DUEL / "catalog" / "check"))
import check_cards  # noqa: E402

NODE = shutil.which("node")


def call(expression, *args):
    code = f"const w = require({json.dumps(str(HERE / 'card_writer.js'))}); const a = JSON.parse(process.argv[1]);" \
           f"process.stdout.write(JSON.stringify({expression}))"
    return json.loads(subprocess.run([NODE, "-e", code, json.dumps(args)], check=True, capture_output=True, text=True, encoding="utf-8").stdout)


@unittest.skipIf(NODE is None, "node is not installed")
class CardWriterTests(unittest.TestCase):
    def test_every_multiplier_can_be_chosen(self):
        """The editor writes a recipe through compact(): one for a number of counters has no zones."""
        made = call("""['monster', 'spell', 'trap'].flatMap((type) => { const card = { type, subtype: 'normal', abilities: ['effect'] };
            return w.timings(card).flatMap((t) => w.programVerbs(card, t.key).flatMap((verb) => ['counters', 'link', 'used', 'die', 'paid', 'chosen'].map((kind) => {
              const full = w.normalizeProgram(card, { program: 1, timing: t.key, chance: { kind: 'die', min: 1 }, do: [{ verb, per: { [kind]: true } }] }), text = w.build(w.compact(card, full));
              return JSON.stringify(w.normalizeProgram(card, w.upgrade(card, w.parse(text)))) === JSON.stringify(full) && (kind !== 'counters' || !full.do[0].per || Boolean(full.do[0].per.counters)); }))); }).reduce((n, ok) => [n[0] + ok, n[1] + 1], [0, 0])""")
        self.assertEqual(made[0], made[1])
        self.assertGreater(made[1], 3000)

    def test_a_comparison_with_another_card_and_the_older_filter_for_lv_monsters(self):
        step = {"verb": "summon", "side": "self", "from": ["deck"], "filter": {"like": {"card": "self", "named": "either", "level": "higher"}}}
        text = call("w.build(w.normalizeProgram({type: 'monster'}, {program: 1, timing: 'ignition', do: [a[0]]}))", step)
        self.assertIn('compared = { with = "this_card", named = "either", level = "higher" }', text)
        self.assertEqual(call("w.parse(a[0]).do[0].filter", text), step["filter"])
        older = text.replace('"like":{"card":"self","named":"either","level":"higher"}', '"line":{"of":"self","to":"up"}') \
            .replace('compared = { with = "this_card", named = "either", level = "higher" }', 'level_line = { of = "this_card", next = "up" }')
        self.assertEqual(call("w.build(w.parse(a[0]))", older), text)
        # what the effect does not know cannot be compared
        self.assertEqual(call("w.normalizeProgram({type: 'monster'}, {program: 1, timing: 'ignition', do: [a[0]]}).do[0].filter",
                              {**step, "filter": {"like": {"card": "paid", "level": "lower"}}}), {})

    def test_a_question_has_the_names_of_the_cards_and_the_script_their_numbers(self):
        program = {"program": 1, "timing": "ignition", "do": [{"verb": "summon", "side": "self", "from": ["hand"], "filter": {"cards": ["me.koala", 4041, 4042]}}]}
        names = "(x) => ({'me.koala': 'Koala Kun', 4041: 'Dark Magician'})[x]"
        asked, plain, text = call(f"((p) => [w.effectQuestion(p, {names}), w.effectQuestion(p), w.build(p)])(w.normalizeProgram({{type: 'monster'}}, a[0]))", program)
        self.assertIn('"Koala Kun" or "Dark Magician" or copy of card 4042', asked)
        for unchanged in (plain, text):
            self.assertIn('"me.koala" or copy of card 4041', unchanged)

    def test_atk_and_def_can_be_swapped_as_long_as_the_card_is_there(self):
        program = {"program": 1, "timing": "always", "do": [{"verb": "swap_stats", "side": "both"}, {"verb": "atk", "side": "self", "target": "self", "of": {"card": "self", "stat": "def"}}]}
        made = call("w.normalizeProgram({type: 'monster'}, a[0])", program)
        self.assertEqual(made["do"][0]["verb"], "swap_stats")
        self.assertIn("swapped", call("w.build(a[0])", made))

    def test_several_values_in_one_filter(self):
        step = {"verb": "destroy", "side": "opponent", "from": ["monster"], "filter": {"archetype": ["Ojama", "Armed Dragon", "ojama"], "attribute": ["light", "dark"], "race": ["dragon"], "cards": ["me.a", "4041", "me.a", "12"]}}
        text = call("w.build(w.normalizeProgram({type: 'monster'}, {program: 1, timing: 'ignition', do: [a[0]]}))", step)
        filter_ = {"archetype": ["ojama", "armed-dragon"], "attribute": ["light", "dark"], "race": "dragon", "cards": ["me.a", 4041]}
        self.assertEqual(call("w.parse(a[0]).do[0].filter", text), filter_)
        for words in ('LIGHT or DARK Dragon "Ojama" or "Armed Dragon" "me.a" or copy of card 4041', 'archetype = { "ojama", "armed-dragon" }', 'attribute = { "light", "dark" }', 'race = "dragon"', 'cards = { "me.a", 4041 }'):
            self.assertIn(words, text)
        self.assertEqual(call("w.archetypesOf(w.parse(a[0]))", text), ["ojama", "armed-dragon"])
        # one value, in whatever form, is the text it always was
        same = {"archetype": "sky", "attribute": "light", "race": "dragon", "named": "me.a"}
        build = "w.build(w.normalizeProgram({type: 'monster'}, {program: 1, timing: 'ignition', do: [{verb: 'destroy', side: 'opponent', filter: a[0]}]}))"
        self.assertEqual(call(build, {"archetype": ["sky", "Sky"], "attribute": ["light"], "race": ["dragon", ""], "cards": ["me.a"]}), call(build, same))
        self.assertNotIn("cards =", call(build, {**same, "cards": []}).split("zone =")[1].split("face")[0].replace('named = "me.a"', ""))
        summon = call("w.build(w.normalizeSummon(a[0]))", {"summon": "fusion", "materials": [{"race": ["dragon", "fiend"], "archetype": ["sky", "sea"], "attribute": ["light", "light"]}]})
        self.assertIn('Material { archetype = { "sky", "sea" }, attribute = "light", race = { "dragon", "fiend" } }', summon)

    def test_every_combination_of_choices_loads_and_plays(self):
        with tempfile.TemporaryDirectory() as tmp:
            made = int(subprocess.run([NODE, str(HERE / "write_all.js"), tmp], check=True, capture_output=True, text=True).stdout)
            self.assertGreater(made, 1000)
            status, text = check_cards.check(tmp, 200)
            self.assertEqual(status, 0, text[-2000:])
            self.assertIn(f"{made} cards", text)

    def test_the_written_toml_holds_what_was_given(self):
        card = {"id": "me.a", "name": 'A "quoted" \\ name', "description": "Two\nlines\t\u007f è 🐉", "type": "monster", "race": "dragon",
                "attribute": "dark", "level": 5, "atk": "?", "def": 0, "abilities": ["effect", "ritual"], "archetypes": ["sky"],
                "password": "00012345", "obtain": "found", "summon": {"normal": False, "special": "restricted"}, "distribution": [{"pack": "me.p", "rarity": "rare"}]}
        self.assertEqual(tomllib.loads(call("w.toToml(a[0])", card)), card)
        self.assertEqual(tomllib.loads(call("w.toToml({id: 'x\\ud800y', name: '\\udc00'})")), {"id": "xy", "name": ""})

    def test_a_free_password_is_not_one_that_is_taken(self):
        self.assertEqual(call("(() => { const r = [0, 0, 0.5]; return w.freePassword(['00000001'], () => r.shift()); })()"), "50000000")
        self.assertEqual(call("w.freePassword([], () => 0.9999999999)"), "99999999")

    def test_a_name_becomes_a_valid_id(self):
        for name, want in (("Volpe delle Lanterne", "volpe-delle-lanterne"), ("  È già!  ", "e-gia"), ("青眼", "card"), ("a" * 80, "a" * 60), ("7 Colors", "7-colors")):
            self.assertEqual(call("w.slug(a[0])", name), want)

    def test_an_archetype_becomes_a_valid_name_and_reads_back(self):
        for text, want in (("Sky  Lord", "sky-lord"), ("Volpi d'Oro", "volpi-doro"), ("  \u00c8 gi\u00e0! ", "e-gia"), ("Blue-Eyes", "blue-eyes"), ("a" * 31 + " b", "a" * 31), ("...", "")):
            self.assertEqual(call("w.archetype(a[0])", text), want)
        known = call("w.ARCHETYPES")
        self.assertTrue(all(re.fullmatch("[a-z][a-z0-9-]{0,31}", name) for name in known), known)
        self.assertEqual((len(set(known)), known[8], known[:25]), (len(known), "elemental-hero", call("w.FAMILIES")))
        self.assertEqual(call("w.ARCHETYPES.concat('sky-lord').filter(x => w.archetype(w.archetypeLabel(x)) !== x)"), [])
        self.assertEqual(call("['blue-eyes', 'sky-lord'].map(w.archetypeLabel)"), ["Blue-Eyes", "Sky Lord"])

    def test_rules_and_rarities(self):
        self.assertEqual(call("w.normalizeRules({type: 'monster'}, ['piercing', 'nothing', 'cannot_attack'])"), {"rules": ["cannot_attack", "piercing"]})
        self.assertEqual(call("w.rulesOf({timing: 'always', action: 'battle_proof'}).concat(w.rulesOf({action: 'draw'}))"), ["not_destroyed_by_battle"])
        self.assertIn("EquippedCard", call("w.build(w.normalizeRules({type: 'spell', subtype: 'equip'}, ['piercing']))"))
        self.assertEqual(call("Object.keys(w.RARITIES).map(k => w.RARITIES[k].raw)"), [0, 1, 3, 4, 5, 6, 7])
        self.assertEqual(call("[w.nameInk({type: 'monster'}), w.nameInk({type: 'trap'}, 'super')].map(x => x.fill)"), ["#000000", "#ffffff"])

    def test_an_impossible_choice_is_replaced_and_amounts_are_bounded(self):
        spell = {"type": "spell", "subtype": "normal"}
        self.assertEqual(call("w.normalize(a[0], a[1])", spell, {"timing": "destroyed_battle", "action": "piercing", "optional": True, "cost": "tribute"}),
                         {"timing": "activate", "action": "damage", "n": 500})
        monster = {"type": "monster"}
        for given, want in ((0, 500), (-5, 100), (10 ** 9, 10000), ("abc", 500), (250.4, 250)):
            self.assertEqual(call("w.normalize(a[0], a[1])", monster, {"timing": "summon", "action": "damage", "n": given})["n"], want)

    def test_a_way_to_summon_is_bounded_and_reads_back(self):
        given = {"summon": "special", "consume": "eat", "materials": [{"count": 9, "zone": "moon", "attribute": "fire", "level_min": 40}, {"count": 2}]}
        want = {"summon": "special", "materials": [{"count": 5, "attribute": "fire", "level_min": 12}], "consume": "banish"}
        self.assertEqual(call("w.normalizeSummon(a[0])", given), want)
        self.assertEqual(call("w.normalizeSummon({summon: 'fusion', consume: 'banish', materials: [{named: ' me.a ', race: 'dragon', zone: 'hand'}]})"),
                         {"summon": "fusion", "materials": [{"named": "me.a"}]})
        self.assertEqual(call("w.normalizeSummon({summon: 'contact', materials: [{}]})"), {"summon": "contact", "consume": "shuffle_into_deck"})
        text = call("w.build(w.normalizeSummon(a[0]))", given)
        self.assertIn('Material { count = 5, attribute = "fire", level_min = 12 }', text)
        self.assertEqual(call("w.parse(a[0])", text), want)
        self.assertIsNone(call("w.parse(a[0])", text.replace('"banish"\n}', '"eat"\n}')))

    def test_a_material_can_ask_for_an_archetype(self):
        made = call("w.normalizeSummon({summon: 'fusion', materials: [{archetype: ' Sky  Lord ', race: 'dragon'}, {named: 'me.a', archetype: 'sky'}, {archetype: '  '}]})")
        self.assertEqual(made["materials"], [{"archetype": "sky-lord", "race": "dragon"}, {"named": "me.a"}, {}])
        self.assertIn('Material { archetype = "sky-lord", race = "dragon" }', call("w.build(a[0])", made))

    def test_a_material_can_be_a_card_of_the_game(self):
        made = call("w.normalizeSummon({summon: 'fusion', materials: [{original: '4007', race: 'dragon', count: 2}, {original: 3999}, {original: '40x7'}]})")
        self.assertEqual(made["materials"], [{"count": 2, "original": 4007}, {}, {}])
        self.assertIn("Material { count = 2, original = 4007 }", call("w.build(a[0])", made))

    def test_conditions_and_costs_are_joined(self):
        program = {"program": 1, "timing": "ignition", "do": [{"verb": "damage", "n": 100, "per": {"paid": True}}],
                   "if": {"kind": "did", "what": "attacked"}, "ifs": [{"join": "or", "kind": "did", "who": "this", "what": "took_damage", "when": "summoned"}, {"kind": "nonsense"}],
                   "cost": {"kind": "life", "n": 500}, "costs": [{"join": "and", "kind": "discard", "n": 2, "up_to": True}, {"join": "or", "kind": "send_self"}]}
        made = call("w.normalizeProgram(a[0], a[1])", {"type": "monster"}, program)
        self.assertEqual(made["ifs"], [{"join": "or", "kind": "did", "who": "self", "what": "took_damage", "when": "turn", "cmp": "at_least", "n": 1000}])
        self.assertEqual([[c["kind"] for c in way] for way in call("w.waysOf(w.costsOf(a[0]))", made)], [["life", "discard"], ["send_self"]])
        self.assertEqual(made["do"][0]["per"], {"paid": True})
        self.assertEqual(call("w.parse(w.build(a[0]))", made), made)
        self.assertIn("pay 500 LP and discard 1 to 2 cards or send this card to the Graveyard", call("w.describe(a[0])", made))
        # what does not fit goes away: no cost for what holds as long as it is there, nothing that pays with a Spell in the Graveyard
        self.assertNotIn("cost", call("w.normalizeProgram(a[0], a[1])", {"type": "monster"}, {**program, "timing": "always"}))
        self.assertNotIn("send_self", call("w.programCosts(a[0], a[1])", {"type": "monster"}, "from_graveyard"))

    def test_up_to_a_number_of_cards(self):
        monster = {"type": "monster"}
        step = {"verb": "destroy", "side": "opponent", "count": 3, "up_to": True}
        made = call("w.normalizeProgram(a[0], a[1])", monster, {"program": 1, "timing": "ignition", "do": [step, {**step, "count": 1}, {**step, "pick": "random"}, {"verb": "discard", "side": "self", "count": 2, "up_to": True}]})
        self.assertEqual([s.get("up_to") for s in made["do"]], [True, None, None, True])
        self.assertIn("up_to = 3", call("w.build(a[0])", made))
        self.assertEqual(call("w.parse(w.build(a[0]))", made), made)
        said = call("w.describe(a[0])", made)
        self.assertIn("destroy up to 3 ", said)
        self.assertIn("you discard up to 2 ", said)

    def test_an_effect_can_be_about_an_archetype(self):
        monster = {"type": "monster"}
        for action, timing, want in (("search", "summon", 'level_max = 4, archetype = "sky-lord" }'), ("revive", "summon", 'summonable = true, archetype = "sky-lord" }'),
                                     ("all_atk", "always", 'controller = "self", archetype = "sky-lord" }'), ("boost_def", "quick", 'face = "up", archetype = "sky-lord" }')):
            made = call("w.normalize(a[0], a[1])", monster, {"timing": timing, "action": action, "archetype": "Sky Lord"})
            self.assertEqual(made["archetype"], "sky-lord")
            self.assertIn(want, call("w.build(a[0])", made))
        self.assertNotIn("archetype", call("w.normalize(a[0], a[1])", monster, {"timing": "summon", "action": "draw", "archetype": "sky"}))

    def test_a_way_with_a_condition_may_have_no_materials(self):
        made = call("w.normalizeSummon({summon: 'special', when: 'no_own_monsters', materials: [], consume: 'banish'})")
        self.assertEqual(made, {"summon": "special", "when": "no_own_monsters", "materials": []})
        self.assertIn('from = "hand",\n    when = "no_own_monsters"\n}', call("w.build(a[0])", made))
        self.assertEqual(len(call("w.normalizeSummon({summon: 'special', when: 'raining', materials: []})")["materials"]), 1)
        self.assertNotIn("when", call("w.normalizeSummon({summon: 'fusion', when: 'no_own_monsters'})"))

    def test_a_script_changed_by_hand_is_not_taken_for_a_recipe(self):
        text = call("w.build(w.normalize({type: 'monster'}, {timing: 'summon', action: 'draw', n: 2}))")
        self.assertEqual(call("w.parse(a[0])", text)["n"], 2)
        for changed in (text.replace("draw(ctx.controller, 2", "draw(ctx.controller, 3"), text + "-- note\n", "return 1", "-- editor: {", '-- editor: {"timing":"no"}\n', ""):
            self.assertIsNone(call("w.parse(a[0])", changed))


if __name__ == "__main__":
    unittest.main()
