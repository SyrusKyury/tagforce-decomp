// Cards of the player in the real game: turns card patches (duel/content/patch-js) into the one file platform/pc/cards.c reads, and
// keeps the installed patches in the browser (OPFS, folder tagforce-cards). pre.js hands the file to the game when it starts.
//
// The file (little endian; every offset is from its start, pictures at multiples of 16):
//   "TFGC", version 11, number of cards, offset of the small pictures
//   per card, 120 bytes: slot, level, race, attribute (bytes, the game's codes), ATK and DEF / 10 (u16, 0x1FF = "?"), then the
//   offsets of the name and the text (UTF-16, ended by 0), of the illustration (GIM) and of the medium picture, and four effects (two words
//   each, see "effects" below; 0 = none). An effect can name the card of the game whose effect it uses (patch file original-effect.txt)
//   at 56: kind of card (0 main deck, 1 Fusion, 2 Ritual, 3 Spell, 4 Trap), icon of a Spell or Trap (the game's), limits (1 no Normal Summon,
//   2 only after a proper Summon), own way (0 none, 1 from the hand, 2 from the extra deck), what happens to its materials (1 Graveyard,
//   2 banished, 3 deck), number of materials, condition of the own way (0 none, 1 no own monster,
//   2 only the opponent has monsters), rarity; then 5 materials of 8 bytes: places (1 hand, 2 field, 4 Graveyard), attribute,
//   race, lowest and highest level, number of an archetype, then one card (u16): slot + 1, or the number of a card of the game (each 0 = any)
//   at 104: the archetypes of the card (u32, bit number - 1). Only those that a material or an effect asks for have a number, 1 to 32
//   at 108: the archetype each of the four effects is about (its number, 0 = any)
//   at 112: the families of the game it belongs to (u32, bits in the order of TFWriter.FAMILIES), also those nothing asks for
//   at 116: its rules (u32, bits in the order of TFWriter.RULES)
//   after the cards, 32 offsets: for each number of an archetype its name (ASCII, ended by 0) when it is one of the game's own cards, or 0
//   the pictures have the formats of the game's own files (docs/formats.md):
//   - illustration: GIM, 128x64 DXT1. It holds the 78x78 picture and the 96x12 name strip in the pieces of src/BOOT/cardlist.c
//   - medium picture: the whole card, 64x64 DXT1 without a header
//   - small pictures: one GIM, 512x256 RGB565, tiles of 22x30 in rows of 23, tile number = slot
//
// The slot of a card is remembered by its id for ever, also after its patch is removed: a save knows the card by it.
'use strict';
if (typeof module !== 'undefined' && module.exports) {
  if (!globalThis.TFWriter) require('../../../../duel/content/patch-js/card_writer.js');
  if (!globalThis.TFCompile) require('../../../../duel/content/compile-js/compile_catalog.js');
}
const GC = (() => {
  const VERSION = 11, RECORD = 120, ARCHETYPES = 32, EFFECTS = 4, SLOTS = 120, NAME_MAX = 40, TEXT_MAX = 500, TILE_W = 22, TILE_H = 30, TILES = 23;

  // ---- which cards can enter, and why not. monsters: the ids that a material can name
  function refusal(c, monsters = new Set()) {
    if (c.head[0] !== 1) return effects(c).words.length || effects(c).rules ? null : 'its effect cannot run in the game' + (effects(c).problems.length ? ': ' + effects(c).problems[0] : '');
    const way = summoning(c, monsters);
    if (c.head[5] & 2 && !way.materials.length) return 'a Fusion Monster needs its materials' + (way.problems.length ? ': ' + way.problems[0] : '');
    if (!(c.head[5] & 6) && c.head[6] & 2 && !way.way) return 'it could never be Summoned' + (way.problems.length ? ': ' + way.problems[0] : ', it has no way of its own');
    return null;
  }

  // ---- how a monster is Summoned (docs/duel-engine/CARD-AUTHORING.md)
  const PLACE = { hand: 1, monster: 2, graveyard: 4 }, CONSUME = { send_to_graveyard: 1, banish: 2, shuffle_into_deck: 3 };
  const WAY_WHEN = { no_own_monsters: 1, only_opponent_monsters: 2 };
  /* { way, consume, when, materials: [at most 5, count is always 1], problems } */
  function summoning(c, monsters = new Set()) {
    const out = { way: 0, consume: 1, when: 0, materials: [], problems: [] }, decoder = new TextDecoder(), fusion = Boolean(c.head[5] & 2);
    for (const [name, bytes] of c.scripts) {
      if (!name.startsWith('summon-')) continue;
      const r = TFWriter.parse(decoder.decode(bytes)), bad = (why) => out.problems.push(`${name}: ${why}`);
      if (!r || !r.summon) { bad('a script written by hand does not work in the game yet'); continue; }
      const lost = (r.materials || []).find((m) => m.named && !monsters.has(m.named));
      if (lost) { bad(`the material ${lost.named} is not among the installed cards`); continue; }
      if (r.summon === 'special' && r.consume === 'send_to_graveyard' && r.materials.some((m) => m.zone === 'graveyard' || !m.zone)) {
        bad('materials of the Graveyard cannot be sent to the Graveyard'); continue;
      }
      if (r.materials) out.materials = r.materials.flatMap((m) => Array(m.count || 1).fill(m));
      if (r.summon !== 'fusion') { out.way = r.summon === 'contact' ? 2 : 1; out.consume = CONSUME[r.consume] || 1; out.when = WAY_WHEN[r.when] || 0; }
    }
    if (fusion && !out.materials.length) out.way = 0;
    return out;
  }
  const ICON = [0, 4, 3, 2, 5, 6, 1];                    // subtype of the catalog -> icon of the game
  function putSummoning(out, o, c, slots, archetypes) {
    const s = summoning(c, new Set(slots.keys())), kind = c.head[0] !== 1 ? c.head[0] + 1 : c.head[5] & 2 ? 1 : c.head[5] & 4 ? 2 : 0, races = TFCompile.tables.RACE, attributes = TFCompile.tables.ATTRIBUTE;
    const code = (names, name) => (name ? Number(Object.keys(names).find((k) => names[k] === name)) : 0);
    out.set([kind, c.head[0] === 1 ? 0 : ICON[c.head[1]], c.head[0] === 1 ? c.head[6] : 0, s.way, s.consume, s.materials.length, s.when], o + 56);
    const one = (m) => (m.named ? slots.get(m.named) + 1 : m.original || 0);
    s.materials.forEach((m, i) => out.set([PLACE[m.zone] || 0, code(attributes, m.attribute), code(races, m.race), m.level_min || 0, 0, archetypes.indexOf(m.archetype) + 1, one(m) & 255, one(m) >> 8], o + 64 + 8 * i));
  }

  // ---- effects: only the ones made from the editor's choices, and only those the game can run (include/host_effects.h).
  // First word: when (4 bits), what (6), counted by (3), may refuse (1), usable in both players' turns (1), 1 bit 0, amount (16); or 6 and the number of a card of the game (16).
  // Second word: the cost, what (16) and how much (16)
  const WHEN = { normal_summon: 1, summon: 2, destroyed_battle: 3, ignition: 4, quick: 4, always: 5, attacks: 7, to_graveyard: 8, standby: 9, flipped: 10,
    activate: 11, ritual: 11, on_attack: 12, on_summon: 13, on_activation: 14, equipped: 15 }, BORROWED = 6;
  const ACTION = { damage: 1, gain_lp: 2, draw: 3, destroy_all: 4, atk: 5, def: 6, destroy_monster: 7, banish_monster: 8, bounce: 9, boost_atk: 10, boost_def: 11,
    destroy_spell_trap: 12, revive: 13, search: 14, all_atk: 15, all_def: 16, destroy_attacker: 24, destroy_summoned: 25, negate: 26, fusion: 27, ritual: 28 };
  const PER = { own_graveyard: 1, own_hand: 2, their_field: 3 }, COST = { life: 1, discard: 2, tribute: 3 };
  // the moments the game cannot tell apart: a card has one effect for each
  const SAME = [['normal_summon', 'summon'], ['summon', 'flipped'], ['destroyed_battle', 'to_graveyard'], ['activate', 'ritual', 'on_attack', 'on_summon', 'on_activation'], ['ignition', 'quick']];
  /* { words: [[effect, cost], at most 4], groups: [archetype of each, or ''], rules: bits, problems: [text] } of a decoded card; like: the card of the game whose effect it uses, or 0 */
  function effects(c, like = 0) {
    const words = like >= 4000 && like <= 6957 ? [[(BORROWED | like << 16) >>> 0, 0]] : [], groups = words.map(() => ''), problems = [], moments = [], decoder = new TextDecoder();
    let rules = 0;
    for (const [name, bytes] of c.scripts) {
      if (!name.startsWith('effect-')) continue;
      const r = TFWriter.parse(decoder.decode(bytes)), bad = (why) => problems.push(`${name}: ${why}`);
      if (!r) { bad('a script written by hand does not work in the game yet'); continue; }
      if (TFWriter.rulesOf(r).length) { rules |= TFWriter.RULES.reduce((bits, x, i) => bits | (TFWriter.rulesOf(r).includes(x.key) ? 1 << i : 0), 0); continue; }
      if (!WHEN[r.timing] || !ACTION[r.action] || (r.cost && !COST[r.cost])) { bad('this effect does not work in the game yet'); continue; }
      const clash = (t) => t === r.timing || SAME.some((group) => group.includes(t) && group.includes(r.timing));
      if (r.timing !== 'always' && r.timing !== 'equipped' && moments.some(clash)) { bad('the game takes only one effect for the same moment'); continue; }
      if (words.length === EFFECTS) { bad(`the game takes at most ${EFFECTS} effects, a borrowed one included`); continue; }
      moments.push(r.timing);
      groups.push(r.archetype || '');
      words.push([(WHEN[r.timing] | ACTION[r.action] << 4 | (PER[r.per] || 0) << 10 | (r.optional ? 1 : 0) << 13 | (r.timing === 'quick' ? 1 : 0) << 14 | (r.n || 1) << 16) >>> 0,
        r.cost ? (COST[r.cost] | (r.costN || 0) << 16) >>> 0 : 0]);
    }
    return { words, groups, rules, problems };
  }

  // ---- pictures: RGBA in, the game's formats out
  function dxt1(rgba, w, h) {
    const out = new Uint8Array(w * h / 2), v = new DataView(out.buffer), px = new Int32Array(64);
    const pack = (i) => (px[i * 4] >> 3) << 11 | (px[i * 4 + 1] >> 2) << 5 | px[i * 4 + 2] >> 3;
    const wide = (c) => [(c >> 11) * 255 / 31, (c >> 5 & 63) * 255 / 63, (c & 31) * 255 / 31];
    for (let by = 0, at = 0; by < h; by += 4) for (let bx = 0; bx < w; bx += 4, at += 8) {
      const solid = [];
      for (let i = 0; i < 16; i++) {
        const o = ((by + (i >> 2)) * w + bx + (i & 3)) * 4;
        for (let k = 0; k < 4; k++) px[i * 4 + k] = rgba[o + k];
        if (px[i * 4 + 3] >= 128) solid.push(i);
      }
      // the ends are the two colors that are farthest apart
      let a = solid[0] || 0, b = a, far = -1;
      for (const i of solid) for (const j of solid) {
        const d = (px[i * 4] - px[j * 4]) ** 2 + (px[i * 4 + 1] - px[j * 4 + 1]) ** 2 + (px[i * 4 + 2] - px[j * 4 + 2]) ** 2;
        if (j > i && d > far) { far = d; a = i; b = j; }
      }
      let c0 = solid.length ? pack(a) : 0, c1 = solid.length ? pack(b) : 0;
      const holes = solid.length < 16;                   // the first color not above the second: 3 colors and transparent
      if (holes ? c0 > c1 : c0 < c1) [c0, c1] = [c1, c0];
      const p = wide(c0), q = wide(c1), mix = (s, t) => p.map((x, k) => (x * s + q[k] * t) / (s + t));
      const colors = c0 > c1 ? [p, q, mix(2, 1), mix(1, 2)] : [p, q, mix(1, 1)];
      let bits = 0;
      for (let i = 0; i < 16; i++) {
        let best = 3;
        if (px[i * 4 + 3] >= 128) {
          let low = Infinity;
          colors.forEach((c, k) => {
            const d = (px[i * 4] - c[0]) ** 2 + (px[i * 4 + 1] - c[1]) ** 2 + (px[i * 4 + 2] - c[2]) ** 2;
            if (d < low) { low = d; best = k; }
          });
        }
        bits |= best << 2 * i;
      }
      v.setUint32(at, bits >>> 0, true);                 // the PSP has the indices first
      v.setUint16(at + 4, c0, true);
      v.setUint16(at + 6, c1, true);
    }
    return out;
  }

  function rgb565(rgba, w, h) {                          // red in the low bits, unlike DXT1
    const out = new Uint8Array(w * h * 2);
    for (let i = 0; i < w * h; i++) {
      const c = rgba[i * 4] >> 3 | (rgba[i * 4 + 1] >> 2) << 5 | (rgba[i * 4 + 2] >> 3) << 11;
      out[i * 2] = c; out[i * 2 + 1] = c >> 8;
    }
    return out;
  }

  /* One image: magic, root, picture and image blocks, pixels at 0x80. */
  function gim(format, bpp, w, h, pixels) {
    const out = new Uint8Array(0x80 + pixels.length), v = new DataView(out.buffer);
    out.set(new TextEncoder().encode('MIG.00.1PSP'));
    const block = (at, id, size, child) => { v.setUint16(at, id, true); v.setUint32(at + 4, size, true); v.setUint32(at + 8, child, true); v.setUint32(at + 12, 0x10, true); };
    block(0x10, 2, out.length - 0x10, 0x10);
    block(0x20, 3, out.length - 0x20, 0x10);
    block(0x30, 4, out.length - 0x30, out.length - 0x30);
    [[0, 0x30], [4, format], [6, 0], [8, w], [10, h], [12, bpp], [14, 16], [16, 1], [18, 2], [0x2A, 1], [0x2C, 1], [0x2E, 1]]
      .forEach(([at, n]) => v.setUint16(0x40 + at, n, true));
    v.setUint32(0x58, 0x30, true);                       // where the offset of the only frame is
    v.setUint32(0x5C, 0x40, true);
    v.setUint32(0x60, pixels.length + 0x40, true);
    v.setUint32(0x70, 0x40, true);                       // that offset
    out.set(pixels, 0x80);
    return out;
  }

  /* 78x78 picture and 96x12 name strip -> the 128x64 texture. [source, sx, sy, w, h, x, y], from cardlist_v_pict and cardlist_v_pict2. */
  const PIECES = [[0, 0, 0, 78, 60, 0, 0], [0, 0, 60, 48, 18, 80, 0], [0, 48, 60, 30, 18, 80, 20],
    [1, 0, 0, 48, 12, 80, 40], [1, 48, 0, 48, 8, 80, 52], [1, 48, 8, 48, 4, 0, 60]];
  function cutUp(picture, strip) {
    const out = new Uint8ClampedArray(128 * 64 * 4), from = [[picture, 78], [strip, 96]];
    for (const [k, sx, sy, w, h, x, y] of PIECES) {
      const [src, sw] = from[k];
      for (let r = 0; r < h; r++) out.set(src.subarray(((sy + r) * sw + sx) * 4, ((sy + r) * sw + sx + w) * 4), ((y + r) * 128 + x) * 4);
    }
    return out;
  }

  // ---- the file. cards: [{ slot, card (decoded, card_patch.js), picture 78x78, strip 96x12, medium 64x64, small 22x30 }], RGBA
  function build(cards) {
    if (!cards.length) return new Uint8Array(0);
    const parts = [], records = [];
    const start = 16 + RECORD * cards.length + 4 * ARCHETYPES;
    let at = start;
    const add = (bytes, align) => { const pad = -at & (align - 1); if (pad) parts.push(new Uint8Array(pad)); at += pad; const o = at; parts.push(bytes); at += bytes.length; return o; };
    const text = (s, max) => {
      const chars = Array.from(s.replace(/\r\n?/g, '\n').replace(/[\u0000-\u0009\u000b-\u001f]/g, ' ')).slice(0, max).join('');
      const b = new Uint8Array(chars.length * 2 + 2), v = new DataView(b.buffer);
      for (let i = 0; i < chars.length; i++) v.setUint16(i * 2, chars.charCodeAt(i), true);
      return b;
    };
    const atlas = new Uint8ClampedArray(512 * 256 * 4);
    for (const c of cards) for (let y = 0; y < TILE_H; y++) {
      atlas.set(c.small.subarray(y * TILE_W * 4, (y + 1) * TILE_W * 4), (((c.slot / TILES | 0) * TILE_H + y) * 512 + c.slot % TILES * TILE_W) * 4);
    }
    const slots = new Map(cards.map((c) => [c.card.id, c.slot])), ids = new Set(slots.keys());
    const archetypes = [...new Set(cards.flatMap((c) => [...summoning(c.card, ids).materials.map((m) => m.archetype), ...effects(c.card, c.like).groups]))].filter(Boolean).sort();
    if (archetypes.length > ARCHETYPES) throw new Error(`the materials and effects of all installed cards ask for ${archetypes.length} archetypes, the game takes ${ARCHETYPES}`);
    const names = archetypes.map((a) => (TFWriter.ARCHETYPES.includes(a) ? add(new TextEncoder().encode(a + '\0'), 1) : 0));
    const atlasAt = add(gim(0, 16, 512, 256, rgb565(atlas, 512, 256)), 16);
    for (const c of cards) {
      records.push([c, add(text(c.card.name, NAME_MAX), 2), add(text(c.card.description, TEXT_MAX), 2),
        add(gim(8, 4, 128, 64, dxt1(cutUp(c.picture, c.strip), 128, 64)), 16), add(dxt1(c.medium, 64, 64), 16)]);
    }
    const out = new Uint8Array(at), v = new DataView(out.buffer), stat = (n) => (n < 0 ? 0x1FF : n / 10);
    out.set(new TextEncoder().encode('TFGC'));
    v.setUint32(4, VERSION, true); v.setUint32(8, cards.length, true); v.setUint32(12, atlasAt, true);
    records.forEach(([c, ...offsets], i) => {
      const o = 16 + RECORD * i;
      const monster = c.card.head[0] === 1;              // a Spell or Trap has the codes the game gives them
      out.set(monster ? [c.slot, c.card.head[4], c.card.head[2], c.card.head[3]] : [c.slot, 0, c.card.head[0] + 20, c.card.head[0] + 6], o);
      if (monster) { v.setUint16(o + 4, stat(c.card.atk), true); v.setUint16(o + 6, stat(c.card.def), true); }
      putSummoning(out, o, c.card, slots, archetypes);
      const belongs = (list) => list.reduce((bits, a, bit) => (bits | ((c.card.archetypes || []).includes(a) ? 1 << bit : 0)) >>> 0, 0);
      v.setUint32(o + 104, belongs(archetypes), true);
      v.setUint32(o + 112, belongs(TFWriter.FAMILIES), true);
      v.setUint32(o + 116, effects(c.card, c.like).rules, true);
      out[o + 63] = (TFWriter.RARITIES[c.card.rarity] || TFWriter.RARITIES.common).raw;
      offsets.forEach((n, k) => v.setUint32(o + 8 + 4 * k, n, true));
      out.set(effects(c.card, c.like).groups.map((a) => archetypes.indexOf(a) + 1), o + 108);
      effects(c.card, c.like).words.flat().forEach((w, k) => v.setUint32(o + 24 + 4 * k, w, true));
    });
    names.forEach((n, k) => v.setUint32(start - 4 * (ARCHETYPES - k), n, true));
    let pos = start;
    for (const p of parts) { out.set(p, pos); pos += p.length; }
    return out;
  }

  // ---- drawing (needs a canvas): a plain card of our own, no image of the game
  function canvas(w, h, draw) {
    const c = Object.assign(document.createElement('canvas'), { width: w, height: h }), g = c.getContext('2d', { willReadFrequently: true });
    draw(g);
    return g.getImageData(0, 0, w, h).data;
  }
  function picture(g, image, x, y, w, h) {               // the middle square of the image
    if (!image) { g.fillStyle = '#6d6a78'; g.fillRect(x, y, w, h); return; }
    const s = Math.min(image.width, image.height);
    g.imageSmoothingQuality = 'high';
    g.drawImage(image, (image.width - s) / 2, (image.height - s) / 2, s, s, x, y, w, h);
  }
  // frame and name bar: the usual color of each kind of card; then the color behind the name on the game's own large card
  const FRAMES = { normal: ['#dcb04f', '#f0d38a', 0xc99e3e], effect: ['#c2622b', '#e39a68', 0xc97533], fusion: ['#8a4fae', '#b98bd3', 0x9d5eba],
    ritual: ['#3f74c4', '#86ace3', 0x4695ca], spell: ['#1f9a76', '#6cc7ab', 0x31a888], trap: ['#b93680', '#dc83b3', 0xc5629c] };
  function frameOf(c) {
    if (c.head[0] !== 1) return c.head[0] === 2 ? 'spell' : 'trap';
    return c.head[5] & 2 ? 'fusion' : c.head[5] & 4 ? 'ritual' : c.head[6] || c.scripts.some(([name]) => name.startsWith('summon-')) || effects(c).words.length || effects(c).rules ? 'effect' : 'normal';
  }
  function wholeCard(w, h, image, [frame, bar]) {        // drawn in the 108x154 of a card on the screen
    return canvas(w, h, (g) => {
      const fill = (color, ...r) => { g.fillStyle = color; g.fillRect(...r); };
      g.scale(w / 108, h / 154);
      fill('#3b2b1c', 0, 0, 108, 154); fill(frame, 4, 4, 100, 146); fill(bar, 8, 9, 92, 14);
      fill('#5c4426', 13, 32, 82, 82); picture(g, image, 15, 34, 78, 78); fill('#f0e2bd', 8, 119, 92, 26);
    });
  }
  /* The name on the large card. A pixel of this texture is there or not, nothing between: the soft edges of the letters are mixed with the
     color behind them, instead of turning into black steps. */
  function nameStrip(name, behind, ink) {
    const data = canvas(96, 12, (g) => {
      g.font = '600 11px "Palatino Linotype", Palatino, "Book Antiqua", "Noto Serif", Georgia, serif';
      if ('fontVariantCaps' in g) g.fontVariantCaps = 'small-caps';
      g.textBaseline = 'alphabetic';
      if (ink.edge) { g.strokeStyle = ink.edge; g.lineWidth = 1.2; g.lineJoin = 'round'; g.strokeText(name, 1.5, 9.6, 76); }
      g.fillStyle = ink.fill; g.fillText(name, 1.5, 9.6, 76);
    });
    return softEdges(data, behind);
  }
  function softEdges(data, behind) {
    for (let i = 0; i < data.length; i += 4) {
      const a = data[i + 3];
      for (let k = 0; k < 3; k++) data[i + k] = a < 40 ? 0 : (data[i + k] * a + (behind >> 16 - 8 * k & 255) * (255 - a)) / 255;
      data[i + 3] = a < 40 ? 0 : 255;
    }
    return data;
  }
  async function draw(card, art, like) {
    const frame = FRAMES[like && card.head[0] === 1 && frameOf(card) === 'normal' ? 'effect' : frameOf(card)];
    let image = null;
    if (art) try { image = await createImageBitmap(new Blob([art.bytes], { type: art.type })); } catch (e) { image = null; }
    return {
      picture: canvas(78, 78, (g) => picture(g, image, 0, 0, 78, 78)),
      strip: nameStrip(Array.from(card.name).slice(0, NAME_MAX).join(''), frame[2], TFWriter.nameInk({ type: card.head[0] === 1 ? 'monster' : 'spell' }, card.rarity)),
      medium: wholeCard(64, 64, image, frame), small: wholeCard(TILE_W, TILE_H, image, frame),
    };
  }

  // ---- installed patches: state.json { order, disabled, slots: { card id: slot } }, one file per patch, and the result cards.bin
  const dir = async () => (await navigator.storage.getDirectory()).getDirectoryHandle('tagforce-cards', { create: true });
  const read = async (name) => (await (await dir()).getFileHandle(name)).getFile();
  async function write(name, data) {
    const w = await (await (await dir()).getFileHandle(name, { create: true })).createWritable();
    await w.write(data); await w.close();
  }
  async function state() {
    let text;
    try { text = await (await read('state.json')).text(); } catch (e) { return { order: [], disabled: [], slots: {} }; }
    return JSON.parse(text);                             // a damaged list is an error: guessing the slots again would mix up the decks
  }
  const fileOf = (name) => 'patch-' + encodeURIComponent(name) + '.zip';
  async function open(name) { return TFPatch.open(await TFPatch.unzip(new Uint8Array(await (await read(fileOf(name))).arrayBuffer()))); }

  /* The cards of the patches that are on; for equal ids the patch installed last wins. */
  async function cards(s) {
    const byId = new Map();
    for (const name of s.order) {
      if (s.disabled.includes(name)) continue;
      const p = await open(name);
      p.catalog.cards.forEach((c) => byId.set(c.id, { card: c, art: p.art[c.id], like: (p.like || {})[c.id] || 0 }));
    }
    const monsters = new Set([...byId.values()].filter((c) => c.card.head[0] === 1).map((c) => c.card.id));
    byId.forEach((c) => { c.why = refusal(c.card, monsters); });
    return byId;
  }
  /* Gives a slot to every card that has none; returns the ids that found no room. */
  function giveSlots(slots, ids) {
    const used = new Set(Object.values(slots)), left = [];
    let next = 0;
    for (const id of [...ids].sort()) {
      if (id in slots) continue;
      while (used.has(next)) next++;
      if (next >= SLOTS) { left.push(id); continue; }
      slots[id] = next; used.add(next);
    }
    return left;
  }
  async function rebuild(s) {
    const all = await cards(s), ready = [...all].filter(([, c]) => !c.why), full = giveSlots(s.slots, ready.map(([id]) => id)), list = [];
    for (const [id, c] of ready) if (id in s.slots) list.push({ slot: s.slots[id], card: c.card, like: c.like, ...await draw(c.card, c.art, c.like) });
    const bytes = build(list.sort((a, b) => a.slot - b.slot));
    await write('state.json', JSON.stringify(s));        // first the slots: a file must never use one that is not remembered
    await write('cards.bin', bytes);
    return { count: list.length, full, monsters: new Set([...all.values()].filter((c) => c.card.head[0] === 1).map((c) => c.card.id)) };
  }
  async function install(file) {
    if (/\.tfcards$/i.test(file.name)) throw new Error('choose the .zip: a .tfcards file has no pictures');
    const bytes = new Uint8Array(await file.arrayBuffer()), p = TFPatch.open(await TFPatch.unzip(bytes));
    if (!p.catalog.cards.length) throw new Error('no card in it can be read. ' + p.refused.map((r) => r.join(': ')).join('; '));
    const name = file.name.replace(/\.zip$/i, '').replace(/ \(\d+\)$/, ''), s = await state();
    await write(fileOf(name), bytes);
    s.order = s.order.filter((x) => x !== name).concat(name);
    s.disabled = s.disabled.filter((x) => x !== name);
    const r = await rebuild(s), why = (c) => refusal(c, r.monsters), skipped = p.catalog.cards.filter(why).map((c) => [c.name, why(c)]);
    const silent = p.catalog.cards.filter((c) => !why(c)).flatMap((c) => [...effects(c, p.like[c.id]).problems, ...summoning(c, r.monsters).problems].map((text) => [c.name, text]));
    return { name, added: p.catalog.cards.length - skipped.length, skipped: p.refused.concat(skipped, silent), full: r.full };
  }
  async function remove(name) {
    const s = await state();
    s.order = s.order.filter((x) => x !== name); s.disabled = s.disabled.filter((x) => x !== name);
    await rebuild(s);
    try { await (await dir()).removeEntry(fileOf(name)); } catch (e) { /* already gone */ }
  }
  async function setEnabled(name, on) {
    const s = await state();
    s.disabled = s.disabled.filter((x) => x !== name);
    if (!on) s.disabled.push(name);
    await rebuild(s);
  }
  /* The file of an older version of this page is written again from the patches. */
  async function refresh() {
    let head;
    try { head = new DataView(await (await read('cards.bin')).slice(0, 8).arrayBuffer()); } catch (e) { return; }      // nothing installed
    if (head.byteLength === 8 && head.getUint32(4, true) !== VERSION) await rebuild(await state());
  }
  /* "4007 Name" of every card of the disc. nameAt(id): where its UTF-16 text is in the game's memory, 0 = none */
  function numbers(nameAt, memory) {
    const out = [];
    for (let id = 4000; id <= 6957; id++) {
      let at = nameAt(id), name = '';
      if (!at) continue;
      for (let c; name.length < 200 && (c = memory[at] | memory[at + 1] << 8); at += 2) name += String.fromCharCode(c);
      if (name) out.push(`${id} ${name}`);
    }
    return out;
  }
  return { SLOTS, numbers, frameOf, softEdges, refusal, effects, summoning, refresh, dxt1, rgb565, gim, cutUp, build, giveSlots, state, open, install, remove, setEnabled };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = GC;
