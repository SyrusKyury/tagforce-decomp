// make.js FOLDER: files of banlists as the page makes them, for lists.c, after checks of what the page keeps
"use strict";
const fs = require("fs"), path = require("path"), assert = require("assert"), root = path.join(__dirname, "../..");
const B = require(path.join(root, "platform/web/ui/lib/banlists.js")), P = require(path.join(root, "duel/content/patch-js/card_patch.js"));
const bytes = (s) => new TextEncoder().encode(s), open = (toml) => P.open([{ path: "banlists/x/banlist.toml", bytes: bytes(toml) }]);

// the list of the game is the one of the source
const source = fs.readFileSync(path.join(root, "src/liblimitlist/ll_util.c"), "utf8"), pairs = [.../ll_default_limits\[93\] = \{([\s\S]*?)\n\};/.exec(source)[1].matchAll(/\{ (0x[0-9A-F]+), (\d) \}/g)].map((m) => [Number(m[1]), Number(m[2])]);
assert.strictEqual(pairs.length, 93);
assert.deepStrictEqual(B.GAME[1].rows, pairs);

const mine = 'id = "me.mine"\nname = "Mine"\ncover = "me.a"\n[[card]]\nnumber = 4100\nlimit = 0\n[[card]]\nnumber = 4101\nlimit = 1\n[[card]]\nid = "me.a"\nlimit = 1\n[[card]]\nid = "me.gone"\nlimit = 0\n';
const good = open(mine);
assert.deepStrictEqual([good.refused, good.banlists.length, good.files.length], [[], 1, 1]);
for (const [from, to] of [["limit = 0", "limit = 3"], ["4101", "4100"], ["4101", "9000"], ['name = "Mine"', 'name = ""'], ['name = "Mine"', `name = "${"x".repeat(32)}"`], ['cover = "me.a"', "cover = 1"], ['cover = "me.a"', 'replaces = "third"'], ['cover = "me.a"', "x = 1"], ["number = 4100\n", ""]]) {
  const bad = open(mine.replace(from, to));
  assert.deepStrictEqual([bad.banlists.length, bad.refused.length], [0, 1], to);
}
const of = (toml) => B.ofPatch(open(toml).banlists[0], { "me.a": 2 }), one = of(mine);
assert.deepStrictEqual(one, { list: { id: "me.mine", key: B.keyOf("me.mine"), name: "Mine", rows: [[4100, 0], [4101, 1], [0x8002, 1]], cover: "me.a" }, lost: ["me.gone"] });
const first = of('id = "me.start"\nname = "My start"\nreplaces = "first"\n[[card]]\nnumber = 4110\nlimit = 2\n').list, second = of('id = "me.second"\nname = "My second"\nreplaces = "second"\n[[card]]\nnumber = 4111\nlimit = 0\n').list;
assert.deepStrictEqual([first.id, first.key, second.id, second.key], ["game:1", 1, "game:2", 2]);
assert.deepStrictEqual(B.all([one.list]).map((l) => l.name), ["Default Settings", "Second list of the game", "Mine"]);
assert.deepStrictEqual(B.all([one.list, second, first]).map((l) => l.name), ["My start", "My second", "Mine"]);
assert.strictEqual(B.build(B.all([]), "").length, 0);                    // nothing of the player: no file
assert.strictEqual(B.build(B.all([]), "me.gone").length, 0);
assert.strictEqual(B.counts(one.list.rows), "1 Forbidden, 2 Limited");
const files = { game: B.build(B.all([]), "game:2"), mine: B.build(B.all([one.list]), ""), chosen: B.build(B.all([one.list]), "me.mine"), changed: B.build(B.all([one.list, first, second]), "") };
const later = { ...one.list, rows: [[4102, 2]] };
files.later = B.build(B.all([later]), "me.mine");
for (const [name, data] of Object.entries(files)) fs.writeFileSync(path.join(process.argv[2], name + ".bin"), data);
fs.writeFileSync(path.join(process.argv[2], "key.h"), `#define MINE ${B.keyOf("me.mine")}u\n`);
console.log("ok");
