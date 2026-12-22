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
  if (found.problems.length || found.words.length + (found.rules ? list.filter((r) => W.rulesOf(r).length).length : 0) !== list.length) { throw new Error(slot + ": " + found.problems.join()); }
  return { slot, card, picture: plain(78, 78), strip: plain(96, 12), medium: plain(64, 64), small: plain(22, 30) };
});
cards.push({ ...cards[8], slot: cards.length, card: { ...cards[8].card, id: "t.33" }, like: LIKE });
cards.push({ ...cards[8], slot: cards.length, card: { ...cards[8].card, id: "t.34", head: [1, 0, 11, 4, 8, 0, 0, 0] } });     // level 8
// Summons, Spells and Traps. head of the catalog: type, subtype, race, attribute, level, kinds (1 effect, 2 Fusion, 4 Ritual), limits
const monster = (kinds, limits, level, ...list) => ({ head: [1, 0, 11, 4, level, kinds, limits, 0], list });
const spell = (subtype, ...list) => ({ head: [2, subtype, 0, 0, 0, 0, 0, 0], list });
const trap = (subtype, ...list) => ({ head: [3, subtype, 0, 0, 0, 0, 0, 0], list });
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
];
more.forEach(({ head, list, archetypes = [] }) => {
  const type = ["", "monster", "spell", "trap"][head[0]], subtype = ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][head[1]];
  const scripts = list.map((r, i) => [r.summon ? W.SUMMONS[r.summon].file : "effect-" + "ab"[i] + ".lua",
    new TextEncoder().encode(W.build(r.summon ? W.normalizeSummon(r) : r.rules ? W.normalizeRules({ type }, r.rules) : W.normalize({ type, subtype }, r)))]);
  const card = { ...cards[0].card, id: "t." + cards.length, head, scripts, archetypes }, monsters = new Set(cards.map((c) => c.card.id));
  const why = [GC.refusal(card, monsters), ...GC.effects(card).problems, ...GC.summoning(card, monsters).problems].filter(Boolean);
  if (why.length) { throw new Error(card.id + ": " + why.join()); }
  cards.push({ ...cards[0], slot: cards.length, card });
});
fs.writeFileSync(process.argv[2], GC.build(cards));
