// What a patch may say about events, and what the page makes of them, without a browser.
"use strict";
const assert = require("assert"), path = require("path"), root = path.join(__dirname, "../..");
globalThis.document = { createElement: () => ({ getContext: () => ({}) }) };
globalThis.TFCompile = require(path.join(root, "duel/content/compile-js/compile_catalog.js"));
const P = require(path.join(root, "duel/content/patch-js/card_patch.js")), { E, made, first, second, third, on, numbers } = require("./make.js");
for (const e of [first, second, third]) { assert.deepStrictEqual(P.eventProblems(e), [], e.id); }
assert.deepStrictEqual([made.in, made.out], [["First", "Second", "Third", "Third"], []]);
const bad = (more, about) => { const p = P.eventProblems({ ...first, ...more }); assert.ok(p.length === 1 && p[0].startsWith(about), JSON.stringify([more, p])); };
for (const [k, v] of Object.entries({ id: "First", name: "", start: "noon", parts: [], from: "04-30", at: "08:10", days: "monday", room: 0, after: "me.first", result: "answer 6", not: 1, step: [], colour: 1 })) { bad({ [k]: v }, k); }
bad({ at: "13:00" }, "until"); bad({ friendship: [4, 8] }, "friendship"); bad({ start: "talk" }, "who");
const step = (...s) => P.eventProblems({ ...first, step: s }), t = { kind: "tell", say: "A" };
for (const s of [{ kind: "dance" }, { kind: "say", say: "A" }, { kind: "tell", say: "x".repeat(201) }, { kind: "tell", say: "A", who: 2 }, { kind: "say", who: 2, say: "A", face: 20 }, { kind: "ask", answers: ["A"], goes: ["a"] }, { kind: "ask", answers: ["A", "B"], goes: ["a"] }, { kind: "ask", answers: ["A", "B"], goes: ["a", "a"] },
  { kind: "duel", who: 1 }, { kind: "duel", who: 2, deck: 351 }, { kind: "card" }, { kind: "card", number: 4100, id: "me.card" }, { kind: "money", amount: 0 }, { kind: "friendship", who: 2, points: 9000 }, { kind: "tell", say: "A", block: "lost" }]) { assert.strictEqual(step(s).length, 1, JSON.stringify(s)); }
// a circle cannot be reached from the beginning
assert.match(step(t, { block: "a", kind: "duel", who: 2, won: "a" })[0], /block a: nothing goes there/);
const pack = (toml) => P.open([{ path: "events/first/event.toml", bytes: new TextEncoder().encode(toml) }]);
const read = pack('id = "me.x"\nname = "X"\nstart = "auto"\nfrom = "06-15"\nto = "06-15"\n[[step]]\nkind = "tell"\nsay = "Hi"\n');
assert.deepStrictEqual([read.events.length, read.refused, read.files.length], [1, [], 1]);
assert.match(pack('id = "me.x"\n').refused[0][1], /^event.toml: name/);
// numbers stay
const n = { "a.a": 0 }; E.giveNumbers(n, ["a.b", "a.a"]); assert.deepStrictEqual(n, { "a.a": 0, "a.b": 1 });
const all = Array.from({ length: 151 }, (_, i) => "b.x" + i); assert.deepStrictEqual(E.giveNumbers(n, all), ["b.x150"]); assert.strictEqual(new Set(Object.values(n)).size, 150);
// what is not installed says so
const without = (more) => E.build([{ number: 0, event: first }, { number: 1, event: second }], { ...on, ...more }).out.map((x) => x[1]);
assert.deepStrictEqual(without({ person: (w) => (typeof w === "number" ? w : 0) }), ["me.kai is not installed"]); assert.deepStrictEqual(without({ card: () => 0 }), ["a card it gives is not installed"]);
assert.deepStrictEqual(without({ deck: () => 0 }), ["the deck me.deck is not installed"]); assert.deepStrictEqual(without({ event: () => undefined }), ["the event me.first is not installed"]);
assert.strictEqual(E.build([], on).bytes.length, 0); assert.strictEqual(numbers["me.third"], 2);
assert.deepStrictEqual(P.deckProblems({ id: "me.d", name: "D", character: 2, parts: [], from: "05-01", to: "12-31" }), []);
console.log("ok");
