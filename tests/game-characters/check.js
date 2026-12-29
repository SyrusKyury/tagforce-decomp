// The numbers of the characters and what a patch may say, without a browser.
"use strict";
const assert = require("assert"), path = require("path"), fs = require("fs"), root = path.join(__dirname, "../..");
globalThis.TFCompile = require(path.join(root, "duel/content/compile-js/compile_catalog.js"));
const P = require(path.join(root, "duel/content/patch-js/card_patch.js")), C = require(path.join(root, "platform/web/ui/lib/characters.js")), { kai } = require("./make.js");
const words = (o) => Object.entries(o).filter(([k]) => k !== "place").map(([k, v]) => `${k} = ${JSON.stringify(v)}`).join("\n") + (o.place || []).map((p) => "\n[[place]]\n" + words(p)).join("") + "\n";
const file = (name, text) => ({ path: name, bytes: typeof text === "string" ? new TextEncoder().encode(text) : text });

assert.deepStrictEqual([C.slotOf("05:45"), C.slotOf("06:00"), C.slotOf("23:45")], [1, 2, 73]);
const people = {};
assert.deepStrictEqual(C.giveNumbers(people, ["a.a", "a.b"]), []); assert.deepStrictEqual(people, { "a.a": 47, "a.b": 48 });
C.giveNumbers(people, ["a.c"]); assert.strictEqual(people["a.c"], 49);                          // not that of one that is away for now
const many = Array.from({ length: 27 }, (_, i) => "b.x" + i);
assert.deepStrictEqual(C.giveNumbers(people, many), ["b.x26"]); assert.strictEqual(new Set(Object.values(people)).size, 26);
assert.deepStrictEqual(C.fit(102, 168).map(Math.round), [0, 0, 51, 84]); assert.deepStrictEqual(C.fit(84, 84).map(Math.round), [0, 33, 51, 51]);
assert.strictEqual(C.build([], null).length, 0);
// the free numbers are the same here, in the C code and in the game's own table
const table = [...fs.readFileSync(path.join(root, "src/BOOT/wstr.c"), "utf8").matchAll(/\{ 0x([0-9A-F]{2}), (\d), 0x[0-9A-F]{3}, \d+, 0 \}/g)].map((m) => [parseInt(m[1], 16), Number(m[2])]);
assert.strictEqual(table.length, 111);
assert.deepStrictEqual(table.filter(([n, kind]) => !kind && n < 0x89).map(([n]) => n), C.NUMBERS);
for (const [n, kind] of table) { assert.strictEqual(P.canLend(n), kind > 0 && kind < 5, String(n)); }

const open = (o, more = []) => P.open([file("characters/kai/character.toml", words(o)), ...more]), good = open(kai);
assert.deepStrictEqual([good.characters, good.refused, good.files.length], [[kai], [], 1]);
const wrong = { page: 4, profile: "x".repeat(901), sandwiches: { 51: "loves" }, line: [{ say: "Hi", friendship: [5, 4] }], rank: "green", like: 47, name: "x".repeat(21), id: "Kai", colour: "red", open: 1, parts: [4], from: "04-30", to: "13-01", talk: "Hi", won: ["x".repeat(201)], gift: [""] };
for (const [k, v] of Object.entries(wrong)) { const p = open({ ...kai, [k]: v }); assert.deepStrictEqual([p.characters.length, p.refused.length], [0, 1], k); }
for (const p of [{ from: "05:30" }, { from: "08:10" }, { from: "24:00" }, { from: "08:00", say: "Hi" }, { from: "8:00" }, { from: "08:00", days: "monday" }, { from: "08:00", room: 3 }, { from: "08:00", room: 3, x: 1, z: 1, dir: 8 }, { from: "08:00", room: 300, x: 1, z: 1, dir: 1 }]) {
  assert.strictEqual(open({ ...kai, place: [p] }).characters.length, 0, JSON.stringify(p));
}
for (const l of [{}, { say: "Hi", friendship: [0, 3] }, { say: "Hi", friendship: 4 }, { say: "Hi", moment: "supper" }, { say: "Hi", room: 0 }, { say: "Hi", parts: [] }, { say: "Hi", from: "08-01", to: "07-01" }, { say: "Hi", place: 3 }]) { assert.strictEqual(open({ ...kai, line: [l] }).characters.length, 0, JSON.stringify(l)); }
for (const s of [{ 0: "loves" }, { 3: "adores" }]) { assert.strictEqual(P.characterProblems({ ...kai, sandwiches: s }).length, 1); }
assert.deepStrictEqual(P.characterProblems({ ...kai, page: 1, profile: "Me", sandwiches: { 50: "favourite" }, line: [{ say: "Hi", friendship: [4, 8], name: "Shop", room: 3, parts: [1], from: "06-01", to: "06-30", moment: "talk" }], favourite: ["Yes"] }), []);
// changes to one of the game
const change = { id: "me.jaden", changes: true, like: 2, like_name: "Jaden Yuki", name: "Jay", profile: "Me", talk: ["Hi"], place: [{ from: "08:00", room: 3, x: 1, z: 1, dir: 0 }] };
assert.deepStrictEqual(P.characterProblems(change), []);
for (const more of [{ like: 1 }, { like: 47 }, { like: 152 }, { page: 1 }, { rank: "red" }, { open: true }, { loves: ["Yes"] }, { sandwiches: {} }, { changes: 1 }, { name: "" }]) { assert.ok(P.characterProblems({ ...change, ...more }).length, JSON.stringify(more)); }
assert.ok(P.characterProblems({ ...kai, like: 2 }).length);
assert.deepStrictEqual([1, 2, 40, 41, 47, 151, 152].map((n) => P.ofGame(n)), [false, true, true, true, false, true, false]);
assert.deepStrictEqual([C.big(change), C.big({ ...change, like: 41 }), C.big(kai)], [true, false, false]);
assert.deepStrictEqual(P.PEOPLE_SAY, C.MOMENTS); assert.deepStrictEqual(P.TASTES, C.TASTES);
assert.deepStrictEqual(C.fitLarge(128, 256), [64, 0, 128, 256]); assert.deepStrictEqual(C.fitLarge(512, 256), [0, 128, 256, 128]);
const twice = (a, b) => P.characterProblems({ ...kai, place: [{ from: "08:00", days: a }, { from: "08:00", days: b }] }).length;
assert.strictEqual(open({ ...kai, from: "10-01" }).characters.length, 0);
assert.deepStrictEqual([twice("week", "sunday"), twice("all", "sunday"), twice("week", "week")], [0, 1, 1]);
const face = open(kai, [file("characters/kai/portrait.png", new Uint8Array(20))]);
assert.strictEqual(face.characters.length, 1); assert.match(face.refused[0][1], /the character works, the picture does not/);
const both = open(kai, [file("characters/kai/figure.png", new Uint8Array(20))]);
assert.strictEqual(both.characters.length, 1); assert.strictEqual(both.refused.length, 1);
const deck = P.deckProblems({ id: "me.d", name: "D", character: "me.kai", parts: [1], from: "05-01", to: "12-31" }); assert.deepStrictEqual(deck, []);
const R = require(path.join(root, "platform/web/ui/lib/recipes.js")), d = { id: "me.d", name: "D", character: "me.kai", parts: [1], from: "05-01", to: "12-31", card: [{ number: 4100, count: 40 }] };
assert.strictEqual(R.ofPatch(d, {}, undefined, { "me.kai": 47 }).recipe.character, 47);
assert.match(R.refusal(R.ofPatch(d, {}).recipe), /character is not installed/);
console.log("ok");
