/* TFDisc: what the editor can read from the author's own disc of the game, if he gives it: texts, values and passwords of the cards as this game has them, and its
 * small pictures. Without it everything works as before, with card_facts.js and web_art.js. Nothing of the disc leaves the browser: the two files that are
 * needed are kept in a database of this page, so the disc is asked for once.
 *
 *   TFDisc.take(file)      -> reads an .iso; { cards } how many; an Error that says why not
 *   TFDisc.facts()         -> a promise of { cards, byPassword } as TFFacts.load gives them, or null without a disc
 *   TFDisc.image(number)   -> a promise of the illustration, 78x78, or null
 *   TFDisc.drop()          -> forgets it
 *   TFDisc.read(cardinfo)  -> the rows for TFFacts.open, from the bytes of duelsys/cardinfo_eng.ehp        (formats: docs/formats.md, CARD-DATABASE.md) */
"use strict";
const TFDisc = (() => {
  const INFO = "duelsys/cardinfo_eng.ehp", ART = "card/cardh_e.cip", FIRST = 4000, SECTOR = 2048;
  const u32 = (d, o) => (d[o] | d[o + 1] << 8 | d[o + 2] << 16 | d[o + 3] << 24) >>> 0, u16 = (d, o) => d[o] | d[o + 1] << 8;
  const bytesOf = async (blob, at, size) => new Uint8Array(await blob.slice(at, at + size).arrayBuffer());

  function store(mode, work) {
    return new Promise((resolve, reject) => {
      const request = indexedDB.open("tagforce-disc", 1);
      request.onupgradeneeded = () => request.result.createObjectStore("files");
      request.onerror = () => reject(request.error);
      request.onsuccess = () => {
        const db = request.result, t = db.transaction("files", mode), r = work(t.objectStore("files"));
        t.oncomplete = () => { db.close(); resolve(r && r.result); };
        t.onerror = t.onabort = () => { db.close(); reject(t.error); };
      };
    });
  }

  /* The place of PSP_GAME/USRDIR/path in an ISO 9660 image. */
  async function find(iso, path) {
    const volume = await bytesOf(iso, 16 * SECTOR, SECTOR);
    if (volume.length < SECTOR || volume[0] !== 1 || String.fromCharCode(...volume.subarray(1, 6)) !== "CD001") { throw new Error("This is not an .iso of a PSP disc. A .cso has to be unpacked first."); }
    let at = u32(volume, 158) * SECTOR, size = u32(volume, 166);
    for (const part of ["PSP_GAME", "USRDIR", ...path.split("/")]) {
      const d = await bytesOf(iso, at, Math.min(size, 1 << 20));
      let next = null;
      for (let o = 0; o + 33 < d.length && !next;) {
        const length = d[o];
        if (!length) { o = (Math.floor(o / SECTOR) + 1) * SECTOR; continue; }       // no record goes over the end of a sector
        const name = String.fromCharCode(...d.subarray(o + 33, o + 33 + d[o + 32])).replace(/;\d+$/, "");
        if (name.toLowerCase() === part.toLowerCase()) { next = [u32(d, o + 2) * SECTOR, u32(d, o + 10)]; }
        o += length;
      }
      if (!next) { throw new Error("This disc is another game, or another version: it has no " + path + "."); }
      [at, size] = next;
    }
    return iso.slice(at, at + size);
  }
  /* The files of an EHP archive: name -> bytes. */
  function unpack(d) {
    const out = {}, n = u32(d, 12);
    if (n < 1 || n > 4096 || 16 + 8 * n > d.length) { throw new Error("The card database of this disc cannot be read."); }
    const places = Array.from({ length: n }, (_, i) => [u32(d, 16 + 8 * i), u32(d, 20 + 8 * i)]), starts = places.map(([, data]) => data).concat(d.length).sort((a, b) => a - b);
    for (const [name, data] of places) {
      let end = name;
      while (d[end]) { end++; }
      out[String.fromCharCode(...d.subarray(name, end))] = d.subarray(data, starts.find((s) => s > data));
    }
    return out;
  }

  const SUBTYPE = [0, 6, 3, 2, 1, 4, 5], KIND = { 1: 1, 2: 2, 3: 3, 4: 4, 5: 5, 6: 1, 7: 1, 8: 1 }, ABILITY = { 6: "toon", 7: "spirit", 8: "union" };      // icons and categories of the game -> a head of compile_catalog.js
  function read(info) {
    const f = unpack(info), prop = f["CARD_Prop.bin"], ids = f["CARD_IntID.bin"], pass = f["CARD_Pass.bin"], index = f["CARD_Indx_E.bin"], names = f["CARD_Name_E.bin"], texts = f["CARD_Desc_E.bin"], rows = [];
    if (![prop, ids, pass, index, names, texts].every(Boolean)) { throw new Error("The card database of this disc cannot be read."); }
    const text = (d, at) => { let end = at; while (end + 1 < d.length && (d[end] || d[end + 1])) { end += 2; } return new TextDecoder("utf-16le").decode(d.subarray(at, end)); };
    for (let k = 0; 2 * k + 1 < ids.length; k++) {
      const i = u16(ids, 2 * k), number = FIRST + k;
      if (!i || 8 * i + 8 > prop.length) { continue; }
      const a = u32(prop, 8 * i), b = u32(prop, 8 * i + 4), kind = b & 15, stat = (v) => (v === 511 ? -1 : v * 10);
      if ((a & 0x1FFF) !== number || kind === 9) { continue; }                      // a Token is no card of a deck
      const head = kind >= 13 ? [kind === 13 ? 2 : 3, SUBTYPE[b >>> 12 & 7] || 0, 0, 0, 0, 0, 0, 0] : [1, 0, b >>> 15 & 31, b >>> 4 & 15, b >>> 8 & 15, KIND[kind] || 0, 0, 0], password = u32(pass, 4 * i);
      rows.push([number, text(names, u32(index, 8 * i)), text(texts, u32(index, 8 * i + 4)), head, head[0] === 1 ? stat(a >>> 13 & 511) : 0, head[0] === 1 ? stat(a >>> 22 & 511) : 0, ABILITY[kind] || "", password ? [password] : []]);
    }
    if (rows.length < 1000) { throw new Error("The card database of this disc cannot be read."); }
    return rows;
  }

  let kept = null;                                                                   // a promise of { facts, art, slots } or null
  const opened = ({ info, art }) => ({ facts: TFFacts.open(read(info)), art, slots: unpack(info)["CARD_IntID.bin"] });
  function there() {
    kept = kept || store("readonly", (s) => s.get("disc")).then((d) => (d ? opened(d) : null)).catch(() => null);
    return kept;
  }
  async function take(file) {
    const found = await find(file, INFO), art = await find(file, ART).catch(() => null);
    const disc = { info: new Uint8Array(await found.arrayBuffer()), art: art && new Uint8Array(await art.arrayBuffer()) }, now = opened(disc);
    kept = Promise.resolve(now);
    pictures.clear();
    let stored = true;
    try { await store("readwrite", (s) => s.put(disc, "disc")); } catch (e) { stored = false; }
    return { cards: now.facts.cards.size, stored };
  }
  async function drop() { kept = Promise.resolve(null); pictures.clear(); try { await store("readwrite", (s) => s.delete("disc")); } catch (e) { /* nothing was kept */ } }
  const facts = async () => { const d = await there(); return d && d.facts; };

  /* DXT1 as the PSP has it: the indices of a block first, then its two colours. */
  function dxt1(d, w, h) {
    const out = new Uint8ClampedArray(w * h * 4), rgb = (v) => [(v >> 11 & 31) * 255 / 31, (v >> 5 & 63) * 255 / 63, (v & 31) * 255 / 31];
    for (let block = 0; block < w * h / 16; block++) {
      const at = 8 * block, bits = u32(d, at), c0 = u16(d, at + 4), c1 = u16(d, at + 6), a = rgb(c0), b = rgb(c1), mix = (x, y, n) => a.map((v, i) => (v * x + b[i] * y) / n);
      const colours = [a, b, ...(c0 > c1 ? [mix(2, 1, 3), mix(1, 2, 3)] : [mix(1, 1, 2), [0, 0, 0]])], x = block % (w / 4) * 4, y = Math.floor(block / (w / 4)) * 4;
      for (let p = 0; p < 16; p++) { out.set([...colours[bits >>> 2 * p & 3], 255], ((y + (p >> 2)) * w + x + (p & 3)) * 4); }
    }
    return out;
  }
  /* The illustration lies in three pieces of the texture (game_cards.js, PIECES). [x, y, w, h, x in the picture, y] */
  const PIECES = [[0, 0, 78, 60, 0, 0], [80, 0, 48, 18, 0, 60], [80, 20, 30, 18, 48, 60]];
  function illustration(art, slot) {
    if (String.fromCharCode(art[0], art[1], art[2]) !== "CIP") { return null; }
    const base = 0x30 + u32(art, 16) + 0x7FF & ~0x7FF, size = u32(art, 32) * 0x800, at = base + slot * size;
    if (!slot || !size || at + 0x80 > art.length) { return null; }
    const all = new Uint8Array(4096), texture = (all.set(art.subarray(at + 0x80, Math.min(art.length, at + 0x80 + 4096))), dxt1(all, 128, 64)), out = new Uint8ClampedArray(78 * 78 * 4);
    for (const [x, y, w, h, to, down] of PIECES) { for (let r = 0; r < h; r++) { out.set(texture.subarray(((y + r) * 128 + x) * 4, ((y + r) * 128 + x + w) * 4), ((down + r) * 78 + to) * 4); } }
    return out;
  }
  const pictures = new Map();
  async function image(number) {
    const d = await there(), k = 2 * (number - FIRST);
    if (!d || !d.art || k < 0 || k + 1 >= d.slots.length) { return null; }
    if (!pictures.has(number)) { const p = illustration(d.art, u16(d.slots, k)); pictures.set(number, p ? createImageBitmap(new ImageData(p, 78, 78)) : Promise.resolve(null)); }
    return pictures.get(number);
  }
  return { take, facts, image, drop, read, illustration, find };
})();
if (typeof module !== "undefined" && module.exports) { module.exports = TFDisc; }
