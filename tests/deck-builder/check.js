// check.js ANSWER.json CARD_FACTS.js: what the deck builder makes of an answer of the card database (made_up.py), without a browser
"use strict";
const assert = require("assert"), fs = require("fs"), path = require("path"), ROOT = path.join(__dirname, "../..");
global.TFCompile = require(path.join(ROOT, "duel/content/compile-js/compile_catalog.js"));
const F = require(path.resolve(process.argv[3])), names = JSON.parse(fs.readFileSync(path.join(ROOT, "duel/release/browser-solo/game_cards.json"), "utf8"));
const answer = JSON.parse(fs.readFileSync(process.argv[2], "utf8")), numbers = Object.keys(names).map(Number);
const rows = F.rows([answer, undefined, { error: "x" }, answer], numbers), facts = F.open(JSON.parse(JSON.stringify(rows))), c = (n) => facts.cards.get(n);
assert.strictEqual(rows.length, numbers.length);
const { description, scripts, ...blue } = c(4007);
assert.deepStrictEqual(blue, { number: 4007, name: "Blue-Eyes White Dragon", head: [1, 0, 1, 1, 8, 0, 0, 0], atk: 3000, def: 2500, ability: "", password: 89631139, token: false });
assert(description.startsWith("What Blue-Eyes"));
assert.strictEqual(c(4011).atk, -1);                                             // "?"
assert.deepStrictEqual([c(4837).head[0], c(4837).atk], [2, 0]);
assert.strictEqual(facts.byPassword.get(24094653), 4837); assert.strictEqual(facts.byPassword.get(24094653 + 50000000), 4837);      // also of another picture
const one = (more) => F.rows([{ data: [{ id: 5, name: "X", type: "Effect Monster", frameType: "effect", race: "Winged Beast", attribute: "WIND", level: 4, atk: 0, def: 10, misc_info: [{ konami_id: 4007 }], ...more }] }], [4007])[0];
assert.deepStrictEqual(one({})[3], [1, 0, 16, 6, 4, 1, 0, 0]); assert.strictEqual(one({})[4], 0);
assert.deepStrictEqual(one({ race: "Beast-Warrior", type: "Ritual Effect Monster", frameType: "ritual" })[3], [1, 0, 12, 6, 4, 5, 0, 0]);
assert.strictEqual(one({ type: "Fusion Monster", frameType: "fusion" })[3][5], 2); assert.strictEqual(one({ type: "Fusion Monster", frameType: "fusion", typeline: ["Beast", "Fusion", "Effect"] })[3][5], 3);
for (const [type, ability] of [["Toon Monster", "toon"], ["Spirit Monster", "spirit"], ["Union Effect Monster", "union"], ["Flip Effect Monster", ""]]) { assert.strictEqual(one({ type })[6], ability); assert(one({ type })[3][5] & 1); }
["Normal", "Continuous", "Equip", "Field", "Quick-Play", "Ritual", "Counter"].forEach((race, k) => assert.deepStrictEqual(one({ type: "Trap Card", frameType: "trap", race })[3].slice(0, 3), [3, k, 0]));
assert.strictEqual(one({ race: "Divine-Beast", attribute: "DIVINE" })[3][3], 7);
console.log("ok");
