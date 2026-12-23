#!/usr/bin/env node
/* lab_trace.js LAB.wasm CARDS_FILE CARDS SEED DUELS: the duels of random_duel.c in the wasm module, with the same lines. */
"use strict";
const fs = require("fs"), TFLab = require("../../platform/lab/lab.js");
const [wasm, file, cards, first, duels] = [process.argv[2], process.argv[3], ...process.argv.slice(4).map(Number)];
const lab = TFLab.open(fs.readFileSync(wasm), fs.readFileSync(file)), made = JSON.parse(fs.readFileSync(file + ".json"));
let seed = 0;
const pick = (n) => { seed = (Math.imul(seed, 1103515245) + 12345) >>> 0; return (seed >>> 16) % n; };
for (let i = first; i < first + duels; i++) {
  seed = i * 7919 + 17;
  const decks = [0, 1].map(() => {
    const deck = { main: [], extra: [] };
    for (let n = 0; n < 400 && deck.main.length < 40; n++) {
      const slot = pick(cards), id = lab.number(slot), head = made[slot].head;
      if (slot === 0 || !id) continue;                                         // the Token
      if (head[0] === 1 && head[5] & 2) { if (deck.extra.length < 15) deck.extra.push(id); } else deck.main.push(id);
    }
    return deck;
  });
  const r = lab.duel({ decks, seed: i, first: i >> 1 & 1, players: ["robot", i & 1 ? "computer" : "robot"] });
  let trace = 5381;
  r.events.forEach((e) => e.forEach((x) => { trace = (Math.imul(trace, 33) ^ x) >>> 0; }));
  console.log(`${{ over: "OK", endless: "ENDLESS", wrong: "BAD" }[r.result]} duel ${i}: ${r.events.length} events, trace ${trace & 0x7FFFFFFF}${r.result === "wrong" ? ": " + r.why : ""}`);
}
