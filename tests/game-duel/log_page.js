#!/usr/bin/env node
/* The page's side of the duel log (platform/web/ui/features/26-duel-log.js) with an invented game that writes a text. */
"use strict";
const fs = require("fs"), path = require("path"), assert = require("assert"), vm = require("vm");
const source = fs.readFileSync(path.join(__dirname, "../../platform/web/ui/features/26-duel-log.js"), "utf8");

const store = new Map(), saved = [], logged = [], heap = new Uint8Array(new SharedArrayBuffer(4096)), leaving = [];
let room = Infinity, state = 0, size = 0, clock = 1e12;
const write = (text) => { const b = new TextEncoder().encode(text); heap.set(b, 100); size = b.length; };
function open() {                                                               // the page is opened, with what the browser has kept
  const features = [], TF = { runtimeUp: true, add: (f) => features.push(f), emit() {}, log: (t, c) => logged.push([t, c]), download: (name, blob) => saved.push([name, blob.text]),
    get: (k, d) => (store.has(k) ? store.get(k) : d), set(k, v) { if (v.length > room) throw new Error("full"); store.set(k, v); } };
  const Module = { HEAPU8: heap, _web_duel_log: () => 100, _web_duel_log_size: () => size, _web_duel_log_state: () => state };
  const world = { TF, Module, TextDecoder, Blob: function (parts) { this.text = parts.join(""); }, setInterval() {}, addEventListener: (kind, f) => leaving.push(f), Date: class extends Date { constructor(...a) { super(...(a.length ? a : [clock])); } static now() { return clock; } } };
  world.window = world;
  vm.runInNewContext(source, world);
  return { TF, one: features.find((f) => f.id === "duel-log"), many: features.find((f) => f.id === "duel-logs") };
}
const next = (page) => { clock += 60000; page.TF.duelLog.look(); };

let page = open();
page.one.run();
assert.deepStrictEqual([saved.length, logged.pop()[1]], [0, "err"], "nothing to save before a duel");
state = 2; write("first"); next(page);
assert(!page.one.quick);
page.one.run();
assert(saved.pop()[1].includes("(not finished)\nfirst"), "it can be saved in the middle of a duel");
write("first duel è finito"); state = 3; next(page);
assert(page.one.quick, "a button in the bar when the duel is over");
page.one.run();
const [name, text] = saved.pop();
assert(/^tagforce-duel-\d{4}-\d\d-\d\d-\d{4}\.txt$/.test(name), name);
assert(text.endsWith("first duel è finito") && !text.includes("not finished"), text);
state = 4; write("second"); next(page);
assert(!page.one.quick, "the button goes when the next duel begins");
state = 6; write("third"); next(page);                                          // the second one was left
assert.strictEqual(JSON.stringify(page.TF.duelLog.all().map((d) => [d.text, d.over])), JSON.stringify([["first duel è finito", true], ["second", false], ["third", false]]));
leaving.forEach((f) => f());
state = 0; size = 0;
page = open();
assert.strictEqual(page.TF.duelLog.all().length, 3, "they are there when the page is opened again");
for (let i = 1; i <= 12; i++) { state = i * 2 + 1; write("duel " + i); next(page); }
page.many.run();
assert.deepStrictEqual(saved.pop()[1].match(/duel \d+/g), Array.from({ length: 10 }, (_, i) => "duel " + (i + 3)), "the last ten");
room = 200; state = 27; write("x".repeat(120)); next(page);
assert.strictEqual(page.TF.duelLog.all().length, 1, "without room the oldest ones go");
room = 10; state = 29; write("last"); next(page);
page.one.run();
assert(saved.pop()[1].endsWith("last"), "and the last one can be saved although the browser keeps nothing");
store.set("duel-logs", "{broken");
assert.strictEqual(open().TF.duelLog.all().length, 0);
console.log("passed");
