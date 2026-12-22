#!/usr/bin/env node
/* Test helper of card_writer.js: write_all.js OUTPUT_DIR writes one card for every combination of choices the editor offers. */
"use strict";
const fs = require("fs"), path = require("path"), w = require("./card_writer.js");
const kinds = [{ type: "monster" }];
["normal", "quick-play", "ritual", "equip", "field", "continuous"].forEach((subtype) => kinds.push({ type: "spell", subtype }));
["normal", "counter", "continuous"].forEach((subtype) => kinds.push({ type: "trap", subtype }));
let n = 0;
for (const kind of kinds) {
  for (const t of w.timings(kind)) {
    for (const a of w.actions(t.key, kind)) {
      const pers = w.counts(a.key).length ? w.counts(a.key) : [{ key: undefined }], costs = w.costs(t.key).length ? w.costs(t.key) : [{ key: undefined }];
      for (const per of pers) { for (const cost of costs) { for (const optional of w.canBeOptional(t.key) ? [false, true] : [false]) {
        const recipe = w.normalize(kind, { timing: t.key, action: a.key, per: per.key, cost: cost.key, optional });
        const lua = w.build(recipe), again = w.parse(lua);
        if (JSON.stringify(again) !== JSON.stringify(recipe) || w.parse(lua + " ") !== null) { throw new Error("does not read back: " + lua); }
        const card = Object.assign({ id: "all.c" + String(n).padStart(4, "0"), name: 'Card "' + n + '" \\ é', description: [t.label, per.label, a.label].join("\n") }, kind,
          kind.type === "monster" ? { race: "dragon", attribute: "light", level: 4, atk: 1000 + n % 10 * 100, def: 1000, abilities: ["effect"] } : {});
        const dir = path.join(process.argv[2], card.id.slice(4));
        fs.mkdirSync(dir, { recursive: true });
        fs.writeFileSync(path.join(dir, "card.toml"), w.toToml(card));
        fs.writeFileSync(path.join(dir, "effect-one.lua"), lua);
        n++;
      } } }
    }
  }
}
console.log(n);
