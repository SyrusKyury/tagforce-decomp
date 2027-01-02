#!/usr/bin/env node
/* cards.js OUTPUT: the cards of duel_test.c, made as the game's page makes them. The order is the enum of the test. */
"use strict";
const fs = require("fs"), GC = require("../../platform/web/ui/lib/game_cards.js"), W = require("../../duel/content/patch-js/card_writer.js");
const plain = (w, h) => new Uint8ClampedArray(w * h * 4).fill(255);
const recipes = [
  [{ timing: "normal_summon", action: "damage", n: 500 }],
  [{ timing: "normal_summon", action: "damage", n: 200, per: "own_graveyard" }],
  [{ timing: "summon", action: "draw", n: 2 }],
  [{ timing: "destroyed_battle", action: "gain_lp", n: 1000 }],
  [{ timing: "destroyed_battle", action: "draw", n: 1, optional: true }],
  [{ timing: "summon", action: "destroy_all" }],
  [{ timing: "ignition", action: "damage", n: 300 }],
  [{ timing: "always", action: "atk", n: 300 }, { timing: "always", action: "def", n: 100, per: "own_hand" }],
  [],
  [{ timing: "summon", action: "damage", n: 100 }, { timing: "destroyed_battle", action: "gain_lp", n: 700 }],
  [{ timing: "normal_summon", action: "destroy_monster" }],
  [{ timing: "destroyed_battle", action: "banish_monster", optional: true }],
  [{ timing: "ignition", action: "bounce" }],
  [{ timing: "ignition", action: "boost_atk", n: 500 }, { timing: "normal_summon", action: "boost_def", n: 400 }],
  // the other moments
  [{ timing: "attacks", action: "gain_lp", n: 100 }],
  [{ timing: "to_graveyard", action: "gain_lp", n: 100 }],
  [{ timing: "standby", action: "gain_lp", n: 100 }],
  [{ timing: "flipped", action: "gain_lp", n: 100 }],
  // costs
  [{ timing: "ignition", action: "damage", n: 1000, cost: "life", costN: 700 }],
  [{ timing: "ignition", action: "draw", n: 1, cost: "discard", costN: 2 }],
  [{ timing: "ignition", action: "destroy_monster", cost: "tribute" }, { timing: "to_graveyard", action: "gain_lp", n: 100 }],
  [{ timing: "normal_summon", action: "gain_lp", n: 1000, cost: "discard", costN: 1, optional: true }],
  [{ timing: "ignition", action: "boost_atk", n: 500, cost: "tribute" }],
  // choices
  [{ timing: "normal_summon", action: "destroy_spell_trap" }],
  [{ timing: "normal_summon", action: "revive" }, { timing: "ignition", action: "revive", cost: "tribute" }],
  [{ timing: "normal_summon", action: "search", n: 4 }],
  // as long as it is face-up
  [{ timing: "always", action: "all_atk", n: 300 }, { timing: "always", action: "all_def", n: 100 }],
  [{ timing: "always", action: "piercing" }, { timing: "always", action: "two_attacks" }, { timing: "always", action: "atk", n: 500 }],
  [{ timing: "always", action: "direct_attack" }],
  [{ timing: "always", action: "battle_proof" }],
  [{ timing: "always", action: "effect_proof" }],
  [{ timing: "always", action: "untargetable" }],
  [{ timing: "always", action: "cannot_attack" }],
];
const LIKE = 4078;                                       // the card after the last one borrows the effect of this card of the game
const cards = recipes.map((list, slot) => {
  const scripts = list.map((r, i) => ["effect-" + "ab"[i] + ".lua", new TextEncoder().encode(W.build(W.normalize({ type: "monster" }, r)))]);
  const card = { id: "t." + slot, name: "Card " + slot, description: "", head: [1, 0, 11, 4, 4, 0, 0, 0], atk: 1000, def: 1000, scripts };
  const found = GC.effects(card);
  if (found.problems.length || found.programs.length + (found.rules ? list.filter((r) => W.rulesOf(r).length).length : 0) !== list.length) { throw new Error(slot + ": " + found.problems.join()); }
  return { slot, card, picture: plain(78, 78), strip: plain(96, 12), medium: plain(64, 64), small: plain(22, 30) };
});
cards.push({ ...cards[8], slot: cards.length, card: { ...cards[8].card, id: "t.33" }, like: LIKE });
cards.push({ ...cards[8], slot: cards.length, card: { ...cards[8].card, id: "t.34", head: [1, 0, 11, 4, 8, 0, 0, 0] } });     // level 8
// Summons, Spells and Traps. head of the catalog: type, subtype, race, attribute, level, kinds (1 effect, 2 Fusion, 4 Ritual), limits
const monster = (kinds, limits, level, ...list) => ({ head: [1, 0, 11, 4, level, kinds, limits, 0], list });
const spell = (subtype, ...list) => ({ head: [2, subtype, 0, 0, 0, 0, 0, 0], list });
const trap = (subtype, ...list) => ({ head: [3, subtype, 0, 0, 0, 0, 0, 0], list });
const prog = (timing, steps, rest = {}) => ({ program: 1, timing, do: steps, ...rest });
const as = (ability, kinds, ...list) => ({ ...monster(kinds, 0, 4, ...list), ability });
const more = [
  monster(1, 3, 4, { summon: "special", materials: [{ zone: "graveyard", race: "dragon" }, { zone: "graveyard", attribute: "fire" }], consume: "banish" }),
  monster(1, 1, 8, { summon: "special", materials: [{ zone: "monster", count: 2 }], consume: "send_to_graveyard" }),
  monster(1, 0, 4, { summon: "special", materials: [{}, { race: "beast" }], consume: "shuffle_into_deck" }),
  monster(2, 3, 8, { summon: "fusion", materials: [{}, { race: "beast" }] }, { summon: "contact", consume: "shuffle_into_deck" }),
  monster(2, 3, 8, { summon: "fusion", materials: [{ named: "t.8" }, { race: "dragon", level_min: 4 }] }),
  monster(4, 3, 7),
  spell(5, { timing: "ritual", action: "ritual" }),
  spell(0, { timing: "activate", action: "fusion" }),
  spell(0, { timing: "activate", action: "damage", n: 500, cost: "discard", costN: 1 }),
  spell(4, { timing: "activate", action: "draw", n: 1 }),
  spell(1, { timing: "always", action: "all_atk", n: 300 }),
  spell(3, { timing: "always", action: "all_def", n: 200 }),
  spell(2, { timing: "equipped", action: "atk", n: 500 }, { timing: "equipped", action: "battle_proof" }),
  trap(0, { timing: "on_attack", action: "destroy_attacker" }),
  trap(0, { timing: "on_summon", action: "destroy_summoned" }),
  trap(6, { timing: "on_activation", action: "negate" }),
  trap(0, { timing: "activate", action: "destroy_monster" }),
  spell(0, { timing: "activate", action: "damage", n: 100, per: "own_hand" }),
  monster(4, 3, 4),
  { ...monster(0, 0, 4), archetypes: ["sky", "sea"] },
  monster(1, 3, 4, { summon: "special", materials: [{ zone: "graveyard", archetype: "sky", count: 2 }], consume: "banish" }),
  monster(2, 3, 8, { summon: "fusion", materials: [{ archetype: "sky" }, {}] }),
  monster(2, 3, 8, { summon: "fusion", materials: [{ original: 4700, count: 2 }] }),
  monster(1, 1, 5, { summon: "special", when: "only_opponent_monsters", materials: [] }),
  monster(1, 0, 4, { summon: "special", when: "no_own_monsters", materials: [{ zone: "hand" }], consume: "banish" }),
  monster(1, 0, 4, { timing: "quick", action: "destroy_monster" }),
  monster(1, 0, 4, { timing: "normal_summon", action: "search", n: 4, archetype: "sky" }),
  monster(1, 0, 4, { timing: "normal_summon", action: "revive", archetype: "sky" }),
  monster(1, 0, 4, { timing: "always", action: "all_atk", n: 300, archetype: "sky" }, { timing: "ignition", action: "boost_def", n: 500, archetype: "sky" }),
  { ...monster(1, 0, 4, { timing: "normal_summon", action: "search", n: 4, archetype: "monarch" }, { timing: "always", action: "all_atk", n: 300, archetype: "monarch" }), archetypes: ["elemental-hero"] },
  monster(1, 0, 4, { rules: ["cannot_change_position"] }),
  monster(1, 0, 4, { rules: ["not_tributed_for_summon"] }),
  monster(1, 0, 4, { rules: ["not_tributed"] }),
  monster(1, 0, 4, { rules: ["not_banished"] }),
  monster(1, 0, 4, { rules: ["unaffected_by_spells"] }),
  monster(1, 0, 4, { rules: ["unaffected_by_traps"] }),
  monster(1, 0, 4, { rules: ["cannot_change_control"] }),
  monster(1, 0, 4, { rules: ["no_battle_damage"] }),
  // programs: several actions, conditions, costs and filters
  monster(1, 0, 4, prog("normal_summon", [{ verb: "damage", side: "opponent", n: 300 }, { verb: "draw", side: "self", n: 1 }, { verb: "gain_lp", side: "self", n: 200 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "damage", side: "both", n: 500 }], { if: { kind: "count", side: "opponent", from: ["monster"], cmp: "at_least", n: 2 } })),
  monster(1, 0, 4, prog("ignition", [{ verb: "destroy", side: "both", from: ["monster"], pick: "all", filter: { atk_min: 1100 } }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "destroy", side: "opponent", from: ["monster", "spell_trap"], pick: "choose", count: 2 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "mill", side: "opponent", n: 3 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "banish", side: "opponent", from: ["graveyard"], pick: "choose", count: 2 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "to_deck", side: "self", from: ["graveyard"], pick: "all", filter: { card: "monster" } }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "send", side: "opponent", from: ["hand"], pick: "random", count: 1 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "to_hand", side: "self", from: ["graveyard"], pick: "choose", count: 1, filter: { card: "monster" } }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "summon", side: "self", from: ["deck"], pick: "choose", count: 2 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "position", side: "opponent", from: ["monster"], pick: "all" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "face_down", side: "opponent", from: ["monster"], pick: "choose", count: 1 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "face_up", side: "opponent", from: ["monster"], pick: "all" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "control", side: "opponent", from: ["monster"], pick: "choose", count: 1 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "atk", side: "opponent", from: ["monster"], pick: "all", n: -300 }])),
  monster(1, 0, 4, prog("always", [{ verb: "atk", side: "opponent", from: ["monster"], pick: "all", n: -300 },
    { verb: "atk", pick: "self", n: 100, per: { side: "both", from: ["graveyard"], filter: { card: "monster" } } }])),
  monster(1, 0, 4, prog("always", [{ verb: "rule", side: "self", from: ["monster"], pick: "all", rules: ["not_targeted"], filter: { atk_min: 1100 } }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "draw", side: "self", n: 1 }], { cost: { kind: "banish_grave", n: 2, filter: { card: "monster" } } })),
  monster(1, 0, 4, prog("ignition", [{ verb: "draw", side: "self", n: 1 }], { cost: { kind: "send_field", n: 1 } })),
  monster(1, 0, 4, prog("ignition", [{ verb: "draw", side: "self", n: 2 }], { cost: { kind: "tribute", n: 1, filter: { atk_min: 1100 } } })),
  monster(1, 0, 4, prog("discarded", [{ verb: "gain_lp", side: "self", n: 400 }])),
  monster(1, 0, 4, prog("milled", [{ verb: "gain_lp", side: "self", n: 600 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "destroy", side: "opponent", from: ["monster"], pick: "all", filter: { position: "attack" } }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "banish", side: "opponent", from: ["monster"], pick: "all" }, { verb: "damage", side: "opponent", n: 100, per: { side: "opponent", from: ["banished"] } }])),
  monster(1, 0, 4, prog("destroyed", [{ verb: "gain_lp", side: "self", n: 300 }])),
  monster(1, 0, 4, prog("destroyed_effect", [{ verb: "gain_lp", side: "self", n: 700 }])),
  monster(1, 0, 4, prog("end_phase", [{ verb: "gain_lp", side: "self", n: 100 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "atk", pick: "self", n: 500, until: "field" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "damage", side: "opponent", n: 1000 }], { chance: { kind: "coin" } })),
  monster(1, 0, 4, prog("ignition", [{ verb: "damage", side: "opponent", n: 1000 }], { chance: { kind: "die", min: 4 } })),
  monster(1, 0, 4, prog("ignition", [{ verb: "rule", side: "self", from: ["monster"], pick: "all", rules: ["piercing", "not_destroyed_by_battle"] }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "atk", side: "opponent", from: ["monster"], pick: "all", mode: "set", n: 0 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "atk", pick: "self", mode: "double" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "atk", side: "opponent", from: ["monster"], pick: "all", mode: "half" }])),
  // the primitives of docs/custom-card-primitives.md, in the order of the enum in duel_test.c
  trap(0, prog("on_attack", [{ verb: "negate_attack" }, { verb: "draw", n: 1, if_did: true }])),
  trap(0, prog("on_attack", [{ verb: "end_battle" }])),
  trap(6, prog("on_summon_try", [{ verb: "negate_summon" }])),
  trap(6, prog("on_activation", [{ verb: "negate", keep: true }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "disable", side: "opponent", from: ["monster"], pick: "all" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "level", pick: "self", n: 3 }, { verb: "attribute", pick: "self", attribute: "water" }, { verb: "race", pick: "self", race: "warrior", until: "field" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "token", count: 2, attribute: "fire", race: "warrior", level: 3, n: 700, def: 300, position: "defense" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "counter", pick: "self", n: 2 }]), prog("always", [{ verb: "atk", pick: "self", n: 100, per: { counters: true } }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "counter", pick: "self", n: 3 }]), prog("ignition", [{ verb: "draw", n: 1 }], { cost: { kind: "counters", n: 2 }, if: { kind: "counters", n: 3 } })),
  monster(1, 0, 4, prog("ignition", [{ verb: "forbid", side: "opponent", forbid: ["attack", "battle_phase", "spell_trap", "special_summon", "normal_summon", "draw"], until: "next_turn" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "forbid", side: "self", forbid: ["battle_damage"] }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "look_hand" }, { verb: "look_deck", side: "opponent", n: 2 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "order", n: 3 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "to_hand", side: "self", from: ["deck"], pick: "all", top: 2 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "to_deck", side: "self", from: ["graveyard"], pick: "choose", place: "top" }])),
  monster(1, 0, 4, prog("leaves_field", [{ verb: "gain_lp", n: 100 }]), prog("banished", [{ verb: "gain_lp", n: 1000 }])),
  monster(1, 0, 4, prog("battle_damage", [{ verb: "draw", n: 1 }]), prog("destroys", [{ verb: "gain_lp", n: 500 }])),
  monster(1, 0, 4, prog("any_summon", [{ verb: "destroy", pick: "culprit" }], { turn: "opponent" })),
  spell(1, prog("spell", [{ verb: "counter", pick: "self", n: 1 }], { turn: "both" }), prog("ignition", [{ verb: "damage", n: 300, per: { counters: true } }])),
  monster(1, 0, 4, prog("targeted", [{ verb: "gain_lp", n: 700 }])),
  monster(1, 0, 4, prog("drawn", [{ verb: "gain_lp", n: 900 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "damage", n: 100 }, { verb: "gain_lp", n: 100 }, { verb: "draw", n: 1 }], { one_of: true })),
  monster(1, 0, 4, prog("ignition", [{ verb: "destroy", side: "opponent", from: ["monster"], pick: "all" }, { verb: "draw", n: 1, if_did: true }])),
  monster(1, 0, 4, prog("normal_summon", [{ verb: "gain_lp", n: 100 }]), prog("normal_summon", [{ verb: "damage", n: 200 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "equip", side: "opponent", from: ["monster"], pick: "choose", n: 600 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "swap", from: ["monster"], pick: "choose" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "control", from: ["monster"], pick: "choose", until: "field" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "summon", side: "self", from: ["hand"], pick: "all", dest: "opponent", position: "defense" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "send", side: "self", from: ["extra"], pick: "all" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "send", side: "opponent", from: ["monster"], pick: "choose", by: "opponent" }])),
  monster(1, 0, 4, prog("standby", [{ verb: "gain_lp", n: 100 }], { turn: "opponent" }), prog("end_phase", [{ verb: "gain_lp", n: 10 }], { turn: "both" })),
  monster(1, 3, 4, { summon: "special", when: "no_own_monsters", materials: [] }),
  monster(1, 0, 4, prog("from_hand", [{ verb: "draw", n: 2 }], { cost: { kind: "tribute_self" } })),
  monster(1, 0, 4, prog("from_hand", [{ verb: "summon", pick: "self" }], { cost: { kind: "life", n: 500 } }), prog("ignition", [{ verb: "gain_lp", n: 100 }])),
  monster(1, 0, 4, prog("from_hand_quick", [{ verb: "destroy", side: "opponent", from: ["monster"], pick: "choose" }], { cost: { kind: "tribute_self" } })),
  monster(1, 0, 4, prog("from_graveyard", [{ verb: "to_hand", pick: "self" }], { cost: { kind: "discard", n: 1 } })),
  spell(0, prog("activate", [{ verb: "draw", n: 1 }]), prog("from_graveyard", [{ verb: "gain_lp", n: 1000 }], { cost: { kind: "tribute_self" } })),
  monster(1, 0, 4, prog("from_hand", [{ verb: "gain_lp", n: 300 }]), prog("from_graveyard", [{ verb: "damage", n: 200 }])),
  // a Token of the player, and those that use it
  { ...monster(1, 0, 7, prog("summon", [{ verb: "gain_lp", n: 150 }]), prog("always", [{ verb: "def", pick: "self", n: 40 }]), { rules: ["not_tributed"] }), token: true, id: "t.fluffy", archetypes: ["sky"] },
  monster(1, 0, 4, prog("ignition", [{ verb: "token", token: "t.fluffy", count: 2, position: "defense" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "token", token: "t.fluffy", count: 1, dest: "opponent" }, { verb: "destroy", side: "opponent", from: ["monster"], pick: "all", filter: { named: "t.fluffy" } }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "token", token: "t.none", count: 1 }])),
  monster(1, 0, 4, prog("end_phase", [{ verb: "nothing" }], { cost: { kind: "discard", n: 1 } })),
  monster(1, 0, 4, prog("standby", [{ verb: "nothing" }], { cost: { kind: "life", n: 700 }, turn: "both" })),
  monster(1, 0, 4, prog("ignition", [{ verb: "token", original: 0x14F9, count: 4, position: "defense" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "token", original: 0x15BD, count: 1 }])),
  monster(1, 0, 4, prog("end_phase", [{ verb: "send", side: "self", from: ["hand"], pick: "choose" }, { verb: "destroy", pick: "self" }], { one_of: true })),
  // the rules that are used up, and those of the attack target
  monster(1, 0, 4, { rules: ["not_destroyed_by_battle_once"] }),
  monster(1, 0, 4, { rules: ["not_destroyed_by_effects_once"] }),
  monster(1, 0, 4, { rules: ["not_destroyed_once"] }),
  monster(1, 0, 4, { rules: ["counter_instead"] }, prog("ignition", [{ verb: "counter", pick: "self", n: 1 }])),
  monster(1, 0, 4, { rules: ["not_attacked"] }),
  monster(1, 0, 4, { rules: ["attacked_first"] }),
  monster(1, 0, 4, prog("ignition", [{ verb: "rule", pick: "self", rules: ["direct_attack", "not_destroyed_once"] }])),
  // without a target, the cards chosen before, and amounts taken from a card or a player
  monster(1, 0, 4, prog("ignition", [{ verb: "destroy", side: "opponent", no_target: true }, { verb: "damage", of: { card: "chosen", stat: "atk" }, n: 50 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "choose", side: "opponent" }, { verb: "atk", pick: "self", of: { card: "chosen", stat: "atk" } }, { verb: "atk", pick: "chosen", mode: "set", n: 0 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "choose", side: "both", from: ["graveyard"], count: 2 }, { verb: "banish", pick: "chosen" }, { verb: "gain_lp", of: { card: "chosen", stat: "level" }, n: 200 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "atk", pick: "self", mode: "set", of: { card: "self", stat: "base_atk" }, n: 200 }, { verb: "def", pick: "self", of: { card: "each", stat: "atk" }, n: -10 }])),
  monster(1, 0, 4, prog("always", [{ verb: "atk", pick: "all", side: "self", from: ["monster"], of: { card: "each", stat: "level" }, n: 100 }, { verb: "def", pick: "self", of: { card: "opponent" }, n: 10 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "life", side: "both", mode: "half" }], { cost: { kind: "half_life" } })),
  monster(1, 0, 4, prog("ignition", [{ verb: "life", side: "self", mode: "double" }, { verb: "life", side: "opponent", mode: "set", of: { card: "you" }, n: 25 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "destroy", pick: "self" }, { verb: "damage", of: { card: "self", stat: "atk" } }])),
  monster(1, 0, 4, { rules: ["not_targeted"] }),
  // only if the chosen card is something, or is not
  monster(1, 0, 4, prog("ignition", [{ verb: "choose", side: "opponent" }, { verb: "destroy", pick: "chosen", only: { card: "chosen", filter: { atk_max: 1500 } } }, { verb: "gain_lp", n: 700, only: { card: "chosen", filter: { atk_max: 1500 } } },
    { verb: "to_hand", pick: "chosen", only: { card: "chosen", not: true, filter: { atk_max: 1500 } } }])),
  monster(1, 0, 4, prog("summon", [{ verb: "gain_lp", n: 100 }], { if: { kind: "card", card: "self", filter: { attribute: "wind" } } })),
  // instead of being destroyed
  monster(1, 0, 4, prog("would_be_destroyed", [{ verb: "send", side: "self", from: ["hand"] }])),
  monster(1, 0, 4, prog("would_be_destroyed", [{ verb: "gain_lp", n: 100 }], { by: "battle" })),
  // damage, Normal Summons, hand and draws of a player
  monster(1, 0, 4, prog("always", [{ verb: "damage_rule", side: "self", change: "half" }, { verb: "damage_rule", side: "opponent", damage: "effects", change: "double" }, { verb: "hand_limit", n: 9 }, { verb: "draw_more", n: 1 }, { verb: "more_summons", n: 1 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "damage_rule", side: "self", change: "reflect" }, { verb: "more_summons", n: 2 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "win", side: "opponent" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "forbid", side: "opponent", forbid: ["monster_effects", "next_turn"] }])),
  // attacks and Tributes
  monster(1, 0, 4, { rules: ["two_tributes", "attacks_all"] }),
  monster(1, 0, 4, { rules: ["attacks_in_defense", "must_attack"] }),
  monster(1, 0, 4, { rules: ["unaffected_by_monsters"] }),
  monster(1, 0, 4, { rules: ["unaffected_by_opponent"] }),
  // how often
  monster(1, 0, 4, prog("ignition", [{ verb: "gain_lp", n: 100 }], { limit: "name" })),
  monster(1, 0, 4, prog("ignition", [{ verb: "gain_lp", n: 100 }], { limit: "duel" })),
  // "only if" for the first action, for what is chosen and as long as the card is face-up
  monster(1, 0, 4, prog("ignition", [{ verb: "gain_lp", n: 100, only: { card: "self", filter: { level_min: 5 } } }, { verb: "gain_lp", n: 1000 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "gain_lp", n: 100, only: { card: "self", filter: { level_min: 5 } } }, { verb: "gain_lp", n: 1000 }], { one_of: true })),
  monster(1, 0, 4, prog("always", [{ verb: "atk", pick: "self", n: 300, only: { card: "self", filter: { atk_max: 1000 } } }, { verb: "def", pick: "self", n: 500, only: { card: "self", not: true, filter: { atk_max: 1000 } } }])),
  monster(1, 0, 4, prog("always", [{ verb: "atk", pick: "self", n: 700 }], { if: { kind: "count", side: "opponent", from: ["monster"], n: 2, filter: {} } })),
  // Union, Spirit, Toon
  as("union", 1, prog("ignition", [{ verb: "union" }]), prog("equipped", [{ verb: "atk", n: 300 }, { verb: "def", n: 500, only: { card: "each", filter: { level_min: 9 } } }])),
  as("spirit", 1, prog("normal_summon", [{ verb: "gain_lp", n: 100 }])),
  as("toon", 1),
  { ...as("toon", 1, { summon: "special", when: "toon_world", materials: [] }), way: true },
  // another monster is saved, immunity with a filter, phases that are skipped
  monster(1, 0, 4, prog("other_destroyed", [{ verb: "nothing" }], { which: { level_min: 3 }, cost: { kind: "discard", n: 1 } })),
  monster(1, 0, 4, prog("always", [{ verb: "immune", pick: "self", against: { side: "opponent", filter: { atk_max: 1100 } } }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "forbid", side: "opponent", forbid: ["standby", "main_1", "main_2"] }])),
  monster(1, 0, 4, prog("standby", [{ verb: "gain_lp", n: 100 }])),
  // the Summoning conditions are ignored; cards used as Fusion Material; Fusion Summons with rules of their own
  { ...monster(1, 0, 4), head: [1, 0, 11, 4, 4, 1, 3, 0], list: [{ summon: "special", materials: [{ zone: "monster", count: 3 }] }] },
  { ...monster(2, 3, 6), id: "t.dragon", list: [{ summon: "fusion", materials: [{ level_min: 2, count: 2 }] }, { summon: "contact", consume: "send_to_graveyard" }] },
  { ...monster(2, 3, 6), head: [1, 0, 1, 2, 6, 2, 3, 0], list: [{ summon: "fusion", materials: [{ level_min: 2, count: 3 }] }] },
  monster(1, 0, 4, prog("ignition", [{ verb: "summon", side: "self", from: ["hand", "extra", "graveyard"], ignore: true }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "summon", side: "self", from: ["hand", "extra", "graveyard"] }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "to_hand", side: "self", from: ["graveyard"], pick: "all", filter: { material: true } }])),
  spell(0, prog("activate", [{ verb: "fusion", from: ["deck", "graveyard"], filter: { race: "beast" } }, { verb: "atk", pick: "chosen", n: 500, until: "field" }, { verb: "gain_lp", of: { card: "chosen", stat: "level" }, n: 100 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "fusion", from: ["hand", "monster"], consume: "deck", filter: { race: "dragon" } }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "fusion", from: ["hand", "monster"], consume: "banish" }])),
  // where an event comes from: whose card, which one, why, from where, how; the card that did it
  monster(1, 0, 4, prog("destroyed_effect", [{ verb: "destroy", pick: "culprit" }], { cause: { by: "opponent", card: { atk_min: 1100 } } })),
  monster(1, 0, 4, prog("to_graveyard", [{ verb: "gain_lp", n: 100 }], { cause: { why: ["cost"], from: ["hand"] } }), prog("to_graveyard", [{ verb: "gain_lp", n: 1000 }], { cause: { why: ["tribute"] } })),
  monster(1, 0, 4, prog("to_graveyard", [{ verb: "gain_lp", n: 100 }], { cause: { why: ["material"] } })),
  monster(1, 0, 4, prog("destroyed_battle", [{ verb: "send", pick: "culprit" }], { cause: { card: { atk_min: 1100 } } })),
  monster(1, 0, 4, prog("summon", [{ verb: "gain_lp", n: 100 }], { cause: { how: ["special"], from: ["graveyard"] } }), prog("summon", [{ verb: "gain_lp", n: 1000 }], { cause: { how: ["tribute"] } })),
  monster(1, 0, 4, prog("any_summon", [{ verb: "gain_lp", n: 100 }], { cause: { how: ["fusion"] }, turn: "both" })),
  trap(6, prog("on_activation", [{ verb: "negate" }], { which: { card: "monster", atk_max: 1100 } })),
  monster(1, 0, 4, prog("destroys", [{ verb: "damage", n: 50, of: { card: "culprit", stat: "base_atk" } }, { verb: "banish", pick: "culprit" }], { which: { level_max: 11 } })),
  // other cards and players
  monster(1, 0, 4, prog("another_destroyed", [{ verb: "gain_lp", n: 100 }], { which: { card: "monster" }, turn: "both", cause: { why: ["effect"] } })),
  monster(1, 0, 4, prog("another_sent_to_graveyard", [{ verb: "banish", pick: "culprit" }], { which: { card: "monster" }, cause: { from: ["hand", "deck"] } })),
  monster(1, 0, 4, prog("another_attacks", [{ verb: "negate_attack" }, { verb: "destroy", pick: "culprit" }], { turn: "opponent" })),
  monster(1, 0, 4, prog("player_draws", [{ verb: "damage", n: 100 }], { turn: "opponent" }), prog("player_gains_lp", [{ verb: "gain_lp", n: 100 }]), prog("player_damaged", [{ verb: "draw", n: 1 }])),
  // later, and banished instead
  monster(1, 0, 4, prog("ignition", [{ verb: "banish", side: "opponent", from: ["monster"] }, { verb: "summon", pick: "chosen", dest: "opponent", later: "end_phase" }])),
  monster(1, 0, 4, prog("summon", [{ verb: "send", pick: "self", later: "end_phase" }, { verb: "draw", n: 2, later: "standby" }])),
  monster(1, 0, 4, { rules: ["banished_when_leaves"] }),
  monster(1, 0, 4, prog("always", [{ verb: "banish_instead", side: "opponent" }])),
  // costs
  monster(1, 0, 4, prog("ignition", [{ verb: "gain_lp", n: 100 }], { cost: { kind: "to_deck", n: 1 } }), prog("from_graveyard", [{ verb: "gain_lp", n: 100 }], { cost: { kind: "banish_hand", n: 1 } })),
  monster(1, 0, 4, prog("ignition", [{ verb: "gain_lp", n: 100 }], { cost: { kind: "to_hand", n: 1 } })),
  // discarding when it resolves, and other ways from a zone to another
  spell(0, prog("activate", [{ verb: "draw", n: 2 }, { verb: "discard", side: "self" }, { verb: "discard", side: "opponent" }])),
  spell(0, prog("activate", [{ verb: "place", side: "self", from: ["deck", "graveyard"], filter: { card: "trap" } }, { verb: "place", side: "self", from: ["hand"], face_up: true }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "move", side: "opponent", from: ["monster"] }, { verb: "move", pick: "self" }, { verb: "send", side: "both", from: ["banished"], pick: "all" }])),
  spell(0, prog("activate", [{ verb: "to_deck", side: "self", from: ["deck"], filter: { card: "trap" }, place: "top" }, { verb: "draw", n: 1 }])),
  // several cards: targets on the field, up to N, the hand, and a choice between the field and the Graveyard
  monster(1, 0, 4, prog("ignition", [{ verb: "destroy", side: "opponent", count: 3, up_to: true }, { verb: "gain_lp", n: 100, if_did: true }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "destroy", side: "opponent", count: 2 }])),
  spell(0, prog("activate", [{ verb: "discard", side: "self", count: 3, up_to: true }])),
  spell(0, prog("activate", [{ verb: "banish", side: "opponent", from: ["monster", "graveyard"] }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "send", side: "opponent", from: ["monster", "spell_trap"], count: 2, up_to: true, no_target: true }])),
  // cards that name each other: a level up, and down with a Spell
  { ...monster(1, 0, 3, prog("ignition", [{ verb: "summon", side: "self", from: ["hand", "deck"], filter: { like: { card: "self", named: "either", level: "higher" } }, ignore: true }], { cost: { kind: "send_self" } }),
    prog("end_phase", [{ verb: "summon", side: "self", from: ["deck"], filter: { like: { card: "self", named: "either", level: "higher" } }, ignore: true }], { cost: { kind: "send_self" }, if: { kind: "did", what: "destroyed_monster" } })), id: "t.low", archetypes: ["lv"], names: ["t.high"] },
  { ...monster(1, 3, 7), id: "t.high", archetypes: ["lv"], names: ["t.low"] },
  spell(0, prog("activate", [{ verb: "send", side: "self" }, { verb: "summon", side: "self", from: ["graveyard", "deck"], filter: { like: { card: "chosen", named: "either", level: "lower" } } }])),
  // what has happened
  monster(1, 0, 4, prog("ignition", [{ verb: "gain_lp", n: 100 }], { if: { kind: "did", what: "attacked" } }), prog("from_graveyard", [{ verb: "gain_lp", n: 10 }], { if: { kind: "did", what: "was_destroyed" } })),
  monster(1, 0, 4, prog("ignition", [{ verb: "gain_lp", n: 100 }], { if: { kind: "did", who: "self", what: "took_battle_damage", n: 200 }, ifs: [{ join: "or", kind: "did", who: "opponent", what: "special_summoned", when: "duel", n: 2, filter: { card: "monster", level_max: 4 } }] })),
  monster(1, 0, 4, prog("quick", [{ verb: "gain_lp", n: 100 }], { if: { kind: "compare", from: ["monster"], cmp: "fewer" }, ifs: [{ join: "and", kind: "phase", side: "self", phases: ["battle", "main_2"] }] })),
  // more than one cost
  monster(1, 0, 4, prog("ignition", [{ verb: "gain_lp", n: 100 }], { cost: { kind: "life", n: 500 }, costs: [{ join: "and", kind: "discard", n: 1 }, { join: "or", kind: "tribute", n: 1 }] })),
  monster(1, 0, 4, prog("ignition", [{ verb: "gain_lp", n: 100 }], { cost: { kind: "discard", n: 1 }, costs: [{ join: "and", kind: "discard", n: 1, filter: { card: "spell" } }] })),
  monster(1, 0, 4, prog("ignition", [{ verb: "damage", n: 300, per: { paid: true } }], { cost: { kind: "discard", n: 3, up_to: true } })),
  monster(1, 0, 4, prog("ignition", [{ verb: "damage", of: { card: "paid", stat: "atk" } }], { cost: { kind: "tribute", n: 1 } })),
  spell(0, prog("activate", [{ verb: "destroy", side: "opponent", pick: "all" }, { verb: "damage", n: 300, per: { chosen: true } }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "gain_lp", n: 100, per: { die: true } }], { chance: { kind: "die", min: 1 } })),
  monster(1, 0, 4, prog("ignition", [{ verb: "gain_lp", n: 100 }], { cost: { kind: "mill", n: 2 }, costs: [{ join: "and", kind: "send_deck", n: 1 }, { join: "and", kind: "self_to_hand" }] })),
  // waiting in the hand and in the Graveyard
  monster(1, 0, 4, prog("player_damaged", [{ verb: "summon", pick: "self" }], { waits: "hand" })),
  monster(1, 0, 4, prog("any_summon", [{ verb: "gain_lp", n: 100 }], { waits: "graveyard", turn: "opponent" })),
  // battles
  monster(1, 0, 4, prog("attacked", [{ verb: "destroy", pick: "culprit" }])),
  monster(1, 0, 4, prog("destroys", [{ verb: "attack_again", pick: "self" }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "swap_stats", pick: "self" }])),
  // as long as they are face-up
  monster(1, 0, 4, prog("always", [{ verb: "forbid", side: "both", forbid: ["special_summon", "attack"] }])),
  monster(1, 0, 4, prog("always", [{ verb: "disable", side: "both", from: ["monster"], filter: { other: true } }])),
  monster(1, 0, 4, prog("always", [{ verb: "attribute", attribute: "dark", side: "both", pick: "all" }, { verb: "level", n: 2, side: "opponent", pick: "all" }, { verb: "race", race: "zombie", pick: "self" }])),
  // cards compared with another one
  monster(1, 0, 4, prog("ignition", [{ verb: "summon", side: "self", from: ["deck"], filter: { like: { card: "paid", level: "lower", same: ["race"] } } }], { cost: { kind: "tribute", n: 1 } })),
  { ...spell(0, prog("activate", [{ verb: "to_hand", side: "self", from: ["deck"], filter: { like: { card: "self", named: "by" } } }])), id: "t.finder", names: ["t.high", "t.sought", "5000"] },
  { ...spell(0, prog("activate", [{ verb: "draw", n: 1 }])), id: "t.sought" },
  monster(1, 0, 4, prog("always", [{ verb: "atk", n: 500, side: "self", pick: "all", filter: { other: true, like: { card: "self", same: ["attribute"] } } }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "destroy", side: "opponent", from: ["monster"], filter: { like: { card: "self", atk: "lower" } } }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "send", side: "self", from: ["hand"] }, { verb: "to_hand", side: "self", from: ["deck"], filter: { like: { card: "chosen", same: ["name"] } } }])),
  // where an event comes from: at the moment and later
  { ...monster(1, 0, 4, prog("always", [{ verb: "atk", n: 500, pick: "self" }], { if: { kind: "did", who: "this", what: "special_summoned", when: "summoned", cause: { card: { named: "t.caller" } } } })), id: "t.called", archetypes: ["sky"] },
  { ...spell(0, prog("activate", [{ verb: "summon", side: "self", from: ["hand", "graveyard"] }])), id: "t.caller" },
  spell(0, prog("activate", [{ verb: "summon", side: "self", from: ["hand", "graveyard"] }])),
  monster(1, 0, 7, prog("summon", [{ verb: "gain_lp", n: 100 }], { cause: { used: { archetype: "sky" } } }), prog("ignition", [{ verb: "gain_lp", n: 1000 }], { if: { kind: "did", who: "this", what: "normal_summoned", when: "summoned", cause: { how: ["tribute"], used: { archetype: "sky" } } } })),
  monster(1, 0, 4, prog("summon", [{ verb: "gain_lp", n: 100 }], { cause: { used: { archetype: "sky" } } }), { summon: "special", consume: "send_to_graveyard", materials: [{ zone: "hand" }] }),
  monster(1, 0, 4, prog("added_to_hand", [{ verb: "gain_lp", n: 100 }], { cause: { why: ["effect"], from: ["monster", "graveyard", "deck"] } }), prog("returned_to_deck", [{ verb: "gain_lp", n: 1000 }])),
  { ...monster(1, 0, 4, prog("ignition", [{ verb: "to_hand", side: "self", from: ["monster", "graveyard", "deck"], filter: { other: true } }])), id: "t.bouncer" },
  monster(1, 0, 4, prog("ignition", [{ verb: "to_deck", side: "self", from: ["monster"], filter: { other: true } }])),
  monster(1, 0, 4, prog("position_changed", [{ verb: "gain_lp", n: 100 }], { cause: { why: ["effect"] } }), prog("control_changed", [{ verb: "gain_lp", n: 4000 }], { cause: { by: "self" } }),
    prog("negated", [{ verb: "gain_lp", n: 1000 }], { cause: { card: { card: "trap" } } }), prog("ignition", [{ verb: "gain_lp", n: 100 }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "position", side: "both", filter: { other: true } }])),
  monster(1, 0, 4, prog("ignition", [{ verb: "control", side: "opponent", until: "field" }])),
  trap(6, prog("on_activation", [{ verb: "negate", keep: true }])),
  monster(1, 0, 4, prog("another_returned_to_hand", [{ verb: "gain_lp", n: 4000 }], { turn: "both", cause: { card: { named: "t.bouncer" } } }), prog("any_summon", [{ verb: "gain_lp", n: 100 }], { turn: "both", cause: { card: { named: "t.caller" } } }),
    prog("player_damaged", [{ verb: "gain_lp", n: 1000 }], { turn: "both", cause: { why: ["battle"], card: { archetype: "sky" } } }), prog("player_draws", [{ verb: "gain_lp", n: 200 }], { turn: "both", cause: { why: ["effect"] } })),
  monster(1, 0, 4, prog("summon", [{ verb: "destroy", side: "opponent", pick: "all" }]), prog("ignition", [{ verb: "gain_lp", n: 100 }], { if: { kind: "did", who: "opponent", what: "was_destroyed", cause: { by: "this" } } })),
  monster(1, 0, 4, prog("leaves_field", [{ verb: "gain_lp", n: 100 }], { cause: { to: ["hand"] } })),
];
more.forEach(({ head, list, token, id, ability, names, archetypes = [] }) => {
  const type = ["", "monster", "spell", "trap"][head[0]], subtype = ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]];
  const scripts = list.map((r, i) => [r.summon ? W.SUMMONS[r.summon].file : "effect-" + "ab"[i] + ".lua",
    new TextEncoder().encode(W.build(r.summon ? W.normalizeSummon(r) : r.rules ? W.normalizeRules({ type }, r.rules) : W.normalize({ type, subtype, token, abilities: ["effect", ability] }, r)))]);
  const card = { ...cards[0].card, id: id || "t." + cards.length, head, scripts, archetypes, ...(names ? { names } : {}), ...(token ? { token } : {}), ...(ability ? { ability } : {}) }, monsters = new Set(cards.map((c) => c.card.id));
  const why = [GC.refusal(card, monsters), ...GC.effects(card).problems, ...GC.summoning(card, monsters).problems].filter(Boolean);
  if (why.length) { throw new Error(card.id + ": " + why.join()); }
  cards.push({ ...cards[0], slot: cards.length, card });
});
// cards.js FILE 3: scripts written by hand, one card each, in the order of the enum SCRIPT_* in duel_test.c
const byHand = (head, text, more = {}) => ({ head, text, ...more });
const M = [1, 0, 11, 4, 4, 1, 0, 0], hands = [
  byHand(M, `return Effect.trigger { on = Event.normal_summon, resolve = function(ctx)
    ctx:draw(ctx.controller, 2)
    ctx:damage(ctx.opponent, 100 * (1 + ctx:count { zone = "hand", owner = "self" }))
  end }`),
  byHand(M, `return Effect.ignition { limit = Limit.once_per_turn(), cost = Cost.all { Cost.life_points(700), Cost.discard(1) },
    condition = function(ctx) return ctx:life_points(ctx.opponent) > ctx:life_points(ctx.controller) end,
    resolve = function(ctx) ctx:gain_lp(ctx.controller, 3000) end }`),
  byHand(M, `return Effect.ignition { target = Target.select { zone = "monster", controller = "opponent", atk_max = 1500 },
    resolve = function(ctx, event, targets)
      local c = targets.first()
      if c.level == 4 and c.position == "attack" then ctx:damage(ctx.opponent, c.atk // 2) end
      ctx:destroy(targets)
    end }`),
  byHand(M, `return Effect.continuous { apply = { Status.atk(function(ctx) return 300 * ctx:count { zone = "graveyard", owner = "self", archetype = "sky" } end),
    Status.def(50), Status.rule("piercing") } }`),
  byHand([3, 0, 0, 0, 0, 0, 0, 0], `return Effect.activate { when = "opponent_attacks", target = Target.attacker(),
    resolve = function(ctx, event, targets) assert(event.card.atk == targets[1].atk) ctx:banish(event.card) end }`),
  byHand(M, `return Effect.ignition { pick = Target.select { zone = "deck", controller = "self", type = "monster", count = 2 },
    resolve = function(ctx, event, targets, picks) assert(#picks == 2 and #targets == 0) ctx:return_to_hand(picks) end }`),
  byHand(M, `return Effect.ignition { resolve = function(ctx) ctx:draw(ctx.controller, 1) local x = nil; x.y = 1 end }`),
  byHand(M, `return Effect.trigger { on = "summon", observe = "any", resolve = function(ctx, event)
    ctx:gain_lp(ctx.controller, event.controller == ctx.controller and 100 or 1000) end }`),
  byHand(M, `return Effect.ignition { resolve = function(ctx)
    ctx:apply(ctx.card, Status.atk(800), { duration = Duration.end_of_turn() }) ctx:destroy_monsters(ctx.opponent) end }`),
  byHand(M, `return Effect.replacement { from = "graveyard", to = "banished" }`),
  byHand(M, `return Effect.trigger { on = "destroyed", by = "effect", pick = Target.select { zone = "graveyard", controller = "self", named = "h.3", summonable = true },
    resolve = function(ctx, event, targets, picks) ctx:special_summon(picks) end }`),
  byHand([2, 0, 0, 0, 0, 0, 0, 0], `return Effect.activate { cost = Cost.life_points(500), resolve = function(ctx) while true do end end }`),
  byHand(M, `return Effect.quick { zone = "hand", cost = Cost.this_card(), when = "opponent_attacks",
    resolve = function(ctx, event) ctx:return_to_hand(event.card) end }`),
  byHand(M, `return Effect.ignition { zone = "graveyard", cost = Cost.life_points(300), resolve = function(ctx) ctx:special_summon(ctx.card) end }`),
  byHand(M, "return Effect.normal {", { archetypes: ["sky"] }),
];
if (process.argv[3] === "3") {
  fs.writeFileSync(process.argv[2], GC.build(hands.map(({ head, text, archetypes = [] }, slot) => {
    const card = { ...cards[0].card, id: "h." + slot, head, archetypes, scripts: [["effect-a.lua", new TextEncoder().encode(text)]] };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "6") {                           // Fusion Monsters that can only be Fusion Summoned (F457)
  const two = { summon: "fusion", materials: [{}, {}] }, from = ["hand", "extra", "graveyard", "banished"];
  const list = [monster(2, 0, 8, two), monster(2, 4, 8, two), monster(2, 4, 8, two, { summon: "contact", consume: "shuffle_into_deck" }), spell(0, { timing: "activate", action: "fusion" }),
    monster(1, 0, 4, prog("ignition", [{ verb: "fusion", from: ["hand", "monster"], consume: "banish" }])), monster(1, 0, 4, prog("ignition", [{ verb: "summon", side: "self", from }])),
    monster(1, 0, 4, prog("ignition", [{ verb: "summon", side: "self", from, ignore: true }])), monster(1, 0, 4, { timing: "normal_summon", action: "revive" })];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell"][head[0]], subtype: "normal", abilities: [head[5] & 2 ? "fusion" : "effect"] };
    const write = (r) => W.build(r.summon ? W.normalizeSummon(r) : r.program ? W.normalizeProgram(kind, r) : W.normalize(kind, r));
    const card = { ...cards[0].card, id: "f." + slot, head, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "ab"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "7") {                           // several values in one filter or material (F504): the enum S_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", land = ["sky", "sea"], sees = (attribute, race, level, archetypes) => ({ head: [1, 0, race, attribute, level, 0, 0, 0], list: [], archetypes });
  const all = (filter) => prog("ignition", [{ verb: "destroy", side: "opponent", pick: "all", filter }]);
  const list = [sees(1, 1, 4, ["sky"]), sees(2, 3, 4, ["sea"]), sees(3, 3, 7, ["sky"]), sees(4, 11, 4, []),
    spell(0, prog("activate", [{ verb: "gain_lp", n: 1000 }], { cost: { kind: "grave_to_deck", n: 3, filter: { archetype: land } } })),
    monster(1, 0, 4, prog("always", [{ verb: "atk", n: 500, pick: "self", per: { side: "self", from: ["monster"], filter: { archetype: land } } }])),
    monster(1, 0, 4, all({ race: ["dragon", "fiend"], level_max: 4 })), monster(1, 0, 4, all({ attribute: ["light", "water"] })),
    monster(1, 0, 4, all({ cards: ["s.0", 4700, "s.gone"] })), monster(1, 0, 4, all({ cards: ["s.gone", "s.lost"] })),
    monster(1, 0, 4, prog("ignition", [{ verb: "gain_lp", n: 100 }], { if: { kind: "count", side: "self", from: ["monster"], n: 2, filter: { attribute: ["light", "dark"], archetype: land } } })),
    monster(2, 0, 8, { summon: "fusion", materials: [{ race: ["dragon", "fiend"], archetype: land }, { attribute: ["water", "divine"] }] }), spell(0, { timing: "activate", action: "fusion" }),
    monster(1, 3, 4, { summon: "special", materials: [{ zone: "graveyard", archetype: land, attribute: ["light", "dark"] }] })];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, list: recipes, archetypes = [] }, slot) => {
    const kind = { type: ["", "monster", "spell"][head[0]], subtype: "normal", abilities: [head[5] & 2 ? "fusion" : "effect"] };
    const write = (r) => (r.summon ? W.build(W.normalizeSummon(r)) : lua ? W.build(W.normalizeProgram(kind, W.upgrade(kind, r))).replace(/^.*\n/, "") : W.build(r.program ? W.normalizeProgram(kind, r) : W.normalize(kind, r)));
    const card = { ...cards[0].card, id: "s." + slot, head, archetypes, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "ab"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "8") {                           // Equip Spells (F510): the enum E_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], list });
  const to = (side, filter, from = "monster", more = {}) => ({ verb: "attach", side, from: [from], filter, ...more }), worn = (...steps) => prog("equipped", steps);
  const list = [sees(6, 15), sees(6, 11),
    spell(2, prog("activate", [to("both", { race: "warrior" })]), worn({ verb: "atk", n: 700 }), prog("to_graveyard", [{ verb: "damage", n: 500 }])),
    spell(2, prog("activate", [to("self", {}, "graveyard"), { verb: "draw", n: 1 }], { cost: { kind: "life", n: 800 } }), prog("destroyed", [{ verb: "destroy", pick: "equipped" }])),
    spell(2, prog("activate", [to("opponent")]), worn({ verb: "control" }), prog("standby", [{ verb: "gain_lp", side: "opponent", n: 1000 }], { turn: "opponent" })),
    spell(2, prog("equipped_attacks", [{ verb: "gain_lp", n: 300 }]), prog("equipped_battle_damage", [{ verb: "gain_lp", n: 100 }]), prog("equipped_destroys", [{ verb: "gain_lp", n: 1000 }, { verb: "banish", pick: "culprit" }], { which: { race: "beast" } })),
    spell(2, prog("activate", [to("self"), { verb: "draw", n: 1 }], { cost: { kind: "discard", n: 1 }, if: { kind: "life", side: "self", cmp: "at_most", n: 3000 } }),
      prog("end_phase", [{ verb: "atk", n: -200, pick: "equipped", until: "field" }]), prog("ignition", [{ verb: "to_hand", pick: "equipped" }])),
    spell(2, prog("activate", [to("self")]), prog("leaves_field", [{ verb: "gain_lp", n: 1000, only: { card: "each", filter: { race: "warrior" } } }, { verb: "gain_lp", n: 300 }]), prog("to_graveyard", [{ verb: "to_deck", pick: "self", place: "top" }])),
    spell(2, worn({ verb: "atk", n: 100 })),
    monster(1, 0, 4, prog("ignition", [{ verb: "destroy", side: "both", from: ["spell_trap"], pick: "all" }])),
    spell(2, worn({ verb: "atk", n: 100 }), prog("from_graveyard", [{ verb: "to_hand", pick: "self" }], { cost: { kind: "banish_grave", n: 2, filter: { race: "warrior" } } })),
    spell(2, prog("activate", [to("both")]), prog("equipped_battle_damage", [{ verb: "destroy", pick: "self" }]), prog("standby", [{ verb: "position", pick: "equipped" }], { if: { kind: "card", card: "each", filter: { race: "warrior" } } })),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell"][head[0]], subtype: head[1] === 2 ? "equip" : "normal", abilities: ["effect"] };
    const write = (r) => (lua ? W.build(W.normalizeProgram(kind, W.upgrade(kind, r))).replace(/^.*\n/, "") : W.build(W.normalizeProgram(kind, r)));
    const card = { ...cards[0].card, id: "e." + slot, head, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "9") {                           // battles (F511): the enum B_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list }), foe = (filter = {}, more = {}) => ({ card: "foe", filter, ...more });
  const hold = (...steps) => prog("always", steps), all = { side: "self", pick: "all" };
  const list = [sees(2, 3, 1000), sees(1, 3, 1500), sees(1, 3, 1000, prog("to_graveyard", [{ verb: "gain_lp", n: 5000 }])),
    sees(6, 15, 1000, prog("battled", [{ verb: "banish", pick: "culprit" }, { verb: "banish", pick: "self" }])),
    sees(6, 15, 1000, prog("battles", [{ verb: "destroy", pick: "culprit" }], { role: "attacker", which: { position: "defense" } })),
    { ...spell(3, hold({ verb: "atk", n: 1000, ...all, filter: { race: "warrior" }, only: foe({ like: { card: "each", atk: "higher" } }, { role: "attacker" }) })) },
    sees(6, 11, 1000, hold({ verb: "atk", n: 500, only: foe({ attribute: "dark" }) }, { verb: "atk", n: 700, only: foe({}, { role: "direct" }) }, { verb: "def", n: 300, only: foe({ attribute: "dark" }, { role: "target", not: true }) })),
    sees(6, 11, 1000, hold({ verb: "battle_damage", whose: "takes", change: "reflect" })), sees(6, 11, 2000, hold({ verb: "battle_damage", change: "half" })),
    sees(6, 11, 1000, hold({ verb: "attack_cost", n: 700 })), sees(6, 11, 1000, hold({ verb: "attack_cost", pay: "tribute" })),
    spell(1, hold({ verb: "attack_cost", n: 500, side: "both", pick: "all" })),
    sees(6, 11, 2000, hold({ verb: "rule", rules: ["negates_destroyed"] })), sees(6, 11, 1000, hold({ verb: "rule", rules: ["not_destroyed_by_battle"], only: foe({ atk_min: 1900 }) })),
    trap(0, prog("on_attack", [{ verb: "retarget", side: "self", from: ["monster"] }])), trap(0, prog("on_attack", [{ verb: "attack_player" }])),
    sees(6, 11, 1000, prog("another_attacks", [{ verb: "retarget", pick: "self" }], { turn: "opponent", optional: true })),
    spell(2, prog("equipped_battled", [{ verb: "gain_lp", n: 100 }]), prog("equipped", [{ verb: "atk", n: 300, only: foe({ race: "fiend" }) }, { verb: "battle_damage", change: "double" }])),
    sees(6, 11, 1000, prog("battled", [{ verb: "to_hand", pick: "culprit" }], { role: "target" })),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field"][head[1]], abilities: ["effect"] };
    const write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "b." + slot, head, atk, def: head[0] === 1 ? 1000 : 0, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "a") {                           // answers (F512): the enum R_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list }), no = [{ verb: "negate" }], hurts = (n) => [{ verb: "damage", side: "opponent", n }];
  const list = [sees(2, 1, 1000), sees(1, 3, 1500),
    sees(6, 11, 1000, prog("quick_activation", no, { which: { card: "spell" } })),
    sees(6, 11, 1000, prog("quick_activation", no, { aims: { card: "this" }, cost: { kind: "life", n: 500 } })),
    trap(6, prog("on_activation", no, { aims: { card: "yours", filter: { race: "dragon" } } })),
    sees(6, 11, 1000, prog("from_hand_activation", no, { which: { card: "spell" }, cost: { kind: "tribute_self" } })),
    trap(0, prog("on_destroyed", [{ verb: "summon", side: "self", from: ["deck"], filter: { attribute: "dark" } }], { which: { card: "monster" }, cause: { why: ["battle"] } })),
    spell(4, prog("on_damage", [{ verb: "gain_lp", n: 400 }])), spell(4, prog("on_attack", [{ verb: "negate_attack" }])),
    trap(0, prog("on_draw", hurts(300), { turn: "opponent", cause: { why: ["effect"] } })),
    trap(0, prog("on_summon", [{ verb: "destroy", pick: "culprit" }], { turn: "both" })), trap(0, prog("set_destroyed", hurts(1000))),
    sees(6, 11, 1000, prog("always", [{ verb: "forbid", side: "both", forbid: ["traps"] }])), sees(6, 11, 1000, prog("always", [{ verb: "forbid", side: "both", forbid: ["spells"] }])),
    spell(0, prog("activate", [{ verb: "destroy", side: "opponent", from: ["monster"], pick: "choose" }])), spell(0, prog("activate", hurts(500))),
    trap(0, prog("on_destroyed", hurts(600), { turn: "both", which: { card: "monster" } })), trap(0, prog("on_gain_lp", hurts(200), { turn: "both" })),
    trap(0, prog("activate", hurts(500))), spell(0, prog("activate", [{ verb: "draw", side: "self", n: 1 }])), spell(0, prog("activate", [{ verb: "destroy", side: "opponent", from: ["spell_trap"], pick: "choose" }])),
    trap(0, prog("on_activation", [{ verb: "gain_lp", n: 250 }], { turn: "self" })), spell(0, prog("activate", [{ verb: "to_hand", side: "both", from: ["monster"], pick: "all" }])),
    trap(0, prog("on_returned_to_hand", hurts(800), { turn: "self", which: { card: "monster" } })), spell(0, prog("activate", [{ verb: "gain_lp", n: 100 }])),
    trap(0, prog("on_sent_to_graveyard", hurts(700), { turn: "opponent", which: { card: "monster" } })), trap(0, prog("on_banished", hurts(900), { turn: "opponent" })), spell(0, prog("activate", [{ verb: "banish", side: "opponent", from: ["monster"], pick: "choose" }])),
    sees(6, 11, 1000, prog("quick", [{ verb: "gain_lp", n: 150 }], { limit: "name" }), prog("quick_activation", no, { which: { card: "spell" } })),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: ["effect"] };
    const write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "r." + slot, head, atk, def: head[0] === 1 ? 1000 : 0, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "b") {                           // phases, durations and what a card needs to stay (F528): the enum P_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list }), hurts = (n) => [{ verb: "damage", side: "opponent", n }];
  const hold = (...steps) => prog("always", steps), no_field = { kind: "count", side: "both", from: ["spell_trap"], cmp: "at_most", n: 0, filter: { card: "spell", spell: ["field"] } };
  const list = [sees(2, 1, 1000), sees(1, 3, 1500),
    sees(6, 11, 1000, prog("battle_end", [{ verb: "to_deck", pick: "self" }, { verb: "summon", side: "self", from: ["deck"], filter: { named: "p.1" } }], { if: { kind: "did", who: "this", what: "attacked" } })),
    sees(6, 11, 1000, prog("battle_end", [{ verb: "gain_lp", n: 300 }], { turn: "opponent" })),
    sees(6, 11, 1000, prog("standby", [{ verb: "summon", pick: "self" }], { waits: "graveyard" })), spell(1, prog("end_phase", hurts(200), { waits: "graveyard", turn: "both" })),
    sees(6, 11, 1000, prog("draw_phase", [{ verb: "to_hand", side: "self", from: ["graveyard"], filter: { attribute: "light" } }])),
    sees(6, 11, 1000, { ...hold({ verb: "perish" }), if: no_field }), sees(6, 11, 1000, { ...hold({ verb: "perish" }), if: { kind: "count", side: "both", from: ["monster"], n: 1, filter: { other: true, like: { card: "self", same: ["name"] } } } }),
    spell(3, hold({ verb: "atk", n: 100, side: "both", pick: "all" })), spell(0, prog("activate", [{ verb: "atk", n: 500, side: "self", pick: "all", until: "next_turn" }, { verb: "rule", rules: ["not_destroyed_by_battle"], side: "self", pick: "all", until: "next_turn" }])),
    spell(0, prog("activate", [{ verb: "rule", rules: ["cannot_attack"], side: "opponent", pick: "all", until: "field" }])),
    sees(6, 11, 1000, prog("standby", [{ verb: "pay", n: 500 }, { verb: "destroy", pick: "self" }], { one_of: true })),
    spell(0, prog("activate", hurts(100), { cost: { kind: "reveal", n: 2, filter: { attribute: "light" } } })),
    spell(0, prog("activate", [{ verb: "reveal", side: "opponent", pick: "random" }, { verb: "damage", side: "opponent", n: 900, only: { card: "chosen", filter: { card: "monster" } } }])),
    sees(6, 11, 1000, hold({ verb: "forbid", side: "both", forbid: ["special_summon"], filter: { attribute: "dark" } })), sees(6, 11, 1000, hold({ verb: "forbid", side: "both", forbid: ["normal_summon", "special_summon"], filter: { attribute: "dark" }, except: true })),
    sees(6, 11, 1000, hold({ verb: "forbid", side: "both", forbid: ["deck_to_hand"] })), sees(6, 11, 1000, hold({ verb: "forbid", side: "opponent", forbid: ["banish"] })),
    spell(0, prog("activate", [{ verb: "to_hand", side: "self", from: ["deck"], filter: { card: "monster" } }])), spell(0, prog("activate", [{ verb: "banish", side: "opponent", from: ["monster"], pick: "all" }])),
    spell(0, prog("activate", [{ verb: "summon", side: "self", from: ["graveyard"] }])), spell(0, prog("activate", hurts(100), { cost: { kind: "banish_grave", n: 1 } })),
    spell(0, prog("activate", [{ verb: "pay", n: 1000 }, { verb: "draw", n: 1, if_did: true }])),
    sees(6, 11, 1000, prog("standby", [{ verb: "summon", pick: "self" }], { waits: "banished" })), spell(1, prog("standby", hurts(200), { waits: "banished", turn: "both" })),
    sees(6, 11, 1000, prog("standby", [{ verb: "forbid", side: "opponent", forbid: ["normal_summon"], until: "next_turn" }], { waits: "banished" })),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: ["effect"] };
    const write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "p." + slot, head, atk, def: head[0] === 1 ? 1000 : 0, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "c") {                           // Normal Summons with other Tributes, and the cards used for a Summon (F533): the enum N_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list }), hurts = (n) => [{ verb: "damage", side: "opponent", n }];
  const hold = (...steps) => prog("always", steps), big = (attribute, race, level, ...list) => ({ head: [1, 0, race, attribute, level, 0, 0, 0], atk: 2000, list });
  const other = (more) => hold({ verb: "tributes", pick: "self", mode: "set", ...more }), many = (from, cmp, n, filter) => ({ kind: "count", side: "self", from: [from], cmp, n, filter });
  const list = [sees(2, 1, 1000), sees(1, 3, 1500),
    big(6, 11, 7, other({ n: 1, fits: { race: "dragon" } })),
    big(6, 11, 7, { ...other({ n: 0 }), if: many("monster", "at_most", 0) }, prog("normal_summon", [{ verb: "gain_lp", n: 100 }], { if: { kind: "used", cmp: "at_most", n: 0 } })),
    big(6, 11, 8, other({ n: 3, instead: true }), prog("normal_summon", [{ verb: "atk", pick: "self", mode: "set", until: "field", of: { card: "used", stat: "atk" }, n: 100 }])),
    sees(1, 11, 1000, hold({ verb: "tributes", side: "self", pick: "all", filter: { attribute: "dark" }, mode: "fewer", n: 1 })),
    sees(1, 11, 1000, hold({ verb: "two_tributes", fits: { race: "dragon" } })), big(2, 1, 8),
    sees(6, 11, 1000, { ...hold({ verb: "summon_if" }), if: many("monster", "at_least", 1, { attribute: "light" }) }),
    sees(6, 11, 1000, hold({ verb: "more_summons", side: "self", n: 1, filter: { attribute: "dark" } })), spell(0, prog("activate", [{ verb: "more_summons", side: "self", n: 1, filter: { attribute: "light" } }])),
    big(6, 11, 5, prog("standby", [{ verb: "summon", pick: "used" }])),
    big(6, 11, 8, hold({ verb: "atk", pick: "self", n: 100, per: { used: true, filter: { race: "dragon" } } }, { verb: "atk", pick: "self", n: 100, of: { card: "used", stat: "base_atk", filter: { race: "fiend" } } })),
    big(6, 11, 7, other({ n: 1, no_set: true })),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: ["effect"] };
    const write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "n." + slot, head, atk, def: head[0] === 1 ? 1000 : 0, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "d") {                           // numbers and filters (F540): the enum M_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list }), hurts = (n) => [{ verb: "damage", side: "opponent", n }];
  const hold = (...steps) => prog("always", steps), big = (attribute, race, level, ...list) => ({ head: [1, 0, race, attribute, level, 0, 0, 0], atk: 2000, list });
  const use = (steps, more) => spell(0, prog("activate", steps, more)), up = { face: "up" };
  const list = [sees(2, 1, 1000), sees(1, 3, 1500), big(4, 11, 7),
    use([{ verb: "destroy", side: "opponent", filter: { rank: "high_atk" } }]), use([{ verb: "destroy", side: "both", pick: "all", filter: { rank: "low_atk" } }]),
    use([{ verb: "summon", side: "self", from: ["graveyard"], filter: { was: "destroyed_battle", this_turn: true } }]),
    sees(6, 11, 1800, prog("battle_end", [{ verb: "summon", side: "opponent", from: ["graveyard"], filter: { was: "destroyed_battle", by_this: true, this_turn: true } }])),
    use([{ verb: "destroy", side: "opponent", pick: "all", filter: { was: "special" } }]),
    sees(6, 11, 1000, hold({ verb: "atk", pick: "self", n: 300, per: { side: "self", from: ["graveyard"], filter: { attribute: "dark", different: true } } })),
    use([{ verb: "gain_lp", n: 1000 }], { if: { kind: "count", side: "self", from: ["graveyard"], cmp: "at_least", n: 2, filter: { card: "monster", different: true } } }),
    use([{ verb: "to_hand", side: "self", from: ["graveyard"], count: 2, filter: { card: "monster", different: true } }]),
    use([{ verb: "destroy", side: "opponent", up_to: true, count: 1, number: { side: "self", from: ["monster"], filter: { race: "dragon" } } }]),
    sees(6, 11, 1000, prog("ignition", [{ verb: "to_hand", side: "opponent", number: { paid: true } }], { cost: { kind: "discard", n: 5, up_to: true } })),
    sees(6, 11, 1000, hold({ verb: "atk", pick: "self", n: 100, of: { card: "behind" } })), sees(6, 11, 1000, prog("player_damaged", [{ verb: "gain_lp", n: 50, of: { card: "event" } }])),
    sees(6, 11, 0, hold({ verb: "atk", pick: "self", n: 300, of: { card: "cards", stat: "level", side: "self", from: ["monster"], filter: up } })), use([{ verb: "draw", side: "self", mode: "until", n: 3 }]),
    sees(6, 11, 1000, prog("ignition", [{ verb: "choose", side: "opponent", from: ["monster"], filter: up }, { verb: "level", pick: "self", mode: "set", of: { card: "chosen" } }])),
    use([{ verb: "token", attribute: "dark", race: "fiend", level: 1, n: 0, def: 0, number: { side: "opponent", from: ["monster"] } }]),
    use([{ verb: "destroy", side: "both", pick: "all", filter: { was: "equipped" } }]), spell(2, prog("equipped", [{ verb: "atk", n: 100 }])),
    { ...sees(6, 1, "?", hold({ verb: "atk", pick: "self", n: 1000, per: { side: "self", from: ["hand"], filter: {} } }, { verb: "rule", pick: "self", rules: ["summon_unanswered"] })), def: "?" },
    trap(0, prog("on_summon", [{ verb: "destroy", pick: "culprit" }], { turn: "both" })), trap(0, prog("on_summon_try", [{ verb: "negate_summon" }])), sees(6, 11, 1000, prog("any_summon", [{ verb: "gain_lp", n: 100 }], { turn: "both" })),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: ["effect"] };
    const write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "m." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "e") {                           // answers, attacks and chains (F546): the enum V_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const quick = (steps, more) => spell(4, prog("activate", steps, more)), dragon = { card: "any", filter: { race: "dragon" } }, hurts = (n) => ({ verb: "damage", side: "opponent", n });
  const on = (does, ...more) => trap(6, prog("on_activation", [{ verb: "negate" }, ...more], { does }));
  const list = [sees(2, 1, 1000), sees(1, 3, 1500),
    trap(0, prog("on_attack", [{ verb: "destroy", pick: "culprit" }, { verb: "gain_lp", n: 100, of: { card: "other", stat: "atk" } }], { aims: dragon })),
    trap(0, prog("on_attack", [{ verb: "end_battle" }], { aims: { card: "player" } })), trap(0, prog("on_attack", [{ verb: "to_hand", pick: "other" }], { turn: "both" })),
    sees(6, 11, 2000, prog("another_attacks", [{ verb: "retarget", pick: "self" }], { turn: "opponent", aims: dragon })),
    sees(1, 17, 1100, prog("another_battles", [{ verb: "atk", pick: "culprit", of: { card: "other", stat: "atk" }, n: 100 }], { waits: "hand", which: { attribute: "light" }, cost: { kind: "tribute_self" }, optional: true })),
    trap(0, prog("on_battle", [{ verb: "forbid", side: "self", forbid: ["battle_damage"] }], { turn: "opponent" })),
    on(["destroy_monster"]), on(["destroy_spell_trap"]), on(["damage_you"]), on(["damage"]), on(["special_summon"]), on(["draw", "discard_you"]), on(["graveyard"]),
    quick([{ verb: "destroy", side: "both", filter: { face: "up" } }]), quick([{ verb: "destroy", side: "both", from: ["spell_trap"] }]), quick([hurts(500)]), quick([{ verb: "summon", side: "self", from: ["graveyard"] }]),
    quick([{ verb: "discard", side: "opponent" }]), quick([{ verb: "damage", side: "self", n: 700 }]),
    quick([{ ...hurts(400), per: { link: true } }], { if: { kind: "chain", cmp: "at_least", n: 2 } }), quick([{ verb: "gain_lp", n: 100 }]),
    sees(6, 11, 1000, prog("chain_over", [hurts(1000)], { if: { kind: "chain", cmp: "at_least", n: 3 } })), sees(6, 11, 1000, prog("chain_over", [hurts(100)])),
    sees(6, 7, 1800, prog("always", [{ verb: "forbid", side: "opponent", forbid: ["spell_trap"] }], { if: { kind: "battle", who: "this", role: "attacker" } })),
    sees(6, 11, 1000, prog("another_position_changed", [{ verb: "damage", side: "both", n: 100 }], { turn: "both" })),
    trap(0, prog("on_destroyed", [{ verb: "destroy", pick: "other" }], { cause: { why: ["battle"] }, which: { race: "dragon" } })),
    sees(6, 11, 1000, prog("always", [{ verb: "atk", side: "self", pick: "all", n: 500, filter: { race: "dragon" } }], { if: { kind: "battle", who: "opponent", filter: { attribute: "light" } } })),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: ["effect"] };
    const write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "v." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "f") {                           // Summons with any cost (F549): the enum O_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const move = (from, to, filter, more) => ({ kind: "move", side: "self", from: [].concat(from), to, n: 1, filter, ...more });
  const way = (costs, more = {}, dest, alone) => ({ head: [1, 0, 1, 2, 8, 0, 1, 0], atk: 3000, list: [prog("own_summon", [{ verb: "own_summon", dest, alone }], { cost: costs[0], costs: costs.slice(1), ...more })] });
  const list = [sees(2, 1, 1000), sees(1, 3, 1500), spell(1, prog("always", [{ verb: "atk", side: "self", pick: "all", n: 100 }])), spell(0, prog("activate", [{ verb: "gain_lp", n: 100 }])),
    way([move("spell_trap", "banished", { card: "spell", face: "up" })]), way([move("hand", "graveyard", { attribute: "dark" })]), way([move(["monster", "spell_trap"], "hand", {}, { n: 2 })]),
    way([move("monster", "tribute", {}, { side: "opponent", n: 2 })], {}, "opponent", true), way([{ kind: "life", n: 1000 }, move("graveyard", "banished", { attribute: "dark" }, { join: "or", n: 2 })]),
    way([move("hand", "graveyard", {}), move("monster", "graveyard", {}, { join: "and" })]), way([move(["hand", "monster"], "banished", { race: "dragon" }, { n: 2 })]),
    { ...way([{ kind: "life", n: 500 }], { if: { kind: "count", side: "opponent", from: ["monster"], n: 2 }, limit: "name" }) },
    { ...way([move("monster", "graveyard", { attribute: "light" })]), head: [1, 0, 1, 2, 8, 2, 3, 0] },
    sees(6, 11, 1000, prog("ignition", [{ verb: "draw", n: 1 }], { cost: move(["monster", "graveyard"], "deck", { race: "dragon" }, { side: "both", n: 2 }) })),
    { ...way([move("graveyard", "banished", {}, { n: 3, up_to: true })]), },
  ];
  list[12].list.push({ summon: "fusion" });
  list[14].list.push(prog("summon", [{ verb: "gain_lp", n: 100, per: { used: true } }]));
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: ["effect"] };
    const write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "w." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => (r.summon ? [W.SUMMONS[r.summon].file, new TextEncoder().encode(W.build(W.normalizeSummon(r)))] : ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))])) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "g") {                           // links and Trap Monsters: the enum L_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const linked = { was: "linked" }, all = { pick: "all", side: "both", filter: linked }, gone = (n = 0) => ({ kind: "count", side: "both", from: ["monster"], cmp: "at_most", n, filter: linked });
  const perish = prog("always", [{ verb: "perish" }], { if: gone() });
  const list = [sees(2, 1, 1000), sees(1, 3, 1500),
    trap(1, prog("activate", [{ verb: "summon", side: "self", from: ["graveyard"], filter: { card: "monster" }, link: "destroy" }]), perish),
    trap(1, prog("activate", [{ verb: "choose", side: "opponent", from: ["monster"], link: "keep" }]), prog("always", [{ verb: "rule", rules: ["cannot_attack", "cannot_change_position"], ...all }, { verb: "atk", n: -700, ...all }]), perish),
    sees(6, 11, 500, prog("ignition", [{ verb: "control", side: "opponent", until: "field", link: "control" }])),
    trap(1, prog("activate", [{ verb: "become_monster", attribute: "earth", race: "machine", level: 4, n: 1600, def: 1800 }])),
    trap(1, prog("on_attack", [{ verb: "become_monster", attribute: "water", race: "aqua", level: 10, n: 0, def: 3000, position: "defense" }])),
    sees(6, 11, 1000, prog("summon", [{ verb: "summon", side: "self", from: ["graveyard"], count: 2, up_to: true, link: "banish" }]), prog("always", [{ verb: "atk", pick: "self", n: 100, per: { side: "both", from: ["monster"], filter: linked } }])),
    spell(0, prog("to_graveyard", [{ verb: "gain_lp", n: 300 }])), spell(1, prog("activate", [{ verb: "gain_lp", n: 200 }]), prog("leaves_field", [{ verb: "damage", side: "opponent", n: 400 }])),
    spell(0, prog("activate", [{ verb: "destroy", side: "both", from: ["spell_trap"], filter: { face: "up", other: true } }])), spell(0, prog("activate", [{ verb: "destroy", side: "both", filter: { attribute: "earth", race: "machine", level_min: 4, level_max: 4, atk_min: 1600, atk_max: 1600 } }])),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: ["effect"] };
    const write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "x." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "h") {                           // what is declared, revealed cards: the enum S_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const declared = { like: { card: "declared" } }, shown = { like: { card: "shown" } }, field = { pick: "all", side: "both", from: ["monster"] }, deck = { side: "self", from: ["deck"] };
  const list = [sees(2, 1, 1000), sees(1, 3, 1500), spell(0, prog("activate", [{ verb: "gain_lp", n: 100 }])), trap(0, prog("on_attack", [{ verb: "gain_lp", n: 100 }])),
    trap(1, prog("activate", [{ verb: "declare", what: "race" }]), prog("always", [{ verb: "race", race: "declared", ...field }])),
    sees(6, 11, 500, prog("ignition", [{ verb: "declare", what: "attribute" }, { verb: "destroy", ...field, filter: declared }])),
    spell(0, prog("activate", [{ verb: "declare", what: "name" }, { verb: "discard", side: "opponent", pick: "all", filter: declared }])),
    sees(6, 11, 500, prog("ignition", [{ verb: "excavate", n: 3 }, { verb: "to_hand", ...deck, filter: shown }, { verb: "to_deck", pick: "all", place: "bottom", ...deck, filter: shown }])),
    spell(0, prog("activate", [{ verb: "excavate", n: 1, stop: true, filter: { card: "monster" } }, { verb: "summon", pick: "all", ...deck, filter: { ...shown, card: "monster" } }, { verb: "send", pick: "all", ...deck, filter: shown }])),
    spell(0, prog("activate", [{ verb: "reveal", ...deck, count: 3 }, { verb: "to_hand", by: "opponent", ...deck, filter: shown }, { verb: "send", pick: "all", ...deck, filter: shown }])),
    spell(0, prog("activate", [{ verb: "declare", side: "opponent", what: "kind" }, { verb: "reveal", side: "self", from: ["hand"], pick: "random" }, { verb: "damage", side: "self", n: 1000, only: { card: "chosen", filter: declared } }, { verb: "gain_lp", n: 1000, only: { card: "chosen", not: true, filter: declared } }])),
    trap(1, prog("always", [{ verb: "open_hand", side: "opponent" }])),
    spell(0, prog("activate", [{ verb: "declare", side: "opponent", what: "level" }, { verb: "excavate", n: 1, stop: true, filter: { card: "monster" } }, { verb: "send", pick: "all", ...deck, filter: { like: { card: "declared", shown: true } } }, { verb: "summon", pick: "all", ...deck, filter: { ...shown, card: "monster" } }])),
    sees(6, 11, 500, prog("ignition", [{ verb: "reveal", side: "opponent", from: ["spell_trap"], filter: { face: "down" } }, { verb: "destroy", pick: "all", side: "both", from: ["spell_trap"], filter: { ...shown, card: "trap" } }])),
    sees(6, 11, 500, prog("ignition", [{ verb: "declare", what: "attribute" }, { verb: "attribute", attribute: "declared", pick: "self", until: "field" }])),
    sees(6, 11, 500, prog("ignition", [{ verb: "declare", what: "attribute" }, { verb: "declare", what: "attribute" }, { verb: "destroy", ...field, filter: declared }])),
    trap(1, prog("activate", [{ verb: "declare", what: "race" }, { verb: "declare", what: "attribute" }]), prog("always", [{ verb: "atk", n: -500, ...field, filter: declared }])),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: ["effect"] };
    const write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "y." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "i") {                           // several cards at once, actions in sequence: the enum Q_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const grave = { side: "self", from: ["graveyard"] }, deck = { side: "self", from: ["deck"] }, dark = { attribute: "dark" }, light = { attribute: "light" };
  const list = [sees(2, 1, 1000), sees(1, 3, 1500),
    spell(0, prog("activate", [{ verb: "to_deck", count: 3, ...grave }])),
    spell(0, prog("activate", [{ verb: "draw", n: 1 }], { cost: { kind: "move", n: 3, from: ["graveyard"], to: "deck" } })),
    spell(0, prog("activate", [{ verb: "to_hand", ...deck, filter: dark }, { verb: "to_hand", ...deck, filter: light }])),
    spell(0, prog("activate", [{ verb: "to_hand", ...deck, filter: dark }, { verb: "to_hand", ...deck, filter: dark }])),
    spell(0, prog("activate", [{ verb: "to_hand", ...deck, filter: dark }, { verb: "to_hand", ...deck, filter: light, maybe: true }])),
    spell(0, prog("activate", [{ verb: "send", ...deck, filter: dark }, { verb: "summon", ...grave, filter: dark }])),
    spell(0, prog("activate", [{ verb: "banish", ...grave, count: 5, up_to: true }])),
    spell(0, prog("activate", [{ verb: "summon", ...grave, count: 3 }])),
    spell(0, prog("activate", [{ verb: "to_hand", ...deck, filter: dark }, { verb: "destroy", side: "opponent", from: ["monster"] }])),
    spell(0, prog("activate", [{ verb: "discard", side: "self", count: 2 }, { verb: "gain_lp", n: 100 }])),
    sees(2, 1, 800, prog("discarded", [{ verb: "gain_lp", n: 1000 }])),
    sees(2, 1, 900),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: ["effect"] };
    const write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "z." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "j") {                           // counters with a name: the enum N_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const venom = { counter: "venom" }, had = { was: "counters", counter: "venom" }, all = { pick: "all", side: "both", from: ["monster"] }, theirs = { side: "opponent", from: ["monster"] };
  const list = [sees(2, 1, 1000), sees(1, 3, 1500),
    spell(0, prog("activate", [{ verb: "counter", n: 2, ...venom, side: "both", from: ["monster"] }])),
    trap(1, prog("always", [{ verb: "atk", n: -500, of: { card: "each", stat: "counters", ...venom }, ...all }, { verb: "rule", rules: ["cannot_attack"], ...all, filter: { ...had, counters: 3 } }])),
    spell(0, prog("activate", [{ verb: "choose", side: "both", from: ["monster"], filter: had }, { verb: "counter", all: true, ...venom, pick: "chosen" }, { verb: "damage", side: "opponent", n: 700, of: { card: "chosen", stat: "counters", ...venom } }])),
    sees(6, 11, 500, prog("ignition", [{ verb: "draw", n: 1 }], { cost: { kind: "counters", n: 2, counter: "fog" } }), prog("normal_summon", [{ verb: "counter", n: 1, counter: "fog", pick: "self", per: { side: "both", from: ["monster"], filter: {} } }])),
    sees(6, 11, 500, prog("own_summon", [{ verb: "own_summon" }], { cost: { kind: "counters", n: 3, counter: "venom", on: "both" } })),
    sees(6, 11, 500, prog("ignition", [{ verb: "gain_lp", n: 100 }], { if: { kind: "counters", n: 3, counter: "any", on: "opponent" } })),
    spell(0, prog("activate", [{ verb: "counter", n: 1, counter: "a", ...theirs }])),
    trap(1, prog("another_destroyed", [{ verb: "gain_lp", n: 1000 }], { turn: "both", which: had })),
    spell(0, prog("activate", [{ verb: "destroy", ...theirs, filter: had }, { verb: "draw", n: 1, of: { card: "chosen", stat: "counters", ...venom } }])),
    spell(0, prog("activate", [{ verb: "counter", n: 3, counter: "spell", side: "self", from: ["monster"] }])),
    sees(6, 11, 500, prog("ignition", [{ verb: "counter", n: 1, pick: "self" }]), prog("always", [{ verb: "atk", n: 100, pick: "self", per: { counters: true } }])),
    spell(0, prog("activate", [{ verb: "gain_lp", n: 500 }], { cost: { kind: "counters", n: 3, counter: "venom", on: "opponent" } })),
    // cards that have room for three, and for two
    { ...sees(6, 11, 500, prog("ignition", [{ verb: "counter", n: 2, counter: "fog", pick: "self" }]), prog("always", [{ verb: "atk", n: 100, pick: "self", per: { counters: true } }])), most: 3 },
    { ...sees(6, 11, 500, prog("spell", [{ verb: "counter", n: 1, counter: "fog", pick: "self" }], { turn: "both" }), prog("always", [{ verb: "atk", n: 100, pick: "self", per: { counters: true } }])), most: 2 },
    { ...sees(6, 11, 500, prog("ignition", [{ verb: "counter", n: 1, pick: "self" }]), prog("always", [{ verb: "atk", n: 100, pick: "self", per: { counters: true } }])), most: 2 },
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, most, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: ["effect"] };
    const write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "k." + slot, counters_max: most, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "k") {                           // Ritual and Fusion Summons in other ways: the enum T_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const rite = (level, attribute, race) => ({ head: [1, 0, race, attribute, level, 5, 0, 0], atk: 2000, list: [] }), plain = (level, atk) => ({ head: [1, 0, 1, 2, level, 0, 0, 0], atk, list: [] });
  const by = (more) => prog("activate", [{ verb: "ritual", ...more }]), poly = (more) => prog("activate", [{ verb: "fusion", ...more }]);
  const list = [plain(4, 1000), plain(3, 900), plain(7, 1700), rite(7, 1, 3), rite(4, 2, 1), spell(5, prog("ritual", [{ verb: "ritual" }])),
    spell(0, by({ from: ["deck"], exact: true, fits: { card: "monster", monster: ["normal"] } })),
    spell(0, by({ from: ["graveyard", "hand"], where: ["graveyard", "deck"], filter: { attribute: "light" } })),
    spell(0, by({ both: true, consume: "banish" })),
    sees(6, 11, 500, prog("ignition", [{ verb: "ritual", itself: true }, { verb: "atk", pick: "chosen", n: 300, until: "field" }])),
    sees(6, 11, 500, prog("always", [{ verb: "ritual_material", way: "whole", fits: { attribute: "light" } }], { if: { kind: "life", side: "self", cmp: "at_most", n: 8000 } })),
    sees(6, 11, 500, prog("always", [{ verb: "ritual_material", way: "graveyard" }])),
    { head: [1, 0, 6, 4, 8, 3, 0, 0], atk: 2500, list: [{ summon: "fusion", materials: [{}, {}] }] },
    spell(0, poly({ both: true, from: ["monster"] })),
    spell(0, poly({ from: ["banished"], consume: "deck" })),
    sees(6, 11, 500, prog("ignition", [{ verb: "fusion", itself: true, fits: { level_max: 4 } }])), rite(8, 2, 1),
    spell(0, poly({ without_spell: true })), spell(0, poly({})), spell(0, poly({ without_spell: true, from: ["graveyard"] })),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: [head[5] & 2 ? "fusion" : head[5] & 4 ? "ritual" : "effect"] };
    const write = (r) => { if (r.summon) { return W.build(W.normalizeSummon(r)); } const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "x." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "l") {                           // cards that equip themselves, monsters in the Spell and Trap Zone: the enum W_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const theirs = { side: "opponent", from: ["monster"] }, worn = (...list) => prog("equipped", list.map((x) => ({ pick: "equipped", ...x })));
  const list = [sees(2, 1, 1000), sees(1, 3, 1500),
    trap(0, prog("activate", [{ verb: "wear", ...theirs }]), worn({ verb: "atk", n: -500 }, { verb: "rule", rules: ["cannot_attack"] })),
    sees(6, 11, 800, prog("ignition", [{ verb: "wear", ...theirs }]), worn({ verb: "atk", n: -800 }), prog("ignition", [{ verb: "summon", pick: "self" }])),
    sees(6, 11, 800, prog("from_graveyard", [{ verb: "wear", side: "self", from: ["monster"] }]), worn({ verb: "atk", n: 600 })),
    sees(6, 11, 800, prog("destroyed_battle", [{ verb: "wear", pick: "culprit" }]), worn({ verb: "atk", n: -1000 })),
    sees(6, 11, 800, prog("destroyed", [{ verb: "lay", pick: "self" }]), prog("ignition", [{ verb: "gain_lp", n: 100 }])),
    spell(0, prog("activate", [{ verb: "lay", side: "self", from: ["graveyard", "deck"], count: 2 }])),
    spell(0, prog("activate", [{ verb: "summon", side: "self", from: ["spell_trap"], pick: "all" }])),
    trap(0, prog("activate", [{ verb: "summon", side: "self", from: ["banished"] }, { verb: "wear", pick: "chosen" }]), prog("leaves_field", [{ verb: "destroy", pick: "equipped" }])),
    sees(6, 11, 800, prog("ignition", [{ verb: "choose", side: "self", from: ["monster"], filter: { other: true } }, { verb: "equip", side: "self", from: ["deck"], onto: true, n: 500 }])),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: ["effect"] };
    const write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "y." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "m") {                           // a throw with an action for each result: the enum X_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const each = (kind, coins, ...list) => prog("activate", list, { chance: { kind, coins, each: true } }), all = { side: "opponent", from: ["monster"], pick: "all" };
  const list = [sees(2, 1, 1000),
    spell(0, each("coin", 1, { verb: "gain_lp", n: 200, on: [1] }, { verb: "gain_lp", side: "opponent", n: 200, on: [0] })),
    spell(0, each("coin", 3, { verb: "damage", n: 300, per: { die: true } }, { verb: "destroy", ...all, on: [3] }, { verb: "gain_lp", n: 500, on: [0, 2] })),
    spell(0, each("die", 1, { verb: "choose", side: "opponent", from: ["monster"] }, { verb: "destroy", pick: "chosen", on: [2, 3, 4, 5] }, { verb: "gain_lp", n: 100, per: { die: true } })),
    spell(0, each("coin", 1, { verb: "destroy", ...all, pick: "choose", on: [1] })),
    spell(0, each("coin", 1, { verb: "destroy", ...all, pick: "choose", on: [1] }, { verb: "gain_lp", n: 100, on: [0] })),
    spell(0, each("coin", 1, { verb: "gain_lp", n: 100 }, { verb: "damage", n: 50, on: [0] }, { verb: "gain_lp", n: 1000, if_did: true, on: [1] })),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: ["effect"] };
    const write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "w." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "n") {                           // cards with the name of another one: the enum Y_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const it = { named: "u.0" }, holds = (where, more) => prog("always", [{ verb: "name", fits: it, where }], more), own = { side: "self", from: ["monster"] };
  const list = [sees(2, 1, 1000), sees(2, 1, 1100, holds(["field", "graveyard"])), sees(2, 1, 1200, holds(["graveyard"])),
    spell(0, prog("activate", [{ verb: "gain_lp", n: 500 }], { if: { kind: "count", ...own, n: 1, filter: it } })),
    spell(0, prog("activate", [{ verb: "to_hand", side: "self", from: ["graveyard"], filter: it }])),
    sees(2, 1, 1300, prog("ignition", [{ verb: "choose", side: "self", from: ["graveyard"], filter: { card: "monster" } }, { verb: "name", pick: "self", as: "chosen" }])),
    spell(0, prog("activate", [{ verb: "name", side: "both", from: ["monster"], fits: it, until: "field" }])), sees(1, 3, 1500),
    { head: [1, 0, 6, 4, 8, 3, 0, 0], atk: 2500, list: [{ summon: "fusion", materials: [it, {}] }] },
    spell(0, prog("activate", [{ verb: "fusion", from: ["monster", "graveyard"] }])),
    sees(2, 1, 1400, holds(["field"], { if: { kind: "life", side: "self", cmp: "at_most", n: 4000 } })),
    spell(0, prog("activate", [{ verb: "gain_lp", n: 100, per: { ...own, filter: { different: true } } }])),
    sees(2, 1, 1200, prog("always", [{ verb: "name", fits: { original: 4088 }, where: ["field"] }])), sees(2, 1, 1200, prog("always", [{ verb: "name", fits: { original: 4700 }, where: ["field"] }])),
    ...[true, false].map((substitutes) => ({ head: [1, 0, 6, 1, 8, 3, 0, 0], atk: 2500, list: [{ summon: "fusion", materials: [{ original: 4700 }, { original: 4701 }], substitutes }] })),
    { head: [1, 0, 6, 1, 8, 3, 0, 0], atk: 2500, list: [{ summon: "fusion", materials: [{ original: 4700 }, { race: "fiend" }] }, { summon: "contact", consume: "send_to_graveyard" }] },
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: [head[5] & 2 ? "fusion" : head[5] & 4 ? "ritual" : "effect"] };
    const write = (r) => { if (r.summon) { return W.build(W.normalizeSummon(r)); } const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "u." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set(["u.0"])), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "o") {                           // Gemini monsters: the enum G_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const again = prog("ignition", [{ verb: "wake", pick: "self" }]), gemini = (...list) => ({ ...sees(2, 1, 1000, again, ...list), ability: "gemini" }), own = { side: "self", from: ["monster"] };
  const list = [sees(2, 1, 1000), gemini(prog("always", [{ verb: "atk", n: 700, pick: "self" }, { verb: "rule", pick: "self", rules: ["not_targeted"] }]), prog("ignition", [{ verb: "gain_lp", n: 200 }])),
    gemini(prog("destroyed", [{ verb: "gain_lp", n: 1000 }]), prog("from_graveyard", [{ verb: "gain_lp", n: 3000 }])),
    spell(0, prog("activate", [{ verb: "wake", ...own }])),
    spell(0, prog("activate", [{ verb: "gain_lp", n: 100, per: { side: "self", from: ["monster", "graveyard"], filter: { card: "monster", monster: ["normal"] } } }])),
    spell(0, prog("activate", [{ verb: "face_down", ...own }])),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes, ability }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: [head[5] & 2 ? "fusion" : head[5] & 4 ? "ritual" : "effect"], ability };
    const write = (r) => { if (r.summon) { return W.build(W.normalizeSummon(r)); } const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, ...(ability ? { ability } : {}), id: "z." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set(["u.0"])), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "p") {                           // zones: the enum ZN_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const column = { like: { card: "column" } };
  const list = [sees(2, 1, 1000), sees(6, 11, 800, prog("summon", [{ verb: "block", side: "opponent", n: 2 }])), sees(6, 11, 800, prog("summon", [{ verb: "block", side: "both", n: 5, zone: "spell_trap" }])),
    sees(6, 11, 900, prog("ignition", [{ verb: "destroy", side: "both", from: ["monster", "spell_trap"], pick: "all", filter: column }]), prog("always", [{ verb: "atk", pick: "self", n: 500, per: { side: "opponent", from: ["monster"], filter: column } }])),
    spell(1, prog("ignition", [{ verb: "gain_lp", n: 100 }])), spell(0, prog("activate", [{ verb: "face_down", side: "self", from: ["monster"] }])),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: [head[5] & 2 ? "fusion" : head[5] & 4 ? "ritual" : "effect"] };
    const write = (r) => { if (r.summon) { return W.build(W.normalizeSummon(r)); } const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "e." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set(["u.0"])), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "q") {                           // what players cannot do, and who chooses: the enum LM_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const no = (side, forbid, extra) => prog("always", [{ verb: "forbid", side, forbid, ...extra }]);
  const list = [sees(2, 1, 1000), sees(1, 1, 1500), { ...sees(1, 1, 2500), head: [1, 0, 1, 1, 7, 0, 0, 0] }, { ...sees(2, 1, 2400), head: [1, 0, 1, 2, 7, 0, 0, 0] }, sees(6, 11, 1200), sees(2, 11, 1300),
    sees(6, 5, 900, no("both", ["tribute_summon"], { filter: { attribute: "dark" }, except: true })), sees(6, 5, 900, no("opponent", ["spells"], { filter: { spell: ["quick-play"] } })),
    sees(6, 5, 900, no("opponent", ["monster_effects"], { filter: { attribute: "dark" } })), { ...spell(1, prog("always", [{ verb: "one_kind", side: "both", what: "attribute" }])) }, { ...spell(1, prog("always", [{ verb: "one_kind", side: "opponent", what: "race" }])) },
    spell(0, prog("activate", [{ verb: "gain_lp", n: 300 }])), { ...spell(4, prog("activate", [{ verb: "gain_lp", n: 300 }])) }, sees(2, 5, 900, prog("ignition", [{ verb: "gain_lp", n: 500 }])), sees(1, 5, 900, prog("ignition", [{ verb: "gain_lp", n: 500 }])),
    sees(6, 5, 1900, prog("always", [{ verb: "forbid", side: "opponent", forbid: ["spell_trap"] }], { if: { kind: "battle", who: "this", role: "attacker" } })), { ...spell(0, prog("on_attack", [{ verb: "destroy", pick: "culprit" }])), head: [3, 0, 0, 0, 0, 0, 0, 0] },
    sees(6, 5, 900, prog("ignition", [{ verb: "damage", side: "opponent", n: 700 }, { verb: "gain_lp", side: "self", n: 900 }], { one_of: true, chooser: "opponent" })),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: [head[5] & 2 ? "fusion" : head[5] & 4 ? "ritual" : "effect"] };
    const write = (r) => { if (r.summon) { return W.build(W.normalizeSummon(r)); } const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "m." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set(["u.0"])), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "r") {                           // monsters that copy others: the enum CP_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const list = [sees(2, 1, 1000), sees(1, 1, 700, prog("ignition", [{ verb: "banish", side: "self", from: ["graveyard"] , filter: { card: "monster" } }, { verb: "copy", pick: "chosen" }])),
    sees(1, 1, 700, prog("ignition", [{ verb: "copy", side: "both", from: ["monster"], until: "field" }]), prog("always", [{ verb: "atk", pick: "self", n: 50 }]), prog("destroyed", [{ verb: "damage", side: "opponent", n: 150 }])),
    sees(2, 2, 900, prog("ignition", [{ verb: "gain_lp", n: 500 }])), sees(2, 2, 900, prog("always", [{ verb: "atk", pick: "self", n: 400 }, { verb: "rule", pick: "self", rules: ["direct_attack"] }]), prog("always", [{ verb: "forbid", side: "opponent", forbid: ["traps"] }]), { rules: ["piercing"] }),
    sees(2, 2, 900, prog("another_destroyed", [{ verb: "gain_lp", n: 200 }], { turn: "both" })), sees(2, 2, 900, prog("destroyed", [{ verb: "damage", side: "opponent", n: 900 }])),
    sees(2, 2, 900, prog("ignition", [{ verb: "destroy", side: "opponent", from: ["monster"], pick: "all", filter: { named: "m.3" } }])), sees(2, 2, 900, prog("would_be_destroyed", [{ verb: "gain_lp", n: 300 }])),
    sees(1, 1, 700, prog("ignition", [{ verb: "copy", side: "both", from: ["monster"], until: "next_turn" }])),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: [head[5] & 2 ? "fusion" : head[5] & 4 ? "ritual" : "effect"] };
    const write = (r) => { if (r.rules) { return W.build({ rules: r.rules }); } if (r.summon) { return W.build(W.normalizeSummon(r)); } const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "m." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set(["u.0"])), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "s") {                           // a throw the card remembers, Set again, damage and life points: the enum TH_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const thrown = (cmp, n) => ({ if: { kind: "thrown", cmp, n } }), rule = (side, damage, change) => prog("always", [{ verb: "damage_rule", side, damage, change }]);
  const trap = (...list) => ({ head: [3, 0, 0, 0, 0, 0, 0, 0], list });
  const list = [sees(2, 1, 1000), sees(1, 1, 1000, prog("summon", [{ verb: "throw" }]), prog("always", [{ verb: "atk", pick: "self", n: 500 }], thrown("at_least", 1)), prog("always", [{ verb: "atk", pick: "self", n: -300 }], thrown("at_most", 0))),
    sees(1, 1, 1000, prog("summon", [{ verb: "throw" }], { chance: { kind: "die", each: true } }), prog("always", [{ verb: "atk", pick: "self", n: 500 }], thrown("at_least", 5))),
    trap(prog("on_attack", [{ verb: "negate_attack" }, { verb: "set_again" }])), sees(6, 5, 900, rule("opponent", "gained", "turn")), sees(6, 5, 900, rule("self", "effects", "turn")), sees(6, 5, 900, rule("self", "battle", "turn")),
    sees(6, 5, 900, rule("both", "gained", "none")), sees(6, 5, 900, rule("self", "gained", "double")), sees(6, 5, 900, rule("opponent", "gained", "reflect")),
    spell(0, prog("activate", [{ verb: "gain_lp", side: "self", n: 400 }])), spell(0, prog("activate", [{ verb: "damage", side: "opponent", n: 400 }])), spell(0, prog("activate", [{ verb: "gain_lp", side: "self", n: 100 }, { verb: "set_again" }])),
    spell(0, prog("activate", [{ verb: "damage_rule", side: "self", change: "turn" }])),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: [head[5] & 2 ? "fusion" : head[5] & 4 ? "ritual" : "effect"] };
    const write = (r) => { if (r.rules) { return W.build({ rules: r.rules }); } if (r.summon) { return W.build(W.normalizeSummon(r)); } const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "m." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set(["u.0"])), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "t") {                           // effects given to monsters: the enum GV_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list });
  const give = (until, more) => ({ verb: "give", side: "self", from: ["monster"], until, ...more }), forIt = (timing, list, more) => prog(timing, list, { given: true, ...more });
  const revive = { verb: "summon", side: "self", from: ["graveyard"] };
  const list = [sees(2, 1, 1000), spell(0, prog("activate", [give("field")]), forIt("destroys", [{ verb: "gain_lp", n: 700 }])),
    spell(0, prog("activate", [revive, give("field", { pick: "chosen" })]), forIt("always", [{ verb: "atk", pick: "self", n: 500 }, { verb: "rule", pick: "self", rules: ["piercing"] }], { if: { kind: "life", side: "self", cmp: "at_most", n: 2000 } })),
    spell(0, prog("activate", [give()]), forIt("always", [{ verb: "atk", pick: "self", n: 300 }]), forIt("attacks", [{ verb: "gain_lp", n: 100 }])),
    spell(0, prog("activate", [give("field")]), forIt("standby", [{ verb: "gain_lp", n: 600 }]), forIt("another_destroyed", [{ verb: "gain_lp", n: 200 }], { turn: "both" })),
    spell(0, prog("activate", [give("field")]), forIt("always", [{ verb: "forbid", side: "opponent", forbid: ["traps"] }]), forIt("battle_damage", [{ verb: "gain_lp", n: 300 }]), forIt("battled", [{ verb: "gain_lp", n: 4000 }])),
    sees(1, 1, 1500, prog("destroys", [{ verb: "gain_lp", n: 100 }])), sees(6, 1, 900, prog("ignition", [give("field", { filter: { other: true } })]), forIt("always", [{ verb: "atk", pick: "all", side: "self", n: 40, filter: { other: true } }])),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: [head[5] & 2 ? "fusion" : head[5] & 4 ? "ritual" : "effect"] };
    const write = (r) => { if (r.rules) { return W.build({ rules: r.rules }); } if (r.summon) { return W.build(W.normalizeSummon(r)); } const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "m." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set(["u.0"])), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "u") {                           // what a monster can be Tributed or used for, and Tributes of the opponent's field: the enum TU_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (attribute, race, atk, ...list) => ({ head: [1, 0, race, attribute, 4, 0, 0, 0], atk, list }), high = (race, level) => ({ head: [1, 0, race, 1, level, 0, 0, 0], atk: 2000, list: [] });
  const DRAGON = 1, BEAST = 11;
  const use = (more, extra) => prog("always", [{ verb: "use_for", pick: "self", ...more }], extra), pays = (cost) => prog("ignition", [{ verb: "gain_lp", n: 500 }], { cost });
  const rite = (race) => ({ head: [1, 0, race, 1, 4, 5, 0, 0], atk: 2000, list: [] }), fused = (race) => ({ head: [1, 0, race, 4, 8, 3, 0, 0], atk: 2500, list: [{ summon: "fusion", materials: [{}, {}] }] });
  const list = [sees(2, 1, 1000), sees(1, 1, 1500, pays({ kind: "tribute", n: 1 })), sees(1, 1, 1500, pays({ kind: "tribute", n: 1, filter: { attribute: "dark" } })),
    { head: [3, 1, 0, 0, 0, 0, 0, 0], list: [prog("ignition", [{ verb: "gain_lp", n: 200 }])] }, { head: [2, 1, 0, 0, 0, 0, 0, 0], list: [prog("ignition", [{ verb: "gain_lp", n: 200 }])] },
    sees(2, 1, 900, use({ uses: ["summon"], fits: { race: "dragon" }, alone: true })), sees(2, 1, 900, use({ uses: ["cost"], never: true })), high(BEAST, 5), high(DRAGON, 5), rite(BEAST), rite(DRAGON), spell(5, prog("ritual", [{ verb: "ritual" }])),
    sees(2, 1, 900, use({ uses: ["ritual", "fusion"], fits: { race: "dragon" } })), fused(BEAST), fused(DRAGON), spell(0, prog("activate", [{ verb: "fusion" }])),
    spell(1, prog("always", [{ verb: "use_for", side: "both", pick: "all", filter: { attribute: "dark" }, uses: ["summon"], never: true, fits: { race: "beast" } }])),
    sees(2, 1, 900, use({ uses: ["cost"], fits: { card: "spell" } }, { if: { kind: "life", side: "self", cmp: "at_most", n: 9000 } })), spell(0, prog("activate", [{ verb: "gain_lp", n: 700 }], { cost: { kind: "tribute", n: 1 } })),
    spell(0, prog("activate", [{ verb: "ritual", from: ["monster", "hand"], exact: true }])),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: [head[5] & 2 ? "fusion" : head[5] & 4 ? "ritual" : "effect"] };
    const write = (r) => { if (r.rules) { return W.build({ rules: r.rules }); } if (r.summon) { return W.build(W.normalizeSummon(r)); } const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "m." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set(["u.0"])), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "v") {                           // what the computer weighs: the enum HC_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (level, atk, ...list) => ({ head: [1, 0, 1, 2, level, 0, 0, 0], atk, list });
  const all = (side) => ({ verb: "destroy", side, from: ["monster"], pick: "all" }), one = { verb: "destroy", side: "opponent", from: ["monster"] };
  const list = [sees(4, 1000), sees(4, 1900), spell(0, prog("activate", [all("both")])), spell(0, prog("activate", [{ verb: "damage", side: "opponent", n: 800 }])), spell(0, prog("activate", [{ verb: "draw", side: "self", n: 2 }])),
    spell(0, prog("activate", [one])), spell(0, prog("activate", [{ verb: "damage", side: "opponent", n: 500 }], { cost: { kind: "life", n: 2000 } })),
    sees(4, 1200, prog("summon", [{ verb: "destroy", side: "both", from: ["monster"], filter: { other: true } }], { optional: true })),
    spell(0, prog("activate", [{ verb: "gain_lp", side: "self", n: 300 }, { verb: "damage", side: "opponent", n: 2000 }], { one_of: true })),
    { head: [3, 0, 0, 0, 0, 0, 0, 0], list: [prog("on_attack", [{ verb: "negate_attack" }])] },
    sees(4, 1500, prog("ignition", [one], { cost: { kind: "discard", n: 1 } })), sees(4, 600, prog("ignition", [{ verb: "gain_lp", side: "self", n: 900 }])), { ...sees(7, 2600, { rules: ["attacks_all"] }), def: 3000 }, sees(4, 0), { head: [3, 0, 0, 0, 0, 0, 0, 0], list: [prog("activate", [one])] }, sees(4, 100, { rules: ["not_destroyed_by_battle"] }), sees(4, 900, prog("quick_activation", [{ verb: "negate" }], { which: { card: "spell" } })), spell(0, prog("activate", [{ verb: "damage", side: "self", n: 500 }])), spell(0, prog("activate", [{ verb: "damage", side: "opponent", n: 200 }])),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: [head[5] & 2 ? "fusion" : head[5] & 4 ? "ritual" : "effect"] };
    const write = (r) => { if (r.rules) { return W.build({ rules: r.rules }); } if (r.summon) { return W.build(W.normalizeSummon(r)); } const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "m." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set(["u.0"])), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "w") {                           // monsters that stand for a Fusion Material: the enum FS_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", fused = (materials, substitutes) => ({ head: [1, 0, 6, 4, 8, 3, 0, 0], atk: 2500, list: [{ summon: "fusion", materials, substitutes }] }), two = [{ original: 4700 }, { original: 4701 }];
  const list = [{ head: [1, 0, 11, 2, 4, 0, 0, 0], atk: 1000, list: [] }, fused(two, true), fused(two), fused([{ race: "beast" }, { race: "fiend" }], true), spell(0, prog("activate", [{ verb: "fusion" }])),
    spell(0, prog("activate", [{ verb: "fusion", from: ["graveyard"], consume: "banish" }])), fused([{}, ...two], true),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: [head[5] & 2 ? "fusion" : head[5] & 4 ? "ritual" : "effect"] };
    const write = (r) => { if (r.rules) { return W.build({ rules: r.rules }); } if (r.summon) { return W.build(W.normalizeSummon(r)); } const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "m." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set(["u.0"])), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "x") {                           // one menu for a choice, and the computer's attacks: the enum BX_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", sees = (level, atk, def, ...list) => ({ head: [1, 0, 1, 2, level, 0, 0, 0], atk, def, list }), gain = (n) => ({ verb: "gain_lp", side: "self", n });
  const foe = (verb, more) => ({ verb, pick: "culprit", ...more });
  const list = [
    sees(4, 1000, 1000, prog("ignition", [gain(100)], { cost: { kind: "discard", n: 1 } }), prog("ignition", [gain(200)], { cost: { kind: "life", n: 500 } }), prog("ignition", [gain(300)], { cost: { kind: "tribute", n: 2 } })),
    spell(0, prog("activate", [gain(100), gain(200), { verb: "destroy", side: "opponent", from: ["monster"] }, gain(400), gain(500)], { one_of: true })),
    sees(4, 1500, 1000), sees(7, 2700, 1000), sees(8, 3000, 1000), sees(4, 1900, 1000), sees(4, 400, 400),
    sees(4, 1000, 1000, prog("attacked", [foe("destroy")])), sees(4, 1000, 1000, prog("destroyed_battle", [foe("destroy")])),
    sees(4, 1000, 1000, prog("attacked", [{ verb: "atk", pick: "self", n: 1500 }])), sees(4, 1000, 1000, prog("attacked", [foe("destroy")], { limit: "turn" })),
    spell(0, prog("activate", [{ verb: "destroy", side: "opponent", from: ["monster"] }])),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk = 0, def = 1000, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: [head[5] & 2 ? "fusion" : head[5] & 4 ? "ritual" : "effect"] };
    const write = (r) => { if (r.rules) { return W.build({ rules: r.rules }); } if (r.summon) { return W.build(W.normalizeSummon(r)); } const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "m." + slot, head, atk: atk === "?" ? -1 : atk, def: def === "?" ? -1 : head[0] === 1 ? def : 0, scripts: recipes.map((r, i) => [(r.summon ? "summon-" : "effect-") + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set(["u.0"])), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "z") {                           // groups of effects, and more than four: the enum G_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", one = (head, ...list) => ({ head, list }), body = [1, 0, 1, 2, 4, 0, 0, 0], group = { group: 1 }, more = { group: 1, group_more: true }, life = (n) => ({ cost: { kind: "life", n } });
  const kill = { verb: "destroy", side: "opponent", from: ["monster"], pick: "choose", count: 1 }, tribute = { cost: { kind: "tribute", n: 1, filter: { other: true } } }, gain = (n) => [{ verb: "gain_lp", n }];
  const list = [
    one(body, prog("ignition", [{ verb: "draw", n: 2 }], { ...tribute, ...group }), prog("ignition", [kill], { ...life(500), ...group }), prog("ignition", gain(100))),
    one(body, prog("ignition", [{ verb: "draw", n: 2 }], { ...tribute, ...more }), prog("ignition", [kill], { ...life(500), ...more }), prog("ignition", gain(1000), { cost: { kind: "discard", n: 1 }, ...more })),
    one(body, prog("summon", gain(300), group), prog("summon", [{ verb: "damage", n: 400 }], group)),
    one(body, prog("summon", gain(300), more), prog("summon", [kill], more), prog("summon", gain(100))),
    one(body, ...[1, 2, 3, 4, 5, 6, 7, 8].map((n) => prog("to_graveyard", gain(100 * n)))),
    one(body, prog("ignition", gain(100), { ...group, limit: "name" }), prog("ignition", gain(200), { ...group, limit: "name" })),
    one([2, 0, 0, 0, 0, 0, 0, 0], prog("activate", gain(100), more), prog("activate", [kill], { ...life(500), ...more })),
    one(body, prog("ignition", [{ verb: "gain_lp", n: 100, of: { card: "paid", stat: "atk" } }], { ...tribute, ...more }), prog("ignition", [{ verb: "damage", n: 100, of: { card: "paid", stat: "atk" } }], { ...tribute, ...more })),
    one(body, prog("ignition", gain(100), { cost: { kind: "tribute_self" }, ...more }), prog("ignition", gain(200), more)),
    one(body, ...[1, 2, 3, 4, 5, 6].map((n) => prog("ignition", gain(100 * n)))),
    one([1, 0, 1, 2, 8, 0, 1, 0], ...[{ kind: "life", n: 1000 }, { kind: "discard", n: 1, filter: {} }, { kind: "tribute", n: 2 }].map((cost) => prog("own_summon", [{ verb: "own_summon" }], { cost }))),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: "normal", abilities: ["effect"] }, write = (r) => { const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "m." + slot, head, atk: head[0] === 1 ? 1000 : 0, def: head[0] === 1 ? 1000 : 0, scripts: recipes.map((r, i) => ["effect-" + "abcdefgh"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
if (process.argv[3] === "y") {                           // what players have reported: the enum Y_* of duel_test.c
  const lua = process.env.CARDS_AS_LUA === "1", one = (head, more, ...list) => ({ head, atk: 1000, def: 1000, ...more, list }), body = [1, 0, 1, 2, 4, 0, 0, 0], SPICE = { archetypes: ["spice"] };
  const banish = (from) => ({ kind: "move", join: "and", n: 1, side: "self", from: [from], to: "banished", filter: {} }), all = { pick: "all", side: "both", from: ["monster"], filter: { other: true } };
  const list = [
    one([2, 1, 0, 0, 0, 0, 0, 0], {}, prog("spell", [{ verb: "counter", pick: "self", n: 1, counter: "one" }], { turn: "both", which: { archetype: "spice" } })),
    one([3, 0, 0, 0, 0, 0, 0, 0], SPICE, prog("activate", [{ verb: "draw", n: 1 }])), one([2, 0, 0, 0, 0, 0, 0, 0], SPICE, prog("activate", [{ verb: "draw", n: 1 }])), one([3, 0, 0, 0, 0, 0, 0, 0], {}, prog("activate", [{ verb: "draw", n: 1 }])),
    one(body, {}, prog("ignition", [{ verb: "position", side: "opponent", from: ["monster"], pick: "all", filter: {} }])), one(body, {}, prog("flipped", [{ verb: "gain_lp", n: 100 }])),
    one(body, {}, { rules: ["unaffected_by_monsters"] }), one(body, {}, prog("always", [{ verb: "atk", n: -500, ...all }, { verb: "level", n: 2, ...all }])),
    one(body, { def: 2500 }, prog("always", [{ verb: "swap_stats", pick: "self" }])), one(body, {}, prog("always", [{ verb: "swap_stats", ...all }])),
    one(body, { def: 700 }, prog("always", [{ verb: "atk", pick: "self", n: 100, of: { card: "each", stat: "def" } }])),
    one(body, {}, prog("always", [{ verb: "atk", pick: "self", n: 300, per: { side: "self", from: ["graveyard"], filter: { named: "m.11" } } }])),
    one([1, 0, 1, 2, 4, 0, 1, 0], {}, prog("own_summon", [{ verb: "own_summon" }], { cost: banish("hand"), costs: [banish("graveyard"), banish("monster")] })),
    one([2, 1, 0, 0, 0, 0, 0, 0], {}, prog("spell", [{ verb: "counter", pick: "self", n: 1, counter: "one" }], { turn: "both" })),
    one(body, {}, { rules: ["unaffected_by_opponent"] }), one(body, { atk: 300, def: 900 }, prog("ignition", [{ verb: "swap_stats", pick: "self" }])), one([1, 0, Number(Object.entries(TFCompile.tables.RACE).find(([, n]) => n === "beast")[0]), 4, 4, 0, 0, 0], {}),
    // targets, costs and the timing
    one(body, {}, prog("ignition", [{ verb: "destroy", pick: "all", side: "self", from: ["monster"], filter: { other: true } }, { verb: "draw", n: 2 }])),
    one(body, {}, prog("to_graveyard", [{ verb: "gain_lp", n: 1000 }], { optional: true })),
    one(body, {}, prog("to_graveyard", [{ verb: "gain_lp", n: 1000 }], { optional: true, in_time: true })),
    one(body, {}, prog("summon", [{ verb: "gain_lp", n: 1000 }], { optional: true, in_time: true })),
    one(body, {}, prog("ignition", [{ verb: "summon", from: ["hand"], side: "self", pick: "choose" }, { verb: "draw", n: 1 }])),
    one(body, {}, prog("ignition", [{ verb: "destroy", side: "both", from: ["monster"], pick: "choose", count: 1 }], { cost: { kind: "tribute", n: 1 } })),
    one([2, 0, 0, 0, 0, 0, 0, 0], {}, prog("activate", [{ verb: "summon", side: "both", from: ["graveyard"], pick: "choose", count: 1 }])),
    one([2, 0, 0, 0, 0, 0, 0, 0], {}, prog("activate", [{ verb: "to_hand", side: "self", from: ["graveyard"], pick: "choose", count: 2 }])),
    one([2, 0, 0, 0, 0, 0, 0, 0], {}, prog("activate", [{ verb: "summon", side: "both", from: ["graveyard"], pick: "choose", count: 1, no_target: true }])),
    one(body, {}, prog("ignition", [{ verb: "atk", pick: "self", n: 700, until: "damage_step" }, { verb: "rule", pick: "self", rules: ["piercing"], until: "damage_step" }])),
    one(body, {}, prog("ignition", [{ verb: "disable", side: "opponent", from: ["spell_trap"], pick: "all", until: "damage_step" }, { verb: "forbid", side: "opponent", forbid: ["traps"], until: "damage_step" }])),
    one([2, 0, 0, 0, 0, 0, 0, 0], {}, prog("activate", [{ verb: "atk", side: "self", from: ["monster"], pick: "choose", count: 1, n: 500 }], { cost: { kind: "tribute", n: 1 } })),
    one([2, 0, 0, 0, 0, 0, 0, 0], {}, prog("activate", [{ verb: "destroy", side: "opponent", from: ["monster"], pick: "all", filter: { monster: ["flip"] } }])),
    one([2, 0, 0, 0, 0, 0, 0, 0], {}, prog("activate", [{ verb: "to_hand", side: "self", from: ["graveyard"], pick: "choose", count: 1, filter: { monster: ["flip"] } }])),
    // a monster like the red one of the three Egyptian Gods, with what the editor has
    one([1, 0, 21, 7, 10, 0, 0, 0], { atk: "?", def: "?" }, prog("always", [...["atk", "def"].map((verb) => ({ verb, pick: "self", n: 1000, per: { side: "self", from: ["hand"], filter: {} } })), { verb: "rule", pick: "self", rules: ["summon_unanswered"] }]),
      prog("always", [{ verb: "tributes", pick: "self", mode: "set", n: 3, no_set: true }]),
      prog("any_summon", [{ verb: "atk", pick: "culprit", n: -2000, until: "field" }, { verb: "destroy", pick: "culprit", only: { card: "culprit", filter: { atk_max: 0 } } }], { turn: "opponent", which: { position: "attack", atk_min: 1 }, cause: { how: ["normal", "tribute", "special"] } }),
      prog("end_phase", [{ verb: "send", pick: "self" }], { turn: "both", if: { kind: "did", who: "this", what: "special_summoned", when: "summoned" } })),
    one(body, { atk: 2000 }, prog("always", [{ verb: "immune", pick: "self", against: { side: "both", filter: { race: "divine-beast" } }, except: true }])),
    one([1, 0, 21, 7, 4, 0, 0, 0], {}, prog("always", [{ verb: "atk", n: -500, ...all }]), prog("ignition", [{ verb: "destroy", side: "opponent", from: ["monster"], pick: "all" }])),
    one([2, 1, 0, 0, 0, 0, 0, 0], {}, prog("always", [{ verb: "atk", n: -300, ...all }])), one([2, 0, 0, 0, 0, 0, 0, 0], {}, prog("activate", [{ verb: "destroy", side: "opponent", from: ["monster"], pick: "all" }])),
    one(body, { atk: 3000 }, prog("ignition", [{ verb: "gain_lp", n: 100 }])),
  ];
  fs.writeFileSync(process.argv[2], GC.build(list.map(({ head, atk, def, archetypes = [], list: recipes }, slot) => {
    const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]], abilities: ["effect"] };
    const write = (r) => { if (r.rules) { return W.build({ rules: r.rules }); } const p = W.normalizeProgram(kind, r); return lua ? W.build(p).replace(/^.*\n/, "") : W.build(p); };
    const card = { ...cards[0].card, id: "m." + slot, head, atk: head[0] === 1 ? atk : 0, def: head[0] === 1 ? def : 0, archetypes, scripts: recipes.map((r, i) => ["effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(write(r))]) };
    const why = [GC.refusal(card, new Set(["u.0"])), ...GC.effects(card).problems].filter(Boolean);
    if (why.length) { throw new Error(card.id + ": " + why.join()); }
    return { ...cards[0], slot, card };
  })));
  process.exit(0);
}
const LATER = cards.findIndex((c) => new TextDecoder().decode((c.card.scripts[0] || [, new Uint8Array()])[1]).includes('"only":{'));
const NEW = cards.findIndex((c) => new TextDecoder().decode((c.card.scripts[0] || [, new Uint8Array()])[1]).includes('"negate_attack"'));
const LAST = cards.findIndex((c) => c.card.id === "t.low");
// with CARDS_AS_LUA=1 no effect is recognized as the editor's any more: the game reads the Lua of each, as after a change by hand
if (process.env.CARDS_AS_LUA === "1") {
  cards.forEach(({ card }) => {
    const kind = { type: ["", "monster", "spell", "trap"][card.head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][card.head[1]], token: card.token, abilities: ["effect", card.ability] };
    card.scripts = card.scripts.map(([name, bytes]) => {
      const r = W.parse(new TextDecoder().decode(bytes));
      if (!r || r.summon || (!r.program && W.rulesOf(r).length)) { return [name, bytes]; }
      return [name, new TextEncoder().encode(W.build(W.normalizeProgram(kind, W.upgrade(kind, r))).replace(/^.*\n/, ""))];
    });
  });
}
// cards.js FILE [2, 4 or 5]: a file has room for 120 cards, so the primitives are in three more, with the few others they need
const others = [8, 44, 45, 88, 93], moved = { 88: 46, 93: 47 };      // PLAIN, QUICK, CONTINUOUS, AURA, DISCARDED
fs.writeFileSync(process.argv[2], GC.build(["2", "4", "5"].includes(process.argv[3]) ? [...cards.filter((c) => others.includes(c.slot)).map((c) => ({ ...c, slot: moved[c.slot] || c.slot })), ...(process.argv[3] === "5" ? cards.slice(LAST) : process.argv[3] === "4" ? cards.slice(LATER, LAST) : cards.slice(NEW, LATER)).map((c, i) => ({ ...c, slot: 48 + i }))]
  : cards.slice(0, NEW)));
