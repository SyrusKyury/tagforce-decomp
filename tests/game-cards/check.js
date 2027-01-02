#!/usr/bin/env node
/* Runs the game's own code (built by build.py) on a synthetic disc with the file the page makes. check.js GAME.wasm [FILE]; exit 1 at the first
 * difference. With FILE it prints the cards the game sees in it.
 * No game data: the disc here has 2479 invented cards, with holes in the numbers as the real one. */
"use strict";
const assert = require("assert"), fs = require("fs"), path = require("path");
const GC = require("../../platform/web/ui/lib/game_cards.js"), W = require("../../duel/content/patch-js/card_writer.js"), P = require("../../duel/content/patch-js/card_patch.js");
const IDS = fs.readFileSync(path.join(__dirname, "../../platform/pc/card_ids.h"), "utf8").split("{")[1].match(/\d+/g).map(Number);
const FIRST = 4000, ROWS = 2480, module_ = new WebAssembly.Module(fs.readFileSync(process.argv[2]));

/* The disc: which numbers exist. 472 holes: most are numbers the code never mentions, as on the real disc. */
const holes = new Set([4000, 4001, 4002, 4003, 4004, 4005, 4006]);
for (let i = 0; holes.size < 7 + 430; i++) { if (i % 7 !== 3) holes.add(IDS[i]); }
for (let n = 4100; holes.size < 2958 - 2479; n += 31) { if (!IDS.includes(n)) holes.add(n); }
const FREE = IDS.filter((n) => holes.has(n) || n > 6957), OLD = [];
for (let n = 4007; n < 6958; n++) if (!holes.has(n)) OLD.push(n);
assert.strictEqual(OLD.length, 2479);

/* The function of the game for each family. */
const FAMILY = {
  "toon": "card_is_in_group_1566", "archfiend": "card_is_in_group_1911", "gravekeeper": "card_is_in_group_158d", "guardian": "card_is_in_group_170b",
  "dark-scorpion": "card_is_in_group_16a3", "amazoness": "card_is_in_group_160f", "ninja": "card_is_in_group_18be", "lv": "card_is_in_group_198c",
  "elemental-hero": "card_is_in_group_1a6f", "destiny-hero": "card_is_in_group_1a6x", "ojama": "card_is_in_group_1946", "batteryman":
  "card_is_in_group_1a2f", "dark-world": "card_is_in_group_1973", "b-e-s": "card_is_in_group_19bf", "ancient-gear": "card_is_in_group_19bb", "sphinx":
  "card_is_in_group_18b2", "machina": "card_is_in_group_18a4", "harpie": "card_is_in_group_183f", "roid": "card_is_in_group_1a5c", "vehicroid":
  "card_is_1a5c_or_1a53", "chrysalis": "card_is_1a6c", "neo-spacian": "card_is_in_group_1a75", "alien": "card_is_in_group_1a90", "white-knight":
  "card_is_in_group_1aad", "phantom-beast": "card_is_in_group_1b2d"
};

const HEADER = fs.readFileSync(path.join(__dirname, "../../include/host_cards.h"), "utf8"), W_rules = (keys) => new TextEncoder().encode(W.build(W.normalizeRules({ type: "monster" }, keys)));

function start(file, first = "Old 1") {                  // first: the name of the first card of the disc
  let top = 40 << 20, position = 0, e;
  const state = { textures: [], images: [] };
  const mem = () => new DataView(e.memory.buffer), u8 = () => new Uint8Array(e.memory.buffer);
  const alloc = (n) => { const p = top; top = (top + n + 63) & ~63; return p; };
  const string = (p) => { const m = u8(); let s = ""; while (m[p]) s += String.fromCharCode(m[p++]); return s; };
  const pack = {}, save = {};
  const given = {
    ehp_mount: () => 1, ehp_find: (_p, name) => { const n = string(name); assert(n in pack, n); return pack[n]; }, cfg_get_language: () => 1,
    gfx_get_state: () => 0, host_foil_skin: () => 0, host_foil_medium: () => 0,       // no card has a skin here
    getenv: (name) => { assert.strictEqual(string(name), "TAGFORCE_CARDS"); return file ? pack.path : 0; }, open: () => { position = 0; return 5; },
    lseek: (_fd, to, from) => { position = from === 2 ? file.length : Number(to); return typeof to === "bigint" ? BigInt(position) : position; },
    close: () => 0, read: (_fd, p, n) => { const part = file.subarray(position, position + Math.min(n, 100000)); u8().set(part, p); position += part.length; return part.length; },
    sysstate_get: () => save.at, sysvar_get_a8c: () => 0,
    dl_tex_mode: (list, format) => { state.format = format; return list; },
    dl_tex_image: (list, _mip, w, h, stride, at) => { state.images.push({ format: state.format, w, h, stride, at }); return list + 4; },
    dl_clut_mode: (l) => l, dl_clut_load: (l, n, at) => { state.clut = [n, at]; return l; },
  };
  const env = {};
  for (const i of WebAssembly.Module.imports(module_)) env[i.name] = given[i.name] || (() => { throw new Error("unexpected call of " + i.name); });
  e = new WebAssembly.Instance(module_, { env }).exports;
  assert(e.__heap_base.value + (30 << 20) < 40 << 20);
  pack.path = alloc(16); u8().set(Buffer.from("/cards.bin\0"), pack.path);
  // tables of the pack
  const words = (list, size) => { const p = alloc(list.length * size); list.forEach((v, i) => (size === 2 ? mem().setUint16(p + i * 2, v, true) : mem().setUint32(p + i * 4, v, true))); return p; };
  const row = new Map(OLD.map((n, i) => [n, i + 1]));
  const text = (s) => { const p = []; for (const c of s + "\0") p.push(c.charCodeAt(0)); return p; };
  const names = [], index = [];
  for (let r = 0; r < ROWS; r++) { index.push(names.length * 2, names.length * 2); names.push(...text(r === 1 ? first : r ? "Old " + r : "")); }
  index.push(names.length * 2, names.length * 2);
  pack["CARD_Name_E.bin"] = pack["CARD_Desc_E.bin"] = words(names, 2);
  pack["CARD_Indx_E.bin"] = words(index, 4);
  pack["CARD_Sort_E.bin"] = words(Array.from({ length: ROWS }, (_, r) => r), 2);
  pack["CARD_Top_E.bin"] = pack["DLG_Indx_E.bin"] = pack["DLG_Text_E.bin"] = pack["CARD_SamePict_E.bin"] = words([0, 0], 4);
  const prop = []; for (let r = 0; r < ROWS; r++) prop.push(r ? (OLD[r - 1] | 150 << 13 | 100 << 22 | 1 << 31) >>> 0 : 0, r ? 1 << 4 | 4 << 8 | 1 << 15 : 0);
  pack["CARD_Prop.bin"] = words(prop, 4);
  pack["CARD_Pass.bin"] = words(Array.from({ length: ROWS }, (_, r) => r * 7), 4);
  const ids = []; for (let n = FIRST; n < 6958; n++) ids.push(row.get(n) || 0);
  pack["CARD_IntID.bin"] = words([...ids, 0xffff, 0xffff], 2);     // what follows is not the table's
  pack["CARD_Genre.bin"] = words(Array.from({ length: ROWS * 3 }, (_, r) => r & 0xff), 2);
  save.at = alloc(1 << 17);
  mem().setInt32(e.card_db_ready.value, 1, true);
  assert.strictEqual(e.card_db_load(), 1);
  const wide = (p) => { let s = ""; for (let c; (c = mem().getUint16(p, true)); p += 2) s += String.fromCharCode(c); return s; };
  return { e, state, row, alloc, wide, mem, u8, save: save.at, pack };
}

/* The PSP's DXT1 as platform/pc/ge.c reads it, to RGBA. */
function undxt(b, w, h) {
  const v = new DataView(b.buffer, b.byteOffset), out = new Uint8Array(w * h * 4);
  const wide = (c) => [(c >> 11) * 255 / 31, (c >> 5 & 63) * 255 / 63, (c & 31) * 255 / 31, 255];
  for (let i = 0; i < w * h / 16; i++) {
    const bits = v.getUint32(i * 8, true), c0 = v.getUint16(i * 8 + 4, true), c1 = v.getUint16(i * 8 + 6, true), p = wide(c0), q = wide(c1);
    const mix = (s, t) => p.map((x, k) => (x * s + q[k] * t) / (s + t)), colors = c0 > c1 ? [p, q, mix(2, 1), mix(1, 2)] : [p, q, mix(1, 1), [0, 0, 0, 0]];
    for (let k = 0; k < 16; k++) out.set(colors[bits >>> 2 * k & 3].map(Math.round), (((i / (w / 4) | 0) * 4 + (k >> 2)) * w + i % (w / 4) * 4 + (k & 3)) * 4);
  }
  return out;
}
function paint(w, h, f) { const a = new Uint8ClampedArray(w * h * 4); for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) a.set(f(x, y), (y * w + x) * 4); return a; }
function near(a, b, limit, what) { let worst = 0; a.forEach((x, i) => { worst = Math.max(worst, Math.abs(x - b[i])); }); assert(worst <= limit, `${what}: ${worst}`); }

