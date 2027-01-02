// make.js FOLDER: made.h with a file of characters as the page makes it, for game/test_characters.c
"use strict";
const fs = require("fs"), path = require("path");
globalThis.document = { createElement: () => ({ getContext: () => ({}) }) };
globalThis.TFEvents = require("../../platform/web/ui/lib/events.js");
globalThis.TFStyles = require("../../platform/web/ui/lib/styles.js");
globalThis.TFLooks = require("../../platform/web/ui/lib/looks.js");
globalThis.TFCharacters = require("../../platform/web/ui/lib/characters.js");
const source = fs.readFileSync(path.join(__dirname, "../../platform/web/ui/lib/game_cards.js"), "utf8"), gim = new Function(source.slice(source.indexOf("  function gim("), source.indexOf("  /* 78x78 picture")) + "return gim;")();
const pixels = new Uint8ClampedArray(64 * 128 * 4).map((_, i) => i % 251);
const large = new Uint8ClampedArray(256 * 256 * 4).map((_, i) => i % 241);
const kai = { id: "me.kai", name: "Kai", page: 3, rank: "blue", like: 50, parts: [1, 2], from: "06-01", to: "09-10", talk: ["Anywhere"], challenge: ["Duel?"], accept: ["Go"], beaten: ["Argh"], first: ["I am Kai"], partner: ["Partners?"], joined: ["We are"], place: [{ from: "18:00" }, { from: "08:00", days: "week", room: 9, x: 12, z: 7, dir: 3, walk: 2, say: ["In class", "Hi {player}"] }, { from: "12:00", days: "all", room: 5, x: 4, z: 30, dir: 7 }] };
const out = TFCharacters.build([{ number: 47, character: kai, pixels }, { number: 135, character: { id: "me.teo", name: "Teo", page: 3, rank: "other", like: 41, open: false }, pixels: null },
  { number: 49, character: { id: "me.ami", name: "Ami", page: 1, rank: "red", like: 50, profile: "Who she is", sandwiches: { 10: "loves", 21: "hates", 50: "favourite" }, talk: ["Box"], loves: ["Steak!"], gift: ["No"],
      line: [{ say: "Stranger", friendship: [1, 3] }, { say: "Friend", friendship: [4, 9] }, { say: "Eat", friendship: [4, 9], room: 9 }, { say: "Room", room: 9 }, { say: "Late", friendship: [4, 9], from: "07-01", to: "07-31" }, { say: "Two", parts: [2] }, { say: "Rematch", moment: "beaten" }, { say: "Zero", after: "me.first", result: "won" }, { say: "Nobody", after: "me.gone" }, { say: "Yellow", worn: "game.ra-yellow" }],
      place: [{ from: "08:00", room: 9, x: 1, z: 1, dir: 0 }, { from: "12:00", room: 5, x: 1, z: 1, dir: 0 }, { from: "18:00", room: 5, x: 1, z: 1, dir: 0, say: ["Line"] }] }, pixels: null, large },
  { number: 48, character: { id: "me.zed", name: "Zed", page: 3, rank: "red", like: 51 }, pixels: null },
  // number 11 of the game with another name, picture, text, places and words; and number 51, of whom only a phrase changes
  { number: 11, character: { id: "me.eleven", changes: true, like: 11, like_name: "Eleven", name: "Leven", profile: "New", to: "10-31", talk: ["{sad} Mine"], beaten: ["Lost"], challenge: ["Yes"], place: [{ from: "08:00", room: 6, x: 3, z: 4, dir: 2, walk: 1 }, { from: "20:00" }] }, pixels, large },
  { number: 51, character: { id: "me.x", changes: true, like: 51, like_name: "Same", name: "Same", talk: ["Hm"] }, pixels: null }], gim, (id) => (id === "me.first" ? 0 : undefined));
if (require.main === module) { fs.writeFileSync(process.argv[2] + "/made.h", "static const unsigned char made[] = {" + [...out].join(",") + "};\n"); }
module.exports = { out, kai, pixels, large };
