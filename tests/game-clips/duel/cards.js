/* cards.js FILE: the cards of scenes_test.c, made by the page's own code. */
"use strict";
const fs = require("fs"), path = require("path"), ROOT = path.join(__dirname, "../../..");
const P = require(path.join(ROOT, "duel/content/patch-js/card_patch.js")), W = require(path.join(ROOT, "duel/content/patch-js/card_writer.js")), GC = require(path.join(ROOT, "platform/web/ui/lib/game_cards.js"));
const MONSTER = 'type = "monster"\nrace = "beast"\nattribute = "wind"\nlevel = 4\natk = 1700\ndef = 1000\nabilities = ["effect"]\n', FUSION = MONSTER.replace("effect", "fusion"), SPELL = 'type = "spell"\n';
const draw = (timing) => ({ timing, action: "draw", n: 1 });
// each: the card, its effects, its ways
const CARDS = [[MONSTER, [{ timing: "always", action: "direct_attack" }, draw("ignition"), draw("normal_summon")]], [MONSTER, []], [SPELL, [draw("activate")]], ['type = "trap"\n', [{ timing: "on_attack", action: "negate_attack" }]],
  [FUSION, [], [{ summon: "fusion", materials: [{}, {}] }]], [SPELL, [{ timing: "activate", action: "fusion" }]], [MONSTER, [{ timing: "normal_summon", action: "revive" }]], [MONSTER, [draw("flipped")]]];
const text = (s) => new TextEncoder().encode(s), files = [];
CARDS.forEach(([toml, effects, ways = []], i) => {
  const card = { type: /type = "(\w+)"/.exec(toml)[1], subtype: "normal", abilities: toml.includes("fusion") ? ["fusion"] : ["effect"] };
  files.push({ path: `c${i}/card.toml`, bytes: text(`id = "me.c${i}"\nname = "Card ${i}"\n${toml}`) });
  effects.forEach((e, k) => files.push({ path: `c${i}/effect-${"abc"[k]}.lua`, bytes: text(W.build(W.normalize(card, e))) }));
  ways.forEach((w, k) => files.push({ path: `c${i}/summon-${"abc"[k]}.lua`, bytes: text(W.build(W.normalizeSummon(w))) }));
});
const patch = P.open(files), plain = (w, h) => new Uint8ClampedArray(w * h * 4).fill(255);
const list = patch.catalog.cards.map((card, slot) => ({ slot, card, picture: plain(78, 78), strip: plain(96, 12), medium: plain(64, 64), small: plain(22, 30) }));
const why = [...patch.refused, ...list.flatMap((c) => [GC.refusal(c.card, new Set()), ...GC.effects(c.card).problems, ...GC.summoning(c.card, new Set()).problems])].filter(Boolean);
if (why.length || list.some((c, i) => c.card.id !== "me.c" + i)) { throw new Error(JSON.stringify(why)); }
fs.writeFileSync(process.argv[2], GC.build(list));
