#!/usr/bin/env node
/* Every choice of the card editor, twice: as the Lua it writes, in the block platform/pc/card_script.c reads, and as the program game_cards.js makes
 * from it. script_test.c compares the two. usage: program_cases.js OUTPUT
 * The file: per case u32 length and bytes of the block, of the program, of its texts (UTF-16, each with a 0), and of the sets its filters name. */
"use strict";
const fs = require("fs"), GC = require("../../platform/web/ui/lib/game_cards.js"), W = require("../../duel/content/patch-js/card_writer.js");
const kinds = [{ type: "monster" }, { type: "monster", token: true }, { type: "monster", ability: "union" }];
["normal", "quick-play", "ritual", "equip", "field", "continuous"].forEach((subtype) => kinds.push({ type: "spell", subtype }));
["normal", "counter", "continuous"].forEach((subtype) => kinds.push({ type: "trap", subtype }));
const slots = new Map([["me.fox", 4], ["me.fluff", 119]]), archetypes = ["sky", "sea-lord"], pick = (list, n) => list[n % list.length];
const FILTERS = [{}, { card: "monster", attribute: "wind", race: "reptile", level_min: 3, level_max: 7, material: true }, { card: "spell", spell: ["field", "counter", "quick-play"] },
  { race: ["reptile", "dragon"], attribute: ["divine", "light", "water"], archetype: ["sky", "sea-lord"] }, { cards: ["me.fox", 4700, "me.gone"], archetype: ["sea-lord", "sky"] }, { cards: ["me.fluff", "me.gone"], race: ["fiend", "dragon"] }, { cards: ["me.gone", "me.lost"] },
  { monster: ["effect", "ritual"], atk_min: 1500, def_max: 0, face: "up", position: "defense" }, { archetype: "sea-lord", other: true }, { named: "me.fluff", face: "down" },
  { was: "destroyed_effect", this_turn: true, by_this: true, rank: "low_def", level_min: 2 }, { was: "counters", this_turn: true, different: true, level_max: 6 }, { was: "counters", counter: "ice", counters: 3 }, { rank: "high_level", different: true, was: "sent" }, { original: 4700, position: "attack" }, { named: "me.gone" }, { archetype: "sky", atk_max: 2450, def_min: 10, card: "trap" }, { race: "sea-serpent", attribute: "divine" },
  { like: { card: "self", named: "either", level: "higher" } }, { like: { card: "chosen", named: "by", atk: "lower" }, card: "monster" }, { like: { card: "paid", def: "equal", same: ["race", "attribute", "archetype"] } },
  { like: { card: "each", atk: "higher" }, card: "monster" }, { like: { card: "culprit", named: "names", same: ["name"] }, card: "spell" }, { like: { card: "self", same: ["archetype", "name"] }, card: "trap" }];
const COSTS = (n, i) => ({ kind: pick(Object.keys(W.COST_KINDS), n * 3 + 5 * i + 1), n: 1 + (n + i) % 4, side: pick(["self", "opponent", "both"], n), to: pick(Object.keys(W.GOES), n + i), from: pick([["monster"], ["hand", "graveyard", "spell_trap"], Object.keys(W.ZONES), undefined], n >> 1), up_to: (n + i) % 3 === 0, join: (n + i) % 2 ? "or" : "and", filter: pick(FILTERS, n + i) });
const CAUSES = [undefined, { by: "this", why: ["rule", "effect"], to: ["hand", "banished"], card: { named: "me.fluff" } }, { by: "self", from: ["graveyard", "deck"], how: ["fusion", "tribute"], used: { archetype: "sky", card: "monster" }, card: { card: "spell" } }, { why: ["battle", "cost"], used: { race: "dragon" } }];
const IFS = (n, i) => ({ join: (n + i) % 3 ? "and" : "or", ...pick([{ kind: "did", who: pick(Object.keys(W.DEED_WHO), n), what: pick([...Object.keys(W.DEEDS), ...Object.keys(W.POINTS)], n + i), when: pick(Object.keys(W.DEED_WHENS), n + i), cmp: n % 2 ? "at_most" : "at_least", n: n % 5, filter: pick(FILTERS, n), cause: pick(CAUSES, n + i) },
  { kind: "phase", side: pick(["self", "opponent", "both"], n), phases: pick([["battle"], ["draw", "end"], Object.keys(W.PHASES)], n) }, { kind: "compare", of: n % 2 ? "life" : "cards", cmp: pick(["more", "fewer", "equal"], n), from: ["hand", "spell_trap"], filter: pick(FILTERS, n + 5) },
  { kind: "card", card: "self", filter: pick(FILTERS, n) }, { kind: "count", from: ["deck"], n: 3 }, { kind: "life", n: 100 }, { kind: "chain", n: 1 + n % 4, cmp: n % 2 ? "at_most" : "at_least" }, { kind: "battle", who: pick(["this", "self", "opponent", "both"], n), role: pick([undefined, "attacker", "target", "direct"], n >> 1), filter: pick(FILTERS, n) }, { kind: "used", n: n % 3, cmp: n % 2 ? "at_most" : "at_least", filter: pick(FILTERS, n) }], n + 2 * i) });
