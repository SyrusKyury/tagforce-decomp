/* run.js check < JSON [base64 ...]: why each is no video, or null.
   run.js build FOLDER < JSON { files: { path: base64 }, slots, most }: the patch as the page of the game reads it; writes clips.bin.
   run.js scripts < JSON [choices ...]: the effects as the editor writes them.
   run.js open < JSON { path: base64 }: what the patch reader says. */
"use strict";
const fs = require("fs"), path = require("path"), ROOT = path.join(__dirname, "../../..");
const P = require(path.join(ROOT, "duel/content/patch-js/card_patch.js")), GC = require(path.join(ROOT, "platform/web/ui/lib/game_cards.js"));
const W = require(path.join(ROOT, "duel/content/patch-js/card_writer.js"));
const input = JSON.parse(fs.readFileSync(0, "utf8")), bytes = (b) => new Uint8Array(Buffer.from(b, "base64"));
const list = (files) => Object.entries(files).map(([p, b]) => ({ path: p, bytes: bytes(b) }));
(async () => {
  if (process.argv[2] === "scripts") { console.log(JSON.stringify(input.map((r) => W.build(W.normalize({ type: "monster", abilities: ["effect"] }, r))))); return; }
  if (process.argv[2] === "check") { console.log(JSON.stringify(input.map((b) => P.clipProblem(bytes(b))))); return; }
  const patch = P.open(await P.unzip(P.zip(list(input.files))));
  if (process.argv[2] === "open") {
    const clips = Object.fromEntries(Object.entries(patch.clips).map(([id, c]) => [id, Object.fromEntries(Object.entries(c).map(([n, b]) => [n, b.length]))]));
    console.log(JSON.stringify({ clips, refused: patch.refused, cards: patch.catalog.cards.map((c) => c.id), files: patch.files.map((f) => f.path).sort() }));
    return;
  }
  const slots = input.slots || {};
  GC.giveSlots(slots, patch.catalog.cards.map((c) => c.id));
  const made = GC.buildClips(patch.catalog.cards.map((card) => ({ slot: slots[card.id], card, clips: patch.clips[card.id] })), input.most);
  fs.writeFileSync(path.join(process.argv[3], "clips.bin"), Buffer.concat(made.parts.map((p) => Buffer.from(p))));
  console.log(JSON.stringify({ slots, out: made.out }));
})().catch((e) => { console.error(e); process.exit(1); });
