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
];
const LIKE = 4078;                                       // the card after the last one borrows the effect of this card of the game
const cards = recipes.map((list, slot) => {
  const scripts = list.map((r, i) => ["effect-" + "ab"[i] + ".lua", new TextEncoder().encode(W.build(W.normalize({ type: "monster" }, r)))]);
  const card = { id: "t." + slot, name: "Card " + slot, description: "", head: [1, 0, 11, 4, 4, 0, 0, 0], atk: 1000, def: 1000, scripts };
  const found = GC.effects(card);
  if (found.problems.length || found.words.length !== list.length) { throw new Error(slot + ": " + found.problems.join()); }
  return { slot, card, picture: plain(78, 78), strip: plain(96, 12), medium: plain(64, 64), small: plain(22, 30) };
});
cards.push({ ...cards[8], slot: cards.length, like: LIKE });
fs.writeFileSync(process.argv[2], GC.build(cards));
