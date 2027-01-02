#!/usr/bin/env node
/* random_cards.js OUTPUT SEED [CARDS [lua]]: cards made by chance from everything the form of the card editor offers, as the game's page makes them.
   Beside the file, OUTPUT.json says what each card is. For random_duel.c. With `lua` the game gets the Lua
   of each effect without the line that says the choices of the form, as after a change by hand: the duels have to be the same. */
"use strict";
const fs = require("fs"), GC = require("../../platform/web/ui/lib/game_cards.js"), W = require("../../duel/content/patch-js/card_writer.js");
const picture = (w, h) => new Uint8ClampedArray(w * h * 4).fill(255);
let seed = Number(process.argv[3]) || 1;
const roll = (n) => { seed = (Math.imul(seed, 1103515245) + 12345) >>> 0; return (seed >>> 16) % n; };
const one = (list) => list[roll(list.length)], some = (list, odds) => list.filter(() => roll(odds) === 0), maybe = (odds, make) => (roll(odds) === 0 ? make() : undefined);
const COUNT = Number(process.argv[4]) || 60, id = (n) => "r." + n, ATTRIBUTES = ["light", "dark", "water", "fire", "earth", "wind"], RACES = ["dragon", "warrior", "beast", "fiend", "machine"], ARCHETYPES = ["sky", "sea"];
const SUBTYPES = { spell: ["normal", "continuous", "equip", "field", "quick-play"], trap: ["normal", "continuous", "counter"] };
const ZONES = ["monster", "spell_trap", "hand", "deck", "graveyard", "banished", "extra"], side = () => one(["self", "opponent", "both"]);

const way = () => one(["higher", "lower", "equal"]);
function filter() {
  if (roll(2)) return {};
  return { card: one([undefined, "monster", "monster", "spell", "trap"]), attribute: maybe(4, () => one(ATTRIBUTES)), race: maybe(4, () => one(RACES)), level_min: maybe(5, () => 1 + roll(5)), level_max: maybe(4, () => 3 + roll(6)),
    atk_min: maybe(6, () => 500 * roll(5)), atk_max: maybe(6, () => 500 * (1 + roll(6))), archetype: maybe(4, () => one(ARCHETYPES)), named: maybe(8, () => id(roll(COUNT))), face: maybe(6, () => one(["up", "down"])),
    was: maybe(6, () => one(Object.keys(W.WAS))), this_turn: roll(2) === 0, ...(roll(2) ? { counter: one([...Object.keys(W.COUNTERS), "any", "venom", "venom"]) } : {}), counters: 1 + roll(3), by_this: roll(4) === 0, rank: maybe(6, () => one(Object.keys(W.RANKS))), different: roll(6) === 0,
    position: maybe(6, () => one(["attack", "defense"])), other: maybe(5, () => true), material: maybe(8, () => true), monster: maybe(6, () => some(["normal", "effect", "fusion", "ritual", "flip"], 2)),
    like: maybe(4, () => ({ card: one(["self", "chosen", "paid", "culprit", "each", "declared", "shown", "column", "column"]), shown: roll(2) === 0, named: maybe(2, () => one(["by", "names", "either"])), level: maybe(4, way), atk: maybe(4, way), def: maybe(6, way), same: maybe(3, () => some(["race", "attribute", "archetype", "name"], 3)) })) };
}
const cost = (join) => ({ join, kind: one(Object.keys(W.COST_KINDS)), side: side(), to: one(Object.keys(W.GOES)), from: some(ZONES, 3), n: one([1, 1, 2, 3, 500, 1000]), up_to: roll(3) === 0, ...(roll(2) ? { counter: one([...Object.keys(W.COUNTERS), "any", "venom", "venom"]) } : {}), on: one(Object.keys(W.COUNTERS_ON)), filter: roll(2) ? {} : filter() });
const cause = () => ({ by: one([undefined, undefined, "self", "opponent", "this"]), why: maybe(3, () => some(Object.keys(W.WHYS), 2)), from: maybe(3, () => some(ZONES, 2)), to: maybe(4, () => some(ZONES, 2)), how: maybe(3, () => some(Object.keys(W.HOWS), 2)), card: maybe(2, filter), used: maybe(3, filter) });
const condition = (join) => ({ join, ...one([{ kind: "did", who: one(Object.keys(W.DEED_WHO)), what: one([...Object.keys(W.DEEDS), ...Object.keys(W.POINTS)]), when: one(Object.keys(W.DEED_WHENS)), cmp: one(["at_least", "at_least", "at_most"]), n: one([0, 1, 1, 2, 500]), filter: roll(2) ? {} : filter(), cause: maybe(2, cause) },
  { kind: "used", n: roll(3), cmp: one(["at_least", "at_most"]), filter: filter() }, { kind: "phase", side: side(), phases: some(Object.keys(W.PHASES), 2) }, { kind: "chain", n: 1 + roll(3), cmp: one(["at_least", "at_most"]) }, { kind: "thrown", n: roll(4), cmp: one(["at_least", "at_most"]) }, { kind: "battle", who: one(["this", "self", "opponent", "both"]), role: one([undefined, "attacker", "target", "direct"]), filter: filter() }, { kind: "compare", of: one(["life", "cards"]), cmp: one(["more", "fewer", "equal"]), from: some(ZONES, 3), filter: roll(2) ? {} : filter() },
  { kind: "card", card: "self", not: roll(2) === 0, filter: filter() }, { kind: "count", side: side(), from: some(ZONES, 3), n: 1, cmp: one(["at_least", "at_most"]) }]) });
