// make.js FILE: a pictures.bin of two pictures as the page makes it, and its checks.
"use strict";
const fs = require("fs"), path = require("path"), assert = require("assert"), P = require(path.join(__dirname, "../../../platform/web/ui/lib/pictures.js"));
const dots = (r) => { const d = new Uint8ClampedArray(4 * P.W * P.H); for (let i = 0; i < P.W * P.H; i++) { d.set([r, i % P.W & 255, Math.floor(i / P.W) & 255, 255], 4 * i); } return d; };
(async () => {
  const a = new Uint8Array([1]), b = new Uint8Array([2]), step = (file) => ({ kind: "picture", file });
  const made = await P.collect(new Map([["x.a", { name: "A", step: [step("a.png"), step("b.jpg"), step("gone.png")], songs: { "a.png": a, "b.jpg": b } }], ["x.b", { name: "B", step: [step("same.png"), { kind: "picture", to: "none" }], songs: { "same.png": new Uint8Array([1]) } }]]), async (f) => dots(f[0] * 50));
  assert.deepStrictEqual([made.number("x.a", "a.png"), made.number("x.a", "b.jpg"), made.number("x.b", "same.png"), made.number("x.a", "gone.png")], [0, 1, 0, undefined]);
  assert.deepStrictEqual(made.out, [["A", "the picture gone.png is missing"]]);
  fs.writeFileSync(process.argv[2], made.bytes);
})();
