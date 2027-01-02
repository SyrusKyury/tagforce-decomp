// What a patch may say about events, and what the page makes of them, without a browser.
"use strict";
const assert = require("assert"), path = require("path"), root = path.join(__dirname, "../..");
globalThis.document = { createElement: () => ({ getContext: () => ({}) }) };
globalThis.TFCompile = require(path.join(root, "duel/content/compile-js/compile_catalog.js"));
const P = require(path.join(root, "duel/content/patch-js/card_patch.js")), { E, made, first, second, third, sixth, seventh, must, tour, on, numbers } = require("./make.js");
for (const e of [first, second, third, sixth, seventh, must, tour]) { assert.deepStrictEqual(P.eventProblems(e), [], e.id); }
assert.deepStrictEqual([made.in, made.out], [["First", "Second", "Third", "Third", "Fifth", "Sixth", "Seventh", "Eighth", "Ninth", "Tenth", "Eleventh", "Again", "Cells", "Must", "Word", "Tour", "Kai, partner"], []]);
const bad = (more, about) => { const p = P.eventProblems({ ...first, ...more }); assert.ok(p.length === 1 && p[0].startsWith(about), JSON.stringify([more, p])); };
for (const [k, v] of Object.entries({ id: "First", name: "", start: "noon", parts: [], from: "04-30", at: "08:10", days: "monday", room: 0, after: "me.first", result: "answer 6", not: 1, step: [], colour: 1 })) { bad({ [k]: v }, k); }
bad({ at: "13:00" }, "until"); bad({ friendship: [4, 8] }, "friendship"); bad({ start: "talk" }, "who");
const step = (...s) => P.eventProblems({ ...first, step: s }), t = { kind: "tell", say: "A" };
for (const s of [{ kind: "dance" }, { kind: "say", say: "A" }, { kind: "tell", say: "x".repeat(201) }, { kind: "tell", say: "A", who: 2 }, { kind: "say", who: 2, say: "A", face: 20 }, { kind: "ask", answers: ["A"], goes: ["a"] }, { kind: "ask", answers: ["A", "B"], goes: ["a"] }, { kind: "ask", answers: ["A", "B"], goes: ["a", "a"] },
  { kind: "duel", who: 1 }, { kind: "duel", who: 2, deck: 351 }, { kind: "card" }, { kind: "card", number: 4100, id: "me.card" }, { kind: "money", amount: 0 }, { kind: "friendship", who: 2, points: 9000 }, { kind: "tell", say: "A", block: "lost" }]) { assert.strictEqual(step(s).length, 1, JSON.stringify(s)); }
// conditions
const asks = (c, s = { kind: "if", when: "a", yes: "y" }) => P.eventProblems({ ...first, condition: [{ step: "a", ...c }], step: [s, { block: "y", kind: "tell", say: "A" }] });
assert.deepStrictEqual(asks({ is: "known", who: 2 }), []);
for (const c of [{ is: "weather" }, { is: "known" }, { is: "known", who: 2, least: 1 }, { is: "friendship", who: 2 }, { is: "friendship", who: 2, least: 10 }, { is: "money", least: 5, most: 4 }, { is: "event", event: "x" }, { is: "event", event: "me.x", result: "lucky" }, { is: "date", from: "06-02", to: "06-01" }, { is: "time" }, { is: "time", at: "08:01" }, { is: "card" }, { is: "card", number: 4100, most: 0 }, { is: "chance", percent: 100 }, { is: "known", who: 2, not: 1 }, { step: "other", is: "known", who: 2 }]) { assert.ok(asks(c).length, JSON.stringify(c)); }
assert.match(asks({ is: "known", who: 2 }, { kind: "if", when: "b", yes: "y" })[0], /when/); bad({ condition: [{ is: "chance", percent: 5 }] }, "condition[0]: chance"); bad({ condition: [{ step: "a", is: "known", who: 2 }] }, "condition: no step a"); bad({ calendar: 1 }, "calendar");
// people on the map
const stage = (...s) => P.eventProblems({ ...first, room: 9, step: s }), good = [{ kind: "place", who: "me.kai", x: 3, z: 4, dir: 3 }, { kind: "walk", who: 0, x: 3, z: 6, run: true, meanwhile: true }, { kind: "turn", who: 0, to: "me.kai" }, { kind: "turn", who: 2, dir: 5 }, { kind: "gone", who: 2 }, { kind: "wait" }, { kind: "wait", seconds: 1.5 }, { kind: "fade", to: "dark", seconds: 0.5 }, { kind: "shake", seconds: 2, strength: 4 }];
assert.deepStrictEqual(stage(...good), []);
for (const s of [{ kind: "place", who: 2, x: 3 }, { kind: "walk", who: 1, x: 3, z: 3 }, { kind: "walk", who: 2, x: 256, z: 3 }, { kind: "turn", who: 2 }, { kind: "turn", who: 2, to: 2 }, { kind: "turn", who: 2, dir: 8 }, { kind: "gone", who: 0 }, { kind: "wait", seconds: 0 }, { kind: "fade", to: "red" }, { kind: "shake" }, { kind: "shake", seconds: 1, strength: 5 }, { kind: "say", who: 0, say: "A" }]) { assert.strictEqual(stage(s).length, 1, JSON.stringify(s)); }
assert.match(step(good[0])[0], /only in an event with a room/);
assert.deepStrictEqual(P.eventProblems({ ...first, room: 9, area: [1, 2, 3, 4] }), []); for (const area of [[1, 2, 3], [3, 2, 1, 4], [1, 2, 3, 256]]) { bad({ room: 9, area }, "area"); } bad({ area: [1, 2, 3, 4] }, "area");
{ const c = E.compile({ step: [good[0], { ...good[1], who: "me.kai" }, { kind: "fade", to: "dark" }, { kind: "duel", who: 2, won: "w" }, { block: "w", kind: "tell", say: "A" }] }, 0, on), at = c.entries[0];
  // after the duel he is where he had walked to, and at the end he goes away with the scene
  assert.deepStrictEqual(c.code.slice(1, 4), [[0xC3F7, 46, 3, 4, 3], [0xC3F8, 46, 3, 6, 3], [0xC3BF, 30, 0, 0, 0]]);
  assert.deepStrictEqual(c.code.slice(at + 1, at + 5), [[0xC3F7, 46, 3, 6, 1], [0xC358, 0, 0, 0, 0], [0xC3FA, 0, 0, 0, 0], [0, 0, 0, 0, 0]]);
  assert.deepStrictEqual(c.code.slice(c.entries[1] + 1, c.entries[1] + 3), [[0xC3FA, 0, 0, 0, 0], [0, 0, 0, 0, 0]]); }