const smooth = (r, g, b) => (x, y) => [r + x, g + y, b, 255];
function card(slot, name, atk, more = {}) {
  return { slot, card: { id: "me." + slot, name, description: "Testo di " + name + "\nriga 2", head: [1, 0, 11, 4, 4, 0, 0, 0], atk, def: 1000, scripts: [], ...more },
    picture: paint(78, 78, smooth(20 + slot, 60, 90)), strip: paint(96, 12, (x, y) => (y > 3 && y < 8 && x % 8 < 4 ? [0, 0, 0, 255] : [0, 0, 0, 0])),
    medium: paint(64, 64, smooth(100, 20 + slot, 30)), small: paint(22, 30, () => [8 * (slot % 30), 100, 200, 255]) };
}
const list = [card(0, "Volpe delle Lanterne", 1700), card(3, "Città ☆ è", -1, { def: 5100 }), card(24, "N".repeat(64), 0), card(119, "Ultima", 5100)];
const file = GC.build(list), numbers = list.map((c) => FREE[c.slot]);

const tests = {
  "the game's cards are what they were, with and without added cards"() {
    const plain = start(null), more = start(file);
    for (const g of [plain, more]) for (const n of OLD.filter((_, i) => i % 5 === 0)) {
      const r = g.row.get(n);
      assert.deepStrictEqual([g.e.card_index_from_id(n), g.wide(g.e.card_get_name(n)), g.e.card_get_atk(n), g.e.card_get_def(n), g === plain ? g.e.card_get_sort(n) : r, g.e.card_get_password(n), g.e.host_card_slot(n), g.e.inv_get_count(n)],
        [r, "Old " + r, 1500, 1000, r, r * 7, -1, 0]);
      assert.strictEqual(g.e.card_has_genre_bit(n, 0), r * 3 & 1);
    }
  },
  "an added card has its name, text and numbers, and is a Normal Monster"() {
    const g = start(file);
    list.forEach((c, i) => {
      const n = numbers[i], max = (v) => (v < 0 ? 0 : v);
      assert.strictEqual(g.e.card_index_from_id(n), 2480 + c.slot);
      assert.strictEqual(g.wide(g.e.card_get_name(n)), c.card.name.slice(0, 40));
      assert.strictEqual(g.wide(g.e.card_get_desc(n)), c.card.description);
      assert.deepStrictEqual([g.e.card_get_atk(n), g.e.card_get_def(n), g.e.card_get_level(n), g.e.card_get_type(n), g.e.card_get_kind(n), g.e.card_get_attribute(n)],
        [max(c.card.atk), max(c.card.def), 4, 11, 4, 0]);
      assert.strictEqual(g.e.card_get_atk_q(n), c.card.atk < 0 ? 0xffff : c.card.atk);
      assert.deepStrictEqual([g.e.card_is_monster(n), g.e.card_get_flag31(n), g.e.card_get_password(n), g.e.card_get_samepict(n)], [1, 0xffff, 0, 1]);
    });
  },
  "an edited card of the game: its look and values everywhere, its own number in a duel"() {
    const [a, b] = [OLD[10], OLD[20]], edits = [card(2, "New Look", 2300, { replaces: a, archetypes: ["toon"] }), card(5, "Same Effect", 100, { replaces: b, keeps: true }), card(7, "Again", 10, { replaces: a }), card(8, "Lost", 10, { replaces: FREE.find((n) => n >= 4007 && n < 6958) })];
    const g = start(GC.build(edits)), { e } = g, [f, kept, again, lost] = edits.map((c) => FREE[c.slot]);
    for (const [n, c] of [[a, edits[0]], [b, edits[1]], [f, edits[0]]]) {
      assert.deepStrictEqual([g.wide(e.card_get_name(n)), g.wide(e.card_get_desc(n)), e.card_get_atk(n), e.card_get_type(n)], [c.card.name, c.card.description, c.card.atk, 11]);
      assert.strictEqual(e.host_card_tile(n), 100 * 391 + c.slot);
      for (const sort of ["dk_sort_key", "ds_sort_key", "dt_sort_key", "rv_file_index", "ll_file_index", "sc_sort_key"]) assert.strictEqual(e[sort](n, 8), 100 * 391 + c.slot, sort);
      assert(e.host_card_picture(n, 0) && e.host_card_picture(n, 0) === e.host_card_picture(FREE[c.slot], 0));
    }
    // the number a duel gives it, what it was, and that only the game's own number is in the lists
    assert.deepStrictEqual([a, b, f, OLD[30]].map((n) => e.host_card_in_duel(n)), [f, b, f, OLD[30]]);
    assert.deepStrictEqual([a, b, f, kept].map((n) => e.host_card_original(n)), [a, b, a, b]);
    assert.deepStrictEqual([a, b, f, kept, again, lost].map((n) => e.card_get_flag31(n)), [0xffff, 0xffff, 0, 0, 0, 0]);
    assert.deepStrictEqual([2, 5, 7, 8].map((s) => e.host_card_number(s)), [a, b, again, lost]);
    assert.deepStrictEqual([a, b].map((n) => e.host_card_slot(n)), [-1, -1]);       // not a card of the player: no three copies, no limit of its own
    assert.deepStrictEqual([a, b, f].map((n) => e.inv_get_count(n)).slice(0, 2), [0, 0]);
    e.inv_set_hi(a, 2); e.inv_set_hi(OLD[30], 2);          // another picture of the original is not shown in place of the author's
    assert.deepStrictEqual([e.inv_get_hi(a), e.inv_get_hi(OLD[30])], [0, 2]);
    assert.deepStrictEqual([e.card_same_name(f, a), e.card_same_name(a, f), e.card_same_name(f, b), e.card_same_name(again, a)], [1, 1, 0, 0]);
    const deck = g.alloc(0x108), words = new DataView(e.memory.buffer);                       // 3 cards in the main deck, 1 in the other
    words.setUint32(deck, 3, true); words.setUint32(deck + 8, 1, true);
    [a, OLD[30], b].forEach((n, i) => words.setUint16(deck + 12 + 2 * i, n, true)); words.setUint16(deck + 12 + 190, a, true);
    e.duel_deck_load(0, deck);
    assert.deepStrictEqual([1, 2, 3, 4].map((k) => e.number_in_duel(2 * k)), [f, OLD[30], b, f]);
    assert.deepStrictEqual([0, 1, 2].map((i) => e.number_in_deck(0, i)), [f, OLD[30], b]);
    assert.strictEqual(g.wide(e.card_get_name(OLD[30])), "Old 31");
    for (const wrong of [3999, 6958]) assert.strictEqual(start(GC.build([card(0, "x", 0, { replaces: wrong })])).e.host_card_number(0), 0);
  },
  "the color of a frame, and the type of the Egyptian Gods"() {
    const made = [card(0, "Red", 4000, { frame: "red", head: [1, 0, 21, 7, 10, 0, 0, 0] }), card(1, "Blue", 0, { frame: "blue" }), card(2, "Yellow", 0, { frame: "yellow", replaces: OLD[10] }), card(3, "Plain", 0), card(4, "Spell", 0, { frame: "red", head: [2, 0, 0, 0, 0, 0, 0, 0], def: 0 })];
    const bytes = GC.build(made), g = start(bytes), { e } = g, n = made.map((c) => FREE[c.slot]);
    assert.deepStrictEqual([...n, OLD[10], OLD[11]].map((k) => e.host_card_frame(k)), [1, 2, 3, 0, 0, 3, 0]);
    assert.deepStrictEqual([e.card_get_type(n[0]), e.card_get_kind(n[0]), g.wide(e.card_db_table_sel(21))], [21, 7, "Divine-Beast"]);
    for (const [at, v] of [[171, 4], [2, 22]]) { const bad = bytes.slice(); bad[16 + at] = v; assert.strictEqual(start(bad).e.host_card_slot(n[0]), -1, at + " = " + v); }
    // a picture with two palettes, 16 colors of 4 bytes and of 2: only the first is read, and it stays as it was
    for (const wide of [true, false]) {
      const size = wide ? 4 : 2, of = (r, gr, b) => (wide ? (r | gr << 8 | b << 16 | 0xff000000) >>> 0 : (r >> 3 | gr >> 2 << 5 | b >> 3 << 11)), image = GC.gim(4, 4, 32, 1, new Uint8Array(16));
      const gim = new Uint8Array(image.length + 0x10 + 0x40 + 32 * size), v = new DataView(gim.buffer), at = image.length;
      gim.set(image); [0x14, 0x24].forEach((p) => v.setUint32(p, v.getUint32(p, true) + gim.length - image.length, true));
      v.setUint16(at, 5, true); v.setUint32(at + 4, gim.length - at, true); v.setUint32(at + 8, gim.length - at, true); v.setUint32(at + 12, 0x10, true);
      v.setUint16(at + 0x10 + 4, wide ? 3 : 0, true); v.setUint32(at + 0x10 + 0x18, 0x30, true); v.setUint16(at + 0x10 + 0x2A, 2, true); v.setUint16(at + 0x10 + 0x2C, 3, true);
      v.setUint32(at + 0x10 + 0x30, 0x40, true); v.setUint32(at + 0x10 + 0x34, 0x40 + 16 * size, true);
      [of(201, 156, 57), of(120, 120, 120), of(223, 194, 134), of(170, 80, 40)].forEach((c, i) => (wide ? v.setUint32(at + 0x50 + i * 4, c, true) : v.setUint16(at + 0x50 + i * 2, c, true)));
      const p = g.alloc(gim.length); new Uint8Array(e.memory.buffer).set(gim, p);
      const near = (i, to) => { const [count, from] = g.state.clut, c = new Uint8Array(e.memory.buffer, from + 4 * i, 4); assert.strictEqual(count, 2); to.forEach((x, k) => assert(Math.abs(c[k] - x) <= 12, [wide, i, [...c], to].join(" / "))); };
      for (const [k, to, box] of [[1, [182, 74, 52], [211, 143, 131]], [2, [52, 84, 190], [131, 150, 216]], [3, [226, 214, 62], [238, 230, 137]]]) { assert.strictEqual(e.host_frame_palette(8, p, k), 8); near(0, [...to, 255]); near(1, [120, 120, 120]); near(2, box); near(3, [170, 80, 40]); }
      g.state.clut = null; e.host_frame_palette(8, p, 0); e.host_frame_palette(8, p, 4); assert.strictEqual(g.state.clut, null);
    }
  },
  "three copies are always owned, more are kept, and the save is not written"() {
    const g = start(file), before = g.u8().slice(g.save, g.save + (1 << 17));
    for (const n of numbers) assert.deepStrictEqual([g.e.inv_get_count(n), g.e.inv_get_limit(n), g.e.card_get_limit(n)], [3, 3, 3]);
    assert.deepStrictEqual(g.u8().slice(g.save, g.save + (1 << 17)), before);
    g.e.inv_set_count(numbers[0], 9);
    assert.strictEqual(g.e.inv_get_count(numbers[0]), 9);
    assert.strictEqual(g.e.inv_get_count(FREE[1]), 0);                       // a slot nobody has
  },
  "a password finds the card and gives copies up to the limit of a deck"() {
    const with_ = (slot, more) => card(slot, "Carta " + slot, 1000, more), [a, b, c, d, e, f] = [0, 1, 2, 3, 4, 5].map((i) => FREE[i]);
    const g = start(GC.build([with_(0, { password: "00001234", obtain: "found" }), with_(1, { password: "99999999", obtain: "found", copies: 2 }), with_(2, { password: "00000070" }),
      with_(3, { password: "00001234" }), with_(4, {}), with_(5, { password: "55555555", obtain: "found", token: true })])), count = (n) => g.e.inv_get_count(n);
    assert.deepStrictEqual([1234, 99999999, 70, 0, 55555555, 4321].map((p) => g.e.card_id_from_password(p)), [a, b, OLD[9], -1, -1, -1]);   // 70 is on the disc
    assert.deepStrictEqual([c, d].map((n) => g.e.card_get_password(n)), [0, 0]);
    assert.deepStrictEqual([a, b, c, d, e, f].map(count), [0, 0, 3, 3, 3, 0]);
    for (const most of [1, 2, 3, 3]) { g.e.inv_set_bit0(a); assert.strictEqual(count(a), most); }
    for (const most of [1, 2, 2]) { g.e.inv_set_bit0(b); assert.strictEqual(count(b), most); }
    g.e.inv_set_bit0(e); g.e.inv_set_bit0(OLD[0]);
    assert.deepStrictEqual([count(e), count(OLD[0]), g.e.inv_get_bit0(OLD[0]), g.e.inv_get_bit0(a), g.e.inv_get_bit0(d)], [3, 0, 1, 1, 0]);
    g.e.inv_adjust_count(a, 1);                                                // one more from a pack
    assert.strictEqual(count(a), 4);
    const token = GC.build([with_(0, { token: true })]);                       // the page never writes one for a Token; the game would not take it
    new DataView(token.buffer).setUint32(16 + 128, 778, true);
    assert.deepStrictEqual([start(token).e.host_card_slot(a), start(token).e.card_id_from_password(778)], [0, -1]);
    for (const [at, value] of [[128, 100000000], [132, 2]]) {
      const bad = file.slice(); new DataView(bad.buffer).setUint32(16 + at, value, true);
      assert.strictEqual(start(bad).e.host_card_slot(FREE[0]), -1);
    }
  },
  "cards that name others are read with any number of cards"() {
    for (let n = 1; n <= 4; n++) {
      const g = start(GC.build(Array.from({ length: n }, (_, i) => card(i, "N" + i, 100, { names: ["me.0", "4007"] })))), out = g.alloc(64);
      for (let i = 0; i < n; i++) {
        assert.strictEqual(g.e.host_card_names(FREE[i], out), 2, `${n} cards`);
        assert.deepStrictEqual([0, 4].map((o) => g.mem().getInt32(out + o, true)), [FREE[0], 4007]);
      }
    }
  },
  "a number without a card is row 0, also past the end of the game's table"() {
    for (const g of [start(null), start(file)]) for (const n of [FREE[1], FREE[118], 6958, 6959, 8191]) {
      assert.deepStrictEqual([g.e.card_index_from_id(n), g.wide(g.e.card_get_name(n)), g.e.inv_get_count(n), g.e.card_get_flag31(n)], [0, "", 0, 0]);
    }
  },
  "a card keeps its number and row when others come and go"() {
    const alone = start(GC.build([list[2]]));
    assert.deepStrictEqual([alone.e.card_index_from_id(numbers[2]), alone.e.card_get_flag31(numbers[0])], [2480 + 24, 0]);
    const slots = {};
    assert.deepStrictEqual(GC.giveSlots(slots, ["b", "a"]), []);
    GC.giveSlots(slots, ["c", "b"]);
    assert.deepStrictEqual(slots, { a: 0, b: 1, c: 2 });
    delete slots.b;
    GC.giveSlots(slots, ["d"]);
    assert.strictEqual(slots.d, 1);
    const many = {}, left = GC.giveSlots(many, Array.from({ length: GC.SLOTS + 5 }, (_, i) => "x" + String(i).padStart(4, "0")));
    assert.deepStrictEqual([Object.keys(many).length, left.length], [GC.SLOTS, 5]);
  },
  "the illustration is cut as the card on screen puts it together"() {
    const g = start(file), cip = g.alloc(0x200), m = g.mem();
    m.setUint8(cip + 0x88, 1);                                               // ready
    m.setUint32(cip + 0xac, 0x1a504943, true); m.setInt32(cip + 0xac + 0x14, 4007, true); m.setInt32(cip + 0xac + 0x18, 6957, true);
    list.forEach((c, i) => {
      assert.strictEqual(g.e.cip_query(cip, numbers[i], 0), 0);
      const at = g.e.cip_read_card(cip, numbers[i], 0);
      assert(at && at % 16 === 0);
      g.e.gim_set_texture(64, at);
      const t = g.state.images.pop();
      assert.deepStrictEqual([t.format, t.w, t.h, t.stride, t.at - at], [8, 128, 64, 128, 0x80]);
      const texture = undxt(g.u8().subarray(t.at, t.at + 4096), 128, 64);
      // the vertices of the game: u, v, x, y, z of two corners per piece
      const back = (vertices, w, h) => {
        const out = new Uint8Array(w * h * 4);
        for (let k = 0; k < 3; k++) {
          const [u, v, x, y, , u2, v2, x2] = SPRITES[vertices].slice(k * 10, k * 10 + 10);
          assert.strictEqual(u2 - u, x2 - x);
          for (let r = 0; r < v2 - v; r++) out.set(texture.subarray(((v + r) * 128 + u) * 4, ((v + r) * 128 + u2) * 4), ((y + r) * w + x) * 4);
        }
        return out;
      };
      near(back("cardlist_v_pict", 78, 78), c.picture, 14, "illustration");
      assert.deepStrictEqual(Buffer.from(back("cardlist_v_pict2", 96, 12)), Buffer.from(c.strip));
    });
  },
  "the medium picture is given for the medium archive"() {
    const g = start(file), cip = g.alloc(0x200), m = g.mem(), loaded = g.alloc(4);
    m.setUint8(cip + 0x88, 1);
    m.setUint32(cip + 0xac, 0x1a4d5043, true); m.setInt32(cip + 0xac + 0x14, 4007, true); m.setInt32(cip + 0xac + 0x18, 6957, true);
    assert.notStrictEqual(g.e.cip_get_image(64, cip, numbers[1], 0, loaded), 64);
    const t = g.state.images.pop();
    assert.deepStrictEqual([g.mem().getInt32(loaded, true), t.format, t.w, t.h], [1, 8, 64, 64]);
    near(undxt(g.u8().subarray(t.at, t.at + 2048), 64, 64), list[1].medium, 14, "medium picture");
    assert.strictEqual(g.e.cip_read_card(cip, numbers[1], 0), 0);            // the medium archive has no illustration
  },
  "a card of the player is where its name belongs among those of the game"() {
    const mine = [card(0, "old 15", 0), card(1, "Öld 14b", 0), card(2, "Zorro", 0), card(3, "ábaco", 0), card(4, "Zebra", 0)], g = start(GC.build(mine)), key = (n) => g.e.card_get_sort(n);
    const all = [...OLD.map((n, i) => ["Old " + (i + 1), key(n)]), ...mine.map((c, i) => [c.card.name, key(FREE[i])])].sort((a, b) => a[1] - b[1]).map(([n]) => n);
    assert.strictEqual(new Set([...OLD.map(key), ...mine.map((_, i) => key(FREE[i]))]).size, OLD.length + 5);
    assert.deepStrictEqual(all.filter((n) => /^Old/.test(n)), OLD.map((_, i) => "Old " + (i + 1)));        // the game's own order stays
    assert.deepStrictEqual([all[0], ...all.slice(-2)], ["ábaco", "Zebra", "Zorro"]);
    const before = (name) => OLD.filter((_, i) => "Old " + (i + 1) < name).length;                               // as many of the game's come first as their names say
    assert.strictEqual(all.indexOf("Öld 14b") - 1, before("Old 14b")); assert.strictEqual(all.indexOf("old 15") - 2, before("Old 15"));
  },
  "the lists take the small picture from the added atlas"() {
    const g = start(file), page = g.alloc(16), entry = g.alloc(16), table = g.alloc(16);
    const atlas = g.alloc(256), m = g.mem();                                 // the game's atlas: 512 wide, a sequence of 7
    m.setUint16(atlas + 0x10, 4, true); m.setUint32(atlas + 0x14, 0xf0, true); m.setUint32(atlas + 0x18, 0xf0, true); m.setUint32(atlas + 0x1c, 0x10, true);
    [[4, 5], [8, 512], [10, 512], [12, 8], [14, 16], [0x2c, 3], [0x2e, 7]].forEach(([o, n]) => m.setUint16(atlas + 0x20 + o, n, true));
    m.setUint32(atlas + 0x20 + 0x18, 0x30, true);
    m.setUint16(table, 1, true); m.setUint16(table + 2, OLD[0], true);
    for (const sort of ["dk_sort_key", "ds_sort_key", "dt_sort_key", "rv_file_index", "ll_file_index", "sc_sort_key"]) assert.deepStrictEqual([g.e[sort](OLD[0], table), g.e[sort](numbers[2], table)], [0, 39124], sort);
    g.e.gim_set_texture_frame(64, atlas, 3);
    assert.strictEqual(g.state.images.pop().at, atlas + 0x20);               // the game's own pages are untouched
    list.forEach((c, i) => {
      m.setUint16(entry, numbers[i], true); m.setUint16(entry + 2, g.e.dk_sort_key(numbers[i], table), true);
      assert.strictEqual(g.e.dk_card_tile(page, page + 2, page + 4, entry, 0), 0);
      const [p, u, v] = [0, 2, 4].map((o) => m.getUint16(page + o, true));
      g.e.gim_set_texture_frame(64, atlas, p);
      const t = g.state.images.pop();
      assert.deepStrictEqual([t.format, t.w, t.h, t.stride], [0, 512, 256, 512]);
      for (const [x, y] of [[0, 0], [21, 29], [11, 7]]) {
        const w = m.getUint16(t.at + ((v + y) * 512 + u + x) * 2, true);
        assert.deepStrictEqual([w & 31, w >> 5 & 63, w >> 11], [c.slot % 30, 25, 25]);
      }
    });
  },
  "the effects of the editor's choices are kept, the others are named"() {
    const lua = (r) => new TextEncoder().encode(W.build(W.normalize({ type: "monster" }, r)));
    const all = (...recipes) => GC.effects({ head: [1, 0, 11, 4, 4, 1, 0, 0], scripts: recipes.map((r, i) => ["effect-" + "abcde"[i] + ".lua", r instanceof Uint8Array ? r : lua(r)]) });
    const hit = { timing: "normal_summon", action: "damage", n: 500 };
    const hand = all(new TextEncoder().encode('return Effect.trigger { target = Target.select { archetype = "b", named = "me.1" } }'));
    assert.deepStrictEqual([hand.programs.length, hand.problems, hand.archetypes, hand.named], [1, [], ["b"], ["me.1"]]);     // tests/game-duel runs such scripts
    assert.match(all({ ...hit, timing: "summon" }, { ...hit, timing: "flipped" }).problems[0], /Flip Summon/);
    for (const [a, b] of [["ignition", "quick"], ["to_graveyard", "destroyed_battle"], ["attacks", "attacks"]]) {
      assert.deepStrictEqual(all({ ...hit, timing: a }, { ...hit, timing: b }).problems, [], a + b);
    }
    const four = ["normal_summon", "ignition", "attacks", "standby", "ignition", "attacks", "standby", "end_phase"].map((timing) => ({ ...hit, timing }));      // as many as there is room for
    assert.deepStrictEqual(all(...four).problems, []);
    assert.match(all(...four, { timing: "always", action: "atk", n: 100 }).problems[0], /at most 8/);
    // rules have their own place, also those of the time when each was an effect
    const both_ = all(...four, { timing: "always", action: "piercing" }, { timing: "always", action: "two_attacks" });
    assert.deepStrictEqual([both_.programs.length, both_.problems.length, both_.rules], [8, 0, 1 << 11 | 1 << 13]);
    W.RULES.forEach((rule, i) => {
      if (rule.group === "activation") {                 // of a Trap or a Quick-Play Spell itself: beside an effect
        const set = [[W.RULES_FILE, new TextEncoder().encode(W.build(W.normalizeRules({ type: "trap", subtype: "normal" }, [rule.key])))]], trap = { head: [3, 0, 0, 0, 0, 0, 0, 0], atk: 0, def: 0 };
        const lp = ["effect-a.lua", new TextEncoder().encode(W.build(W.normalizeProgram({ type: "trap", subtype: "normal" }, { program: 1, timing: "activate", do: [{ verb: "draw", n: 1 }] })))];
        assert.strictEqual(start(GC.build([card(0, "Trappola", 0, { ...trap, scripts: [lp, ...set] })])).e.host_card_rule(FREE[0], i), 1, rule.key);
        assert.match(GC.refusal({ ...trap, scripts: set }), /cannot run in the game/);
        return;
      }
      const r = start(GC.build([card(0, "Regola", 1000, { scripts: [[W.RULES_FILE, W_rules([rule.key])]], rarity: "ultra" }), card(1, "Senza", 1000, { rarity: "rare" })]));
      assert.deepStrictEqual(W.RULES.map((_, k) => r.e.host_card_rule(FREE[0], k)), W.RULES.map((_, k) => (k === i ? 1 : 0)), rule.key);
      assert.deepStrictEqual([r.e.host_card_rule(FREE[1], i), r.e.host_card_rule(OLD[0], i), r.e.card_get_attribute(FREE[0]), r.e.card_get_attribute(FREE[1])], [0, 0, 1, 0]);
      assert.deepStrictEqual([FREE[0], FREE[1]].map((n) => r.e.card_get_prop6_hi(n)), [4, 1]);
      assert(HEADER.includes("HOST_RULE_" + rule.key.toUpperCase()) && HEADER.split("enum HOST_RULE {")[1].match(/HOST_RULE_\w+/g)[i] === "HOST_RULE_" + rule.key.toUpperCase(), rule.key);
    });
    const scripts = [["effect-a.lua", lua({ ...hit, per: "own_graveyard" })], ["effect-b.lua", lua({ timing: "destroyed_battle", action: "draw", n: 1, optional: true, cost: "life", costN: 300 })]];
    const file = GC.build([card(5, "Effetto", 1000, { scripts }), card(6, "Senza", 1000)]), g = start(file), n = FREE[5];
    assert.deepStrictEqual([6, 7, 8, 0x16, 0x100].map((m) => g.e.host_card_effect(n, m) >>> 0),
      [1 | 1 << 16, 0, 0, 3 | 1 << 8 | 1 << 16 | 1 << 24, 0]);             // when, flags, actions, cost
    assert.deepStrictEqual([n, FREE[6], 0xfce].map((k) => g.e.host_card_flips(k)), [0, 0, 0]);
    assert.deepStrictEqual([g.e.host_card_program_at(FREE[6], 0), g.e.host_card_program_at(OLD[0], 0)], [0, 0]);
    assert.deepStrictEqual([n, FREE[6]].map((k) => g.e.card_get_attribute(k)), [1, 0]);      // Effect Monster, Normal Monster
    const HEAD = 136, view = new DataView(file.buffer, file.byteOffset), at = view.getUint32(16 + 24, true);   // the first program of the first card
    for (const [where, byte] of [[0, 0], [0, 6], [0, 11], [12, 3], [13, 7], [60, 3], [61, 3], [HEAD + 7, 8], [2, 0], [2, 6], [3, 9], [6, 5], [HEAD, 0], [HEAD, 36], [HEAD, 45], [HEAD, 18], [HEAD + 2, 9], [HEAD + 10, 1], [HEAD + 10, 7], [HEAD + 11, 1], [HEAD + 16, 128], [HEAD + 63, 2], [HEAD + 84, 9], [64, 3], [65, 1],
      [86, 4], [87, 64], [88, 128], [89, 64], [92, 128], [96, 128], [116, 128]]) {
      const bad = file.slice(); bad[at + where] = byte;
      assert.strictEqual(start(bad).e.host_card_slot(n), -1, "byte " + where + " = " + byte);
    }
    for (const offset of [1, at + 2, file.length, file.length - 8]) {
      const bad = file.slice(); new DataView(bad.buffer).setUint32(16 + 24, offset, true);
      assert.strictEqual(start(bad).e.host_card_slot(n), -1, "offset " + offset);
    }
    // the list of forbidden and limited cards, whatever the save says
    const listed = start(GC.build([0, 1, 2, 3, undefined].map((copies, i) => card(i, "Copie", 1000, copies === undefined ? {} : { copies }))));
    assert.deepStrictEqual([0, 1, 2, 3, 4].map((i) => listed.e.host_card_copies(FREE[i])), [0, 1, 2, 3, 3]);
    assert.strictEqual(listed.e.host_card_copies(OLD[0]), 3);
    const most = start(GC.build([undefined, 3, 99].map((counters_max, i) => card(i, "Segnalini", 1000, { counters_max }))));
    assert.deepStrictEqual([0, 1, 2].map((i) => most.e.host_card_counters_max(FREE[i])).concat(most.e.host_card_counters_max(OLD[0])), [0, 3, 99, 0]);
    for (const where of [133, 135, 0]) { const bad = file.slice(); bad[16 + where] = 100; assert.strictEqual(start(bad).e.host_card_slot(n), -1, "counters"); }
    { const bad = file.slice(); bad[16 + 108] = 4; assert.strictEqual(start(bad).e.host_card_slot(n), -1, "copies"); }
    // the filters of the deck editor are the game's genre words of the card
    const genres = start(GC.build([card(0, "Generi", 1000, { filters: ["banish", "original"] })]));
    const bit = (key) => W.GENRES.findIndex((x) => x.key === key) + 1;
    assert.deepStrictEqual(["banish", "original", "toon"].map((k) => genres.e.card_has_genre_bit(FREE[0], bit(k))), [1, 1, 0]);
    const both = start(GC.build([card(0, "Sempre", 1000, { archetypes: ["b"], scripts: [["effect-a.lua", lua({ timing: "quick", action: "search", n: 4, archetype: "b" })], ["effect-b.lua", lua({ ...hit })]] }), card(1, "Solo mio", 0, { scripts: [["effect-a.lua", lua({ ...hit, timing: "ignition" })]] })]));
    assert.deepStrictEqual([0, 1].map((i) => both.e.host_card_quick(FREE[i])), [1, 0]);
    assert.deepStrictEqual([both.e.host_in_archetype(FREE[0], 1), both.e.host_in_archetype(FREE[1], 1), both.e.host_in_archetype(OLD[0], 1), both.e.host_in_archetype(OLD[0], 0)], [1, 0, 0, 1]);
    const flips = start(GC.build([card(0, "Gira", 1000, { scripts: [["effect-a.lua", lua({ timing: "flipped", action: "draw", n: 1 })]] })]));
    assert.deepStrictEqual([7, 0xb, 0xc, 0x15, 6, 8].map((m) => flips.e.host_card_effect(FREE[0], m) !== 0), [true, true, true, true, false, false]);
    assert.strictEqual(flips.e.host_card_flips(FREE[0]), 1);
  },
  "Spells, Traps, Fusion and Ritual Monsters are what the game expects, with the ways to Summon them"() {
    const lua = (r) => new TextEncoder().encode(W.build(r)), monsters = new Set(["me.0", "me.1"]);
    const monster = (kinds, limits, ...ways) => ({ head: [1, 0, 11, 4, 6, kinds, limits, 0], scripts: ways.map((r) => [W.SUMMONS[r.summon].file, lua(W.normalizeSummon(r))]) });
    const other = (type, subtype, r) => ({ head: [type, subtype, 0, 0, 0, 0, 0, 0], atk: 0, def: 0, scripts: r ? [["effect-a.lua", lua(r)]] : [] });
    const fusion = { summon: "fusion", materials: [{ named: "me.0" }, { race: "dragon", level_min: 5, count: 2 }] }, contact = { summon: "contact", consume: "banish" };
    const own = { summon: "special", materials: [{ zone: "graveyard", attribute: "fire" }, { zone: "hand" }], consume: "shuffle_into_deck" };
    const cards = [card(0, "A", 1000), card(1, "Modo", 1000, monster(1, 3, own)), card(2, "Fusione", 1000, monster(2, 3, fusion, contact)), card(3, "Rituale", 1000, monster(4, 3)),
      card(4, "Magia", 0, other(2, 4, { timing: "activate", action: "draw", n: 1 })), card(5, "Trappola", 0, other(3, 6, { timing: "on_activation", action: "negate" })),
      card(6, "Equip", 0, other(2, 2, { timing: "equipped", action: "atk", n: 500 }))];
    for (const c of cards) assert.strictEqual(GC.refusal(c.card, monsters), null, c.card.name);
    const g = start(GC.build(cards)), n = (i) => FREE[i], each = (f) => cards.map((_, i) => f(n(i)));
    assert.deepStrictEqual(each((k) => g.e.host_card_kind(k)), [0, 0, 1, 2, 3, 4, 3]);
    assert.deepStrictEqual(each((k) => g.e.card_is_monster(k)), [1, 1, 1, 1, 0, 0, 0]);
    assert.deepStrictEqual(each((k) => g.e.card_get_type(k)), [11, 11, 11, 11, 0x16, 0x17, 0x16]);
    assert.deepStrictEqual(each((k) => g.e.card_get_kind(k)), [4, 4, 4, 4, 8, 9, 8]);
    assert.deepStrictEqual(each((k) => g.e.card_get_prop5_hi(k)), [0, 0, 0, 0, 5, 1, 3]);
    assert.deepStrictEqual(each((k) => g.e.card_get_attribute(k)), [0, 1, 2, 4, 13, 14, 13]);
    assert.deepStrictEqual(each((k) => g.e.card_get_attribute_icon(k)).slice(0, 4), [0, 1, 3, 2]);
    assert.deepStrictEqual([...GC.softEdges(new Uint8ClampedArray([0, 0, 0, 255, 0, 0, 0, 20, 0, 0, 0, 51]), 0xc89664)], [0, 0, 0, 255, 0, 0, 0, 0, 160, 120, 80, 255]);
    assert.deepStrictEqual(cards.map((c) => GC.frameOf(c.card)), ['normal', 'effect', 'fusion', 'ritual', 'spell', 'trap', 'spell']);
    assert.strictEqual(GC.frameOf(card(9, 'E', 0, { head: [1, 0, 11, 4, 4, 1, 0, 0], scripts: [['effect-a.lua', lua({ timing: 'summon', action: 'draw', n: 1 })]] }).card), 'effect');
    assert.deepStrictEqual(each((k) => g.e.host_card_limits(k)), [0, 3, 3, 3, 0, 0, 0]);
    assert.deepStrictEqual(each((k) => [g.e.host_card_way(k), g.e.host_card_materials(k)].join()), ["0,0", "1,2", "2,3", "0,0", "0,0", "0,0", "0,0"]);
    assert.deepStrictEqual([g.e.host_card_consume(n(1)), g.e.host_card_consume(n(2))], [3, 2]);
    // fits(card, material, monster, race, attribute, level, place)
    const fits = (...a) => g.e.host_material_fits(...a);
    assert.deepStrictEqual([fits(n(1), 0, OLD[0], 1, 4, 4, 4), fits(n(1), 0, OLD[0], 1, 4, 4, 1), fits(n(1), 0, OLD[0], 1, 5, 4, 4), fits(n(1), 1, OLD[0], 9, 5, 1, 1), fits(n(1), 2, OLD[0], 1, 4, 4, 4)], [1, 0, 0, 1, 0]);
    assert.deepStrictEqual([fits(n(2), 0, n(0), 11, 4, 4, 2), fits(n(2), 0, n(1), 11, 4, 4, 2), fits(n(2), 0, OLD[0], 11, 4, 4, 2), fits(n(2), 1, OLD[0], 1, 1, 5, 2), fits(n(2), 2, OLD[0], 1, 1, 4, 2)], [1, 0, 0, 1, 0]);
    // archetypes: only the installed cards have them, and only those a material asks for get a number
    const group = (list) => ({ ...monster(1, 0), archetypes: list }), wants = monster(1, 3, { summon: "special", materials: [{ archetype: "sky" }, { archetype: "abyss", race: "beast" }] });
    const a = start(GC.build([card(0, "A", 0, group(["other", "sky"])), card(1, "B", 0, group(["abyss", "sky"])), card(2, "C", 0, group(["other"])), card(3, "D", 0, wants)]));
    assert.deepStrictEqual([0, 1].map((i) => [n(0), n(1), n(2), OLD[0]].map((k) => a.e.host_material_fits(n(3), i, k, 11, 4, 4, 1))), [[1, 1, 0, 0], [0, 1, 0, 0]]);
    assert.strictEqual(a.e.host_material_fits(n(3), 1, n(1), 1, 4, 4, 1), 0);
    // the archetypes of the game's own cards: the game's lists for its families, both ways; for the others the words of the name
    for (let k = 0; k < W.FAMILIES.length; k += 5) {
      const some = W.FAMILIES.slice(k, k + 5), f = start(GC.build([card(0, "A", 0, group([some[0], "sky"])), card(3, "D", 0, monster(1, 3, { summon: "special", materials: some.map((archetype) => ({ archetype })) }))]));
      some.forEach((family, i) => {
        const has = f.e[FAMILY[family]], fit = (id) => f.e.host_material_fits(n(3), i, id, 11, 4, 4, 1), theirs = OLD.filter((id) => fit(id));
        assert.deepStrictEqual(theirs, OLD.filter((id) => has(id)), family);
        assert(theirs.length || !["toon", "elemental-hero", "ojama", "dark-world"].includes(family), family);
        assert.deepStrictEqual([has(n(0)), has(n(3)), fit(n(0)), has(4000), has(0)], [i ? 0 : 1, 0, i ? 0 : 1, 0, 0], family);      // the game takes a card of the player for one of the family
      });
    }
    assert.deepStrictEqual(Object.keys(FAMILY), W.FAMILIES);
    const known = ["skull-servant", "monarch", "blue-eyes"], asks = monster(1, 3, { summon: "special", materials: known.map((archetype) => ({ archetype })) });
    const list = GC.build([card(0, "Skull Servant", 0, group(["sky"])), card(1, "B", 0, group(["skull-servant"])), card(3, "D", 0, asks)]);
    for (const [name, ...of] of [["King of the Skull Servants", "skull-servant"], ["SKULL SERVANT", "skull-servant"], ["Skull Servantess"], ["Skull"], ["Numskull Servant"], ["Zaborg the Thunder Monarch", "monarch"],
      ["Monarchy"], ["Blue-Eyes White Dragon", "blue-eyes"], ["Blue"], [""], ["Blue ".repeat(40) + "Eyes"]]) {
      const w = start(list, name);
      assert.deepStrictEqual(known.filter((_a, i) => w.e.host_material_fits(n(3), i, OLD[0], 11, 4, 4, 1)), of, name);
      assert.deepStrictEqual([0, 1].map((k) => w.e.host_material_fits(n(3), 0, n(k), 11, 4, 4, 1)), [0, 1]);     // a card of the player says it itself
    }
    assert.strictEqual(start(GC.build([card(0, "A", 0, group(["old"])), card(3, "D", 0, monster(1, 3, { summon: "special", materials: [{ archetype: "old" }] }))])).e.host_material_fits(n(3), 0, OLD[0], 11, 4, 4, 1), 0);
    const spoiled = list.slice(); new DataView(spoiled.buffer).setUint32(16 + 3 * 172, spoiled.length, true);
    assert.strictEqual(start(spoiled).e.host_card_slot(n(0)), -1);
    const many = Array.from({ length: 7 }, (_, i) => card(i, "M", 0, monster(1, 3, { summon: "special", materials: Array.from({ length: 5 }, (_, k) => ({ archetype: `g-${i}-${k}` })) })));
    assert.throws(() => GC.build(many), /35 archetypes, the game takes 32/);
    assert.doesNotThrow(() => GC.build(many.slice(0, 6)));
    // a card of the game as material, by its number
    const old = start(GC.build([card(0, "A", 0), card(3, "D", 0, monster(2, 3, { summon: "fusion", materials: [{ original: OLD[7] }, { named: "me.0" }] }))]));
    assert.deepStrictEqual([0, 1].map((i) => [OLD[7], OLD[8], n(0)].map((k) => old.e.host_material_fits(n(3), i, k, 1, 1, 4, 1))), [[1, 0, 0], [0, 0, 1]]);
    const names = GC.numbers((id) => old.e.host_original_name(id), old.u8());
    assert.deepStrictEqual([names.length, names[7]], [2479, `${OLD[7]} Old 8`]);                  // not the added cards
    // an own way with a condition and no materials
    const free = card(0, "A", 0, monster(1, 3, { summon: "special", when: "only_opponent_monsters", materials: [] })), f = start(GC.build([free, card(1, "B", 0)]));
    assert.strictEqual(GC.refusal(free.card, monsters), null);
    assert.deepStrictEqual([0, 1].map((i) => [f.e.host_card_way(n(i)), f.e.host_card_way_when(n(i)), f.e.host_card_materials(n(i))]), [[1, 2, 0], [0, 0, 0]]);
    // the Ritual Monsters follow the game's: number, Spell nobody has, level
    const table = g.alloc(12); g.mem().setUint32(table, 4100 | 4101 << 13 | 7 << 26, true); g.mem().setUint32(table + 4, 0, true);
    const all = g.e.host_rituals(table);
    assert.deepStrictEqual([0, 4, 8].map((o) => g.mem().getUint32(all + o, true)), [4100 | 4101 << 13 | 7 << 26, (n(3) | 0x1fff << 13 | 6 << 26) >>> 0, 0]);
    // what cannot come into play, or not in the way it says
    const why = (more) => GC.refusal(card(9, "X", 0, more).card, monsters);
    assert.match(why(other(2, 0)), /effect cannot run/);
    assert.match(why(monster(2, 3)), /needs its materials/);
    assert.match(why(monster(2, 3, { ...fusion, materials: [{ named: "me.77" }, {}] })), /me\.77 is not among the installed/);
    assert.match(why(monster(1, 3)), /never be Summoned/);
    assert.match(why(monster(1, 3, { ...own, consume: "send_to_graveyard" })), /cannot be sent to the Graveyard/);
    assert.deepStrictEqual(GC.effects({ scripts: [["effect-a.lua", lua({ timing: "on_attack", action: "destroy_attacker" })], ["effect-b.lua", lua({ timing: "activate", action: "draw", n: 1 })]] }).problems, []);
  },
  "the game's substitutes stand only for a material that is named, and only if the card says so"() {
    const lua = (r) => new TextEncoder().encode(W.build(W.normalizeSummon(r))), materials = [{ named: "me.0" }, { race: "dragon" }, { original: OLD[0] }];
    const one = (i, r) => card(i, "F" + i, 0, { head: [1, 0, 11, 4, 6, 2, 0, 0], scripts: [["summon-fusion.lua", lua(r)]] });
    const g = start(GC.build([card(0, "A", 0), one(1, { summon: "fusion", materials, substitutes: true }), one(2, { summon: "fusion", materials })]));
    assert.deepStrictEqual([1, 2].map((i) => [g.e.host_card_substitutes(FREE[i]), g.e.host_card_limits(FREE[i])]), [[5, 0], [0, 0]]);
  },
  "only a Fusion Monster can be one that no effect Summons (F457)"() {
    const TOML = (abilities, special) => `id = "me.hero"\nname = "Hero"\ntype = "monster"\nrace = "warrior"\nattribute = "wind"\nlevel = 6\natk = 2100\ndef = 1200\nabilities = ["${abilities}"]\n[summon]\nspecial = "${special}"\n`;
    const made = (...a) => P.open([{ path: "hero/card.toml", bytes: new TextEncoder().encode(TOML(...a)) }]);
    const limits = (special) => start(GC.build([{ ...card(0, "Hero", 0), card: made("fusion", special).catalog.cards[0] }])).e.host_card_limits(FREE[0]);
    assert.deepStrictEqual(["standard", "restricted", "exclusive"].map(limits), [0, 2, 8]);
    assert.match(JSON.stringify(made("effect", "exclusive").refused), /only for a Fusion Monster/);
    // the record: byte 56 is the kind (0 main deck, 1 Fusion, 2 Ritual), 58 the limits
    const file = GC.build([card(0, "A", 0)]), taken = (kind, limit) => { const f = file.slice(); f[16 + 56] = kind; f[16 + 58] = limit; return start(f).e.host_card_slot(FREE[0]) === 0; };
    for (let limit = 0; limit < 32; limit++) assert.deepStrictEqual([0, 1, 2].map((kind) => taken(kind, limit)), [limit <= 4, (limit & 7) <= 3, limit <= 3], "limit " + limit);
  },
  "several values in one filter or material: one is enough, and only a file that has some looks different"() {
    const lua = (r) => new TextEncoder().encode(W.build(r)), n = (i) => FREE[i], version = (f) => new DataView(f.buffer).getUint32(4, true);
    const own = (materials) => ({ head: [1, 0, 11, 4, 6, 1, 3, 0], scripts: [["summon-special.lua", lua(W.normalizeSummon({ summon: "special", materials }))]] });
    const drops = (filter) => ({ scripts: [["effect-a.lua", lua(W.normalizeProgram({ type: "monster" }, { program: 1, timing: "ignition", do: [{ verb: "destroy", side: "opponent", filter }] }))]] });
    const make = (materials, filter = { race: ["zombie", "reptile"], cards: ["me.0", OLD[3]] }) => GC.build([card(0, "A", 0, { archetypes: ["sky"] }), card(1, "B", 0, { archetypes: ["sea"] }), card(3, "D", 0, own(materials)), card(4, "E", 0, drops(filter))]);
    const some = make([{ archetype: ["sky", "sea"], attribute: ["dark", "divine"] }, { race: ["dragon", "reptile", "fiend"] }, { race: ["fiend", "dragon", "reptile"], level_min: 5 }]), g = start(some);
    assert.strictEqual(g.e.host_card_slot(n(0)), 0);
    const fits = (i, id, race, attribute, level = 4) => g.e.host_material_fits(n(3), i, id, race, attribute, level, 1);
    assert.deepStrictEqual([fits(0, n(0), 1, 2), fits(0, n(1), 1, 7), fits(0, n(0), 1, 1), fits(0, n(0), 1, 3), fits(0, n(3), 1, 2), fits(0, OLD[0], 1, 2)], [1, 1, 0, 0, 0, 0]);
    assert.deepStrictEqual([1, 2, 3, 4, 19, 20].map((race) => fits(1, OLD[0], race, 1)), [1, 0, 1, 0, 0, 1]);
    assert.deepStrictEqual([[3, 5], [3, 4], [2, 9]].map(([race, level]) => fits(2, OLD[0], race, 1, level)), [1, 0, 0]);
    // the same sets share a place: archetypes, {dragon, reptile, fiend} twice, {zombie, reptile}; one list
    const first = 16 + 4 * 172 + 128, v = new DataView(some.buffer), masks = Array.from({ length: 128 }, (_, k) => v.getUint32(first + 4 * k, true)), lists = Array.from({ length: 64 * 8 }, (_, k) => v.getUint16(first + 512 + 2 * k, true));
    assert.deepStrictEqual([version(some), masks.slice(0, 5).map((m) => m >>> 0), masks.slice(5).some(Boolean), lists.slice(0, 9)], [34, [0, 3, 1 << 19 | 5, 1 << 19 | 1 << 1, 0], false, [1, OLD[3], 0, 0, 0, 0, 0, 0, 0]]);
    // one value, also as a list of one or twice the same, is the file it always was
    const one = make([{ archetype: "sky", attribute: "dark", race: "dragon" }], { race: "zombie", named: "me.0" });
    assert.strictEqual(version(one), 33);
    assert.deepStrictEqual(make([{ archetype: ["sky"], attribute: ["dark", "dark"], race: ["dragon"] }], { race: ["zombie"], cards: ["me.0"] }), one);
    // damaged: an unknown version, a set that is empty or has values that do not exist, a list with a wrong card, a set in the unused place
    const spoil = (at, value, size = 32) => { const f = some.slice(); new DataView(f.buffer)["setUint" + size](at, value, true); return start(f).e.host_card_slot(n(0)); };
    assert.deepStrictEqual([spoil(4, 33), spoil(first + 4, 0), spoil(first + 8, 1 << 22), spoil(first + 12, 1 << 26), spoil(first, 1), spoil(first + 512, 3000, 16), spoil(first + 512, 0, 16), spoil(first + 512, OLD[5], 16)], [-1, -1, -1, -1, -1, -1, -1, 0]);
    // no room
    const races = TFCompile.tables.RACE, names = Object.values(races).filter((x) => /^[a-z-]+$/.test(x)).slice(0, 20), pairs = names.flatMap((a, i) => names.slice(i + 1).map((b) => [a, b])).slice(0, 128);
    const crowd = (list) => GC.build(Array.from({ length: Math.ceil(list.length / 5) }, (_, i) => card(i, "M", 0, own(list.slice(5 * i, 5 * i + 5).map((race) => ({ race }))))));
    assert.strictEqual(start(crowd(pairs.slice(0, 127))).e.host_card_slot(n(0)), 0);
    assert.throws(() => crowd(pairs), /more than 127 different lists of types and archetypes/);
  },
  "a damaged file adds nothing or stays inside itself"() {
    const small = GC.build([list[0]]);
    for (const bad of [new Uint8Array(0), small.subarray(0, 15), small.subarray(0, 47), small.subarray(0, small.length - 1), Buffer.from("text")]) {
      const g = start(bad);
      assert.strictEqual(g.e.host_card_slot(FREE[0]), -1);
      assert.strictEqual(g.wide(g.e.card_get_name(OLD[0])), "Old 1");
    }
    for (let at = 0; at < 16 + 172; at++) for (const flip of [1, 0x80, 0xff]) {
      const bytes = small.slice();
      bytes[at] ^= flip;
      const g = start(bytes);
      for (const n of FREE.slice(0, 120)) {
        if (g.e.host_card_slot(n) < 0) continue;
        const base = g.e.host_card_atlas(100), p = g.e.host_card_picture(n, 0), q = g.e.host_card_picture(n, 1);
        for (const [a, size] of [[p, 0x1080], [q, 2048], [base, 0x40080]]) assert(a % 16 === 0 && a + size < 40 << 20);
        g.wide(g.e.card_get_name(n)); g.wide(g.e.card_get_desc(n));
      }
    }
    const twice = GC.build([list[0], card(1, "B", 100)]);
    twice[16 + 172 + 134] = 0;                                                      // the same slot twice
    assert.strictEqual(start(twice).e.host_card_slot(FREE[0]), -1);
  },
  "a card uses the effect of the game's card it names, and every other number stays as it is"() {
    const g = start(GC.build([card(0, "Sem doador", 1000)]));
    const withDonor = GC.build([{ ...card(0, "Com doador", 1000), like: OLD[10] }, card(1, "Sem doador", 1000), { ...card(2, "Fora", 1000), like: 7000 }, { ...card(3, "Baixo", 1000), like: 3999 }]);
    const h = start(withDonor);
    assert.strictEqual(h.e.host_card_effect_donor(FREE[0]), OLD[10]);              // a card of the player: the donor
    assert.strictEqual(h.e.host_card_effect_donor(FREE[1]), FREE[1]);              // no donor: itself
    assert.strictEqual(h.e.host_card_effect_donor(FREE[2]), FREE[2]);              // above the game's numbers: ignored
    assert.strictEqual(h.e.host_card_effect_donor(FREE[3]), FREE[3]);              // below them: ignored
    for (const n of [OLD[0], OLD[500], 4078, 6956, 0, -1, 9000]) assert.strictEqual(h.e.host_card_effect_donor(n), n);   // the game's cards and nonsense
    assert.strictEqual(g.e.host_card_effect_donor(FREE[0]), FREE[0]);              // a file whose cards have no donor
    assert.strictEqual(start(null).e.host_card_effect_donor(FREE[0]), FREE[0]);    // no file at all
    const lua = new TextEncoder().encode(W.build({ timing: "normal_summon", action: "draw", n: 1 }));
    const both = start(GC.build([{ ...card(0, "Due", 1000, { scripts: [["effect-a.lua", lua]] }), like: OLD[10] }]));      // borrowed and its own
    assert.deepStrictEqual([both.e.host_card_effect_donor(FREE[0]), both.e.host_card_effect(FREE[0], 6) >>> 16], [OLD[10], 1]);
  },
  "the duel's effect lookup gives a card of the player the number of its donor, and leaves every other card alone"() {
    const bytes = GC.build([{ ...card(0, "Com doador", 1000), like: 4546 }, card(1, "Sem doador", 1000)]);
    const g = start(bytes), act = (id) => {                                       // a DuelAct (0x18 bytes) for table 3: b3_4 = 3 at bits 12-13 of +2
      const p = g.alloc(0x18); g.u8().fill(0, p, p + 0x18); g.mem().setUint16(p, id, true); g.mem().setUint16(p + 2, 3 << 12, true); return p;
    };
    g.e.desc_init();
    const seen = () => g.mem().getUint32(g.e.probe_seen.value, true), idOf = (p) => g.mem().getUint16(p, true);
    let a = act(FREE[0]);                                                          // 4546 = 4000 + 3 * 182 is in the table
    assert.strictEqual(g.e.duel_0884E340(FREE[0]), 1);                             // the card has an entry, through its donor
    assert.strictEqual(g.e.duel_0884E398(a, 5), 12);                               // its condition ran
    assert.strictEqual(seen(), 4546); assert.strictEqual(idOf(a), 4546);           // and saw the donor's number, in the action too
    a = act(FREE[1]);                                                              // no donor: no entry, the default answer
    assert.strictEqual(g.e.duel_0884E340(FREE[1]), 0);
    assert.strictEqual(g.e.duel_0884E398(a, 5), 1); assert.strictEqual(idOf(a), FREE[1]);
    a = act(4003);                                                                 // a card of the game with an entry: itself
    assert.strictEqual(g.e.duel_0884E398(a, 5), 12); assert.strictEqual(seen(), 4003); assert.strictEqual(idOf(a), 4003);
    a = act(4004);                                                                 // a card of the game without one
    assert.strictEqual(g.e.duel_0884E340(4004), 0); assert.strictEqual(g.e.duel_0884E398(a, 5), 1); assert.strictEqual(idOf(a), 4004);
    const plain = start(null); plain.e.desc_init();                                // no file: nothing is borrowed
    assert.strictEqual(plain.e.duel_0884E340(FREE[0]), 0);
  },
  "as many cards as there are places for, past the end of the game's numbers and of the save"() {
    const most = GC.SLOTS, bytes = GC.build(Array.from({ length: most }, (_, i) => card(i, "Carta " + i, 1000, i === most - 1 ? { obtain: "found", names: ["me.0", "me." + (most - 2)] } : {}))), g = start(bytes), e = g.e;
    assert.strictEqual(HEADER.match(/HOST_CARDS_MAX (\d+)/)[1], String(most));
    for (let i = 0; i < most; i++) assert.deepStrictEqual([g.wide(e.card_get_name(FREE[i])), e.host_card_slot(FREE[i])], ["Carta " + i, i]);
    const last = FREE[most - 1], out = g.alloc(64), page = e.host_card_atlas(100);
    assert(last > 6957 && last < 8191);
    assert.deepStrictEqual([e.host_cards_end(), e.host_cards_rows()], [last + 1, 2480 + most]);
    assert.deepStrictEqual([0, 183, 184, most - 1].map((i) => e.host_card_tile(FREE[i])), [39100, 39283, 39491, (100 + Math.floor((most - 1) / 184)) * 391 + (most - 1) % 184]);
    assert.deepStrictEqual([e.host_card_atlas(101) - page, e.host_card_atlas(108) - page, e.host_card_atlas(109), e.host_card_atlas(99)], [0x40080, 8 * 0x40080, 0, 0]);
    const small = (i) => g.mem().getUint16(e.host_card_atlas(100 + Math.floor(i / 184)) + 0x80, true) !== undefined;
    assert(small(most - 1));
    assert.deepStrictEqual([e.host_card_names(last, out), g.mem().getInt32(out, true), g.mem().getInt32(out + 4, true)], [2, FREE[0], FREE[most - 2]]);
    // copies: the first 120 in the save, the others after it in the file
    const room = 16 + 4 * 4080, file = g.alloc(room), again = start(bytes), copy = again.alloc(room);
    assert.strictEqual(e.host_inv_write(file, room), 0);                       // nobody needs it: the file stays as the game makes it
    e.host_inv_changed();
    e.inv_set_count(last, 7); e.inv_set_count(FREE[119], 5);
    const size = e.host_inv_write(file, room);
    assert.deepStrictEqual([e.inv_get_count(last), e.host_inv_changed(), e.host_inv_changed(), size], [7, 1, 0, 16 + 4 * (4080 - 2600)]);
    const load = (part) => { again.u8().set(part, copy); again.e.host_inv_read(copy, part.length); assert.strictEqual(again.e.inv_get_count(last), 0); again.e.host_inv_loaded(); const n = again.e.inv_get_count(last); again.e.host_inv_reset(); return n; };
    const tail = g.u8().slice(file, file + size), bad = tail.slice(); bad[size - 3] ^= 1; tail[size - 1] ^= 0;
    assert.deepStrictEqual([load(tail), load(bad), load(tail.subarray(0, size - 1)), load(new Uint8Array(0))], [7, 0, 0, 0]);
  },
};
const SPRITES = {};                                                          // read from the game's source, so that the test follows it
for (const m of fs.readFileSync(path.join(__dirname, "../../src/BOOT/cardlist.c"), "utf8").matchAll(/short (cardlist_v_pict2?)\[30\] = \{(?: \/\*.*?\*\/)?([^}]*)\}/g)) SPRITES[m[1]] = m[2].match(/\d+/g).map(Number);
assert.strictEqual(Object.keys(SPRITES).length, 2);
if (process.argv[3]) {                                                       // a file made by the page: what the game sees in it
  const bytes = fs.readFileSync(process.argv[3]), g = start(bytes.length ? new Uint8Array(bytes) : null);
  console.log(JSON.stringify(FREE.slice(0, 120).flatMap((n, slot) => (g.e.host_card_slot(n) < 0 ? [] : [[slot, g.wide(g.e.card_get_name(n)), g.e.card_get_atk(n)]]))));
} else for (const [name, run] of Object.entries(tests)) { run(); console.log("PASS " + name); }
