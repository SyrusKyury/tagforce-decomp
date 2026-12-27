/* TFDisc: the cards of the game, read in the browser from the disc image of its owner: names, texts, values, passwords and pictures.
 *
 *   TFDisc.read(file) -> what is kept: { version, info, h, m } (ArrayBuffers); throws an Error that says what is wrong
 *   TFDisc.open(kept) -> { cards: Map(number -> card), byPassword: Map, thumb(number), art(number) }
 *      card: { number, name, description, head, atk, def, password, frame, ability, token, scripts: [] }, as the page decodes a card of its own
 *      (head: compile_catalog.js), so that TFFace draws both. thumb: { width, height, rgba } of the whole card, 64 x 64 for a card of 108 x 154;
 *      art: its picture, 78 x 78. Both null when there is none
 *   TFDisc.load() -> what open gives for the disc chosen before, or null; TFDisc.choose(file): reads and keeps one; TFDisc.forget()
 *
 * Nothing of it leaves the browser: only the tables and the two files of pictures are kept, in a database of this page. Formats: src/BOOT/card_db.c,
 * src/BOOT/cip.c, tools/ehp.py, tools/cip.py. No DOM: it runs in Node for its tests, without load, choose and forget. */
"use strict";
const TFDisc = (() => {
  const VERSION = 1, FIRST = 4000, SECTOR = 2048;
  const u16 = (d, o) => d[o] | d[o + 1] << 8, u32 = (d, o) => (d[o] | d[o + 1] << 8 | d[o + 2] << 16 | d[o + 3] << 24) >>> 0;
  const latin = (d, from, to) => String.fromCharCode(...d.subarray(from, to));
  const NO_DISC = "This is not the .iso of the game.";

  // ---- the disc: ISO 9660
  async function at(file, from, length) {
    if (from + length > file.size) { throw new Error("The .iso is cut off: it ends before one of its files."); }
    return new Uint8Array(await file.slice(from, from + length).arrayBuffer());
  }
  async function folder(file, lba, size) {
    if (size > 1 << 22) { throw new Error(NO_DISC); }
    const d = await at(file, lba * SECTOR, size), out = new Map();
    for (let o = 0; o < size;) {
      if (!d[o]) { o = (Math.floor(o / SECTOR) + 1) * SECTOR; continue; }
      const name = latin(d, o + 33, o + 33 + d[o + 32]).replace(/;\d+$/, "").toLowerCase();
      out.set(name, { lba: u32(d, o + 2), size: u32(d, o + 10), folder: Boolean(d[o + 25] & 2) });
      o += d[o];
    }
    return out;
  }
  async function read(file) {
    if (file.size < 17 * SECTOR) { throw new Error(NO_DISC); }
    const head = await at(file, 16 * SECTOR, SECTOR);
    if (head[0] !== 1 || latin(head, 1, 6) !== "CD001") { throw new Error(/\.cso$/i.test(file.name || "") ? "A .cso is packed: unpack it to an .iso first." : NO_DISC); }
    const root = await folder(file, u32(head, 158), u32(head, 166));
    const inside = async (...path) => {
      let list = root;
      for (const name of path) { const e = list.get(name); if (!e || !e.folder) { throw new Error("This disc is another game: it has no " + path.join("/") + "."); } list = await folder(file, e.lba, e.size); }
      return list;
    };
    const tables = await inside("psp_game", "usrdir", "duelsys"), pictures = await inside("psp_game", "usrdir", "card");
    const code = ["eng", "ita", "fra", "ger", "spa", "jpn"].find((c) => tables.has(`cardinfo_${c}.ehp`));
    if (!code) { throw new Error("This disc is another game: it has no list of cards."); }
    const letter = code === "ger" ? "g" : code === "jpn" ? "j" : code[0];
    const take = async (e) => (e ? (await at(file, e.lba * SECTOR, e.size)).buffer : null);
    const kept = { version: VERSION, info: await take(tables.get(`cardinfo_${code}.ehp`)), h: await take(pictures.get(`cardh_${letter}.cip`)), m: await take(pictures.get(`cardm_${letter}.cip`)) };
    if (!open(kept).cards.size) { throw new Error("No card of this disc can be read."); }
    return kept;
  }

  // ---- the tables
  function archive(d) {
    if (latin(d, 0, 3) !== "EHP") { throw new Error("The list of cards of this disc cannot be read."); }
    const n = u32(d, 12), out = new Map();
    for (let i = 0; i < n; i++) {
      const name = u32(d, 16 + 8 * i), from = u32(d, 20 + 8 * i);
      let end = name;
      while (d[end]) { end++; }
      const size = d[3] >= 3 ? u32(d, end + 1) : (i + 1 < n ? u32(d, 28 + 8 * i) : u32(d, 4)) - from;
      out.set(latin(d, name, end), d.subarray(from, from + size));
    }
    return out;
  }
  /* A text without the readings of "$Rbase(reading)", as wtext_strip_tags */
  function words(d, o) {
    let out = "", ruby = false;
    for (; o + 1 < d.length; o += 2) {
      let c = u16(d, o);
      if (c === 0) { break; }
      if (c === 36) { o += 2; c = u16(d, o); if (c === 82) { ruby = true; continue; } }
      if (ruby && c === 40) { while (o + 1 < d.length && u16(d, o) !== 41) { o += 2; } ruby = false; continue; }
      out += String.fromCharCode(c);
    }
    return out;
  }
  /* The kinds of a card in the game -> [frame, ability]. 9 a Token, 10 to 12 the Egyptian Gods, 13 a Spell, 14 a Trap */
  const KINDS = { 0: ["normal"], 1: ["effect"], 2: ["fusion"], 3: ["fusion"], 4: ["ritual"], 5: ["ritual"], 6: ["effect", "toon"], 7: ["effect", "spirit"], 8: ["effect", "union"], 9: ["token"], 10: ["effect"], 11: ["effect"], 12: ["effect"], 13: ["spell"], 14: ["trap"] };
  const SUBTYPES = [0, 6, 3, 2, 1, 4, 5];               // the icon of a Spell or Trap in the game -> the subtype of the catalog

  function open(kept) {
    if (!kept || kept.version !== VERSION) { return null; }
    const files = archive(new Uint8Array(kept.info)), cards = new Map(), byPassword = new Map();
    const file = (start) => { const name = [...files.keys()].find((n) => n.startsWith(start)); if (!name) { throw new Error("The list of cards of this disc has no " + start + "."); } return files.get(name); };
    const names = file("CARD_Name_"), index = file("CARD_Indx_"), texts = file("CARD_Desc_"), values = file("CARD_Prop"), ids = file("CARD_IntID"), passwords = file("CARD_Pass");
    for (let k = 0; 2 * k + 1 < ids.length; k++) {
      const row = u16(ids, 2 * k), number = FIRST + k;
      if (!row || 8 * row + 8 > values.length || 8 * row + 8 > index.length) { continue; }
      const a = u32(values, 8 * row), b = u32(values, 8 * row + 4), [frame, ability] = KINDS[b & 15] || [];
      if (!(a >>> 31) || !frame) { continue; }
      const monster = b % 16 < 13, stat = (n) => (n === 0x1FF ? -1 : 10 * n), name = words(names, u32(index, 8 * row));
      if (!name) { continue; }
      const effect = [1, 3, 5, 6, 7, 8, 10, 11, 12].includes(b & 15);
      const card = { number, name, description: words(texts, u32(index, 8 * row + 4)), frame, ability, token: frame === "token", scripts: [],
        head: [monster ? 1 : (b & 15) - 11, monster ? 0 : SUBTYPES[b >>> 12 & 7] || 0, monster ? b >>> 15 & 31 : 0, monster ? b >>> 4 & 15 : 0, monster ? b >>> 8 & 15 : 0, (effect ? 1 : 0) | (frame === "fusion" ? 2 : 0) | (frame === "ritual" ? 4 : 0), 0, 0],
        atk: monster ? stat(a >>> 13 & 0x1FF) : 0, def: monster ? stat(a >>> 22 & 0x1FF) : 0, password: 4 * row + 4 <= passwords.length ? u32(passwords, 4 * row) : 0 };
      cards.set(number, card);
      if (card.password && !byPassword.has(card.password)) { byPassword.set(card.password, number); }
    }
    const small = kept.m && new Uint8Array(kept.m), large = kept.h && new Uint8Array(kept.h);
    return {
      cards, byPassword,
      thumb: (number) => { const s = small && slot(small, number); return s ? { width: 64, height: 64, rgba: dxt1(s, 64, 64) } : null; },
      art: (number) => { const s = large && slot(large, number), p = s && pixels(s); return p ? joined(p) : null; },
    };
  }

  // ---- the pictures
  /* The bytes of the first picture of a card in a .cip, null when it has none. */
  function slot(d, number) {
    const first = u32(d, 0x14), last = u32(d, 0x18), table = u32(d, 0x1C), size = u32(d, 0x20) * SECTOR;
    if (number < first || number > last) { return null; }
    let chunk = u32(d, table + 8 * (number - first));
    if (chunk >>> 31) { chunk = u32(d, chunk & 0x7FFFFFFF) & 0x7FFFFFFF; }                 // several pictures: the first of its list
    const from = chunk * SECTOR;
    return chunk && from + size <= d.length ? d.subarray(from, from + size) : null;
  }
  /* DXT1 as the PSP has it: the indices first, then the two colors. */
  function dxt1(d, w, h) {
    const out = new Uint8ClampedArray(w * h * 4), wide = (c) => [(c >> 11) * 255 / 31, (c >> 5 & 63) * 255 / 63, (c & 31) * 255 / 31, 255], mix = (a, b, k, n) => a.map((x, i) => (i === 3 ? 255 : ((n - k) * x + k * b[i]) / n));
    for (let i = 0; i < w * h / 16 && 8 * i + 8 <= d.length; i++) {
      const bits = u32(d, 8 * i), c0 = u16(d, 8 * i + 4), c1 = u16(d, 8 * i + 6), a = wide(c0), b = wide(c1);
      const colors = c0 > c1 ? [a, b, mix(a, b, 1, 3), mix(a, b, 2, 3)] : [a, b, mix(a, b, 1, 2), [0, 0, 0, 0]];
      const x = i % (w / 4) * 4, y = Math.floor(i / (w / 4)) * 4;
      for (let k = 0; k < 16; k++) { out.set(colors[bits >>> 2 * k & 3], ((y + (k >> 2)) * w + x + (k & 3)) * 4); }
    }
    return out;
  }
  /* The image of a .gim with DXT1 pixels of 128 x 64, the only kind these files have; null for another one. */
  function pixels(d) {
    if (latin(d, 0, 4) !== "MIG.") { return null; }
    for (let o = 0x10; o + 16 <= d.length;) {
      const id = u16(d, o), size = u32(d, o + 4);
      if (id === 4) { const h = o + 16; return u16(d, h + 4) === 8 && u16(d, h + 8) === 128 && u16(d, h + 10) === 64 ? dxt1(d.subarray(h + u32(d, h + 0x1C)), 128, 64) : null; }
      if (!size) { return null; }
      o += id === 2 || id === 3 ? 16 : size;
    }
    return null;
  }
  /* The picture of 78 x 78, which the texture has in three pieces: [x, y in the picture, width, height, x, y in the texture] (PIECES of game_cards.js) */
  function joined(texture) {
    const out = new Uint8ClampedArray(78 * 78 * 4);
    for (const [x, y, w, h, tx, ty] of [[0, 0, 78, 60, 0, 0], [0, 60, 48, 18, 80, 0], [48, 60, 30, 18, 80, 20]]) {
      for (let r = 0; r < h; r++) { out.set(texture.subarray(((ty + r) * 128 + tx) * 4, ((ty + r) * 128 + tx + w) * 4), ((y + r) * 78 + x) * 4); }
    }
    return { width: 78, height: 78, rgba: out };
  }

  // ---- what this browser keeps
  function store(mode, work) {
    return new Promise((resolve, reject) => {
      const request = indexedDB.open("tagforce-disc", 1);
      request.onupgradeneeded = () => request.result.createObjectStore("disc");
      request.onerror = () => reject(request.error);
      request.onsuccess = () => {
        const db = request.result, t = db.transaction("disc", mode), asked = work(t.objectStore("disc"));
        t.oncomplete = () => { db.close(); resolve(asked.result); };
        t.onerror = t.onabort = () => { db.close(); reject(t.error || new Error("the browser refused to store it")); };
      };
    });
  }
  let opened;
  async function load() {
    if (opened === undefined) { try { opened = open(await store("readonly", (s) => s.get("cards"))); } catch (e) { opened = null; } }
    return opened;
  }
  /* -> [what open gives, whether the browser keeps it] */
  async function choose(file) {
    const kept = await read(file);
    opened = open(kept);
    try { await store("readwrite", (s) => s.put(kept, "cards")); return [opened, true]; } catch (e) { return [opened, false]; }
  }
  async function forget() { opened = null; await store("readwrite", (s) => s.delete("cards")); }
  return { read, open, load, choose, forget };
})();
if (typeof module !== "undefined" && module.exports) { module.exports = TFDisc; }
