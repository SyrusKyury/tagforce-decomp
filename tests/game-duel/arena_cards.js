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
if (process.argv[3] === "fusion") {                     // a deck of halves of Fusion Monsters
  const hero = (atk, def, attribute) => { const m = monster(4, atk, def); m.head[2] = 15; m.head[3] = attribute; return m; }, fuse = () => spell(0, prog("activate", [{ verb: "fusion" }]));
  const fused = (atk, def, ...n) => ({ head: [1, 0, 3, 4, 6, 3, 0, 0], atk, def, list: [{ summon: "fusion", materials: n.map((x) => ({ named: "a." + x })) }] });
  list.splice(0, list.length, hero(1600, 1400, 1), hero(1200, 800, 2), hero(1000, 1500, 3), hero(800, 2000, 4), monster(4, 1800, 1000), monster(4, 1500, 1600), monster(4, 1900, 900), monster(5, 2300, 1000),
    fuse(), fuse(), spell(0, prog("activate", [{ verb: "to_hand", side: "self", from: ["deck"], filter: { race: "warrior" } }])), spell(0, prog("activate", [{ verb: "destroy", ...theirs() }])),
    trap(0, prog("on_attack", [{ verb: "destroy", pick: "culprit" }])), fused(2100, 1200, 0, 1), fused(2000, 2500, 2, 3), fused(2400, 1500, 0, 3), fused(2200, 1800, 1, 2));
}
if (process.argv[3] === "gifts") {                      // monsters that give something when they are gone, cards that take several at once, monsters that have to be Set
  list.splice(0, list.length,
    monster(4, 1400, 1400, prog("destroyed_battle", [{ verb: "summon", side: "self", from: ["deck"], count: 1, filter: { atk_max: 1500 } }])), monster(4, 1100, 1400, prog("sent_to_graveyard", [{ verb: "draw", side: "self", n: 1 }])),
    monster(3, 1000, 600, prog("destroyed_battle", [{ verb: "draw", side: "self", n: 1 }])), monster(4, 1900, 1200), monster(4, 1800, 1000), monster(4, 1700, 1300), monster(4, 1500, 1600), monster(4, 1600, 900), monster(6, 2400, 1000),
    monster(2, 700, 600, prog("flipped", [{ verb: "draw", side: "self", n: 2 }])), monster(4, 900, 900, prog("flipped", [{ verb: "destroy", side: "both", from: ["monster"], pick: "all" }])),
    trap(0, prog("on_summon", [{ verb: "destroy", side: "both", from: ["monster"], pick: "all" }])), trap(0, prog("on_attack", [{ verb: "destroy", pick: "culprit" }])), spell(0, prog("activate", [{ verb: "destroy", ...theirs() }])),
  );
}
if (process.argv[3] === "turn") {                       // the positions of turn_test.c: its enum T_*
  const race = (r, m) => { m.head[2] = r; return m; }, hero = (atk, def, attribute) => { const m = race(15, monster(4, atk, def)); m.head[3] = attribute; return m; };
  const fused = (atk, def, ...materials) => ({ head: [1, 0, 3, 4, 6, 3, 0, 0], atk, def, list: [{ summon: "fusion", materials }] });
  const named = (n) => ({ named: "a." + n });
  list.splice(0, list.length,
    monster(4, 1200, 800), monster(4, 800, 2000), monster(2, 0, 1000), monster(4, 2600, 1000),
    monster(3, 400, 1500, prog("battles", [{ verb: "atk", pick: "self", n: 3000, until: "end_of_turn" }], { cost: { kind: "life", n: 2000 }, optional: true })),
    spell(0, prog("activate", [{ verb: "fusion" }])), spell(0, prog("activate", [{ verb: "to_hand", side: "self", from: ["deck"], filter: { race: "warrior" } }])),
    monster(3, 500, 1100, prog("ignition", [{ verb: "to_hand", side: "self", from: ["deck"], filter: { named: "a.5" } }], { cost: { kind: "discard_self" }, from: "hand" })), monster(4, 1600, 1600),
    hero(1600, 1400, 1), hero(1200, 800, 2), hero(1000, 1500, 3), fused(2100, 1200, named(9), named(10)), fused(2000, 2500, named(11), named(15)), fused(2200, 1500, named(8), named(7)),
    hero(800, 2000, 4), monster(4, 1800, 1000), spell(0, prog("activate", [{ verb: "draw", side: "self", n: 1 }])),
    monster(4, -1, 0, prog("always", [{ verb: "atk", pick: "self", n: 300, per: { side: "self", from: ["graveyard"], filter: { race: "dragon" } } }])),
    monster(4, 1400, 1400, prog("destroyed_battle", [{ verb: "draw", side: "self", n: 1 }])), monster(2, 700, 600, prog("flipped", [{ verb: "draw", side: "self", n: 3 }])),
    trap(0, prog("on_summon", [{ verb: "destroy", side: "both", from: ["monster"], pick: "all" }])), monster(4, 900, 900, prog("flipped", [{ verb: "destroy", side: "both", from: ["monster"], pick: "all" }])),
    trap(0, prog("activate", [{ verb: "summon", side: "self", from: ["graveyard"], pick: "choose", count: 3, up_to: true, position: "defense" }, { verb: "disable", pick: "chosen", until: "field" }, { verb: "destroy", pick: "chosen", later: "end_phase" }])),
  );
}
const cards = list.map(({ head, atk = 0, def = 0, list: recipes }, slot) => {
  const kind = { type: ["", "monster", "spell", "trap"][head[0]], subtype: ["normal", "continuous", "equip", "field", "quick-play"][head[1]], abilities: [head[5] & 2 ? "fusion" : "effect"] };
  const card = { id: "a." + slot, name: "Card " + slot, description: "", archetypes: [], head, atk, def, scripts: recipes.map((r, i) => [r.summon ? "summon-fusion.lua" : "effect-" + "abcd"[i] + ".lua", new TextEncoder().encode(W.build(r.summon ? W.normalizeSummon(r) : W.normalizeProgram(kind, r)))]) };
  const why = [GC.refusal(card, new Set(list.map((_, i) => "a." + i))), ...GC.effects(card).problems].filter(Boolean);
  if (why.length) { throw new Error(card.id + ": " + why.join()); }
  return { slot, card, picture: picture(78, 78), strip: picture(96, 12), medium: picture(64, 64), small: picture(22, 30) };
});
fs.writeFileSync(process.argv[2], GC.build(cards));
console.log(cards.length);
