/* TFDisc: what the editor can read from the author's own disc of the game, if he gives it: texts, values and passwords of the cards as this game has them, and its
 * small pictures. Without it everything works as before, with card_facts.js and web_art.js. Nothing of the disc leaves the browser: the files that are
 * needed are kept in a database of this page, so the disc is asked for once.
 *
 *   TFDisc.take(file)      -> reads an .iso, or a .zip of its files (a .pspstudio project is one); { cards, figures } how many; an Error that says why not
 *   TFDisc.facts()         -> a promise of { cards, byPassword } as TFFacts.load gives them, or null without a disc
 *   TFDisc.image(number)   -> a promise of the illustration, 78x78, or null
 *   TFDisc.busts()         -> a promise of the characters whose big figure the disc has: [[number, name of the file], ...]
 *   TFDisc.bust(name)      -> a promise of that figure for TFView.bust, or null
 *   TFDisc.decks(number)   -> a promise of the decks a character of the game plays in the story: [{ name, card: [{ number, count }], parts, from, to }], from and to null for
 *                             the days that no other line has; [] when the disc has none for him or was given without its program
 *   TFDisc.allDecks()      -> a promise of { character: his decks }, as decks gives them, each with its number
 *   TFDisc.limits()        -> a promise of the banlist a new game begins with: [[number, 0 to 2], ...], or null
 *   TFDisc.poses()         -> a promise of the expressions of each big figure: { character: [{ face, frame }] }, face as a script of the story counts them, frame of its animation
 *   TFDisc.room(name)      -> a promise of the files of a room of the map, "bg_01_01" and so on (room_view.js), or null; rooms() of how many there are
 *   TFDisc.packs()         -> a promise of the 48 booster packs of the shop: [{ number, name, message, price, slots, list: [Common, Rare, Super, Ultra] }], and TFDisc.packPicture(number) -> a canvas
 *   TFDisc.withOwn({ head, clothes, hair })  -> the same of a student of the game with these pieces of the author (TFLooks.piece); TFDisc.only(kind) -> a head, clothes or the hair of the game alone
 *   TFDisc.sprite(who)     -> a promise of how he looks on the map, as a function (direction 1, 3, 5 or 7, step of his walk 0 to 5 or nothing) -> a canvas; TFDisc.FOOT is where he stands in
 *                             it. who: a number, 0 the player. null when the disc is not there or was given before there were sprites
 *   TFDisc.dressed(head, clothes, colour) -> the same for a head of the students, 0 to 9, in a colour, 0 to 9, and clothes: 0 red, 1 yellow, 2 blue, 3 those of the girls
 *   TFDisc.track(number)   -> a promise of the music that a script of the story calls by this number, 1 to 23, the bytes of a RIFF file (ATRAC3+, tune.js), or null
 *   TFDisc.drop()          -> forgets it
 *   TFDisc.read(cardinfo)  -> the rows for TFFacts.open, from the bytes of duelsys/cardinfo_eng.ehp        (formats: docs/formats.md, CARD-DATABASE.md) */