assert.deepStrictEqual(E.compile({ step: [{ kind: "fade", to: "dark", seconds: 2 }] }, 0, on).code.slice(1), [[0xC3BF, 60, 0, 0, 0], [0xC3BE, 30, 0, 0, 0], [0, 0, 0, 0, 0]]);
// another room, the map of the island, pictures, how often
for (const s of [{ kind: "room" }, { kind: "room", room: 3, to: "map" }, { kind: "room", room: 0 }, { kind: "room", to: "moon" }, { kind: "picture" }, { kind: "picture", file: "Sea.jpg" }, { kind: "picture", file: "sea.mp3" }, { kind: "picture", to: "gone" }]) { assert.strictEqual(step(s).length, 1, JSON.stringify(s)); }
assert.match(step({ kind: "room", to: "map" }, t)[0], /nothing can come after/); bad({ happens: "never" }, "happens"); assert.deepStrictEqual(step({ kind: "room", room: 3 }, good[0]), []);
{ const c = E.compile(tour, 0, on).code.slice(1);
  assert.deepStrictEqual(c.map((x) => x[0]), [0xC400, 0xC402, 0xC358, 0xC402, 0xC3BF, 0xC357, 0xC35A, 0xC402, 0xC401, 0xC400, 0xC3F7, 0xC358, 0xC357, 0xC35A, 0xC402, 0xC3FA, 0xC400, 0xC401, 0xC3D9, 0]);
  assert.deepStrictEqual([c[1], c[3], c[8], c[9], c[17]], [[0xC402, 5, 0, 0, 0], [0xC402, 0, 0, 0, 0], [0xC401, 3, 0, 0, 0], [0xC400, 2, 4, 0, 0], [0xC401, 0, 0, 0, 0]]);
  assert.match(E.compile(tour, 0, { ...on, picture: () => undefined }).why, /picture sea.jpg/); }
{ const files = { "event.toml": 'id = "me.x"\nname = "X"\nstart = "auto"\nfrom = "06-15"\nto = "06-15"\n[[step]]\nkind = "picture"\nfile = "sea.jpg"\n', "pictures/sea.jpg": "x" }, open = (names) => P.open(names.map((n) => ({ path: "events/a/" + n, bytes: new TextEncoder().encode(files[n]) })));
  assert.deepStrictEqual([Object.keys(open(["event.toml", "pictures/sea.jpg"]).events[0].songs), open(["event.toml"]).refused[0][1]], [["sea.jpg"], "pictures/sea.jpg is missing"]); }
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
/* how a character becomes the partner: every way, all of them or one */
{ const C = { id: "me.kai", name: "Kai", page: 3, rank: "other", like: 50 }, ways = [{ kind: "card", number: 4100, keep: true }, { kind: "sandwich", sandwich: 5, count: 2 }, { kind: "money", amount: 500 }, { kind: "question", ask: "2+2", answers: ["3", "4"], right: 2 }, { kind: "duel" }, { kind: "friendship", least: 3 }, { kind: "won", least: 2 }, { kind: "event", event: "me.first" }];
  assert.strictEqual(E.ofCharacter(C), null);
  for (const c of [{ ...C, way: ways }, ...ways.map((w) => ({ ...C, way: [w] })), { ...C, team: { join: "one", yes: "Yes" }, way: ways.slice(0, 4) }, { ...C, team: { join: "one" }, way: ways.slice(4) }]) {
    const e = E.ofCharacter(c);
    assert.deepStrictEqual([P.characterProblems(c), P.eventProblems(e)], [[], []]);
    assert.ok(!E.compile(e, 3, { ...on, person: () => 47, event: () => 1, card: () => 4100 }).why);
  }
  assert.ok(!E.ofCharacter({ ...C, way: ways }).step.some((s) => s.kind === "take" && s.number));      // a card that is shown stays his
  for (const way of [[], [{ kind: "gold" }], [{ kind: "card" }], [{ kind: "card", number: 1 }], [{ kind: "money", amount: 0 }], [{ kind: "question", ask: "?", answers: ["a", "b"], right: 3 }], [{ kind: "duel" }, { kind: "duel" }]]) { assert.ok(P.characterProblems({ ...C, way }).length, JSON.stringify(way)); }
  assert.ok(P.characterProblems({ ...C, team: { join: "two" } }).length && P.characterProblems({ id: "me.jay", name: "J", changes: true, like: 2, way: ways }).length); }
console.log("ok");
