/* make.js FOLDER < JSON { files: { path: text }, slots: { card id: slot } }: cards.bin and packs.bin in FOLDER, made by the code of the game's page from a
   patch. The slots are those the page remembered, and the new ones are added. Prints { slots, in, out }. Only the pictures are invented: Node has no canvas. */
"use strict";
const fs = require("fs"), path = require("path"), ROOT = path.join(__dirname, "../../..");
const P = require(path.join(ROOT, "duel/content/patch-js/card_patch.js")), GC = require(path.join(ROOT, "platform/web/ui/lib/game_cards.js"));
const input = JSON.parse(fs.readFileSync(0, "utf8")), plain = (w, h) => new Uint8ClampedArray(w * h * 4).fill(255);
(async () => {
  const files = Object.entries(input.files).map(([p, text]) => ({ path: p, bytes: new TextEncoder().encode(text) }));
  const patch = P.open(await P.unzip(P.zip(files))), slots = input.slots || {};
  if (patch.refused.length) { throw new Error(JSON.stringify(patch.refused)); }
  GC.giveSlots(slots, patch.catalog.cards.map((c) => c.id));
  const list = patch.catalog.cards.map((card) => ({ slot: slots[card.id], card, picture: plain(78, 78), strip: plain(96, 12), medium: plain(64, 64), small: plain(22, 30) })).sort((a, b) => a.slot - b.slot);
  const shop = GC.shopPacks(patch.packs, list);
  fs.writeFileSync(path.join(process.argv[2], "cards.bin"), GC.build(list));
  fs.writeFileSync(path.join(process.argv[2], "packs.bin"), GC.buildPacks(shop.packs));
  console.log(JSON.stringify({ slots, in: shop.packs.map((p) => p.name), out: shop.out }));
})().catch((e) => { console.error(e.message || e); process.exit(1); });
