// What the page says and keeps about recipes
"use strict";
const assert = require("assert"), R = require("../../platform/web/ui/lib/recipes.js");
const deck = (n, extra = 0) => ({ main: Array(n).fill(4100), extra: Array(extra).fill(4101), side: [] }), good = { name: "A", character: 5, parts: [1], from: [2, 1], to: [2, 30], deck: deck(40) };
assert.strictEqual(R.refusal(good), "");
for (const [change, why] of [[{ name: " " }, /name/], [{ character: 1 }, /character/], [{ parts: [] }, /part/], [{ parts: [4] }, /part/], [{ from: [2, 31] }, /exist/], [{ to: [9, 1] }, /exist/], [{ to: [1, 31] }, /before/],
  [{ deck: deck(39) }, /39 cards/], [{ deck: deck(81) }, /81 cards/], [{ deck: deck(40, 16) }, /extra/]]) assert.match(R.refusal({ ...good, ...change }), why);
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
console.log("ok");