const amount = () => one([100, 300, 500, 800, 1000, 2000, -300, -500, 1, 2, 3, 4, 8]);
function step(kind, timing) {
  const verb = one(W.programVerbs(kind, timing));
  return { verb, ...(roll(2) ? { counter: one([...Object.keys(W.COUNTERS), "any", "venom", "venom"]) } : {}), all: roll(4) === 0, zone: one([undefined, "spell_trap"]), as: maybe(2, () => "chosen"), on: maybe(2, () => some([0, 1, 2, 3, 4, 5, 6], 4)), onto: roll(2) === 0, exact: roll(3) === 0, both: roll(3) === 0, itself: roll(4) === 0, where: maybe(2, () => some(["hand", "deck", "graveyard", "banished"], 2)), way: one(["whole", "graveyard"]), pick: one(W.picksFor(kind, timing, verb, true).concat(undefined)), side: side(), from: some(ZONES, 3), count: 1 + roll(4), up_to: roll(3) === 0, n: amount(), def: amount(), level: 1 + roll(8), filter: filter(), top: maybe(5, () => 1 + roll(4)),
    fits: maybe(2, filter), uses: some(Object.keys(W.USES), 2), never: roll(3) === 0, instead: roll(3) === 0, no_set: roll(4) === 0, summons: one([undefined, ["normal_summon"], ["special_summon"]]), except: roll(2) === 0,
    by: maybe(4, () => one(["opponent", "self"])), dest: maybe(5, () => "opponent"), per: maybe(5, () => (roll(3) ? { side: side(), from: some(ZONES, 3), filter: filter() } : one([{ counters: true }, { counters: true, counter: "venom" }, { paid: true }, { chosen: true }, { die: true }, { used: true }, { link: true }, { used: true, filter: filter() }]))), mode: one([undefined, undefined, "set", "double", "half", "until", "fewer"]), number: maybe(5, () => one([{ side: side(), from: some(ZONES, 3), filter: filter() }, { paid: true }, { chosen: true }, { die: true }, { used: true }])),
    until: one([undefined, "field", "next_turn"]), if_did: roll(3) === 0, maybe: roll(3) === 0, against: { side: side(), filter: filter() }, no_target: roll(3) === 0, later: one([undefined, "end_phase", "standby"]), ignore: roll(2) === 0, link: maybe(3, () => one(Object.keys(W.LINKS))), face_up: roll(2) === 0, consume: one([undefined, "banish", "deck"]), only: maybe(3, () => ({ card: one(["chosen", "self", "foe", "foe", "culprit", "each"]), role: one([undefined, undefined, "attacker", "target", "direct"]), not: roll(2) === 0, filter: filter() })), whose: one([undefined, "takes"]), pay: one([undefined, "tribute"]), change: one(["none", "half", "double", "reflect", "turn"]), damage: one([undefined, "battle", "effects", "gained"]), of: maybe(4, () => ({ card: one(Object.keys(W.OF_CARDS)), stat: one([...Object.keys(W.STATS), "counters"]), ...(roll(2) ? { counter: one([...Object.keys(W.COUNTERS), "any", "venom", "venom"]) } : {}), side: side(), from: some(ZONES, 3), filter: filter() })), keep: roll(3) === 0, place: one([undefined, "top", "bottom", "shuffle"]), what: one(Object.keys(W.DECLARES)), stop: roll(2) === 0, position: one([undefined, "defense", "face_down"]), attribute: one([...ATTRIBUTES, "declared"]), race: one([...RACES, "declared"]),
    token: maybe(4, () => id(0)), original: maybe(4, () => 0x14F9), rules: some(W.RULES.map((r) => r.key), 5), forbid: some(Object.keys(W.FORBIDS), 3) };
}
function effect(kind) {
  const timing = one(W.timings(kind)).key, passive = timing === "always" || timing === "equipped";
  const steps = Array.from({ length: 1 + roll(roll(3) ? 3 : 5) }, () => step(kind, timing));
  if (kind.subtype === "equip" && timing === "activate") { steps.unshift({ ...step(kind, timing), verb: "attach", from: [one(["monster", "monster", "graveyard"])] }); }
  return W.normalizeProgram(kind, { program: 1, timing, role: one([undefined, "attacker", "target"]), aims: one([undefined, undefined, { card: "this" }, { card: "yours", filter: filter() }, { card: "any" }, { card: "any", filter: filter() }, { card: "player" }]), does: maybe(2, () => some(Object.keys(W.EFFECTS), 3)), optional: roll(2) === 0, cause: maybe(2, cause), which: maybe(3, filter), turn: one([undefined, "opponent", "both", "self"]), one_of: roll(5) === 0, given: roll(8) === 0, chooser: one([undefined, "opponent"]), limit: one([undefined, undefined, undefined, "name", "duel"]), by: one([undefined, "battle", "effects", "gained"]), which: filter(), chance: one([null, null, null, { kind: "coin" }, { kind: "die", min: 2 + roll(5) }, { kind: "coin", each: true, coins: 1 + roll(3) }, { kind: "die", each: true }]),
    cost: roll(2) ? undefined : cost(), costs: maybe(2, () => Array.from({ length: 1 + roll(3) }, () => cost(one(["and", "or"])))), ifs: maybe(4, () => [condition("and"), condition("or")].slice(roll(2))), waits: one([undefined, "hand", "graveyard", "banished"]),
    if: one([null, null, null, condition(), { kind: "card", card: one(["self", "culprit", "each"]), not: roll(2) === 0, filter: filter() }, { kind: "count", side: side(), from: some(ZONES, 3), n: 1 + roll(3), cmp: one(["at_least", "at_most"]), filter: filter() }, { kind: "life", side: side(), n: 4000, cmp: one(["at_least", "at_most"]) }, { kind: "counters", n: 1 + roll(3), ...(roll(2) ? { counter: one([...Object.keys(W.COUNTERS), "any", "venom", "venom"]) } : {}), on: one(Object.keys(W.COUNTERS_ON)) }]), do: steps });
}
function make(n) {
  const type = n === 0 ? "monster" : one(["monster", "monster", "monster", "spell", "trap"]), token = n === 0, category = token || type !== "monster" ? "main" : one(["main", "main", "main", "main", "main", "fusion", "ritual"]);
  const subtype = type === "monster" ? "normal" : one(SUBTYPES[type]), kind = { type, subtype, token, ability: type === "monster" && !token && category === "main" ? one([undefined, undefined, undefined, "toon", "spirit", "union", "union", "gemini", "gemini"]) : undefined }, level = category === "main" ? one([1, 2, 3, 4, 4, 4, 4, 5, 6, 7, 8]) : 4 + roll(5), list = [];
  const own = category === "fusion" ? { summon: "fusion", substitutes: roll(2) === 0, materials: [{ race: maybe(2, () => one(RACES)), attribute: maybe(3, () => one(ATTRIBUTES)) }, { archetype: maybe(3, () => one(ARCHETYPES)) }] }
    : category === "main" && type === "monster" && !token && roll(5) === 0 ? { summon: "special", when: one([undefined, "no_own_monsters", "only_opponent_monsters"]), consume: one(["send_to_graveyard", "banish", "shuffle_into_deck"]),
      materials: Array.from({ length: roll(3) }, () => ({ zone: one([undefined, "hand", "monster", "graveyard"]), race: maybe(3, () => one(RACES)) })) } : null;
  const card = { names: maybe(2, () => [id(roll(COUNT)), one([6106, id(roll(COUNT))]), id(roll(COUNT))]), id: id(n), name: "Random " + n, description: "", archetypes: some(ARCHETYPES, 3), atk: 100 * roll(31), def: 100 * roll(31), token: token || undefined, ability: kind.ability,
    head: [["", "monster", "spell", "trap"].indexOf(type), ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"].indexOf(subtype), type === "monster" ? 1 + roll(20) : 0, type === "monster" ? 1 + roll(6) : 0, type === "monster" ? level : 0,
      { main: 1, fusion: 2, ritual: 4 }[category], category === "main" ? (own ? one([0, 1, 3]) : 0) : 3, 0] };
  if (type !== "monster") { card.atk = card.def = 0; card.head[5] = 0; }
  if (own) list.push([W.SUMMONS[own.summon].file, W.normalizeSummon(own)]);
  const rules = roll(type === "monster" ? 4 : 2) === 0 ? some(W.rulesFor(kind).map((r) => r.key), type === "monster" ? 6 : 2) : [];
  if (rules.length) list.push([W.RULES_FILE, W.normalizeRules(kind, rules)]);
  const effects = type === "monster" ? roll(4) : 1 + roll(2);
  for (let i = 0; i < effects; i++) list.push(["effect-" + "abcd"[i] + ".lua", effect(kind)]);
  if (kind.ability === "union" && effects > 0) list[list.length - 1][1] = W.normalizeProgram(kind, { program: 1, timing: "ignition", do: [{ verb: "union", filter: roll(3) ? {} : filter() }] });
  if (kind.ability === "gemini" && effects > 0) list[0][1] = W.normalizeProgram(kind, { program: 1, timing: "ignition", do: [{ verb: "wake", pick: "self" }] });
  card.scripts = list.map(([name, r]) => [name, new TextEncoder().encode(W.build(r))]);
  return { card, list };
}
const cards = [], report = [];
let refused = 0;
const monsters = new Set(Array.from({ length: COUNT }, (_, n) => id(n)));
while (cards.length < COUNT) {
  const { card, list } = make(cards.length);
  const why = [GC.refusal(card, monsters), ...GC.effects(card).problems, ...GC.summoning(card, monsters).problems].filter(Boolean);
  if (why.length) { if (++refused > 200 * COUNT) throw new Error("almost every card is refused: " + why.join()); continue; }
  if (process.argv[5] === "lua") card.scripts = list.map(([name, r]) => [name, new TextEncoder().encode(r.program ? W.build(r).replace(/^.*\n/, "") : W.build(r))]);
  report.push({ slot: cards.length, id: card.id, head: card.head, atk: card.atk, def: card.def, scripts: list.map(([name, r]) => name + ": " + (r.program ? W.describe(r) : JSON.stringify(r))), recipes: list.map((x) => x[1]) });
  cards.push({ slot: cards.length, card, picture: picture(78, 78), strip: picture(96, 12), medium: picture(64, 64), small: picture(22, 30) });
}
fs.writeFileSync(process.argv[2], GC.build(cards));
fs.writeFileSync(process.argv[2] + ".json", JSON.stringify(report, null, 1));
console.log(cards.length + " cards, " + refused + " refused");
