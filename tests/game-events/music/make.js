// make.js FILE: music.bin as the page makes it, with two pieces; the files of the author are stand-ins here
"use strict";
const fs = require("fs"), path = require("path"), assert = require("assert"), M = require(path.join(__dirname, "../../../platform/web/ui/lib/music.js"));
const wave = (n, f) => Float32Array.from({ length: n }, (_, i) => f(i) / 32767), ramp = (i) => i * 20 % 20000 - 10000;
const songs = { "a.mp3": new Uint8Array([1]), "b.mp3": new Uint8Array([2]), "bad.mp3": new Uint8Array([3]), "same.mp3": new Uint8Array([1]) }, step = (file) => ({ kind: "music", file });
const read = async (b) => { if (b[0] === 3) { throw new Error("no sound"); } return b[0] === 1 ? M.encode(wave(5000, ramp), wave(5000, (i) => -ramp(i))) : M.encode(wave(900, ramp), wave(900, ramp)); };
M.collect(new Map([["x.one", { name: "One", songs, step: [step("a.mp3"), step("b.mp3"), step("a.mp3"), step("bad.mp3")] }], ["x.two", { name: "Two", songs, step: [step("same.mp3"), step("gone.mp3"), { kind: "music", track: 3 }] }]]), read).then((m) => {
  assert.deepStrictEqual([m.number("x.one", "a.mp3"), m.number("x.one", "b.mp3"), m.number("x.two", "same.mp3"), m.number("x.one", "bad.mp3"), m.number("x.two", "gone.mp3")], [0, 1, 0, undefined, undefined]);
  assert.deepStrictEqual(m.out, [["One", "this browser cannot read the music bad.mp3"], ["Two", "the music gone.mp3 is missing"]]);
  assert.strictEqual(m.bytes.length, 48 + 6 * 1032);
  fs.writeFileSync(process.argv[2], m.bytes);
});
