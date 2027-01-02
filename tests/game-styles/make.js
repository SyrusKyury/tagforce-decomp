// The list of the game itself, for a game without patches: node make.js writes platform/pc/styles_default.h; module.exports.header is its text.
"use strict";
const fs = require("fs"), path = require("path"), lib = path.join(__dirname, "../../platform/web/ui/lib/"), target = path.join(__dirname, "../../platform/pc/styles_default.h");
globalThis.TFEvents = require(lib + "events.js");
const S = require(lib + "styles.js"), on = { person: (w) => (typeof w === "number" ? w : 0), card: () => 0, event: () => undefined };
S.know([]);
const { bytes } = S.build(new Map(), on), rows = [];
for (let i = 0; i < bytes.length; i += 32) { rows.push("    " + [...bytes.slice(i, i + 32)].join(",")); }
const header = `/* What the player can wear in a game without patches. Made by tests/game-styles/make.js from platform/web/ui/lib/styles.js: change it there. */\nstatic const unsigned char styles_default[] = {\n${rows.join(",\n")}\n};\n`;
if (require.main === module) { fs.writeFileSync(target, header); }
module.exports = { S, on, header, target };
