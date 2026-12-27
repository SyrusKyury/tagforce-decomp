// make.js FOLDER: made.h with a file of recipes as the page makes it, for game/test_recipes.c
"use strict";
const fs = require("fs"), R = require("../../platform/web/ui/lib/recipes.js");
const deck = (first, own = 0) => ({ main: Array.from({ length: 40 }, (_, i) => (i < own ? 0x8000 + i : first + i % 20)), extra: [first + 21], side: [first + 22, first + 23] });
const s = { list: [], gone: [] }, all = { character: 5, parts: [1, 2, 3], from: [1, 1], to: [8, 31] };
R.add(s, { ...all, name: "June", parts: [1], from: [2, 10], to: [3, 5], deck: deck(4100) });                          // 0x163
R.add(s, { ...all, name: "Always", character: 9, deck: deck(4200), unlocked: true });                                  // 0x164
R.add(s, { ...all, name: "Later", parts: [1, 2], from: [2, 20], to: [4, 10], deck: deck(4300, 2) });                    // 0x165, over the first one
R.add(s, { ...all, name: "Off", character: 7, deck: deck(4100), off: true });                                          // 0x166
R.add(s, { ...all, name: "Lost cards", character: 7, deck: { ...deck(4100), main: deck(4100).main.map(() => 0x8000 + 9) } });     // 0x167: its cards are not there
const mixed = (n) => ({ main: [...Array.from({ length: n }, (_, i) => 4100 + i % 20), 4150, 4150], extra: [], side: [] });           // 4150: a Fusion Monster of the test
R.add(s, { ...all, name: "Mixed", character: 11, deck: mixed(40) });                                                      // 0x168
R.add(s, { ...all, name: "Too few", character: 11, deck: mixed(39) });                                                    // 0x169: 39 without them
R.add(s, { ...all, name: "Pictures", character: 12, deck: { main: [...deck(4100).main.slice(3), 4867, 4867, 4867], extra: [], side: [] } });          // 0x16A: Polymerization, which the disc has as 4837
fs.writeFileSync(process.argv[2] + "/made.h", "static const unsigned char made[] = {" + [...R.build(s.list)].join(",") + "};\n");
