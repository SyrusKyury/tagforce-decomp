// make.js FILE: a looks.bin as the page makes it; what a patch may have of it.
"use strict";
const fs = require("fs"), path = require("path"), assert = require("assert"), root = path.join(__dirname, "../../.."), L = require(path.join(root, "platform/web/ui/lib/looks.js"));
globalThis.document = { createElement: () => ({ getContext: () => ({}) }) };
globalThis.TFCompile = require(path.join(root, "duel/content/compile-js/compile_catalog.js"));
const P = require(path.join(root, "duel/content/patch-js/card_patch.js"));
const dots = (n, r) => { const d = new Uint8ClampedArray(4 * n); for (let i = 0; i < n; i++) { d.set([r, i & 255, i >> 8 & 255, 255], 4 * i); } return d; };
fs.writeFileSync(process.argv[2], L.pack([{ kind: 0, number: 47, face: 0, dots: dots(357 * 336, 1) }, { kind: 1, number: 47, face: 3, dots: dots(256 * 256, 2) }, { kind: 2, number: 60, face: 0, dots: dots(357 * 336, 3), still: true }]));
assert.strictEqual(L.pack([]).length, 0);
// the numbers of outfits
const S = require(path.join(root, "platform/web/ui/lib/styles.js")), n = { "a.x": 61 };
assert.deepStrictEqual(S.giveNumbers(n, ["a.y", "a.x", "a.z"]), []); assert.deepStrictEqual(n, { "a.x": 61, "a.y": 60, "a.z": 62 });
assert.deepStrictEqual(S.giveNumbers(n, Array.from({ length: 101 }, (_, i) => "b.s" + i)), ["b.s100"]);
assert.ok(S.GAME.every((s) => s.number < 60));
// a patch
const zlib = require("zlib"), chunk = (name, data) => { const b = Buffer.concat([Buffer.from(name, "latin1"), data]), n = Buffer.alloc(4), c = Buffer.alloc(4); n.writeUInt32BE(data.length); c.writeUInt32BE(zlib.crc32(b)); return Buffer.concat([n, b, c]); };
const png = new Uint8Array(Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk("IHDR", Buffer.from([0, 0, 0, 64, 0, 0, 0, 64, 8, 6, 0, 0, 0])), chunk("IDAT", zlib.deflateSync(Buffer.alloc(64 * 257))), chunk("IEND", Buffer.alloc(0))])), toml = (t) => new TextEncoder().encode(t);
const one = (files) => P.open(files.map(([p, b]) => ({ path: p, bytes: typeof b === "string" ? toml(b) : b })));
const kai = ["characters/kai/character.toml", 'id = "custom.kai"\nname = "Kai"\npage = 1\nrank = "red"\nlike = 50\n'], got = one([kai, ["characters/kai/map.png", png], ["characters/kai/figure-angry.png", png], ["characters/kai/figure-bored.png", png]]);
assert.deepStrictEqual([Object.keys(got.looks["custom.kai"].faces), Boolean(got.looks["custom.kai"].sheet), got.characters.length, got.files.length], [["3"], true, 1, 4], JSON.stringify(got.refused));
assert.match(got.refused[0][1], /figure-bored.png does not: no expression/);
const style = (t, more = []) => one([["styles/cape/style.toml", t], ...more]), cape = 'id = "custom.cape"\nname = "Cape"\nopen = true\n';
assert.deepStrictEqual(Object.keys(style(cape, [["styles/cape/outfit.png", png]]).outfits), ["custom.cape"]);
assert.match(style(cape).refused[0][1], /outfit.png is missing/); assert.match(style('id = "custom.cape"\n', [["styles/cape/outfit.png", png]]).refused[0][1], /name: required/);