const parts = [], cases = [];
const put = (bytes) => { const n = Buffer.alloc(4); n.writeUInt32LE(bytes.length); parts.push(n, Buffer.from(bytes)); };
let n = 0;
for (const kind of kinds) for (const t of W.timings(kind)) for (const verb of W.programVerbs(kind, t.key)) for (const p of W.picksFor(kind, t.key, verb).concat(undefined)) for (let k = 0; k < 4; k++, n++) {
  const passive = t.key === "always" || t.key === "equipped", second = pick(W.programVerbs(kind, t.key), n * 7);
  const step = (v, i) => ({ verb: v, counter: pick([undefined, ...Object.keys(W.COUNTERS), "any"], n), all: n % 6 === 1, onto: n % 3 === 1, exact: n % 3 === 0, both: n % 4 === 1, itself: n % 5 === 3, where: pick([undefined, ["deck", "graveyard"], ["hand", "banished"]], n >> 1), way: pick(["whole", "graveyard"], n), pick: i ? (n % 4 === 1 ? undefined : "chosen") : p, side: pick(["self", "opponent", "both"], n + i), count: 1 + (n + i) % 5, n: pick([1, 3, 5, 700, -4, 1200], n + i), filter: pick(FILTERS, n + i),
    from: [["monster"], ["monster", "spell_trap", "hand", "deck", "graveyard", "banished", "extra"], ["graveyard", "deck", "hand"]][(n >> 1) % 3], top: n % 4, by: n % 5 ? undefined : n % 2 ? "opponent" : "self",
    per: pick([undefined, { side: "both", from: ["banished", "spell_trap"], filter: pick(FILTERS, n + 3) }, { counters: true, counter: pick([undefined, ...Object.keys(W.COUNTERS), "any"], n) }, { paid: true }, { chosen: true }, { die: true }, { used: true }, { link: true }, { used: true, filter: pick(FILTERS, n + 5) }], n + i), mode: pick([undefined, "set", "double", "half", "until", "fewer"], k + i + (n >> 3)), def: 300, level: 5,
    against: { side: pick(["self", "opponent", "both"], n), filter: pick(FILTERS, n + 4) }, until: pick([undefined, "field", "next_turn"], n), if_did: n % 2 === 0, keep: n % 3 === 0, place: pick([undefined, "top", "bottom"], n), position: pick([undefined, "defense", "face_down"], n),
    dest: n % 4 ? undefined : "opponent", alone: n % 3 === 0, link: pick([undefined, ...Object.keys(W.LINKS)], n >> 1), def: 100 * (n % 30), what: pick(Object.keys(W.DECLARES), n), stop: n % 2 === 0, maybe: n % 5 === 0, level: 1 + n % 12, attribute: "earth", race: "winged-beast", token: k === 1 ? "me.fluff" : k === 3 ? "me.gone" : undefined, original: k === 2 ? 0x1670 : undefined,
    no_target: n % 3 === 1, up_to: n % 7 < 3, fits: pick(FILTERS, n + 2), instead: n % 3 === 0, no_set: n % 4 === 0, number: pick([undefined, undefined, { paid: true }, { chosen: true }, { die: true }, { used: true }, { side: "opponent", from: ["hand", "graveyard"], filter: pick(FILTERS, n + 6) }], n + i), summons: pick([undefined, ["normal_summon"], ["special_summon"]], n), except: n % 2 === 0, later: pick([undefined, "end_phase", "standby"], n), ignore: n % 2 === 0, face_up: n % 3 === 0, consume: pick([undefined, "banish", "deck"], n), only: pick([undefined, undefined, { card: pick(["chosen", "self", "foe", "culprit", "each"], n >> 1), role: pick([undefined, "attacker", "target", "direct"], n >> 2), not: n % 4 === 1, filter: pick(FILTERS, n + 5) }], n + i), whose: pick([undefined, "takes"], n >> 1), pay: pick([undefined, "tribute"], n), change: pick(["none", "half", "double", "reflect"], n), damage: pick([undefined, "battle", "effects"], n), of: pick([undefined, undefined, { card: pick(Object.keys(W.OF_CARDS), n >> 2), stat: pick(Object.keys(W.STATS), n >> 1), side: "both", from: ["monster", "deck"], filter: pick(FILTERS, n) }], n >> 1), rules: W.RULES.filter((_r, x) => (n >> x % 5) & 1).map((r) => r.key), forbid: Object.keys(W.FORBIDS).filter((_f, x) => (n + x) % 3 === 0) });
  const program = W.normalizeProgram(kind, { program: 1, timing: t.key, does: pick([undefined, ["damage_you"], Object.keys(W.EFFECTS), ["destroy_monster", "graveyard"]], n >> 1), role: pick([undefined, "attacker", "target"], n), optional: n % 2 === 1, cause: pick([null, ...CAUSES, { by: "self", why: ["effect", "material"], how: ["normal", "ritual"] }, { by: "opponent", from: ["hand", "extra", "spell_trap"], card: pick(FILTERS, n + 1), how: ["tribute", "flip"] }], n), which: pick(FILTERS, n + 6), turn: pick([undefined, "opponent", "both", "self"], n), aims: pick([undefined, { card: "player" }, { card: "this" }, { card: "yours", filter: pick(FILTERS, n) }, { card: "any" }], n >> 2), one_of: n % 5 === 2,
    chance: pick([null, { kind: "coin" }, { kind: "die", min: n % 2 ? 1 : 5 }, null], n), waits: pick([undefined, "hand", "graveyard"], n), costs: n % 4 === 3 ? [COSTS(n, 0), COSTS(n, 1), COSTS(n, 2)].slice(0, n % 3 + 1) : undefined, ifs: n % 5 === 2 ? [IFS(n, 0), IFS(n, 1)] : undefined,
    cost: { kind: pick(Object.keys(W.COST_KINDS), n * 3), n: 2, counter: pick([undefined, ...Object.keys(W.COUNTERS), "any"], n), on: pick(Object.keys(W.COUNTERS_ON), n >> 1), side: pick(["self", "opponent", "both"], n), to: pick(Object.keys(W.GOES), n >> 1), from: pick([["monster"], ["deck", "banished"]], n), up_to: n % 6 === 1, filter: pick(FILTERS, n + 1) },
    if: pick([null, { kind: "count", side: pick(["self", "opponent", "both"], n), from: ["monster", "extra", "spell_trap"], n: 2, cmp: pick(["at_least", "at_most"], n), filter: pick(FILTERS, n + 2) },
      IFS(n, 3), { kind: "life", side: "both", n: 4000, cmp: "at_most" }, { kind: "counters", n: 3, counter: pick([undefined, ...Object.keys(W.COUNTERS), "any"], n), on: pick(Object.keys(W.COUNTERS_ON), n >> 1) }, { kind: "card", card: pick(["self", "culprit", "each"], n >> 2), not: n % 3 === 0, filter: pick(FILTERS, n) }], n), limit: pick([undefined, "name", "duel"], n), by: pick([undefined, "battle", "effects"], n), which: pick(FILTERS, n >> 2),
    do: [...(kind.subtype === "equip" && t.key === "activate" ? [step("attach", 0)] : []), ...(k ? [step(verb, 0), step(second, 1), step(pick(W.programVerbs(kind, t.key), n), 2)].slice(0, k) : [step(verb, 0)])] });
  
  const lua = W.build(program), texts = [];
  if (JSON.stringify(W.parse(lua)) !== JSON.stringify(program)) throw new Error("does not read back: " + lua);
  const sets = GC.newSets();
  let head = passive;                                    // what holds has no question of its own; an action of it can have one
  const bytes = GC.encode(program, 0, slots, archetypes, (s) => { if (head) { head = false; return 0; } return texts.push(s); }, sets);
  const card = { id: "case", head: [["", "monster", "spell", "trap"].indexOf(kind.type), 0, 0, 0, 0, 0, 0, 0] };
  // Action.move says the same as seven others
  const moved = n % 2 || / to = "/.test(lua) ? lua : lua.replace(/Action\.(return_to_hand|return_to_deck|send_to_graveyard|banish|special_summon|place_on_field|move_to_another_zone) \{/g, (all, name) =>
    `Action.move { to = "${{ return_to_hand: "hand", return_to_deck: "deck", send_to_graveyard: "graveyard", banish: "banished", special_summon: "monster", place_on_field: "spell_trap", move_to_another_zone: "another" }[name]}",`);
  put(GC.scriptBlock({ script: new TextEncoder().encode(moved), name: "case" + n }, card.head, slots, archetypes));
  put(bytes);
  put(Buffer.from(texts.map((s) => Array.from(s).slice(0, 120).join("") + "\0").join(""), "utf16le"));
  const known = Buffer.alloc(4 * 128 + 2 * 64 * 8);
  sets.masks.forEach((m, k) => known.writeUInt32LE(m, 4 * k));
  sets.lists.forEach((l, k) => l.forEach((x, i) => known.writeUInt16LE(x, 512 + 16 * k + 2 * i)));
  put(known);
  cases.push(lua);
}
fs.writeFileSync(process.argv[2], Buffer.concat(parts));
fs.writeFileSync(process.argv[2] + ".json", JSON.stringify(cases));
console.log(n);
