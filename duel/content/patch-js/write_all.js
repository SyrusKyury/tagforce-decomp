#!/usr/bin/env node
/* Test helper of card_writer.js: write_all.js OUTPUT_DIR writes one card for every combination of choices the editor offers,
 * and one for each way to Summon a monster. */
"use strict";
const fs = require("fs"), path = require("path"), w = require("./card_writer.js");
const kinds = [{ type: "monster" }, { type: "monster", token: true }, { type: "monster", abilities: ["effect", "union"] }, { type: "monster", abilities: ["effect", "gemini"] }];
["normal", "quick-play", "ritual", "equip", "field", "continuous"].forEach((subtype) => kinds.push({ type: "spell", subtype }));
["normal", "counter", "continuous"].forEach((subtype) => kinds.push({ type: "trap", subtype }));
let n = 0;
// each moment of other cards is tried with everything, but one of thirty-two becomes a card: a folder holds 10000
let watched = 0, tried = 0;
const enough = (t) => (w.WATCHES.includes(t.key) || w.ANSWERS[t.key]) && watched++ % 32 !== 0;
// what a Union has more than another monster; the rest was written for that one
const again = (kind, t) => ((kind.abilities || []).includes("gemini") && t.key !== "ignition") || (kind.abilities || []).includes("union") && t.key !== "ignition" && t.key !== "equipped";
for (const kind of kinds) {
  for (const t of w.timings(kind)) {
    if (again(kind, t)) { continue; }
    for (const a of w.actions(t.key, kind)) {
      const pers = w.counts(a.key).length ? w.counts(a.key) : [{ key: undefined }], costs = w.costs(t.key).length ? w.costs(t.key) : [{ key: undefined }];
      for (const per of pers) { for (const cost of costs) { for (const optional of w.canBeOptional(t.key) ? [false, true] : [false]) {
        const recipe = w.normalize(kind, { timing: t.key, action: a.key, per: per.key, cost: cost.key, optional, archetype: n % 2 ? "Test Group" : "" });
        const lua = w.build(recipe), again = w.parse(lua);
        if (JSON.stringify(again) !== JSON.stringify(recipe) || w.parse(lua + " ") !== null) { throw new Error("does not read back: " + lua); }
        const card = Object.assign({ id: "all.c" + String(n).padStart(4, "0"), name: 'Card "' + n + '" \\ é', description: [t.label, per.label, a.label].join("\n") }, kind,
          kind.type === "monster" ? { race: "dragon", attribute: "light", level: 4, atk: 1000 + n % 10 * 100, def: 1000, abilities: kind.abilities || ["effect"], archetypes: ["test-group"] } : {});
        const dir = path.join(process.argv[2], card.id.slice(4));
        fs.mkdirSync(dir, { recursive: true });
        fs.writeFileSync(path.join(dir, "card.toml"), w.toToml(card));
        fs.writeFileSync(path.join(dir, "effect-one.lua"), lua);
        n++;
      } } }
    }
  }
}
// the rules of a monster, and those an Equip Spell gives
for (const kind of [{ type: "monster", race: "dragon", attribute: "light", level: 4, atk: 1000, def: 1000, abilities: ["effect"], rarity: "ultra" }, { type: "spell", subtype: "equip" }, { type: "trap", subtype: "normal" }, { type: "spell", subtype: "quick-play" }]) {
  const own = w.rulesFor(kind).map((r) => r.key);
  for (const keys of [...own.map((k) => [k]), own]) {
    const lua = w.build(w.normalizeRules(kind, keys));
    if (w.parse(lua) === null || w.rulesOf(w.parse(lua)).join() !== keys.join()) { throw new Error("does not read back: " + lua); }
    const dir = path.join(process.argv[2], "r" + n);
    fs.mkdirSync(dir, { recursive: true });
    fs.writeFileSync(path.join(dir, "card.toml"), w.toToml(Object.assign({ id: "all.r" + n, name: "Rules " + n }, kind)));
    fs.writeFileSync(path.join(dir, w.RULES_FILE), lua);
    n++;
  }
}
// programs: every action and cost the game has, at a moment that takes it
for (const kind of kinds) {
  for (const t of w.timings(kind)) {
    if (again(kind, t)) { continue; }
    for (const verb of w.programVerbs(kind, t.key)) {
      const picks = w.picksFor(kind, t.key, verb);
      for (const [i, pick] of (picks.length ? picks : [undefined]).entries()) {
        const program = w.normalizeProgram(kind, { program: 1, timing: t.key, optional: true, cost: { kind: Object.keys(w.COST_KINDS)[n % 7], filter: { card: "monster", level_min: 4 } },
          if: n % 3 === 0 ? { kind: "count", side: "both", from: ["monster", "graveyard"], n: 2, filter: { attribute: "dark" } } : n % 3 === 1 ? { kind: "life", side: "opponent", n: 4000 } : null,
          do: [{ verb, pick, side: ["self", "opponent", "both"][(n + i) % 3], count: 2, n: 500, filter: { atk_max: 2000, race: "warrior", other: true },
            per: n % 2 ? { side: "self", from: ["banished"] } : undefined, rules: ["piercing"] }, { verb: "draw", n: 1 }] });
        const lua = w.build(program);
        if (JSON.stringify(w.parse(lua)) !== JSON.stringify(program)) { throw new Error("does not read back: " + lua); }
        const short = w.compact(kind, program);
        if (JSON.stringify(w.normalizeProgram(kind, short.program ? short : w.upgrade(kind, short))) !== JSON.stringify(program)) { throw new Error("the short form says something else: " + lua); }
        if (enough(t) || tried++ % 5 !== 0) { continue; }
        const card = Object.assign({ id: "all.p" + String(n).padStart(4, "0"), name: "Program " + n }, kind,
          kind.type === "monster" ? { race: "dragon", attribute: "light", level: 4, atk: 1000, def: 1000, abilities: kind.abilities || ["effect"] } : {});
        const dir = path.join(process.argv[2], card.id.slice(4));
        fs.mkdirSync(dir, { recursive: true });
        fs.writeFileSync(path.join(dir, "card.toml"), w.toToml(card));
        fs.writeFileSync(path.join(dir, "effect-one.lua"), lua);
        n++;
      }
    }
  }
}
// amounts taken from a card, and the cards an action before has chosen: every one reads back, one of eight becomes a card
let asked = 0;
for (const kind of kinds) {
  for (const t of w.timings(kind)) {
    if (again(kind, t)) { continue; }
    for (const verb of w.programVerbs(kind, t.key)) {
      for (const card of w.ofCards(kind, t.key, verb, true)) {
        for (const stat of w.statsFor(t.key, card, verb)) {
          if (verb === "level" && stat !== "level") { continue; }
          const passive = t.key === "always" || t.key === "equipped", last = { verb, mode: "set", of: { card, stat }, n: asked % 3 ? 100 : 50, pick: passive ? undefined : "chosen" };
          const program = w.normalizeProgram(kind, { program: 1, timing: t.key, do: passive ? [last] : [{ verb: "choose", no_target: asked % 2 === 0 }, last] }), step = program.do[program.do.length - 1];      // an Equip Spell says first who can have it
          if (!step.of || step.of.card !== card || (step.of.stat && step.of.stat !== stat)) { throw new Error("not kept: " + JSON.stringify(program)); }
          const lua = w.build(program), id = "all.o" + String(n).padStart(4, "0"), dir = path.join(process.argv[2], id.slice(4));
          if (JSON.stringify(w.parse(lua)) !== JSON.stringify(program)) { throw new Error("does not read back: " + lua); }
          if (asked++ % 24) { continue; }
          fs.mkdirSync(dir, { recursive: true });
          fs.writeFileSync(path.join(dir, "card.toml"), w.toToml(Object.assign({ id, name: "Amount " + n }, kind, kind.type === "monster" ? { race: "dragon", attribute: "light", level: 4, atk: 1000, def: 1000, abilities: ["effect"] } : {})));
          fs.writeFileSync(path.join(dir, "effect-one.lua"), lua);
          n++;
        }
      }
    }
  }
}
// every short choice is found again from its program
for (const kind of kinds) {
  for (const t of w.timings(kind)) {
    for (const a of w.actions(t.key, kind)) {
      if (w.rulesOf({ action: a.key }).length) { continue; }
      const old = w.normalize(kind, { timing: t.key, action: a.key, archetype: "test-group" });
      if (w.compact(kind, w.upgrade(kind, old)).program) { throw new Error("stays long: " + w.build(old)); }
    }
  }
}
// the ways to Summon a monster
const named = "all.c0000", ways = [
  { summon: "special" }, { summon: "special", materials: [{ zone: "hand", attribute: "dark" }, { zone: "monster", race: "dragon", level_min: 3 }], consume: "send_to_graveyard" },
  { summon: "special", materials: [{ named, zone: "graveyard" }, { count: 2 }, { original: 4007 }], consume: "shuffle_into_deck" },
  { summon: "special", when: "only_opponent_monsters", materials: [] }, { summon: "special", when: "no_own_monsters", materials: [{ zone: "hand" }] },
  { summon: "special", materials: [{ archetype: "Test Group", zone: "hand" }] }, { summon: "fusion", materials: [{ archetype: "test-group", level_min: 2 }, {}] },
  { summon: "fusion" }, { summon: "fusion", materials: [{ named }, { count: 4, attribute: "light" }] }, { summon: "fusion", materials: [{ named }, {}], substitutes: true }];
for (const way of ways) {
  for (const contact of way.summon === "fusion" ? [null, "banish", "shuffle_into_deck", "send_to_graveyard"] : [null]) {
    const files = [w.normalizeSummon(way), ...(contact ? [w.normalizeSummon({ summon: "contact", consume: contact })] : [])];
    const card = { id: "all.s" + String(n).padStart(4, "0"), name: "Summon " + n, type: "monster", race: "dragon", attribute: "light", level: 8, atk: 2500, def: 2000,
      abilities: [way.summon === "fusion" ? "fusion" : "normal"], ...(way.summon === "special" ? { summon: { normal: false, special: "restricted" } } : {}) };
    const dir = path.join(process.argv[2], card.id.slice(4));
    fs.mkdirSync(dir, { recursive: true });
    fs.writeFileSync(path.join(dir, "card.toml"), w.toToml(card));
    for (const r of files) {
      const lua = w.build(r);
      if (JSON.stringify(w.parse(lua)) !== JSON.stringify(r)) { throw new Error("does not read back: " + lua); }
      fs.writeFileSync(path.join(dir, w.SUMMONS[r.summon].file), lua);
    }
    n++;
  }
}
console.log(n);
