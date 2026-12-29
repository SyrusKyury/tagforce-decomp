// What the page says and keeps about recipes
"use strict";
const assert = require("assert"), R = require("../../platform/web/ui/lib/recipes.js");
const deck = (n, extra = 0) => ({ main: Array(n).fill(4100), extra: Array(extra).fill(4101), side: [] }), good = { name: "A", character: 5, parts: [1], from: [2, 1], to: [2, 30], deck: deck(40) };
assert.strictEqual(R.refusal(good), "");
for (const [change, why] of [[{ name: " " }, /name/], [{ character: 1 }, /character/], [{ parts: [4] }, /part/], [{ from: [2, 31] }, /exist/], [{ to: [9, 1] }, /exist/], [{ to: [1, 31] }, /before/],
  [{ deck: deck(39) }, /39 cards/], [{ deck: deck(81) }, /81 cards/], [{ deck: deck(40, 16) }, /Side Deck/], [{ deck: { ...deck(40), side: Array(31).fill(4021) } }, /Extra Deck/]]) assert.match(R.refusal({ ...good, ...change }), why);
const s = { list: [], gone: [] }, first = R.add(s, good), other = R.add(s, { ...good, from: [2, 30], to: [3, 1] });
assert.deepStrictEqual([first.id, other.id], [0x163, 0x164]);
assert.deepStrictEqual(R.overlaps(first, s.list), [other]);
assert.deepStrictEqual([{ from: [3, 1], to: [3, 2] }, { parts: [2] }, { character: 6 }].map((x) => R.overlaps({ ...first, ...x }, s.list).length), [1, 0, 0]);
other.off = true; assert.deepStrictEqual(R.overlaps(first, s.list), []);
assert.deepStrictEqual(R.never({ ...good, parts: [1, 2, 3], to: [4, 1] }), [3]);
// a number is not given again as long as there is another one
R.remove(s, 0x163); assert.strictEqual(R.add(s, good).id, 0x165);
while (R.freeId(s) !== 0x163) R.add(s, good);
assert.strictEqual(s.list.length, 28); R.add(s, good); assert.strictEqual(R.freeId(s), 0);
assert.throws(() => R.add(s, good), /29 recipes/);
assert.strictEqual(s.list.length, 29);
assert.strictEqual(R.build(s.list).length, 12 + 330 * 28);         // without the one that is off
// ---- decks of a patch
const P = require("../../duel/content/patch-js/card_patch.js"), bytes = (t) => new TextEncoder().encode(t);
const toml = (more = "", id = "me.d") => `id = "${id}"\nname = "D"\ncharacter = 5\ncharacter_name = "Ada"\nparts = [2, 1]\nfrom = "05-10"\nto = "09-30"\n${more}`;
const cards = Array.from({ length: 13 }, (_, i) => `[[card]]\nnumber = ${4100 + i}\ncount = 3\n`).join("") + `[[card]]\nid = "me.own"\ncount = 2\n[[card]]\nid = "me.big"\ncount = 1\n[[card]]\nid = "me.gone"\ncount = 3\n`;
const opened = P.open([{ path: "decks/d/deck.toml", bytes: bytes(toml(cards)) }]);
assert.deepStrictEqual([opened.refused, opened.decks.length, opened.files.length, opened.packs], [[], 1, 1, []]);
for (const [from, to, why] of [['"D"', '""', /name/], ["character = 5", "character = 1", /character/], ["[2, 1]", "[4]", /parts/], ["[2, 1]", "[1, 1]", /parts/], ["05-10", "04-10", /from/], ["09-30", "09-31", /to/], ["09-30", "05-09", /before/],
  ["count = 2", "count = 4", /count/], ["number = 4100", "number = 4101", /twice/], ["number = 4100", "number = 1", /not a card/], ["number = 4100\n", "", /one of them/], ['id = "me.d"', 'id = "me.d"\nprice = 3', /unknown/]]) {
  const bad = P.open([{ path: "deck.toml", bytes: bytes(toml(cards).replace(from, to)) }]);
  assert.strictEqual(bad.decks.length, 0, from); assert.match(bad.refused[0].join(), why);
}
const made = R.ofPatch(opened.decks[0], { "me.own": 7, "me.big": 8 }, (c) => c.id === "me.big");
assert.deepStrictEqual([made.lost, made.recipe.deck.main.length, made.recipe.deck.main.slice(-2), made.recipe.deck.side, made.recipe.deck.extra.length, made.recipe.from, made.recipe.to, made.recipe.parts], [["me.gone"], 41, [0x8007, 0x8007], [0x8008], 0, [1, 10], [5, 30], [1, 2]]);
const t = { list: [], gone: [] }, d2 = { ...made, recipe: { ...made.recipe, key: "me.e", name: "E" } }, id = (key) => (t.list.find((r) => r.key === key) || {}).id;
R.add(t, good);                                                     // given in the menu the page once had: it goes
assert.deepStrictEqual(R.sync(t, [made, d2]), { in: ["D", "E"], out: [] });
assert.deepStrictEqual([id("me.d"), id("me.e"), t.list.length], [0x164, 0x165, 2]);
t.list.find((r) => r.key === "me.d").off = true;
R.sync(t, [{ ...made, recipe: { ...made.recipe, name: "New" } }, d2]);
assert.deepStrictEqual([t.list.find((r) => r.key === "me.d").name, id("me.d"), t.list.find((r) => r.key === "me.d").off], ["New", 0x164, true]);
R.sync(t, [d2]); assert.deepStrictEqual([id("me.d"), t.list.length], [undefined, 1]);
const more = (n, from = 0) => Array.from({ length: n }, (_, i) => ({ ...made, recipe: { ...made.recipe, key: "me.x" + (from + i), name: "X" + (from + i) } }));
R.sync(t, [d2, ...more(1)]); assert.strictEqual(id("me.x0"), 0x166);      // does not get the number that waits
R.sync(t, [d2, made]); assert.deepStrictEqual([id("me.d"), id("me.e"), t.list.find((r) => r.key === "me.d").off], [0x164, 0x165, true]);
const few = { ...made, recipe: { ...made.recipe, deck: deck(39) } };
assert.match(R.sync(t, [d2, few]).out[0].join(), /D,.*39 cards.*1 of its cards/); assert.strictEqual(id("me.d"), undefined);
R.sync(t, []); assert.deepStrictEqual(t.list, []);
assert.match(R.sync(t, more(30)).out[0][1], /29 recipes/); assert.strictEqual(t.list.length, 29);
// the numbers of another browser: a deck gets the one it has there, one that only this browser has makes room
{
  const made = (...keys) => keys.map((key) => ({ recipe: { ...good, key }, lost: [] })), u = { list: [], gone: [] }; R.sync(u, made("a", "b", "c")); u.list[0].off = true;
  assert.deepStrictEqual(R.numbers(u), { a: 0x163, b: 0x164, c: 0x165 });
  R.adopt(u, { b: 0x163, a: 0x164, z: 0x166 }); R.sync(u, made("a", "b", "c"));
  assert.deepStrictEqual(R.numbers(u), { z: 0x166, a: 0x164, b: 0x163, c: 0x165 });
  assert.deepStrictEqual(u.list.filter((r) => r.off).map((r) => r.key), ["a"]);
}
// the names of the characters on the site
const lists = require("fs").readFileSync(require("path").join(__dirname, "../../duel/release/browser-solo/game_lists.txt"), "utf8").trim().split("\n");
assert(lists.length > 200 && lists.every((l) => /^(character \d+ \S.*|fusion \d{4}|rarity (rare|super-rare|ultra-rare) \d{4}( \d{4})*)$/.test(l)));
console.log("ok");
