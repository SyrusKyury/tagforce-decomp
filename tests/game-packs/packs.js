/* packs.js OUT < JSON: { files: { path: text }, slots: { card id: slot } }. Reads the patch as the page does, writes packs.bin to OUT and prints
   what the page would say. packs.js problems < JSON list of pack tables: how many of them are wrong, one line each (for the comparison with Python). */
"use strict";
const fs = require("fs"), path = require("path"), ROOT = path.join(__dirname, "../..");
const P = require(path.join(ROOT, "duel/content/patch-js/card_patch.js")), GC = require(path.join(ROOT, "platform/web/ui/lib/game_cards.js"));
const input = JSON.parse(fs.readFileSync(0, "utf8"));
(async () => {
  if (process.argv[2] === "problems") { console.log(JSON.stringify(input.map((p) => P.packProblems(p)))); return; }
  const files = Object.entries(input.files).map(([p, text]) => ({ path: p, bytes: new TextEncoder().encode(text) }));
  let patch = P.open(await P.unzip(P.zip(files)));
  patch = P.open(patch.files);                            // as the editor keeps it and the page opens it again
  const cards = patch.catalog.cards.filter((c) => c.id in input.slots).map((card) => ({ slot: input.slots[card.id], card }));
  const shop = GC.shopPacks([...patch.packs, ...(input.more || [])], cards);
  fs.writeFileSync(process.argv[2], GC.buildPacks(shop.packs));
  console.log(JSON.stringify({ in: shop.packs.map((p) => p.name), out: shop.out, notes: shop.notes, refused: patch.refused, odds: shop.packs.map((p) => p.odds) }));
})().catch((e) => { console.error(e.message || e); process.exit(1); });
