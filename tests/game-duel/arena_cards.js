#!/usr/bin/env node
// arena_cards.js FILE [weak]: the deck of the computer's duels (arena.c), of what decks of players are made of. Prints how many cards.
"use strict";
const fs = require("fs"), GC = require("../../platform/web/ui/lib/game_cards.js"), W = require("../../duel/content/patch-js/card_writer.js");
const picture = (w, h) => new Uint8ClampedArray(w * h * 4).fill(255);
const prog = (timing, list, more) => ({ program: 1, timing, do: list, ...more });
const monster = (level, atk, def, ...list) => ({ head: [1, 0, 1, 2, level, 0, 0, 0], atk, def, list }), spell = (sub, ...list) => ({ head: [2, sub, 0, 0, 0, 0, 0, 0], list }), trap = (sub, ...list) => ({ head: [3, sub, 0, 0, 0, 0, 0, 0], list });
const theirs = (more) => ({ side: "opponent", from: ["monster"], ...more });
const list = [
  monster(4, 1900, 1200), monster(4, 1400, 1800), monster(6, 2400, 1000),
  monster(4, 1500, 800, prog("ignition", [{ verb: "destroy", ...theirs() }], { cost: { kind: "discard", n: 1 } })),      // not every discard is worth it
  monster(4, 1600, 500, prog("ignition", [{ verb: "damage", side: "opponent", n: 300 }])),
  monster(3, 1000, 1000, prog("ignition", [{ verb: "draw", side: "self", n: 1 }], { cost: { kind: "tribute", n: 1 } })),
  spell(0, prog("activate", [{ verb: "destroy", ...theirs({ pick: "all" }) }])),
  spell(0, prog("activate", [{ verb: "draw", side: "self", n: 2 }], { cost: { kind: "discard", n: 1 } })),
  spell(0, prog("activate", [{ verb: "summon", side: "self", from: ["graveyard"] }])),
  spell(0, prog("activate", [{ verb: "destroy", side: "both", from: ["monster"], pick: "all" }])),                       // only when the opponent loses more
  spell(0, prog("activate", [{ verb: "gain_lp", side: "self", n: 1000 }])),
  trap(0, prog("on_attack", [{ verb: "destroy", pick: "culprit" }])),
  trap(0, prog("activate", [{ verb: "destroy", side: "opponent", from: ["monster", "spell_trap"] }])),
  spell(4, prog("activate", [{ verb: "atk", side: "self", from: ["monster"], n: 700 }])),
];
if (process.argv[3] === "weak") {                       // monsters whose worth is their effect: a deck of those that give up themselves or most of the life points
  const beast = (level, atk, def, ...l) => { const m = monster(level, atk, def, ...l); m.head = [1, 0, 11, 2, level, 0, 0, 0]; return m; };
  list.splice(0, list.length,
    beast(4, 300, 100, prog("ignition", [{ verb: "summon", side: "self", from: ["deck"], count: 2, filter: { race: "beast", level_max: 3 } }], { cost: { kind: "tribute_self" } })),
    monster(2, 700, 500, prog("ignition", [{ verb: "summon", side: "self", from: ["extra"], count: 1, ignore: true }], { cost: { kind: "life", n: 5000 } })),
    { head: [1, 0, 6, 4, 12, 3, 0, 0], atk: 4500, def: 3800, list: [{ summon: "fusion", materials: [{}, {}, {}] }] },
    beast(3, 1300, 800), beast(3, 1200, 1400), beast(2, 800, 600, prog("sent_to_graveyard", [{ verb: "draw", side: "self", n: 1 }])),
    monster(4, 1800, 1000), monster(4, 1500, 1200, prog("summon", [{ verb: "destroy", ...theirs({ from: ["spell_trap"] }) }])), monster(5, 2300, 1000),
    monster(4, 200, 2000), monster(3, 600, 400, prog("flipped", [{ verb: "destroy", ...theirs() }])),
    spell(0, prog("activate", [{ verb: "destroy", ...theirs({ pick: "all" }) }])), spell(0, prog("activate", [{ verb: "draw", side: "self", n: 1 }])),
    trap(0, prog("on_attack", [{ verb: "destroy", pick: "culprit" }])),
  );
}
if (process.argv[3] === "traps") {                      // monsters that are better left alone, for who plans his attacks (include/host_battle.h)
  list.splice(0, list.length,
    monster(4, 1900, 1200), monster(4, 1700, 1000), monster(4, 1500, 1500), monster(4, 1300, 1000), monster(4, 1600, 800), monster(6, 2400, 1000), monster(4, 1400, 1800),
    monster(4, 1200, 1200, prog("attacked", [{ verb: "destroy", pick: "culprit" }], { limit: "turn" })), monster(4, 1000, 1000, prog("attacked", [{ verb: "atk", pick: "self", n: 1400 }])),
    monster(4, 1400, 600, prog("destroyed_battle", [{ verb: "destroy", pick: "culprit" }])), monster(4, 500, 2000),
    spell(0, prog("activate", [{ verb: "destroy", ...theirs() }])), trap(0, prog("on_attack", [{ verb: "destroy", pick: "culprit" }])), spell(0, prog("activate", [{ verb: "draw", side: "self", n: 1 }])),
  );
}
const cards = list.map(({ head, atk = 0, def = 0, list: recipes }, slot) => {
  const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play"][head[1]], abilities: [head[5] & 2 ? "fusion" : "effect"] };
  const card = { id: "a." + slot, name: "Card " + slot, description: "", archetypes: [], head, atk, def, scripts: recipes.map((r, i) => [r.summon ? "summon-fusion.lua" : "effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(W.build(r.summon ? W.normalizeSummon(r) : W.normalizeProgram(kind, r)))]) };
  const why = [GC.refusal(card, new Set()), ...GC.effects(card).problems].filter(Boolean);
  if (why.length) { throw new Error(card.id + ": " + why.join()); }
  return { slot, card, picture: picture(78, 78), strip: picture(96, 12), medium: picture(64, 64), small: picture(22, 30) };
});
fs.writeFileSync(process.argv[2], GC.build(cards));
console.log(cards.length);
