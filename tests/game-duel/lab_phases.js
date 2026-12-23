#!/usr/bin/env node
/* lab_phases.js LAB.wasm: whole duels in the module of the page, through what the page uses (lab_duel.js). An effect of the Standby Phase is carried out
   in the Standby Phase, one of the End Phase in the End Phase: tests that call the engine's phases one by one cannot see it when the two are swapped. */
"use strict";
const fs = require("fs"), path = require("path"), assert = require("assert"), at = (p) => require(path.join(__dirname, "../..", p));
globalThis.TFCompile = at("duel/content/compile-js/compile_catalog.js");
const W = globalThis.TFWriter = at("duel/content/patch-js/card_writer.js");
globalThis.GC = at("platform/web/ui/lib/game_cards.js");
globalThis.TFLab = at("platform/lab/lab.js");
const TFTry = at("duel/release/browser-solo/lab_duel.js");
const monster = (id, name, list, more = {}) => ({ id, name, description: "", archetypes: [], head: [1, 0, 1, 1, 4, 1, 0, 0], atk: 1600, def: 1000,
  scripts: list.map((r, i) => ["effect-" + "abc"[i] + ".lua", new TextEncoder().encode(typeof r === "string" ? r : W.build(W.normalizeProgram({ type: "monster" }, r)))]), ...more });
const summon = (r) => [W.SUMMONS[r.summon].file, new TextEncoder().encode(W.build(W.normalizeSummon(r)))];
const lab = TFTry.open(fs.readFileSync(process.argv[2]), [
  monster("t.dawn", "Dawn", [{ program: 1, timing: "standby", do: [{ verb: "gain_lp", side: "self", n: 110 }] }]),
  monster("t.dusk", "Dusk", [{ program: 1, timing: "end_phase", do: [{ verb: "nothing" }], cost: { kind: "discard", n: 1 } }]),
  monster("t.grave", "Grave", [{ program: 1, timing: "from_graveyard", do: [{ verb: "to_hand", pick: "self" }], cost: { kind: "life", n: 100 } }]),
  monster("t.broken", "Broken", ["return Effect.trigger { on = Event.normal_summon,\n  resolve = function(ctx) local x = nil; x.y = 1 end }"]),
  monster("t.joined", "Joined", [], { head: [1, 0, 1, 1, 8, 3, 3, 0], scripts: [summon({ summon: "fusion", materials: [{ race: "dragon" }, {}] }), summon({ summon: "contact", consume: "shuffle_into_deck" })] }),
  // two effects for the same moment, and many of these cards together: each has to remember which of its own are done
  monster("t.twins", "Twins", [1, 2].map((n) => ({ program: 1, timing: "any_summon", turn: "both", optional: true, do: [{ verb: "gain_lp", side: "self", n }] }))),
  monster("t.plain", "Plain", [], { copies: 1 }),
]);
assert.deepStrictEqual(lab.refused, []);
assert.deepStrictEqual(["t.dawn", "t.plain", "t.broken"].map(lab.uses), [true, false, true]);
const uses = { "t.dawn": new Set(), "t.dusk": new Set(), "t.grave": new Set() };
let joined = 0;
for (let n = 1; n <= 30; n++) {
  const duel = lab.play(n);
  assert.notStrictEqual(duel.result, "wrong", duel.why);
  joined += duel.played.has("t.joined");
  let phase = "";
  for (const line of lab.lines(duel)) {
    if (line.kind === "phase") phase = line.text;
    if (line.use && uses[line.ids[0]]) uses[line.ids[0]].add(phase);
  }
}
assert.deepStrictEqual([...uses["t.dawn"]], ["Standby Phase"]);
assert.deepStrictEqual([...uses["t.dusk"]], ["End Phase"]);
assert.deepStrictEqual([...uses["t.grave"]].filter((p) => !p.startsWith("Main Phase")), []);
assert(uses["t.grave"].size > 0, "an effect of the Graveyard is used");
assert(joined > 0, "a contact fusion is Summoned");
assert.match(lab.console(), /t\.broken\/effect-a\.lua:2: attempt to index a nil value/);
assert.deepStrictEqual(lab.play(7).events, lab.play(7).events);
console.log("the phases, the Graveyard, the extra deck and the mistakes of a script are as they should be");
