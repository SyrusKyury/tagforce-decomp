// check.js DISC.iso: what the deck builder reads from a disc (made up by make_disc.py), without a browser
"use strict";
const assert = require("assert"), fs = require("fs"), path = require("path"), SITE = path.join(__dirname, "../../duel/release/browser-solo");
const D = require(path.join(SITE, "disc_cards.js")), names = JSON.parse(fs.readFileSync(path.join(SITE, "game_cards.json"), "utf8"));
const bytes = fs.readFileSync(process.argv[2]), file = (b, name = "game.iso") => Object.assign(new Blob([b]), { name });
(async () => {
  const kept = await D.read(file(bytes)), disc = D.open(kept), c = (n) => disc.cards.get(n);
  assert.strictEqual(disc.cards.size, Object.keys(names).length);                 // a Token more, one that is not in the game less
  assert(!disc.cards.has(4100) && c(5454).token);
  assert.deepStrictEqual([c(4007).name, c(4007).head, c(4007).atk, c(4007).def, c(4007).password], ["Blue-Eyes White Dragon", [1, 0, 1, 1, 8, 0, 0, 0], 3000, 2500, 89631139]);
  assert.strictEqual(c(4008).name, "Mystical Elf");                                 // without the reading
  assert.strictEqual(c(4011).atk, -1);
  assert.deepStrictEqual(c(4837).head.slice(0, 1), [2]);
  assert(/^What Mystical|^What /.test(c(4008).description));
  assert.strictEqual(disc.byPassword.get(24094653), 4837);
  assert([...disc.cards.values()].filter((x) => x.frame === "fusion").every((x) => x.head[5] & 2));
  const near = (i, x, y, color) => { const o = (y * i.width + x) * 4; [16, 8, 0].forEach((s, k) => assert(Math.abs(i.rgba[o + k] - (color >> s & 255)) < 9, `${x}, ${y}: ${i.rgba.slice(o, o + 3)}`)); };
  const tone = (n, k) => (n * 7919 * k) & 0x7F7F7F | 0x303030;
  near(disc.thumb(4007), 20, 20, tone(4007, 3)); near(disc.thumb(4007), 2, 2, 0xC8A060); near(disc.thumb(4009), 20, 20, tone(4009, 3));       // 4009: a list of pictures
  near(disc.art(4007), 70, 59, tone(4007, 3)); near(disc.art(4007), 2, 61, tone(4007, 5)); near(disc.art(4007), 77, 77, tone(4007, 5));
  assert.strictEqual(disc.thumb(4000), null); assert.strictEqual(disc.art(9000), null);
  assert.strictEqual(D.open({ version: 0 }), null);
  await assert.rejects(D.read(file(Buffer.alloc(100))), /not the \.iso/);
  await assert.rejects(D.read(file(Buffer.alloc(80000), "a.cso")), /unpack/);
  await assert.rejects(D.read(file(bytes.subarray(0, 60 * 2048))), /cut off/);
  const other = Buffer.from(bytes); other.write("PSX", other.indexOf("PSP_GAME")); await assert.rejects(D.read(file(other)), /another game/);
  console.log("ok");
})().catch((e) => { console.error(e); process.exit(1); });