"use strict";
const TFDisc = (() => {
  const INFO = "duelsys/cardinfo_eng.ehp", ART = "card/cardh_e.cip", FIRST = 4000, SECTOR = 2048;
  /* The big figures: number of the character -> field/bustup/bu_<name>.ehp.gz (cl_charas in src/libcharalist/cl_list.c). */
  const BUSTS = { 2: "jdi", 3: "sho", 4: "hyt", 5: "ask", 6: "mab maa", 7: "mis", 8: "ryo", 9: "cro", 10: "dai", 11: "fba fbb", 12: "cmu", 13: "tny", 14: "zrg zmg", 15: "ad3", 16: "tiy tit", 17: "amu", 18: "kgy kgo kgw",
    19: "tai", 20: "mtg", 21: "jun", 22: "moe", 23: "sal", 24: "rei rec", 25: "ani", 26: "oto", 27: "bmg", 28: "sas", 29: "kmz", 30: "sei", 31: "tob tom", 32: "cho", 33: "shg", 35: "kni", 36: "ayu", 37: "boy", 38: "sra", 39: "sam", 40: "daa" };
  const BUST_NAMES = Object.values(BUSTS).join(" ").split(" ");
  const FOOT = [25, 84], TALL = 96;                        // of a picture of 51 x 96
  const PROGRAM = "SYSDIR/BOOT.BIN", STORY = ["script/st01_t01_brain.ehp", "script/st02_t01_brain.ehp"];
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
  async function find(iso, path, top = "USRDIR") {
    const volume = await bytesOf(iso, 16 * SECTOR, SECTOR);
    if (volume.length < SECTOR || volume[0] !== 1 || String.fromCharCode(...volume.subarray(1, 6)) !== "CD001") { throw new Error("This is not an .iso of a PSP disc. A .cso has to be unpacked first."); }
    let at = u32(volume, 158) * SECTOR, size = u32(volume, 166);
    for (const part of ["PSP_GAME", top, ...path.split("/")]) {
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
  /* The same files in a .zip, wherever its USRDIR is: path -> a function that unpacks it. */
  async function listZip(file) {
    const from = Math.max(0, file.size - 65557), tail = await bytesOf(file, from, 65557);
    let end = tail.length - 22;
    while (end >= 0 && u32(tail, end) !== 0x06054b50) { end--; }
    if (end < 0) { throw new Error("This .zip is damaged."); }
    const list = await bytesOf(file, u32(tail, end + 16), u32(tail, end + 12)), out = new Map();
    for (let at = 0; at + 46 <= list.length && u32(list, at) === 0x02014b50;) {
      const method = u16(list, at + 10), packed = u32(list, at + 20), size = u32(list, at + 24), length = u16(list, at + 28), local = u32(list, at + 42);
      const name = new TextDecoder().decode(list.subarray(at + 46, at + 46 + length)), path = /(?:^|\/)(?:USRDIR\/(.+)|(SYSDIR\/BOOT\.BIN))$/i.exec(name.replace(/\\/g, "/"));
      if (path && size) {
        out.set((path[1] || path[2]).toLowerCase(), async () => {
          const head = await bytesOf(file, local, 30), start = local + 30 + u16(head, 26) + u16(head, 28), part = file.slice(start, start + packed);
          if (method === 0) { return part; }
          if (method !== 8) { throw new Error("This .zip is packed in a way that cannot be read here."); }
          return new Response(part.stream().pipeThrough(new DecompressionStream("deflate-raw"))).blob();
        });
      }
      at += 46 + length + u16(list, at + 30) + u16(list, at + 32);
    }
    return out;
  }
  /* path, and the piece of it that is wanted -> a promise of its bytes, for a disc or a .zip; an Error that says why not. */
  async function source(file) {
    const zip = u32(await bytesOf(file, 0, 4).then((d) => (d.length === 4 ? d : new Uint8Array(4))), 0) === 0x04034b50 ? await listZip(file) : null;
    let held = [];                                          // the file that was read in pieces last, unpacked once
    return async (path, from = 0, size = Infinity) => {
      const piece = async (blob) => new Uint8Array(await blob.slice(from, size === Infinity ? blob.size : from + size).arrayBuffer());
      if (!zip && path === PROGRAM) { return piece(await find(file, "BOOT.BIN", "SYSDIR")); }
      if (zip && !zip.has(path.toLowerCase())) { throw new Error("This .zip has no USRDIR/" + path + " of the game."); }
      if (held[0] === path) { return piece(held[1]); }
      const blob = zip ? await zip.get(path.toLowerCase())() : await find(file, path);
      if (size !== Infinity) { held = [path, blob]; }
      return piece(blob);
    };
  }
  /* Where the music of the scripts is in snd/psp_snddat.bin: [[number, offset, size], ...]. The list of all sounds lies in the program (SndBank of src/BOOT/snd_bank.c): "SHDS", how many
     groups and sounds, 8 bytes for each sound, 16 for each group with its size, its offset, and the number of its first sound. The numbers of the scripts: st_remap_8124b0 (src/libstory/s_idmap.c). */
  const TRACKS = [15, 16, 17, 18, 19, 20, 21, 22, 24, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39];
  function readTracks(program) {
    let b = -1;
    do { b = program.indexOf(0x53, b + 1); } while (b >= 0 && !(u32(program, b) === 0x53444853 && (u16(program, b + 8) & ~15) === 0x20));
    if (b < 0) { return []; }
    const groups = u16(program, b + 12) + u16(program, b + 16), sounds = groups + u16(program, b + 14), sizes = b + 0x34 + 8 * sounds, offsets = sizes + 16 * groups, firsts = offsets + 4 * groups;
    if (firsts + 2 * groups > program.length) { return []; }
    return TRACKS.map((id, i) => {
      let g = 0;
      while (g < groups && u16(program, firsts + 2 * g) <= id) { g++; }
      return g ? [i + 1, u32(program, offsets + 4 * (g - 1)), u32(program, sizes + 16 * (g - 1) + 8), id - u16(program, firsts + 2 * (g - 1))] : null;
    }).filter((t) => t && t[2] > 64 && t[2] < 1 << 24);
  }
  /* The RIFF file number n in the data of a group. */
  function riff(d, n) {
    for (let at = 0; at + 12 <= d.length; at += 4) {
      if (u32(d, at) === 0x46464952 && u32(d, at + 8) === 0x45564157) { const end = Math.min(d.length, at + 8 + u32(d, at + 4)); if (n-- <= 0) { return d.slice(at, end); } at = (end & ~3) - 4; }
    }
    return null;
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

  /* The decks of the disc lie in the program itself, as an archive of RCP<number>.ydc: 8 bytes the game does not read, then the main deck, the Extra Deck and the Side Deck,
     each with its number of cards (docs/recipes.md). Who plays which on what days is in the scripts of the story: Scr<character - 1>Deck.bin, eight numbers in a line: first and
     last day (month 1 is May), three conditions, the deck; the first line that holds counts. -> { character: [deck, ...] } */
  function readDecks(program, stories) {
    const word = [..."RCP001.ydc"].map((c) => c.charCodeAt(0)), at = program.findIndex((b, i) => b === 82 && word.every((c, k) => program[i + k] === c));
    let head = at;
    const has = (o) => { for (let i = 0, n = Math.min(4096, u32(program, o + 12)); i < n; i++) { if (o + u32(program, o + 16 + 8 * i) === at) { return true; } } return false; };
    while (head >= 0 && !(program[head] === 69 && program[head + 1] === 72 && program[head + 2] === 80 && has(head))) { head--; }
    if (head < 0) { throw new Error("no decks in it"); }
    const pack = unpack(program.subarray(head)), names = pack["recipe_name_e.bin"], out = {}, day = (m, d) => String(m + 4).padStart(2, "0") + "-" + String(d).padStart(2, "0");
    const nameOf = (n) => {
      if (!names || n >= u32(names, 0)) { return "Deck " + n; }
      const from = u32(names, 8) + u32(names, u32(names, 4) + 4 * n);
      let end = from;
      while (end + 1 < names.length && (names[end] || names[end + 1])) { end += 2; }
      return new TextDecoder("utf-16le").decode(names.subarray(from, end)) || "Deck " + n;
    };
    const cardsOf = (n) => {
      const d = pack[`RCP${String(n).padStart(3, "0")}.ydc`], count = new Map();
      if (!d) { return []; }
      const main = u16(d, 8), more = u16(d, 10 + 2 * main);
      if (main > 80 || more > 30) { return []; }
      for (let i = 0; i < main + more; i++) { const c = u16(d, 10 + 2 * (i < main ? i : i + 1)); count.set(c, (count.get(c) || 0) + 1); }
      return [...count].map(([number, n]) => ({ number, count: n }));
    };
    stories.forEach((story, s) => {
      const scripts = unpack(story);
      for (let who = 2; who <= 151; who++) {
        const t = scripts[`Scr${String(who - 1).padStart(3, "0")}Deck.bin`], seen = new Set();
        for (let o = 0; t && o + 16 <= t.length && u16(t, o + 14); o += 16) {
          const n = u16(t, o + 14), dated = u16(t, o) > 0, key = [n, ...(dated ? [0, 2, 4, 6].map((k) => u16(t, o + k)) : [])].join(), card = seen.has(key) ? [] : cardsOf(n);
          seen.add(key);
          if (card.length) { (out[who] = out[who] || []).push({ number: n, name: nameOf(n), card, parts: s ? [2, 3] : [1], from: dated ? day(u16(t, o), u16(t, o + 2)) : null, to: dated ? day(u16(t, o + 4), u16(t, o + 6)) : null }); }
        }
      }
    });
    return out;
  }

  /* card_limit_table of the program (symbols/BOOT.txt): 83 pairs of a card and its limit. Its address is the one in memory: the segments of the file say where it is. */
  function readLimits(program) {
    const at = 0x0887544C, base = u16(program, 16) === 2 ? 0 : 0x08804000, out = [];
    for (let i = 0, o = u32(program, 28); i < u16(program, 44); i++, o += u16(program, 42)) {
      const from = u32(program, o + 4), there = at - base - u32(program, o + 8);
      if (u32(program, o) !== 1 || there < 0 || there + 332 > u32(program, o + 16)) { continue; }
      for (let k = 0; k < 83; k++) { out.push([u16(program, from + there + 4 * k), u16(program, from + there + 4 * k + 2)]); }
      if (out.every(([c, l]) => c >= 4007 && c <= 6957 && l < 3) && new Set(out.map(([c]) => c)).size === 83) { return out; }
      out.length = 0;
    }
    throw new Error("another version");
  }

  /* The expressions: libfield.prx has a table of 19 pairs (number, frame) for each file of a figure (field_anim_frames), and the names of the files in the same order, 16 bytes each.
     Both lie in its data as they lie in memory, so one tells where the other is. -> { name of the file: [{ face, frame }] } */
  function readPoses(prx) {
    const word = [..."bu_jdi.ehp.gz"].map((c) => c.charCodeAt(0)), names = prx.findIndex((b, i) => b === 98 && word.every((c, k) => prx[i + k] === c)), table = names - (0x0883B660 - 0x08832AB8), out = {};
    if (names < 0 || table < 0) { throw new Error("no figures in it"); }
    for (let row = 0; row < 54; row++) {
      const name = /^bu_([a-z0-9]{3})\.ehp\.gz/.exec(String.fromCharCode(...prx.subarray(names + 16 * row, names + 16 * row + 13)));
      if (!name) { continue; }
      const list = [];
      for (let k = 0; k < 19; k++) { const o = table + 152 * row + 8 * k, face = u32(prx, o) + 1, frame = u32(prx, o + 4); if (face > 19 || frame > 2000) { throw new Error("another version"); } if (!list.some((x) => x.face === face || x.frame === frame)) { list.push({ face, frame }); } }
      out[name[1]] = list;
    }
    return out;
  }

  /* The people of the map. libfield.prx has the names of their files: field_pools (one sheet for each model) and field_res_gim (1 the heads of the students and teachers of page 3, 2 to 4 their
     bodies), and where each step lies in a sheet. The addresses are those in memory; the names of readPoses say where they are in the file, its segments where a pointer leads. */
  const MODELS = [[1, 28, 0], [1001, 1001, 28], [31, 36, 29], [1004, 1004, 35], [38, 46, 36], [1002, 1002, 45], [48, 49, 46], [1003, 1003, 48], [51, 51, 49], [1006, 1006, 51], [1005, 1005, 52], [1000, 1000, 53], [1007, 1012, 54]];      // fld_chr_index
  function readSheets(prx) {
    const word = [..."bu_jdi.ehp.gz"].map((c) => c.charCodeAt(0)), names = prx.findIndex((b, i) => b === 98 && word.every((c, k) => prx[i + k] === c)), at = (address) => names + address - 0x0883B660, i32 = (o) => u32(prx, o) | 0;
    if (names < 0) { throw new Error("no people in it"); }
    const segments = Array.from({ length: u16(prx, 44) }, (_, i) => u32(prx, 28) + i * u16(prx, 42)).filter((o) => u32(prx, o) === 1).map((o) => ({ from: u32(prx, o + 4), base: u32(prx, o + 8), size: u32(prx, o + 16) }));
    const text = (o) => { let s = ""; while (o > 0 && o < prx.length && prx[o] && s.length < 64) { s += String.fromCharCode(prx[o++]); } return s; };
    const places = (p) => segments.flatMap((s) => [p - s.base + s.from, p + s.from]).filter((o) => o > 0 && o < prx.length), word_ = (p) => places(p).map(text).find((t) => /^[\w./-]{3,}$/.test(t)) || "";
    const pool = at(0x0883C5B4), folder = word_(u32(prx, pool + 8)), list = places(u32(prx, pool + 12)).find((o) => /\.\w+$/.test(word_(u32(prx, o)))), files = {};
    if (!folder || !list) { throw new Error("another version"); }
    for (const [first, last, row] of MODELS) { for (let id = first; id <= last; id++) { files[id] = folder + "/" + word_(u32(prx, list + 4 * (row + id - first))); } }
    for (let i = 0; i < 9; i++) { const o = at(0x0883BEB8) + 40 * i, id = u32(prx, o); if (id >= 1 && id <= 4) { files["part" + id] = word_(u32(prx, o + 4)) + "/" + word_(u32(prx, o + 8)); } }
    const grid = (address, rows) => Array.from({ length: rows }, (_, r) => Array.from({ length: 7 }, (_, c) => [0, 4].map((k) => i32(at(address) + 56 * r + 8 * c + k))));
    const cells = grid(0x08834B34, 4), bodies = grid(0x08834C14, 5), lift = Array.from({ length: 3 }, (_, s) => Array.from({ length: 5 }, (_, c) => Array.from({ length: 7 }, (_, f) => prx[at(0x08834D30) + 35 * s + 7 * c + f] << 24 >> 24)));
    if ([...cells, ...bodies].flat().some(([u, v]) => u < 0 || u > 461 || v < 0 || v > 206)) { throw new Error("another version"); }
    return { files, cells, bodies, lift };
  }
  /* Which model each character has: those of page 3 in charmap_table of the program, the others by the first line that always holds of a table of the story (st_chr_g_update). */
  function readModels(program, story) {
    const first = [0x29, 4, 0xE8, 3, 0, 0, 0x2A, 4, 0xE8, 3], at = program.findIndex((b, i) => b === 0x29 && first.every((x, k) => program[i + k] === x)), out = {}, scripts = unpack(story);
    for (let i = 0; at >= 0 && i < 111; i++) { out[program[at + 6 * i]] = u16(program, at + 6 * i + 2); }
    for (let who = 2; who <= 40; who++) {
      for (const [table, size] of [["GG", 3], ["GC", 3], ["GS", 3], ["GP", 6]]) {
        const t = scripts[`Scr${String(who - 1).padStart(3, "0")}${table}.bin`], rows = [];
        for (let o = 0; t && o + 2 * size <= t.length && (u16(t, o + 2 * size - 4) || u16(t, o + 2 * size - 2)); o += 2 * size) { rows.push([u16(t, o), u16(t, o + 2 * size - 2)]); }
        const row = rows.find(([flag]) => !flag) || rows[0];
        if (row && row[1]) { out[who] = row[1]; break; }
      }
    }
    return out;
  }
  /* The 48 packs of the shop. libshop.prx has shop_pack_defs (symbols/libshop.txt): how many cards, the price, and where the four lists of cards are; shop_rarity_slots, 1060 bytes behind it, tells where it is.
     The names and what the clerk says are in an archive of the shop. -> [{ number: 1 to 48, name, message, price, slots, list: [Common, Rare, Super, Ultra] }] */
  const SHOP = "shop/all_e.ehp";
  function readPacks(prx, shop) {
    const slots = [0, 0, 14, 0, 4, 0, 2, 0], words = unpack(shop)["pack_str_e.bin"], base = u32(words, 0);
    const text = (i) => { let s = ""; for (let o = base + u32(words, 4 + 4 * i); o + 1 < words.length && u16(words, o); o += 2) { s += String.fromCharCode(u16(words, o)); } return s.replace(/\s+/g, " ").trim(); };
    const segments = Array.from({ length: u16(prx, 44) }, (_, i) => u32(prx, 28) + i * u16(prx, 42)).filter((o) => u32(prx, o) === 1).map((o) => ({ from: u32(prx, o + 4), base: u32(prx, o + 8) }));
    const places = (p) => [...segments.map((s) => p - s.base + s.from), ...segments.map((s) => p + s.from)].filter((o) => o > 0 && o % 2 === 0 && o + 32 <= prx.length);
    const cardsAt = (p, n) => { if (!n) { return []; } for (const o of places(p)) { if (o + 2 * n <= prx.length) { const l = Array.from({ length: n }, (_, i) => u16(prx, o + 2 * i)); if (l.every((c) => c >= 4007 && c <= 6957)) { return l; } } } return null; };
    const listsAt = (p) => { for (const o of places(p)) { const sizes = [0, 1, 2, 3].map((k) => u32(prx, o + 8 * k + 4)); if (sizes.every((n) => n < 3000) && sizes.some((n) => n)) { const all = sizes.map((n, k) => cardsAt(u32(prx, o + 8 * k), n)); if (all.every(Boolean)) { return all; } } } return null; };
    for (let at = 0x424; at + 8 <= prx.length; at += 2) {
      if (!slots.every((x, i) => prx[at + i] === x)) { continue; }
      const defs = at - 0x424, out = [];
      for (let i = 0; i < 48; i++) { const o = defs + 12 * i, n = prx[o] >> 2, list = n >= 1 && n <= 10 ? listsAt(u32(prx, o + 8)) : null; if (!list) { break; } out.push({ number: i + 1, name: text(3 * i), message: text(3 * i + 1), price: u16(prx, o + 4), slots: n, list }); }
      if (out.length === 48) { return out; }
    }
    throw new Error("another version");
  }
  /* A sheet may be packed, or lie in an archive. */
  async function picture(d) {
    if (d[0] === 0x1F && d[1] === 0x8B) { d = new Uint8Array(await new Response(new Blob([d]).stream().pipeThrough(new DecompressionStream("gzip"))).arrayBuffer()); }
    if (d[0] === 69 && d[1] === 72 && d[2] === 80) { d = Object.values(unpack(d)).find((x) => x[0] === 77 && x[1] === 73 && x[2] === 71); }
    return d && d[0] === 77 && d[1] === 73 && d[2] === 71 ? d : null;
  }
  async function readPeople(get) {
    const sheets = readSheets(await get("gmodule/libfield.prx")), models = readModels(await get(PROGRAM), await get(STORY[0])), parts = new Map();
    models[0] = 1;
    for (const id of new Set([...Object.values(models).filter((m) => m < 100 || m >= 1000), "part1", "part2", "part3", "part4"])) {
      const d = sheets.files[id] && await get(sheets.files[id]).then(picture).catch(() => null);
      if (d) { parts.set(String(id), d); }
    }
    return { sheets, models, parts };
  }

  const ROOM_FILES = "01_01 01_02 02_01 02_02 02_03 02_04 02_05 02_06 02_07 02_08 03_01 04_01 05_01 06_01 07_01 08_01 09_01 10_01 11_01 14_01 15_01 16_01 18_01 19_01 20_01 21_01 22_01 22_02".split(" ").map((n) => "bg_" + n), maps = new Map();      // maps: only without a database
  let kept = null;                                                                   // a promise of { facts, art, slots } or null
  const opened = ({ info, art, busts, decks, poses, rooms, limits, people, tracks, packs }) => ({ packs: packs || [], tracks: tracks || [], people: people || null, limits: limits || null, rooms: rooms || [], poses: poses || {}, decks: decks || {}, busts: busts || {}, facts: TFFacts.open(read(info)), art, slots: unpack(info)["CARD_IntID.bin"] });
  function there() {
    kept = kept || store("readonly", (s) => s.get("disc")).then((d) => (d ? opened(d) : null)).catch(() => null);
    return kept;
  }
  async function take(file) {
    const get = await source(file), info = await get(INFO), art = await get(ART).catch(() => null), busts = {};
    for (const name of BUST_NAMES) { const d = await get(`field/bustup/bu_${name}.ehp.gz`).catch(() => null); if (d) { busts[name] = d; } }
    const decks = await (async () => readDecks(await get(PROGRAM), [await get(STORY[0]), await get(STORY[1])]))().catch(() => ({}));
    const limits = await (async () => readLimits(await get(PROGRAM)))().catch(() => null);
    const poses = await (async () => readPoses(await get("gmodule/libfield.prx")))().catch(() => ({}));
    const folk = await readPeople(get).catch(() => null), people = folk && folk.parts.size ? { models: folk.models, sheets: { ...folk.sheets, files: null }, has: [...folk.parts.keys()] } : null;
    sprites.clear(); shaved = null;
    /* The rooms are large: each is kept by itself and read when it is looked at. */
    const rooms = [];
    maps.clear();
    for (const name of ROOM_FILES) { const d = await get(`field/map/${name}.ehp`).catch(() => null); if (d) { rooms.push(name); maps.set(name, d); } }
    if (people) { folk.parts.forEach((d, id) => maps.set("sprite " + id, d)); }
    const shop = await get(SHOP).catch(() => null), packs = await (async () => readPacks(await get("gmodule/libshop.prx"), shop))().catch(() => []);
    if (packs.length) { const faces = unpack(shop); packs.forEach((p) => { const d = faces[`pack_tex${String(p.number - 1).padStart(2, "0")}.gim`]; if (d) { maps.set("sprite pack " + p.number, d.slice()); } }); }
    const tracks = [];
    for (const [n, at, size, sound] of await get(PROGRAM).then(readTracks).catch(() => [])) { const d = await get("snd/psp_snddat.bin", at, size).then((g) => riff(g, sound) || riff(g, 0)).catch(() => null); if (d) { tracks.push(n); maps.set("track " + n, d); } }
    const disc = { info, art, busts, decks, poses, rooms, limits, people, tracks, packs }, now = opened(disc);
    kept = Promise.resolve(now);
    pictures.clear();
    let stored = true;
    try { await store("readwrite", (s) => { s.clear(); maps.forEach((d, name) => s.put(d, /^(sprite|track) /.test(name) ? name : "room " + name)); return s.put(disc, "disc"); }); maps.clear(); } catch (e) { stored = false; }
    return { cards: now.facts.cards.size, figures: Object.keys(busts).length, decks: Object.keys(decks).length, stored };
  }
  const packs = async () => { const d = await there(); return d ? d.packs : []; };
  /* The front of a pack of the game as a canvas, or null. */
  const packPicture = async (number) => { const d = await there(); return d && d.packs.length ? sheet("pack " + number, 0) : null; };
  const decks = async (who) => { const d = await there(); return (d && d.decks[who]) || []; };
  const allDecks = async () => { const d = await there(); return d ? d.decks : {}; };
  const limits = async () => { const d = await there(); return d ? d.limits : null; };
  const poses = async () => { const d = await there(), out = {}; if (d) { (await busts()).forEach(([n, name]) => { if (!out[n] && d.poses[name]) { out[n] = d.poses[name]; } }); } return out; };
  const rooms = async () => { const d = await there(); return d ? d.rooms.length : 0; };
  async function room(name) {
    const d = await there();
    if (!d || !d.rooms.includes(name)) { return null; }
    const bytes = maps.get(name) || await store("readonly", (s) => s.get("room " + name)).catch(() => null);
    return bytes ? unpack(bytes) : null;
  }
  async function track(number) {
    const d = await there();
    if (!d || !(d.tracks || []).includes(number)) { return null; }
    return maps.get("track " + number) || store("readonly", (s) => s.get("track " + number)).catch(() => null);
  }
  /* One sheet of the map as a canvas, in one of its palettes. */
  async function sheet(id, set) {
    const d = maps.get("sprite " + id) || await store("readonly", (s) => s.get("sprite " + id)).catch(() => null), p = d && TFView.gim(d, set);
    if (!p) { return null; }
    const c = Object.assign(document.createElement("canvas"), { width: p.width, height: p.height });
    c.getContext("2d").putImageData(new ImageData(p.data, p.width, p.height), 0, 0);
    return c;
  }
  const sprites = new Map();
  /* As fld_chr_draw_model and fld_chr_draw_sprite put somebody together. */
  function sprite(who) {
    if (!sprites.has(who)) { sprites.set(who, make(who).catch(() => null)); }
    return sprites.get(who);
  }
  async function make(who) {
    const d = await there(), { models } = (d && d.people) || {}, id = models && models[who], size = Math.floor(id / 100) - 1;
    return !id ? null : id >= 100 && id < 1000 ? compose(Math.floor(id % 100 / 10) + (size === 3 ? 5 : 0), size, id % 10) : compose(0, 0, 0, id);
  }
  /* id: a whole sheet; without it a head (0 to 9) in a colour (0 to 9) and clothes (0 red, 1 yellow, 2 blue, 3 those of the girls). */
  /* own: { head, clothes, hair }: pieces of the author (TFLooks.piece) in place of those of the game. Without the disc only they are seen. */
  async function compose(head, size, colour, id, own = {}) {
    const d = await there(), { sheets } = (d && d.people) || {}, mixed = !id, mine = own.head || own.clothes || own.hair;
    if (!sheets) { return mine ? mix(own, null, null, 0) : null; }
    if (mine) { return mix(own, own.clothes ? null : await sheet("part" + [2, 2, 3, 4][size], size === 1 ? 1 : 0), own.head ? null : own.hair ? await bald() : await sheet("part1", colour), head, sheets); }
    const done = new Map(), pages = mixed ? await Promise.all([sheet("part" + [2, 2, 3, 4][size], size === 1 ? 1 : 0), sheet("part1", colour)]) : [await sheet(id, 0)];
    if (pages.some((p) => !p)) { return null; }
    const lift = sheets.lift[size > 1 ? size - 1 : 0];
    return (dir, step) => {
      const at = ((dir | 1) >> 1) % 4, frame = step === undefined ? 0 : 1 + step % 6, key = 8 * at + frame;
      if (!done.has(key)) {
        const c = Object.assign(document.createElement("canvas"), { width: 51, height: TALL }), g = c.getContext("2d");
        if (mixed) {
          const column = [0, 1, 1, 0][at], [u, v] = sheets.bodies[column][frame];
          if (at > 1) { g.translate(51, 0); g.scale(-1, 1); }
          g.drawImage(pages[0], u, v, 51, 64, 0, TALL - 64, 51, 64);
          g.drawImage(pages[1], column * 51 + (head >= 5 ? 255 : 0), head % 5 * 50, 51, 50, 0, TALL - 80 - lift[column][frame], 51, 50);
        } else { const [u, v] = sheets.cells[at][frame]; g.drawImage(pages[0], u, v, 51, 84, 0, TALL - 87, 51, 84); }
        done.set(key, c);
      }
      return done.get(key);
    };
  }
  /* As style_cell of the game (include/host_style_field.h): clothes, head and hair, one over the other. */
  function mix(own, clothes, heads, head, sheets) {
    const done = new Map();
    return (dir, step) => {
      const at = ((dir | 1) >> 1) % 4, frame = step === undefined ? 0 : 1 + step % 6, key = 8 * at + frame, column = [0, 1, 1, 0][at];
      if (!done.has(key)) {
        const c = Object.assign(document.createElement("canvas"), { width: 51, height: TALL }), g = c.getContext("2d"), lift = sheets ? sheets.lift[0][column] : [0, 0, 0, 0, 0, 0, 0];
        const game = (page, u, v, h, y) => { g.save(); if (at > 1) { g.translate(51, 0); g.scale(-1, 1); } g.drawImage(page, u, v, 51, h, 0, y, 51, h); g.restore(); };
        const his = (p, moves) => g.drawImage(p.canvas, (p.still ? 0 : frame) * 51, at * 84, 51, 84, 0, TALL - 87 - (p.still && moves ? lift[frame] - lift[0] : 0), 51, 84);
        if (own.clothes) { his(own.clothes); } else if (clothes) { game(clothes, ...sheets.bodies[column][frame], 64, TALL - 64); }
        if (own.head) { his(own.head, true); } else if (heads) { game(heads, column * 51 + (head >= 5 ? 255 : 0), head % 5 * 50, 50, TALL - 80 - lift[frame]); }
        if (own.hair) { his(own.hair, true); }
        done.set(key, c);
      }
      return done.get(key);
    };
  }
  /* The heads of the game without their hair, which is what differs from one of their colours to the next (style_paint). */
  let shaved = null;
  function bald() {
    shaved = shaved || (async () => {
      const all = [];
      for (let set = 0; set < 10; set++) { const c = await sheet("part1", set); if (c) { all.push(c.getContext("2d").getImageData(0, 0, c.width, c.height)); } }
      if (!all.length) { return null; }
      const first = all[0], skin = (d, i) => { const [r, g, b] = [d[i], d[i + 1], d[i + 2]]; return r >= 110 && r > g && g > b && (r - b) * 100 > r * 12 && (r - b) * 100 < r * 66 && (g - b) * 100 > (r - b) * 15 && (g - b) * 100 < (r - b) * 76; };
      for (let i = 0; i < first.data.length; i += 4) {
        if (!all.every((x) => skin(x.data, i)) && all.some((x) => Math.abs(x.data[i] - first.data[i]) + Math.abs(x.data[i + 1] - first.data[i + 1]) + Math.abs(x.data[i + 2] - first.data[i + 2]) > 48)) { first.data[i + 3] = 0; }
      }
      const c = Object.assign(document.createElement("canvas"), { width: first.width, height: first.height });
      c.getContext("2d").putImageData(first, 0, 0);
      return c;
    })().catch(() => null);
    return shaved;
  }
  const withOwn = (own) => compose(0, 0, 0, 0, own).catch(() => null);
  const only = async (kind, n) => { const d = await there(), { sheets } = (d && d.people) || {}; if (!sheets) { return null; } return mix({}, kind === "clothes" ? await sheet("part2", 0) : null, kind === "clothes" ? null : kind === "hair" ? await hairOnly() : await sheet("part1", 0), n || 0, sheets); };
  async function hairOnly() {
    const [whole, without] = [await sheet("part1", 0), await bald()];
    if (!whole || !without) { return null; }
    const g = whole.getContext("2d");
    g.globalCompositeOperation = "destination-out"; g.drawImage(without, 0, 0);
    return whole;
  }
  const dressed = (head, clothes, colour) => { const key = [head, clothes, colour].join(); if (!sprites.has(key)) { sprites.set(key, compose(head, clothes, colour).catch(() => null)); } return sprites.get(key); };
  const people = async () => { const d = await there(); return !d || Boolean(d.people); };           // false: a disc from before there were sprites
  async function drop() { kept = Promise.resolve(null); pictures.clear(); sprites.clear(); shaved = null; maps.clear(); try { await store("readwrite", (s) => s.clear()); } catch (e) { /* nothing was kept */ } }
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
  const busts = async () => { const d = await there(); return d ? Object.entries(BUSTS).flatMap(([n, names]) => names.split(" ").filter((x) => d.busts[x]).map((x) => [Number(n), x])) : []; };
  async function bust(name) {
    const d = await there();
    if (!d || !d.busts[name]) { return null; }
    return unpack(new Uint8Array(await new Response(new Blob([d.busts[name]]).stream().pipeThrough(new DecompressionStream("gzip"))).arrayBuffer()));
  }
  return { packs, packPicture, readPacks, track, readTracks, riff, sprite, dressed, withOwn, only, people, FOOT, readSheets, readModels, take, unpack, room, rooms, limits, decks, allDecks, poses, readDecks, readPoses, facts, busts, bust, image, drop, read, illustration, find };
})();
if (typeof module !== "undefined" && module.exports) { module.exports = TFDisc; }
