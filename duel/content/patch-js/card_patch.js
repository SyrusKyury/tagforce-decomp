/* A card patch: a set of custom cards that a page adds to the cards it already has.
 *
 * A patch is what an author already has on disk, nothing to prepare: a .zip of card folders, a card folder (or a folder of them), or a
 * .tfcards file made by the compiler. This file reads one, checks it, and puts several together; it keeps no state and touches no page.
 *
 *   unzip(bytes)            -> Promise of [{ path, bytes }]; throws PatchError on a damaged or oversized archive
 *   zip(files)              -> the bytes of an archive that unzip reads back
 *                              a card of `catalog` has also `rarity`, `filters`, `copies`, `counters_max`, `names`, `replaces`, `keeps` (the effect of that card), `password`, `obtain`, `distribution`, `token` and `ability` (toon, spirit, union) when its card.toml says them
 *   open(files)             -> { catalog, cards, art, like, packs, refused, files }   (like: card id -> number of the game's card whose effect it uses)
 *                              files: [{ path, bytes }]; a single *.tfcards entry is taken as a compiled catalog (it has no artwork)
 *                              catalog: decoded cards (see decode), art: { id: { type, width, height, bytes } }
 *                              packs: the booster packs, one pack.toml in a folder of its own: its table, checked with packProblems
 *                              decks: the decks of characters, one deck.toml in a folder of its own: its table, checked with deckProblems
 *                              banlists: the lists of forbidden and limited cards, one banlist.toml in a folder of its own: its table, checked with banlistProblems
 *                              characters: those of the player, one character.toml in a folder of its own: its table, checked with characterProblems; faces, figures: { id: picture }, scenes: { id: { scene: video } }
 *                              refused: [[where, reason]]; a wrong artwork refuses only the picture, a wrong card refuses that card
 *                              files: the entries worth keeping, so that a stored patch can be opened again by a newer compiler
 *   decode(bytes)           -> { archetypes, cards }; the exact reverse of the TFCC encoding, checks the hash and every length
 *   merge([catalog, ...])   -> { bytes, count, replaced }; later catalogs win: a card replaces the earlier card with the same id
 *   probeImage(bytes)       -> { type, width, height }; the rules of duel/import/art/art.py
 *
 * Merging happens on decoded cards, so a compiled catalog and a card folder can be combined. Merging one catalog gives back its bytes.
 * Needs compile_catalog.js (TFCompile). No DOM and no Node API besides TextDecoder, Response and DecompressionStream. */
(function (root) {
  "use strict";
  var compiler = typeof module !== "undefined" && module.exports ? require("../compile-js/compile_catalog.js") : root.TFCompile;

  var MAX_ARCHIVE_ENTRIES = 20000, MAX_UNPACKED_BYTES = 256 * 1024 * 1024, MAX_FILE_BYTES = 8 * 1024 * 1024;
  var MAX_ART_BYTES = 8 * 1024 * 1024, MAX_DIMENSION = 8192, MAX_ARCHETYPES = 32, VERSION = 1, FIXED_BYTES = 24;

  function PatchError(message) { this.message = message; }
  PatchError.prototype.toString = function () { return this.message; };
  function fail(message) { throw new PatchError(message); }
  function text(bytes) { return new TextDecoder("utf-8", { fatal: true }).decode(bytes); }
  function view(bytes) { return new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength); }

  // ---------------------------------------------------------------- zip

  var CRC_TABLE = (function () {
    var table = new Uint32Array(256);
    for (var n = 0; n < 256; n++) {
      var c = n;
      for (var k = 0; k < 8; k++) { c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; }
      table[n] = c >>> 0;
    }
    return table;
  })();
  function crc32(bytes) {
    var c = 0xffffffff;
    for (var i = 0; i < bytes.length; i++) { c = CRC_TABLE[(c ^ bytes[i]) & 255] ^ (c >>> 8); }
    return (c ^ 0xffffffff) >>> 0;
  }

  /* Stops as soon as the output passes the size the archive announced, so that a small file cannot fill the memory. */
  async function inflate(raw, size, name) {
    var reader = new Response(raw).body.pipeThrough(new DecompressionStream("deflate-raw")).getReader();
    var out = new Uint8Array(size), at = 0;
    try {
      for (;;) {
        var step = await reader.read();
        if (step.done) { break; }
        if (at + step.value.length > size) { reader.cancel().catch(function () {}); fail(name + ": larger than the archive says"); }
        out.set(step.value, at);
        at += step.value.length;
      }
    } catch (e) { if (e instanceof PatchError) { throw e; } fail(name + ": damaged data"); }
    if (at !== size) { fail(name + ": shorter than the archive says"); }
    return out;
  }

  /* What operating systems add to an archive and no author means. */
  function isLitter(path) { return /(^|\/)(__MACOSX\/|\.DS_Store$|Thumbs\.db$|desktop\.ini$|\._)/.test(path); }

  async function unzip(bytes) {
    var v = view(bytes), end = bytes.length - 22, lowest = Math.max(0, end - 65535);
    while (end >= lowest && v.getUint32(end, true) !== 0x06054b50) { end--; }
    if (end < lowest || end < 0) { fail("not a zip archive"); }
    var count = v.getUint16(end + 10, true), size = v.getUint32(end + 12, true), at = v.getUint32(end + 16, true);
    if (count === 0xffff || at === 0xffffffff) { fail("zip64 archives are not supported"); }
    if (count > MAX_ARCHIVE_ENTRIES) { fail("more than " + MAX_ARCHIVE_ENTRIES + " files in the archive"); }
    if (at + size > end) { fail("damaged archive: its list of files is outside the file"); }
    var files = [], seen = Object.create(null), total = 0, limit = at + size;
    for (var i = 0; i < count; i++) {
      if (at + 46 > limit || v.getUint32(at, true) !== 0x02014b50) { fail("damaged archive: bad list of files"); }
      var flags = v.getUint16(at + 8, true), method = v.getUint16(at + 10, true), crc = v.getUint32(at + 16, true);
      var packed = v.getUint32(at + 20, true), unpacked = v.getUint32(at + 24, true), nameLength = v.getUint16(at + 28, true);
      var next = at + 46 + nameLength + v.getUint16(at + 30, true) + v.getUint16(at + 32, true), local = v.getUint32(at + 42, true), name;
      if (next > limit) { fail("damaged archive: bad list of files"); }
      try { name = text(bytes.subarray(at + 46, at + 46 + nameLength)).normalize("NFC"); } catch (e) { fail("a file name in the archive is not UTF-8"); }
      at = next;
      name = name.replace(/\\/g, "/");                    // some Windows tools write backslashes
      if (/\/$/.test(name) || isLitter(name)) { continue; }
      if (name[0] === "/" || /^[A-Za-z]:/.test(name) || name.split("/").some(function (p) { return p === "" || p === "." || p === ".."; })) {
        fail("unsafe path in the archive: " + name);
      }
      if (seen[name]) { fail("two files with the same name in the archive: " + name); }
      seen[name] = true;
      if (flags & 1) { fail(name + ": encrypted archives are not supported"); }
      if (unpacked > MAX_FILE_BYTES) { fail(name + ": larger than " + MAX_FILE_BYTES + " bytes"); }
      total += unpacked;
      if (total > MAX_UNPACKED_BYTES) { fail("the archive unpacks to more than " + MAX_UNPACKED_BYTES + " bytes"); }
      if (local + 30 > bytes.length || v.getUint32(local, true) !== 0x04034b50) { fail(name + ": damaged archive"); }
      var start = local + 30 + v.getUint16(local + 26, true) + v.getUint16(local + 28, true);
      if (start + packed > bytes.length) { fail(name + ": damaged archive"); }
      var raw = bytes.subarray(start, start + packed), data;
      if (method === 0) { data = raw.slice(); if (data.length !== unpacked) { fail(name + ": damaged archive"); } }
      else if (method === 8) { data = await inflate(raw, unpacked, name); }
      else { fail(name + ": compression method " + method + " is not supported"); }
      if (crc32(data) !== crc) { fail(name + ": wrong checksum"); }
      files.push({ path: name, bytes: data });
    }
    return files;
  }

  /* [{ path, bytes }] -> the bytes of a zip, stored without compression: cards are small and pictures are compressed already. */
  function zip(files) {
    var encoder = new TextEncoder(), parts = [], central = [], at = 0, listSize = 0;
    function record(size, fields) {                        // fields: [offset, bytes, value]
      var b = new Uint8Array(size), v = view(b);
      fields.forEach(function (f) { if (f[1] === 2) { v.setUint16(f[0], f[2], true); } else { v.setUint32(f[0], f[2], true); } });
      return b;
    }
    files.forEach(function (f) {
      var name = encoder.encode(f.path), crc = crc32(f.bytes), n = f.bytes.length, date = 0x21;      // 1980-01-01: the same cards give the same file
      var local = record(30, [[0, 4, 0x04034b50], [4, 2, 20], [6, 2, 0x800], [12, 2, date], [14, 4, crc], [18, 4, n], [22, 4, n], [26, 2, name.length]]);
      var entry = record(46, [[0, 4, 0x02014b50], [4, 2, 20], [6, 2, 20], [8, 2, 0x800], [14, 2, date], [16, 4, crc], [20, 4, n], [24, 4, n],
        [28, 2, name.length], [42, 4, at]]);
      parts.push(local, name, f.bytes);
      central.push(entry, name);
      at += 30 + name.length + n;
      listSize += 46 + name.length;
    });
    var end = record(22, [[0, 4, 0x06054b50], [8, 2, files.length], [10, 2, files.length], [12, 4, listSize], [16, 4, at]]);
    var out = new Uint8Array(at + listSize + 22), pos = 0;
    parts.concat(central, [end]).forEach(function (p) { out.set(p, pos); pos += p.length; });
    return out;
  }

  // ---------------------------------------------------------------- artwork (port of art.py)

  function dimensions(type, width, height) {
    if (width < 1 || height < 1 || width > MAX_DIMENSION || height > MAX_DIMENSION) {
      fail("dimensions " + width + "x" + height + " outside 1.." + MAX_DIMENSION);
    }
    return { type: type, width: width, height: height };
  }

  function probePng(d) {
    var v = view(d), pos = 8, found = null, data = false;
    while (pos + 12 <= d.length) {
      var length = v.getUint32(pos), kind = String.fromCharCode(d[pos + 4], d[pos + 5], d[pos + 6], d[pos + 7]);
      if (length > d.length - pos - 12) { fail("PNG chunk runs past the end of the file"); }
      if (crc32(d.subarray(pos + 4, pos + 8 + length)) !== v.getUint32(pos + 8 + length)) { fail("PNG chunk " + kind + " is damaged"); }
      if (!found) {
        if (kind !== "IHDR" || length !== 13) { fail("PNG does not start with its header"); }
        found = dimensions("image/png", v.getUint32(pos + 8), v.getUint32(pos + 12));
      } else if (kind === "IHDR") { fail("PNG has a second header"); }
      else if (kind === "acTL") { fail("animated PNG is not supported for artwork yet"); }
      else if (kind === "IDAT") { data = true; }
      else if (kind === "IEND") {
        if (length !== 0 || pos + 12 !== d.length) { fail("PNG has data after its end"); }
        if (!data) { fail("PNG has no image data"); }
        return found;
      }
      pos += 12 + length;
    }
    return fail("PNG ends too early");
  }

  function probeJpeg(d) {
    var v = view(d), pos = 2, found = null, scan = false;
    while (pos + 2 <= d.length) {
      if (d[pos] !== 0xff) { fail("JPEG marker expected"); }
      var marker = d[pos + 1];
      if (marker === 0xff) { pos++; continue; }
      if (marker === 0xd9) { if (!found || !scan) { fail("JPEG ends without an image"); } return found; }
      if (marker === 0x01 || (marker >= 0xd0 && marker <= 0xd8)) { pos += 2; continue; }
      if (pos + 4 > d.length) { fail("JPEG segment runs past the end of the file"); }
      var length = v.getUint16(pos + 2);
      if (length < 2 || pos + 2 + length > d.length) { fail("JPEG segment runs past the end of the file"); }
      if (marker >= 0xc0 && marker <= 0xc2) {
        if (length < 8) { fail("JPEG frame header too short"); }
        found = dimensions("image/jpeg", v.getUint16(pos + 7), v.getUint16(pos + 5));
      } else if (marker === 0xc3 || (marker >= 0xc5 && marker <= 0xcf && marker !== 0xc8 && marker !== 0xcc)) {
        fail("this JPEG coding process is not supported");
      } else if (marker === 0xda) {
        if (!found) { fail("JPEG scan before the frame header"); }
        scan = true;
        pos += 2 + length;
        while (pos + 1 < d.length && !(d[pos] === 0xff && d[pos + 1] !== 0 && d[pos + 1] !== 0xff && !(d[pos + 1] >= 0xd0 && d[pos + 1] <= 0xd7))) { pos++; }
        continue;
      }
      pos += 2 + length;
    }
    return fail("JPEG ends too early");
  }

  function probeImage(d) {
    var png = [0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a];
    if (d.length === 0 || d.length > MAX_ART_BYTES) { fail("image size " + d.length + " outside 1.." + MAX_ART_BYTES); }
    if (png.every(function (b, i) { return d[i] === b; })) { return probePng(d); }
    if (d[0] === 0xff && d[1] === 0xd8) { return probeJpeg(d); }
    return fail("not a PNG or a JPEG (GIF and WebP are not supported yet)");
  }

  // ---------------------------------------------------------------- catalogs

  function decode(bytes) {
    var v = view(bytes), at = 20;
    if (bytes.length < 52 || v.getUint32(0, false) !== 0x54464343) { fail("not a .tfcards file"); }
    if (v.getUint32(4, true) !== VERSION) { fail("catalog version " + v.getUint32(4, true) + " is not supported"); }
    var cardCount = v.getUint32(8, true), archetypeCount = v.getUint32(12, true), end = 20 + v.getUint32(16, true);
    if (end + 32 !== bytes.length || archetypeCount > MAX_ARCHETYPES) { fail("damaged catalog"); }
    if (!compiler.sha256(bytes.subarray(0, end)).every(function (b, i) { return b === bytes[end + i]; })) { fail("damaged catalog: wrong hash"); }
    function u32() { if (at + 4 > end) { fail("damaged catalog"); } at += 4; return v.getUint32(at - 4, true); }
    function blob() { var n = u32(); if (n > end - at) { fail("damaged catalog"); } at += n; return bytes.slice(at - n, at); }
    function word() { try { return text(blob()); } catch (e) { return fail("damaged catalog"); } }
    var archetypes = [], cards = [], i;
    for (i = 0; i < archetypeCount; i++) { archetypes.push(word()); }
    for (i = 0; i < cardCount; i++) {
      var card = { id: word(), name: word(), description: word() };
      if (at + FIXED_BYTES > end) { fail("damaged catalog"); }
      card.head = bytes.slice(at, at + 8);                // kind, subtype, race, attribute, level, abilities, flags, 0
      card.atk = v.getInt32(at + 8, true);
      card.def = v.getInt32(at + 12, true);
      at += 16;
      var bits = u32(), scripts = u32();
      card.archetypes = archetypes.filter(function (_a, bit) { return bits >>> bit & 1; });
      card.scripts = [];
      while (scripts-- > 0) { card.scripts.push([word(), blob()]); }
      cards.push(card);
    }
    if (at !== end) { fail("damaged catalog"); }
    return { archetypes: archetypes, cards: cards };
  }

  function encode(cards) {
    var names = {}, parts = [], size = 0;
    cards.forEach(function (c) { c.archetypes.forEach(function (a) { names[a] = true; }); });
    var archetypes = Object.keys(names).sort(), encoder = new TextEncoder();
    if (archetypes.length > MAX_ARCHETYPES) { fail("together the cards use " + archetypes.length + " archetypes, the engine knows " + MAX_ARCHETYPES); }
    function put(b) { parts.push(b); size += b.length; }
    function u32(n) { var b = new Uint8Array(4); view(b).setUint32(0, n >>> 0, true); put(b); }
    function blob(b) { u32(b.length); put(b); }
    function word(s) { blob(encoder.encode(s)); }
    archetypes.forEach(word);
    cards.forEach(function (c) {
      word(c.id); word(c.name); word(c.description);
      put(c.head); u32(c.atk); u32(c.def);
      u32(c.archetypes.reduce(function (bits, a) { return bits | 1 << archetypes.indexOf(a); }, 0));
      u32(c.scripts.length);
      c.scripts.forEach(function (s) { word(s[0]); blob(s[1]); });
    });
    var body = size, out = new Uint8Array(20 + body + 32), v = view(out), at = 20;
    out.set(encoder.encode("TFCC"));
    [VERSION, cards.length, archetypes.length, body].forEach(function (n, i) { v.setUint32(4 + 4 * i, n, true); });
    parts.forEach(function (p) { out.set(p, at); at += p.length; });
    out.set(compiler.sha256(out.subarray(0, at)), at);
    return out;
  }

  function merge(catalogs) {
    var byId = Object.create(null), replaced = [];
    catalogs.forEach(function (catalog) {
      catalog.cards.forEach(function (card) {
        if (byId[card.id]) { replaced.push(card.id); }
        byId[card.id] = card;
      });
    });
    var cards = Object.keys(byId).sort().map(function (id) { return byId[id]; });
    if (!cards.length) { fail("no card to play"); }
    return { bytes: encode(cards), count: cards.length, replaced: replaced };
  }

  // ---------------------------------------------------------------- decks of characters (docs/recipes.md, "In a patch")

  var DECK_FIELDS = ["schema", "id", "name", "character", "character_name", "parts", "from", "to", "unlocked", "cover", "card"], DECK_DAYS = [31, 30, 31, 31, 30, 31, 30, 31];
  /* "05-01" to "12-31", a day of the story: [month, day], month 1 is May. null when it is none. */
  function deckDay(s) {
    var m = typeof s === "string" ? /^(\d\d)-(\d\d)$/.exec(s) : null, month = m ? Number(m[1]) - 4 : 0, day = m ? Number(m[2]) : 0;
    return month >= 1 && month <= 8 && day >= 1 && day <= DECK_DAYS[month - 1] ? [month, day] : null;
  }
  /* What is wrong with a parsed deck.toml, as [text]; empty means valid. How many cards a deck needs is not asked here: one can be saved half done. */
  function deckProblems(deck) {
    var out = [], seen = {};
    function whole(v, low, high) { return typeof v === "number" && Number.isInteger(v) && v >= low && v <= high; }
    Object.keys(deck).forEach(function (k) { if (DECK_FIELDS.indexOf(k) < 0) { out.push(k + ": unknown field"); } });
    if (deck.schema !== undefined && deck.schema !== 1) { out.push("schema: unsupported schema version"); }
    if (typeof deck.id !== "string" || !PACK_ID.test(deck.id)) { out.push("id: required, in the form namespace.key"); }
    if (typeof deck.name !== "string" || !deck.name.trim() || deck.name.length > 31) { out.push("name: required, 1 to 31 characters"); }
    if (!whole(deck.character, 2, 151) && !(typeof deck.character === "string" && PACK_ID.test(deck.character))) { out.push("character: required, the number of a character from 2 to 151 or the id of one of a patch"); }
    if (deck.character_name !== undefined && (typeof deck.character_name !== "string" || deck.character_name.length > 64)) { out.push("character_name: text of at most 64 characters"); }
    if (!Array.isArray(deck.parts) || deck.parts.some(function (p, i) { return !whole(p, 1, 3) || deck.parts.indexOf(p) !== i; })) { out.push("parts: required, some of 1, 2 and 3, or none for a deck of events"); }
    ["from", "to"].forEach(function (k) { if (!deckDay(deck[k])) { out.push(k + ': required, a day of the story from "05-01" to "12-31"'); } });
    if (deckDay(deck.from) && deckDay(deck.to) && deck.from > deck.to) { out.push("to: before from"); }
    if (deck.unlocked !== undefined && typeof deck.unlocked !== "boolean") { out.push("unlocked: true or false"); }
    if (deck.cover !== undefined && (typeof deck.cover === "number" ? !whole(deck.cover, 4007, 6957) : typeof deck.cover !== "string" || !PACK_ID.test(deck.cover))) { out.push("cover: the number or the id of a card"); }
    if (deck.card !== undefined && (!Array.isArray(deck.card) || deck.card.length > 125)) { out.push("card: at most 125 [[card]] tables"); }
    else {
      (deck.card || []).forEach(function (c, i) {
        var at = "card[" + i + "]", key;
        if (c === null || typeof c !== "object" || Array.isArray(c)) { out.push(at + ": expected a table"); return; }
        Object.keys(c).forEach(function (k) { if (["number", "id", "count"].indexOf(k) < 0) { out.push(at + "." + k + ": unknown field"); } });
        key = c.number !== undefined ? c.number : c.id;
        if ((c.number === undefined) === (c.id === undefined)) { out.push(at + ": a number of the game or the id of a card, one of them"); }
        else if (c.number !== undefined ? !whole(c.number, 4007, 6957) : typeof c.id !== "string" || !PACK_ID.test(c.id)) { out.push(at + ": not a card"); }
        else if (seen["_" + key]) { out.push(at + ": " + key + " appears twice"); }
        if (!whole(c.count, 1, 3)) { out.push(at + ".count: 1 to 3"); }
        seen["_" + key] = true;
      });
    }
    return out;
  }
  function openDecks(files, refused) {
    var decks = [], ids = {};
    files.filter(function (f) { return /(^|\/)deck\.toml$/.test(f.path); }).forEach(function (f) {
      var label = f.path.slice(0, -"/deck.toml".length) || ".", deck, problems;
      try { deck = compiler.parseToml(text(f.bytes)); }
      catch (e) { refused.push([label, "deck.toml: " + (e instanceof compiler.TomlError ? e.message : "not valid UTF-8")]); return; }
      problems = deckProblems(deck);
      if (problems.length) { refused.push([label, "deck.toml: " + problems[0]]); return; }
      if (ids[deck.id]) { refused.push([label, "id " + deck.id + " is also claimed by another deck"]); return; }
      ids[deck.id] = true;
      decks.push(deck);
    });
    return decks;
  }

  // ---------------------------------------------------------------- banlists (docs/banlists.md)

  var BANLIST_FIELDS = ["schema", "id", "name", "cover", "replaces", "card"];
  /* What is wrong with a parsed banlist.toml, as [text]; empty means valid. */
  function banlistProblems(list) {
    var out = [], seen = {};
    function whole(v, low, high) { return typeof v === "number" && Number.isInteger(v) && v >= low && v <= high; }
    Object.keys(list).forEach(function (k) { if (BANLIST_FIELDS.indexOf(k) < 0) { out.push(k + ": unknown field"); } });
    if (list.schema !== undefined && list.schema !== 1) { out.push("schema: unsupported schema version"); }
    if (typeof list.id !== "string" || !PACK_ID.test(list.id)) { out.push("id: required, in the form namespace.key"); }
    if (typeof list.name !== "string" || !list.name.trim() || list.name.length > 31) { out.push("name: required, 1 to 31 characters"); }
    if (list.replaces !== undefined && list.replaces !== "first" && list.replaces !== "second") { out.push('replaces: "first" or "second", a list of the game'); }
    if (list.cover !== undefined && (typeof list.cover === "number" ? !whole(list.cover, 4007, 6957) : typeof list.cover !== "string" || !PACK_ID.test(list.cover))) { out.push("cover: the number or the id of a card"); }
    if (list.card !== undefined && (!Array.isArray(list.card) || list.card.length > 4096)) { out.push("card: at most 4096 [[card]] tables"); }
    else {
      (list.card || []).forEach(function (c, i) {
        var at = "card[" + i + "]", key;
        if (c === null || typeof c !== "object" || Array.isArray(c)) { out.push(at + ": expected a table"); return; }
        Object.keys(c).forEach(function (k) { if (["number", "id", "limit"].indexOf(k) < 0) { out.push(at + "." + k + ": unknown field"); } });
        key = c.number !== undefined ? c.number : c.id;
        if ((c.number === undefined) === (c.id === undefined)) { out.push(at + ": a number of the game or the id of a card, one of them"); }
        else if (c.number !== undefined ? !whole(c.number, 4007, 6957) : typeof c.id !== "string" || !PACK_ID.test(c.id)) { out.push(at + ": not a card"); }
        else if (seen["_" + key]) { out.push(at + ": " + key + " appears twice"); }
        if (!whole(c.limit, 0, 2)) { out.push(at + ".limit: 0 forbidden, 1 limited, 2 semi-limited"); }
        seen["_" + key] = true;
      });
    }
    return out;
  }
  function openBanlists(files, refused) {
    var lists = [], ids = {};
    files.filter(function (f) { return /(^|\/)banlist\.toml$/.test(f.path); }).forEach(function (f) {
      var label = f.path.slice(0, -"/banlist.toml".length) || ".", list, problems;
      try { list = compiler.parseToml(text(f.bytes)); }
      catch (e) { refused.push([label, "banlist.toml: " + (e instanceof compiler.TomlError ? e.message : "not valid UTF-8")]); return; }
      problems = banlistProblems(list);
      if (problems.length) { refused.push([label, "banlist.toml: " + problems[0]]); return; }
      if (ids[list.id]) { refused.push([label, "id " + list.id + " is also claimed by another banlist"]); return; }
      ids[list.id] = true;
      lists.push(list);
    });
    return lists;
  }

  // ---------------------------------------------------------------- characters (docs/characters.md)

  var PEOPLE_FIELDS = ["schema", "id", "name", "changes", "page", "rank", "like", "like_name", "open", "parts", "from", "to", "place", "talk", "first", "partner", "joined", "gift", "challenge", "accept", "refuse", "beaten", "won", "draw", "profile", "sandwiches", "line", "team", "way"], PEOPLE_SAY = ["talk", "first", "partner", "joined", "gift", "challenge", "accept", "refuse", "beaten", "won", "draw"], TASTES = ["favourite", "loves", "enjoys", "likes", "soso", "dislikes", "hates"], LINE_FIELDS = ["say", "moment", "friendship", "name", "room", "parts", "from", "to", "after", "result", "not", "worn"], PEOPLE_RANKS = ["red", "yellow", "blue", "teacher", "other"], PLACE_FIELDS = ["from", "days", "name", "room", "x", "z", "dir", "walk", "say"];
  PEOPLE_SAY = PEOPLE_SAY.concat(TASTES);                  // what he says to a sandwich he likes so much
  PEOPLE_FIELDS = PEOPLE_FIELDS.concat(TASTES);
  /* The characters of the game that can lend their model, voice and words: those of the third page with a name. */
  function canLend(n) { return Number.isInteger(n) && n >= 41 && n <= 136 && !((n >= 47 && n <= 49) || (n >= 89 && n <= 101) || [108, 116, 122, 124, 128, 130, 132, 133, 134, 135].indexOf(n) >= 0); }
  /* Those with a face, a name and words of their own in the game: `changes` can be about any of them. */
  function ofGame(n) { return Number.isInteger(n) && n >= 2 && n <= 151 && (canLend(n) || n < 41 || n > 136); }
  /* What is wrong with a parsed character.toml, as [text]; empty means valid. */
  function characterProblems(c) {
    var out = [], times = {};
    function whole(v, low, high) { return typeof v === "number" && Number.isInteger(v) && v >= low && v <= high; }
    function someParts(l) { return Array.isArray(l) && l.length > 0 && l.every(function (p, i) { return whole(p, 1, 3) && l.indexOf(p) === i; }); }
    Object.keys(c).forEach(function (k) { if (PEOPLE_FIELDS.indexOf(k) < 0) { out.push(k + ": unknown field"); } });
    if (c.schema !== undefined && c.schema !== 1) { out.push("schema: unsupported schema version"); }
    if (typeof c.id !== "string" || !PACK_ID.test(c.id)) { out.push("id: required, in the form namespace.key"); }
    if (typeof c.name !== "string" || !c.name.trim() || c.name.trim().length > 20) { out.push("name: required, 1 to 20 characters"); }
    if (c.changes !== undefined && typeof c.changes !== "boolean") { out.push("changes: true or false"); }
    if (c.changes) { ["page", "rank", "open", "sandwiches"].concat(TASTES).forEach(function (k) { if (c[k] !== undefined) { out.push(k + ": a character of the game keeps his own"); } }); }
    if (!c.changes && !whole(c.page, 1, 3)) { out.push("page: required, 1, 2 or 3"); }
    if (c.profile !== undefined && (typeof c.profile !== "string" || !c.profile.trim() || c.profile.length > 900)) { out.push("profile: text of 1 to 900 characters"); }
    if (c.sandwiches !== undefined) {
      if (c.sandwiches === null || typeof c.sandwiches !== "object" || Array.isArray(c.sandwiches)) { out.push("sandwiches: expected a table"); }
      else { Object.keys(c.sandwiches).forEach(function (k) {
        if (!/^([1-9]|[1-4]\d|50)$/.test(k)) { out.push("sandwiches." + k + ": the number of a sandwich, 1 to 50"); }
        else if (TASTES.indexOf(c.sandwiches[k]) < 0) { out.push("sandwiches." + k + ": one of " + TASTES.join(", ")); }
      }); }
    }
    if (!c.changes && PEOPLE_RANKS.indexOf(c.rank) < 0) { out.push("rank: required, one of " + PEOPLE_RANKS.join(", ")); }
    if (c.changes && !ofGame(c.like)) { out.push("like: required, the number of the character of the game that changes"); }
    if (!c.changes && !canLend(c.like)) { out.push("like: required, the number of a student or teacher of the third page"); }
    if (c.like_name !== undefined && (typeof c.like_name !== "string" || c.like_name.length > 64)) { out.push("like_name: text of at most 64 characters"); }
    if (c.open !== undefined && typeof c.open !== "boolean") { out.push("open: true or false"); }
    if (c.parts !== undefined && !someParts(c.parts)) { out.push("parts: some of 1, 2 and 3"); }
    ["from", "to"].forEach(function (k) { if (c[k] !== undefined && !deckDay(c[k])) { out.push(k + ': a day of the story from "05-01" to "12-31"'); } });
    if ((c.from || "05-01") > (c.to || "12-31")) { out.push("to: before from"); }
    function phrases(list, at) {                           // what he says: some phrases, one of them by chance
      if (list === undefined) { return; }
      if (!Array.isArray(list) || list.length > 100 || list.some(function (t) { return typeof t !== "string" || !t.trim() || t.replace(/^\{[a-z]+\} /, "").length > 200; })) { out.push(at + ": at most 100 texts of 1 to 200 characters"); }
    }
    PEOPLE_SAY.forEach(function (k) { phrases(c[k], k); });
    wayProblems(c).forEach(function (t) { out.push(t); });
    if (c.line !== undefined && (!Array.isArray(c.line) || c.line.length > 900)) { out.push("line: at most 900 [[line]] tables"); return out; }
    (c.line || []).some(function (l, i) {                  // the table of dialogues: a phrase and when it can be said
      var at = "line[" + i + "]", before = out.length, f;
      if (l === null || typeof l !== "object" || Array.isArray(l)) { out.push(at + ": expected a table"); return true; }
      Object.keys(l).forEach(function (k) { if (LINE_FIELDS.indexOf(k) < 0) { out.push(at + "." + k + ": unknown field"); } });
      phrases([l.say], at + ".say");
      if (l.moment !== undefined && PEOPLE_SAY.indexOf(l.moment) < 0) { out.push(at + ".moment: one of " + PEOPLE_SAY.join(", ")); }
      f = l.friendship;
      if (f !== undefined && (!Array.isArray(f) || f.length !== 2 || !whole(f[0], 1, 9) || !whole(f[1], f[0], 9))) { out.push(at + ".friendship: the lowest and the highest level, 1 to 9"); }
      if (l.name !== undefined && (typeof l.name !== "string" || l.name.length > 40)) { out.push(at + ".name: text of at most 40 characters"); }
      if (l.room !== undefined && !whole(l.room, 1, 255)) { out.push(at + ".room: the number of a room, 1 to 255"); }
      if (l.parts !== undefined && !someParts(l.parts)) { out.push(at + ".parts: some of 1, 2 and 3"); }
      ["from", "to"].forEach(function (k) { if (l[k] !== undefined && !deckDay(l[k])) { out.push(at + "." + k + ': a day of the story from "05-01" to "12-31"'); } });
      if ((l.from || "05-01") > (l.to || "12-31")) { out.push(at + ".to: before from"); }
      if (l.after !== undefined && (typeof l.after !== "string" || !PACK_ID.test(l.after))) { out.push(at + ".after: the id of an event"); }
      if (l.worn !== undefined && (typeof l.worn !== "string" || !PACK_ID.test(l.worn))) { out.push(at + ".worn: the id of something the player can wear"); }
      if (l.result !== undefined && !(typeof l.result === "string" && /^(seen|won|lost|answer [1-5])$/.test(l.result))) { out.push(at + ".result: seen, won, lost, or answer 1 to 5"); }
      if (l.not !== undefined && typeof l.not !== "boolean") { out.push(at + ".not: true or false"); }
      if ((l.result !== undefined || l.not !== undefined) && l.after === undefined) { out.push(at + ".after: missing"); }
      return out.length > before;                          // one wrong line is enough
    });
    if (c.place !== undefined && (!Array.isArray(c.place) || c.place.length > 64)) { out.push("place: at most 64 [[place]] tables"); return out; }
    (c.place || []).forEach(function (p, i) {
      var at = "place[" + i + "]", m, minute;
      if (p === null || typeof p !== "object" || Array.isArray(p)) { out.push(at + ": expected a table"); return; }
      Object.keys(p).forEach(function (k) { if (PLACE_FIELDS.indexOf(k) < 0) { out.push(at + "." + k + ": unknown field"); } });
      m = typeof p.from === "string" ? /^(\d\d):(\d\d)$/.exec(p.from) : null;
      minute = m && Number(m[2]) < 60 ? Number(m[1]) * 60 + Number(m[2]) : -1;
      if (minute < 345 || minute > 1425 || minute % 15) { out.push(at + '.from: a quarter of an hour from "05:45" to "23:45"'); }
      if (p.days !== undefined && ["all", "week", "sunday"].indexOf(p.days) < 0) { out.push(at + ".days: all, week or sunday"); }
      (p.days === "week" || p.days === "sunday" ? [p.days] : ["week", "sunday"]).some(function (d) {
        var twice = times[d + p.from];
        if (twice) { out.push(at + ".from: " + p.from + " is there twice for the same day"); }
        times[d + p.from] = true;
        return twice;
      });
      if (p.name !== undefined && (typeof p.name !== "string" || p.name.length > 40)) { out.push(at + ".name: text of at most 40 characters"); }
      phrases(p.say, at + ".say");
      if (p.room === undefined) { return; }                // nowhere
      if (!whole(p.room, 1, 255) || !whole(p.x, 0, 255) || !whole(p.z, 0, 255) || !whole(p.dir, 0, 7)) { out.push(at + ": room, x, z and dir go together, as the game saved them"); }
      if (p.walk !== undefined && !whole(p.walk, 0, 8)) { out.push(at + ".walk: 0 to 8"); }
    });
    return out;
  }
  /* The scenes of a duel in which a character can have a video, in the order of HOST_SCENE_* (include/host_clips.h). */
  var SCENES = ["start", "draw", "summon", "activate", "attack", "damage", "win", "lose", "other"];
  /* The characters of a patch; faces: { id: picture }, from portrait.png or portrait.jpg beside character.toml; scenes: { id: { scene: video } }, from scene-NAME.clip;
   * figures: { id: picture }, from figure.png or figure.jpg; looks: { id: { sheet: map.png, faces: { number of the expression: figure-NAME.png } } }. */
  var EXPRESSIONS = ["", "happy", "angry", "sad", "surprised", "worried", "determined", "laughing", "hurt"];      // from 1 on; 1 is figure.png itself (platform/web/ui/lib/looks.js)
  function openCharacters(files, refused) {
    var people = [], faces = {}, figures = {}, scenes = {}, looks = {}, ids = {};
    files.filter(function (f) { return /(^|\/)character\.toml$/.test(f.path); }).forEach(function (f) {
      var folder = f.path.slice(0, -"character.toml".length), label = folder.slice(0, -1) || ".", c, problems, face;
      try { c = compiler.parseToml(text(f.bytes)); }
      catch (e) { refused.push([label, "character.toml: " + (e instanceof compiler.TomlError ? e.message : "not valid UTF-8")]); return; }
      problems = characterProblems(c);
      if (problems.length) { refused.push([label, "character.toml: " + problems[0]]); return; }
      if (ids[c.id]) { refused.push([label, "id " + c.id + " is also claimed by another character"]); return; }
      ids[c.id] = true;
      people.push(c);
      face = files.filter(function (x) { return x.path === folder + "portrait.png" || x.path === folder + "portrait.jpg"; })[0];
      files.forEach(function (x) {
        var m = x.path.indexOf(folder) === 0 ? /^scene-([a-z]+)\.clip$/.exec(x.path.slice(folder.length)) : null, why = m && SCENES.indexOf(m[1]) >= 0 ? clipProblem(x.bytes) : "no scene has this name";
        if (!m) { return; }
        if (why) { refused.push([label, "the character works, " + m[0] + " does not: " + why]); return; }
        (scenes[c.id] = scenes[c.id] || {})[m[1]] = x.bytes;
      });
      files.forEach(function (x) {                         // his walking figure, and his big figure with an expression
        var n = x.path.indexOf(folder) === 0 ? x.path.slice(folder.length) : "", m = /^figure-([a-z]+)\.(png|jpg)$/.exec(n), at = m && (m[1] === "page" ? 30 : EXPRESSIONS.indexOf(m[1]) + 1), mine;      // 30: TFLooks.PAGE, the figure of his page
        if (n !== "map.png" && !m) { return; }
        if (m && !at) { refused.push([label, "the character works, " + n + " does not: no expression has this name"]); return; }
        try {
          mine = looks[c.id] = looks[c.id] || { faces: {} };
          if (m) { mine.faces[at] = Object.assign(probeImage(x.bytes), { bytes: x.bytes }); } else { mine.sheet = Object.assign(probeImage(x.bytes), { bytes: x.bytes }); }
        } catch (e) { if (!(e instanceof PatchError)) { throw e; } refused.push([label, "the character works, " + n + " does not: " + e.message]); }
      });
      [[face, faces], [files.filter(function (x) { return x.path === folder + "figure.png" || x.path === folder + "figure.jpg"; })[0], figures]].forEach(function (one) {
        if (!one[0]) { return; }
        try { one[1][c.id] = Object.assign(probeImage(one[0].bytes), { bytes: one[0].bytes }); }
        catch (e) { if (!(e instanceof PatchError)) { throw e; } refused.push([label, "the character works, the picture does not: " + e.message]); }
      });
    });
    return { list: people, looks: looks, faces: faces, figures: figures, scenes: scenes };
  }

  // ---------------------------------------------------------------- booster packs (the rules of duel/content/pack/pack_schema.py)

  // ---------------------------------------------------------------- events (docs/events.md)

  var EVENT_FIELDS = ["schema", "id", "name", "start", "who", "who_name", "parts", "from", "to", "at", "until", "days", "room", "room_name", "area", "happens", "friend", "friendship", "after", "result", "not", "mark", "calendar", "any", "condition", "step"], EVENT_STEPS = 400,
    CONDITION_FIELDS = { friendship: ["who", "least", "most"], story: ["who", "least", "most"], event: ["event", "result"], date: ["from", "to"], time: ["at", "until"], money: ["least", "most"], medals: ["least", "most"], "rank-won": ["rank", "least", "most"], style: ["style"], worn: ["style"], card: ["number", "id", "least", "most"], sandwich: ["sandwich", "least", "most"], won: ["who", "least", "most"], lost: ["who", "least", "most"], partner: ["who"], known: ["who"], chance: ["percent"] },
    STEP_FIELDS = { say: ["who", "say", "side", "face"], tell: ["say"], leave: [], ask: ["answers", "goes"], "if": ["when", "any", "yes", "no"], duel: ["who", "deck", "second", "second_deck", "partner", "partner_deck", "again", "won", "lost", "draw"], card: ["number", "id", "count"], take: ["number", "id", "sandwich", "count"], join: ["who"], money: ["amount"], style: ["style", "wear"], music: ["track", "file", "to"], friendship: ["who", "points"],
      place: ["who", "x", "z", "dir"], walk: ["who", "x", "z", "run", "meanwhile"], turn: ["who", "dir", "to"], gone: ["who"], wait: ["seconds"], fade: ["to", "seconds"], shake: ["seconds", "strength"], picture: ["file", "to"], room: ["room", "room_name", "to"] },
    ON_MAP = ["place", "walk", "turn", "gone"];       // on the map of the room; there the player is the character 0
  function whole(v, low, high) { return typeof v === "number" && Number.isInteger(v) && v >= low && v <= high; }
  function person(v) { return whole(v, 2, 151) || (typeof v === "string" && PACK_ID.test(v)); }
  function hour(s) { var m = typeof s === "string" ? /^(\d\d):(\d\d)$/.exec(s) : null, n = m && Number(m[2]) < 60 ? Number(m[1]) * 60 + Number(m[2]) : 0; return n >= 345 && n <= 1425 && n % 15 === 0 ? n : 0; }
  function block(v) { return typeof v === "string" && /^[a-z0-9-]{1,40}$/.test(v); }
  /* What is wrong with a condition, of an event, of one of its steps or of a style. */
  /* What is wrong with how a character becomes a partner: [team] and [[way]] of character.toml. */
  var TEAM_FIELDS = ["join", "asks", "missing", "duel", "lost", "yes"], WAY_FIELDS = { card: ["number", "id", "name", "count", "keep"], sandwich: ["sandwich", "name", "count"], money: ["amount"], duel: [], question: ["ask", "answers", "right", "wrong"], friendship: ["least"], won: ["least"], event: ["event", "result"] };
  function wayProblems(c) {
    var out = [], t = c.team;
    function short(v, most) { return typeof v === "string" && v.trim() !== "" && v.length <= most; }
    if ((t !== undefined || c.way !== undefined) && c.changes) { return ["way: a character of the game keeps his own"]; }
    if (t !== undefined) {
      if (t === null || typeof t !== "object" || Array.isArray(t)) { return ["team: expected a table"]; }
      Object.keys(t).forEach(function (k) {
        if (TEAM_FIELDS.indexOf(k) < 0) { out.push("team." + k + ": unknown field"); } else if (k === "join" ? ["all", "one"].indexOf(t[k]) < 0 : !short(typeof t[k] === "string" ? t[k].replace(/^\{[a-z]+\} /, "") : t[k], 200)) { out.push("team." + k + (k === "join" ? ": all or one" : ": text of 1 to 200 characters")); }
      });
    }
    if (c.way === undefined) { return out; }
    if (!Array.isArray(c.way) || !c.way.length || c.way.length > 8) { return out.concat("way: 1 to 8 [[way]] tables"); }
    if (t && t.join === "one" && c.way.length > 4) { out.push("way: 4 at most when the player chooses one"); }
    if (c.way.filter(function (w) { return w && w.kind === "duel"; }).length > 1) { out.push("way: one duel is enough"); }
    c.way.some(function (w, i) {
      var at = "way[" + i + "]", fields, before = out.length;
      if (w === null || typeof w !== "object" || Array.isArray(w)) { out.push(at + ": expected a table"); return true; }
      if (!Object.prototype.hasOwnProperty.call(WAY_FIELDS, w.kind)) { out.push(at + ".kind: one of " + Object.keys(WAY_FIELDS).join(", ")); return true; }
      fields = WAY_FIELDS[w.kind];
      Object.keys(w).forEach(function (k) { if (k !== "kind" && k !== "words" && fields.indexOf(k) < 0) { out.push(at + "." + k + ": unknown field"); } });
      if (w.words !== undefined && !short(w.words, 40)) { out.push(at + ".words: text of 1 to 40 characters"); }
      if (w.name !== undefined && !short(w.name, 64)) { out.push(at + ".name: text of 1 to 64 characters"); }
      if (w.count !== undefined && !whole(w.count, 1, 99)) { out.push(at + ".count: 1 to 99"); }
      if (w.kind === "card" && ((w.number === undefined) === (w.id === undefined) || (w.number !== undefined ? !whole(w.number, 4007, 6957) : typeof w.id !== "string" || !PACK_ID.test(w.id)))) { out.push(at + ": a number of the game or the id of a card, one of them"); }
      if (w.keep !== undefined && typeof w.keep !== "boolean") { out.push(at + ".keep: true or false"); }
      if (w.kind === "sandwich" && !whole(w.sandwich, 1, 50)) { out.push(at + ".sandwich: the number of a sandwich, 1 to 50"); }
      if (w.kind === "money" && !whole(w.amount, 1, 60000)) { out.push(at + ".amount: 1 to 60000"); }
      if (w.kind === "friendship" && !whole(w.least, 1, 9)) { out.push(at + ".least: 1 to 9"); }
      if (w.kind === "won" && !whole(w.least, 1, 9999)) { out.push(at + ".least: 1 to 9999"); }
      if (w.kind === "event" && ((typeof w.event !== "string" || !PACK_ID.test(w.event)) || (w.result !== undefined && !(typeof w.result === "string" && /^(seen|won|lost|answer [1-5])$/.test(w.result))))) { out.push(at + ".event: the id of an event"); }
      if (w.kind === "question") {
        if (!short(w.ask, 200)) { out.push(at + ".ask: text of 1 to 200 characters"); }
        if (!Array.isArray(w.answers) || w.answers.length < 2 || w.answers.length > 5 || w.answers.some(function (a) { return !short(a, 40); })) { out.push(at + ".answers: 2 to 5 texts of 1 to 40 characters"); } else if (!whole(w.right, 1, w.answers.length)) { out.push(at + ".right: the number of the right answer"); }
        if (w.wrong !== undefined && !short(w.wrong, 200)) { out.push(at + ".wrong: text of 1 to 200 characters"); }
      }
      return out.length > before;
    });
    return out;
  }
  function conditionProblems(c, at, ofStyle) {
    var out = [], fields;
      if (c === null || typeof c !== "object" || Array.isArray(c)) { return [at + ": expected a table"]; }
      if (!Object.prototype.hasOwnProperty.call(CONDITION_FIELDS, c.is)) { out.push(at + ".is: one of " + Object.keys(CONDITION_FIELDS).join(", ")); return out; }
      fields = CONDITION_FIELDS[c.is];
      Object.keys(c).forEach(function (k) { if (["step", "is", "not", "who_name"].indexOf(k) < 0 && fields.indexOf(k) < 0) { out.push(at + "." + k + ": unknown field"); } });
      if (c.step !== undefined && !block(c.step)) { out.push(at + ".step: letters, digits and -"); }
      if (c.not !== undefined && typeof c.not !== "boolean") { out.push(at + ".not: true or false"); }
      if (fields.indexOf("who") >= 0 && !person(c.who)) { out.push(at + ".who: the number of a character or the id of one of a patch"); }
      if (fields.indexOf("least") >= 0) {
        var top = c.is === "friendship" ? 9 : c.is === "story" ? 100 : 9999999;
        ["least", "most"].forEach(function (k) { if (c[k] !== undefined && !whole(c[k], 0, top)) { out.push(at + "." + k + ": 0 to " + top); } });
        if (c.least === undefined && c.most === undefined && ["card", "sandwich", "won", "lost", "rank-won"].indexOf(c.is) < 0) { out.push(at + ": least, most, or both"); }
        if (whole(c.most, 0, top) && (c.least === undefined ? (["card", "sandwich", "won", "lost", "rank-won"].indexOf(c.is) < 0 ? 0 : 1) : c.least) > c.most) { out.push(at + ".most: less than least"); }
      }
      if (c.is === "event" && (typeof c.event !== "string" || !PACK_ID.test(c.event))) { out.push(at + ".event: the id of an event"); }
      if (c.result !== undefined && !(typeof c.result === "string" && /^(seen|won|lost|answer [1-5])$/.test(c.result))) { out.push(at + ".result: seen, won, lost, or answer 1 to 5"); }
      if (c.is === "date" && !(deckDay(c.from) && deckDay(c.to) && c.from <= c.to)) { out.push(at + ': from and to, days of the story from "05-01" to "12-31"'); }
      if (c.is === "time" && !((c.at !== undefined || c.until !== undefined) && (c.at === undefined || hour(c.at)) && (c.until === undefined || hour(c.until) > (hour(c.at) || 345)))) { out.push(at + ': at, until, or both: quarters of an hour from "05:45" to "23:45"'); }
      if (c.is === "card" && ((c.number === undefined) === (c.id === undefined) || (c.number !== undefined ? !whole(c.number, 4007, 6957) : typeof c.id !== "string" || !PACK_ID.test(c.id)))) { out.push(at + ": a number of the game or the id of a card, one of them"); }
      if (c.is === "sandwich" && !whole(c.sandwich, 1, 50)) { out.push(at + ".sandwich: the number of a sandwich, 1 to 50"); }
      if (c.is === "chance" && !whole(c.percent, 1, 99)) { out.push(at + ".percent: 1 to 99"); }
      if (c.is === "chance" && c.step === undefined) { out.push(at + ": chance is only for a step"); }
      if (c.is === "rank-won" && ["red", "yellow", "blue", "teacher"].indexOf(c.rank) < 0) { out.push(at + ".rank: red, yellow, blue or teacher"); }
      if (["style", "worn"].indexOf(c.is) >= 0 && (typeof c.style !== "string" || !PACK_ID.test(c.style))) { out.push(at + ".style: the id of a style"); }
      if (ofStyle && c.step !== undefined) { out.push(at + ".step: only for events"); }
    return out;
  }
  /* What is wrong with a parsed event.toml, as [text]; empty means valid. */
  function eventProblems(e) {
    /* A duel in this block or in those that lie inside. */
    function duelIn(name, deep) { return name !== undefined && deep < 50 && e.step.some(function (x) { return x && x.block === name && (x.kind === "duel" || [x.yes, x.no].concat(Array.isArray(x.goes) ? x.goes : []).some(function (b) { return duelIn(b, deep + 1); })); }); }
    var out = [], blocks = { "": true }, called = {}, duels = 0, asked = {}, used = {};
    function short(v, most) { return typeof v === "string" && v.trim() !== "" && v.length <= most; }
    Object.keys(e).forEach(function (k) { if (EVENT_FIELDS.indexOf(k) < 0) { out.push(k + ": unknown field"); } });
    if (e.schema !== undefined && e.schema !== 1) { out.push("schema: unsupported schema version"); }
    if (typeof e.id !== "string" || !PACK_ID.test(e.id)) { out.push("id: required, in the form namespace.key"); }
    if (!short(e.name, 40)) { out.push("name: required, 1 to 40 characters"); }
    if (["talk", "auto", "partner"].indexOf(e.start) < 0) { out.push("start: required, talk, auto or partner"); }
    if (e.start === "partner" && (typeof e.who !== "string" || !PACK_ID.test(e.who))) { out.push("who: required, a character of a patch, whom the player asks to be his partner"); }
    if (e.start === "partner" && e.happens === "must") { out.push("happens: must is not for a partner"); }
    if (e.start === "talk" && !person(e.who)) { out.push("who: required, the character the player talks to"); }
    ["who_name", "room_name"].forEach(function (k) { if (e[k] !== undefined && (typeof e[k] !== "string" || e[k].length > 64)) { out.push(k + ": text of at most 64 characters"); } });
    if (e.parts !== undefined && (!Array.isArray(e.parts) || !e.parts.length || e.parts.some(function (p, i) { return !whole(p, 1, 3) || e.parts.indexOf(p) !== i; }))) { out.push("parts: some of 1, 2 and 3"); }
    ["from", "to"].forEach(function (k) { if (!deckDay(e[k])) { out.push(k + ': required, a day of the story from "05-01" to "12-31"'); } });
    if (deckDay(e.from) && deckDay(e.to) && e.from > e.to) { out.push("to: before from"); }
    ["at", "until"].forEach(function (k) { if (e[k] !== undefined && !hour(e[k])) { out.push(k + ': a quarter of an hour from "05:45" to "23:45"'); } });
    if (e.until !== undefined && hour(e.until) && hour(e.until) <= (hour(e.at) || 345)) { out.push("until: not after at"); }
    if (e.days !== undefined && ["all", "week", "sunday"].indexOf(e.days) < 0) { out.push("days: all, week or sunday"); }
    if (e.room !== undefined && !whole(e.room, 1, 255)) { out.push("room: the number of a room, 1 to 255"); }
    if (e.area !== undefined && (e.start !== "auto" || e.room === undefined || !Array.isArray(e.area) || e.area.length !== 4 || e.area.some(function (v) { return !whole(v, 0, 255); }) || e.area[0] > e.area[2] || e.area[1] > e.area[3])) { out.push("area: the first x and z and the last x and z of some cells of the room, for an event that begins by itself in one room"); }
    if (e.happens !== undefined && ["once", "again", "must"].indexOf(e.happens) < 0) { out.push("happens: once, again or must"); }
    if (e.friendship !== undefined && (!Array.isArray(e.friendship) || e.friendship.length !== 2 || !whole(e.friendship[0], 1, 9) || !whole(e.friendship[1], e.friendship[0], 9) || !(person(e.friend) || (e.friend === undefined && e.start === "talk")))) { out.push("friendship: the lowest and the highest level, 1 to 9, with friend"); }
    if (e.after !== undefined && (typeof e.after !== "string" || !PACK_ID.test(e.after) || e.after === e.id)) { out.push("after: the id of another event"); }
    if (e.result !== undefined && !(typeof e.result === "string" && /^(seen|won|lost|answer [1-5])$/.test(e.result))) { out.push("result: seen, won, lost, or answer 1 to 5"); }
    if (e.not !== undefined && typeof e.not !== "boolean") { out.push("not: true or false"); }
    if (!Array.isArray(e.step) || !e.step.length || e.step.length > EVENT_STEPS) { out.push("step: 1 to " + EVENT_STEPS + " [[step]] tables"); return out; }
    ["calendar", "any", "mark"].forEach(function (k) { if (e[k] !== undefined && typeof e[k] !== "boolean") { out.push(k + ": true or false"); } });
    if (e.condition !== undefined && (!Array.isArray(e.condition) || e.condition.length > 400)) { out.push("condition: at most 400 [[condition]] tables"); return out; }
    (e.condition || []).some(function (c, i) {
      var wrong = conditionProblems(c, "condition[" + i + "]", false);
      out.push.apply(out, wrong);
      if (!out.length && c.step !== undefined) { asked[c.step] = true; }
      return wrong.length > 0;
    });
    function go(at, name) {                                // every piece is there once: no circles
      if (!block(name)) { out.push(at + ": the name of a block, letters, digits and -"); } else if (called[name]) { out.push(at + ": " + name + " is there twice"); }
      called[name] = true;
    }
    e.step.some(function (s, i) {
      var at = "step[" + i + "]", fields, before = out.length;
      if (s === null || typeof s !== "object" || Array.isArray(s)) { out.push(at + ": expected a table"); return true; }
      fields = STEP_FIELDS[s.kind];
      if (!Object.prototype.hasOwnProperty.call(STEP_FIELDS, s.kind)) { out.push(at + ".kind: one of " + Object.keys(STEP_FIELDS).join(", ")); return true; }
      Object.keys(s).forEach(function (k) { if (k !== "kind" && k !== "block" && k !== "who_name" && fields.indexOf(k) < 0) { out.push(at + "." + k + ": unknown field"); } });
      if (s.block !== undefined) { if (!block(s.block)) { out.push(at + ".block: letters, digits and -"); } blocks[s.block] = true; }
      if (fields.indexOf("who") >= 0 && !person(s.who) && !(s.who === 0 && ON_MAP.indexOf(s.kind) >= 0 && s.kind !== "gone")) { out.push(at + ".who: the number of a character or the id of one of a patch"); }
      if (fields.indexOf("say") >= 0 && !short(s.say, 200)) { out.push(at + ".say: text of 1 to 200 characters"); }
      if (s.side !== undefined && ["left", "right"].indexOf(s.side) < 0) { out.push(at + ".side: left or right"); }
      if (s.face !== undefined && !whole(s.face, 1, 19)) { out.push(at + ".face: 1 to 19"); }
      if (s.kind === "ask") {
        if (!Array.isArray(s.answers) || s.answers.length < 2 || s.answers.length > 5 || s.answers.some(function (a) { return !short(a, 40); })) { out.push(at + ".answers: 2 to 5 texts of 1 to 40 characters"); }
        else if (!Array.isArray(s.goes) || s.goes.length !== s.answers.length) { out.push(at + ".goes: a block for each answer"); } else { s.goes.forEach(function (g) { go(at + ".goes", g); }); }
      }
      if (s.kind === "if") {
        if (!asked[s.when] || used[s.when]) { out.push(at + ".when: the step of some conditions, its own"); }
        used[s.when] = true;
        if (s.any !== undefined && typeof s.any !== "boolean") { out.push(at + ".any: true or false"); }
        ["yes", "no"].forEach(function (k) { if (s[k] !== undefined) { go(at + "." + k, s[k]); } });
      }
      if (s.kind === "duel") {
        duels++;
        ["deck", "second_deck", "partner_deck"].forEach(function (k) { if (s[k] !== undefined && !whole(s[k], 1, 350) && !(typeof s[k] === "string" && PACK_ID.test(s[k]))) { out.push(at + "." + k + ": a deck of the game, 1 to 350, or the id of one of a patch"); } });
        ["second", "partner"].forEach(function (k) { if (s[k] !== undefined && !person(s[k])) { out.push(at + "." + k + ": the number of a character or the id of one of a patch"); } });
        if (s.second === undefined) { ["second_deck", "partner", "partner_deck"].forEach(function (k) { if (s[k] !== undefined) { out.push(at + "." + k + ": only in a Tag Duel, with second"); } }); }
        if (s.partner_deck !== undefined && s.partner === undefined) { out.push(at + ".partner_deck: only with partner"); }
        if (s.second !== undefined && (s.second === s.who || s.partner === s.who || s.partner === s.second)) { out.push(at + ": a Tag Duel needs three different characters"); }
        if (s.again !== undefined && typeof s.again !== "boolean") { out.push(at + ".again: true or false"); }
        if (s.again && s.draw !== undefined) { out.push(at + ".draw: a duel that has to be won has only won and lost"); }
        if (s.again && duelIn(s.lost, 0)) { out.push(at + ".lost: the same duel comes again, so there cannot be another one"); }
        ["won", "lost", "draw"].forEach(function (k) { if (s[k] !== undefined && !(k === "draw" && s.draw === s.lost)) { go(at + "." + k, s[k]); } });
      }
      if (s.kind === "card") {
        if ((s.number === undefined) === (s.id === undefined) || (s.number !== undefined ? !whole(s.number, 4007, 6957) : typeof s.id !== "string" || !PACK_ID.test(s.id))) { out.push(at + ": a number of the game or the id of a card, one of them"); }
        if (s.count !== undefined && !whole(s.count, 1, 3)) { out.push(at + ".count: 1 to 3"); }
      }
      if (ON_MAP.indexOf(s.kind) >= 0 && e.room === undefined && !e.step.some(function (x) { return x && x.kind === "room" && x.room !== undefined; })) { out.push(at + ": people move only in an event with a room"); }
      if (s.kind === "room" && ((s.room === undefined) === (s.to === undefined) || (s.room !== undefined ? !whole(s.room, 1, 255) : s.to !== "map") || (s.room_name !== undefined && (typeof s.room_name !== "string" || s.room_name.length > 64)))) { out.push(at + ": room, 1 to 255, or to = map"); }
      if (s.kind === "room" && s.to === "map" && e.step.slice(i + 1).some(function (x) { return x && (x.block || "") === (s.block || ""); })) { out.push(at + ": nothing can come after the map in its block"); }
      if (s.kind === "picture" && ((s.file === undefined) === (s.to === undefined) || (s.file !== undefined ? !PICTURE.test(s.file) : s.to !== "none"))) { out.push(at + ": file = a picture in the folder pictures, or to = none"); }
      if (["place", "walk"].indexOf(s.kind) >= 0 && !(whole(s.x, 0, 255) && whole(s.z, 0, 255))) { out.push(at + ": x and z, a cell of the room"); }
      if (s.dir !== undefined && !whole(s.dir, 0, 7)) { out.push(at + ".dir: 0 to 7"); }
      ["run", "meanwhile"].forEach(function (k) { if (s[k] !== undefined && typeof s[k] !== "boolean") { out.push(at + "." + k + ": true or false"); } });
      if (s.kind === "turn" && ((s.dir === undefined) === (s.to === undefined) || (s.to !== undefined && ((s.to !== 0 && !person(s.to)) || s.to === s.who)))) { out.push(at + ": dir, or to with another character"); }
      if (s.seconds !== undefined && !(typeof s.seconds === "number" && s.seconds >= 0.1 && s.seconds <= 20)) { out.push(at + ".seconds: 0.1 to 20"); }
      if (s.kind === "shake" && s.seconds === undefined) { out.push(at + ".seconds: required"); }
      if (s.strength !== undefined && !whole(s.strength, 1, 4)) { out.push(at + ".strength: 1 to 4"); }
      if (s.kind === "fade" && ["dark", "light"].indexOf(s.to) < 0) { out.push(at + ".to: dark or light"); }
      if (s.kind === "music" && ([s.track, s.file, s.to].filter(function (x) { return x !== undefined; }).length !== 1 || (s.file !== undefined && !SONG.test(s.file)) || (s.track !== undefined && !whole(s.track, 1, 23)) || (s.to !== undefined && ["room", "silence"].indexOf(s.to) < 0))) { out.push(at + ": track, 1 to 23, to = room or silence, or file = a sound in the folder music"); }
      if (s.kind === "style" && (typeof s.style !== "string" || !PACK_ID.test(s.style))) { out.push(at + ".style: the id of something the player can wear"); }
      if (s.wear !== undefined && typeof s.wear !== "boolean") { out.push(at + ".wear: true or false"); }
      if (s.kind === "take") {
        if ([s.number, s.id, s.sandwich].filter(function (v) { return v !== undefined; }).length !== 1 || (s.number !== undefined && !whole(s.number, 4007, 6957)) || (s.id !== undefined && (typeof s.id !== "string" || !PACK_ID.test(s.id))) || (s.sandwich !== undefined && !whole(s.sandwich, 1, 50))) { out.push(at + ": a number of the game, the id of a card or a sandwich from 1 to 50, one of them"); }
        if (s.count !== undefined && !whole(s.count, 1, 99)) { out.push(at + ".count: 1 to 99"); }
      }
      if (s.kind === "money" && (!whole(s.amount, -60000, 60000) || !s.amount)) { out.push(at + ".amount: 1 to 60000, or less than 0"); }
      if (s.kind === "friendship" && (!whole(s.points, -8000, 8000) || !s.points)) { out.push(at + ".points: 1 to 8000, or less than 0"); }
      return out.length > before;                          // one wrong step is enough
    });
    Object.keys(asked).forEach(function (k) { if (!out.length && !used[k]) { out.push("condition: no step " + k); } });
    if (duels > 10) { out.push("step: at most 10 duels"); }
    Object.keys(blocks).forEach(function (b) { if (b && !called[b]) { out.push("block " + b + ": nothing goes there"); } });
    if (!out.length) {                                     // a block that leads to itself is one that nothing outside leads to
      var reached = {}, open = [""], steps = function (b) { return e.step.filter(function (s) { return (s.block || "") === b; }); };
      while (open.length) { var b = open.pop(); reached[b] = true; steps(b).forEach(function (s) { [].concat(s.goes || [], s.won || [], s.lost || [], s.yes || [], s.no || []).forEach(function (g) { if (!reached[g]) { open.push(g); } }); }); }
      Object.keys(blocks).forEach(function (n) { if (!reached[n]) { out.push("block " + n + ": nothing goes there"); } });
    }
    return out;
  }
  var SONG = /^[a-z0-9][a-z0-9-]{0,39}\.(mp3|ogg|m4a|wav|flac)$/;      // in the folder music beside event.toml
  var PICTURE = /^[a-z0-9][a-z0-9-]{0,39}\.(png|jpg)$/;               // in its folder pictures
  /* Where a file of an event lies beside its event.toml; "" for a name that none can have. */
  function besideEvent(name) { return SONG.test(name) ? "music/" + name : PICTURE.test(name) ? "pictures/" + name : ""; }
  function openEvents(files, refused) {
    var events = [], ids = {};
    files.filter(function (f) { return /(^|\/)event\.toml$/.test(f.path); }).forEach(function (f) {
      var label = f.path.slice(0, -"/event.toml".length) || ".", e, problems;
      try { e = compiler.parseToml(text(f.bytes)); }
      catch (x) { refused.push([label, "event.toml: " + (x instanceof compiler.TomlError ? x.message : "not valid UTF-8")]); return; }
      problems = eventProblems(e);
      if (problems.length) { refused.push([label, "event.toml: " + problems[0]]); return; }
      if (ids[e.id]) { refused.push([label, "id " + e.id + " is also claimed by another event"]); return; }
      var folder = f.path.slice(0, -"event.toml".length), lacks;
      e.songs = {};                                        // its music and its pictures: no name can be both
      files.forEach(function (x) { var n = x.path.indexOf(folder) === 0 ? x.path.slice(folder.length) : ""; if (n && n === besideEvent(n.replace(/^.*\//, ""))) { e.songs[n.replace(/^.*\//, "")] = x.bytes; } });
      lacks = e.step.filter(function (s) { return (s.kind === "music" || s.kind === "picture") && s.file && !e.songs[s.file]; })[0];
      if (lacks) { refused.push([label, besideEvent(lacks.file) + " is missing"]); return; }
      ids[e.id] = true;
      events.push(e);
    });
    return events;
  }

  // ---------------------------------------------------------------- what the player wears (docs/styles.md)

  var STYLE_FIELDS = ["schema", "id", "name", "kind", "open", "any", "hint", "price", "sale_price", "sale_from", "sale_to", "sale_only", "condition"], SHOP_FIELDS = ["schema", "id", "enter", "bought", "poor", "sale"];
  /* What is wrong with a parsed style.toml, as [text]; empty means valid. Which ids there are is known by lib/styles.js. */
  function styleProblems(e) {
    var out = [];
    if (e.id === "game.shop") {                       // what the girl of the shop says about the styles
      Object.keys(e).forEach(function (k) { if (SHOP_FIELDS.indexOf(k) < 0) { out.push(k + ": unknown field"); } });
      if (e.schema !== undefined && e.schema !== 1) { out.push("schema: unsupported schema version"); }
      SHOP_FIELDS.slice(2).forEach(function (k) { if (e[k] !== undefined && (typeof e[k] !== "string" || !e[k].trim() || e[k].length > 127)) { out.push(k + ": 1 to 127 characters"); } });
      return out;
    }
    Object.keys(e).forEach(function (k) { if (STYLE_FIELDS.indexOf(k) < 0) { out.push(k + ": unknown field"); } });
    if (e.schema !== undefined && e.schema !== 1) { out.push("schema: unsupported schema version"); }
    if (typeof e.id !== "string" || !PACK_ID.test(e.id)) { out.push("id: required, in the form namespace.key"); }
    if (e.name !== undefined && (typeof e.name !== "string" || !e.name.trim() || e.name.length > 23)) { out.push("name: 1 to 23 characters"); }
    if (e.kind !== undefined && (["full", "head", "hair", "clothes"].indexOf(e.kind) < 0 || String(e.id).indexOf("game.") === 0)) { out.push("kind: full, head, hair or clothes, for what you have drawn"); }
    if (e.hint !== undefined && (typeof e.hint !== "string" || e.hint.length > 63)) { out.push("hint: at most 63 characters"); }
    ["open", "any", "sale_only"].forEach(function (k) { if (e[k] !== undefined && typeof e[k] !== "boolean") { out.push(k + ": true or false"); } });
    if (e.price !== undefined && !whole(e.price, 1, 999999)) { out.push("price: 1 to 999999"); }
    if (e.price !== undefined && e.open === true) { out.push("price: everybody has it from the start"); }
    if (["sale_price", "sale_from", "sale_to", "sale_only"].some(function (k) { return e[k] !== undefined; })) {
      if (e.price === undefined) { out.push("price: required, what it costs on other days"); }
      if (!(deckDay(e.sale_from) && deckDay(e.sale_to) && e.sale_from <= e.sale_to)) { out.push('sale_from and sale_to: days of the story from "05-01" to "12-31"'); }
      if (e.sale_price !== undefined && !(whole(e.sale_price, 1, 999999) && (!whole(e.price, 1, 999999) || e.sale_price < e.price))) { out.push("sale_price: less than price"); }
      if (e.sale_price === undefined && e.sale_only !== true) { out.push("sale_price: required, unless sale_only is true"); }
    }
    if (e.condition !== undefined && (!Array.isArray(e.condition) || e.condition.length > 20)) { out.push("condition: at most 20 [[condition]] tables"); return out; }
    (e.condition || []).forEach(function (c, i) {
      out.push.apply(out, conditionProblems(c, "condition[" + i + "]", true));
      if (c && c.is === "chance") { out.push("condition[" + i + "]: chance is only for a step of an event"); }
      if (c && c.is === "style" && c.style === e.id) { out.push("condition[" + i + "]: a style cannot need itself"); }
    });
    return out;
  }
  /* outfits: those drawn by the author, { id: outfit.png beside style.toml }. */
  function openStyles(files, refused, outfits) {
    var styles = [], ids = {};
    files.filter(function (f) { return /(^|\/)style\.toml$/.test(f.path); }).forEach(function (f) {
      var label = f.path.slice(0, -"/style.toml".length) || ".", e, problems;
      try { e = compiler.parseToml(text(f.bytes)); }
      catch (x) { refused.push([label, "style.toml: " + (x instanceof compiler.TomlError ? x.message : "not valid UTF-8")]); return; }
      problems = styleProblems(e);
      if (problems.length) { refused.push([label, "style.toml: " + problems[0]]); return; }
      if (ids[e.id]) { refused.push([label, "id " + e.id + " is also claimed by another style"]); return; }
      if (e.id.indexOf("game.") !== 0) {
        var picture = files.filter(function (x) { return x.path === f.path.slice(0, -"style.toml".length) + "outfit.png"; })[0];
        if (!picture) { refused.push([label, "outfit.png is missing: a style of your own is a picture"]); return; }
        if (!e.name) { refused.push([label, "style.toml: name: required, 1 to 23 characters"]); return; }
        try { outfits[e.id] = Object.assign(probeImage(picture.bytes), { bytes: picture.bytes }); }
        catch (x) { if (!(x instanceof PatchError)) { throw x; } refused.push([label, "outfit.png: " + x.message]); return; }
      }
      ids[e.id] = true;
      styles.push(e);
    });
    return styles;
  }

  var PACK_RARITIES = ["common", "rare", "super-rare", "ultra-rare", "ultimate-rare", "secret-rare", "ghost-rare"], PACK_ID = /^[a-z][a-z0-9_-]*[.][a-z0-9][a-z0-9._-]*$/;
  var PACK_FIELDS = ["schema", "id", "name", "price", "slots", "rarity", "message", "look", "replaces", "game_card"];

  /* What is wrong with a parsed pack.toml, as [text]; empty means valid. */
  function packProblems(pack) {
    var out = [];
    function whole(v, low, high) { return typeof v === "number" && Number.isInteger(v) && v >= low && v <= high; }
    function length(s) { return Array.from(s).length; }
    function rows(key, fields, each) {                     // [[key]] tables with these fields, no two with the same first one
      var seen = [];
      pack[key].forEach(function (r, i) {
        var at = key + "[" + i + "]";
        if (r === null || typeof r !== "object" || Array.isArray(r)) { out.push(at + ": expected a table"); return; }
        Object.keys(r).forEach(function (k) { if (fields.indexOf(k) < 0) { out.push(at + "." + k + ": unknown field"); } });
        var why = each(r);
        if (why) { out.push(at + "." + why); }
        var once = key === "game_card" ? r.number + " as " + r.rarity : r[fields[0]];      // a card can be there in several rarities
        if (why) { return; }
        if (seen.indexOf(once) >= 0) { out.push(at + "." + fields[0] + ": " + once + " appears twice"); }
        else { seen.push(once); }
      });
    }
    Object.keys(pack).forEach(function (k) { if (PACK_FIELDS.indexOf(k) < 0) { out.push(k + ": unknown field"); } });
    if (pack.schema !== undefined && pack.schema !== 1) { out.push("schema: unsupported schema version"); }
    if (typeof pack.id !== "string" || !PACK_ID.test(pack.id)) { out.push("id: required, in the form namespace.key"); }
    if (typeof pack.name !== "string" || length(pack.name) < 1 || length(pack.name) > 64) { out.push("name: required, 1 to 64 characters"); }
    if (!whole(pack.price, 0, 1000000)) { out.push("price: required integer from 0 to 1000000"); }
    if (!whole(pack.slots, 1, 20)) { out.push("slots: required integer from 1 to 20"); }
    if (pack.message !== undefined && (typeof pack.message !== "string" || length(pack.message) > 120)) { out.push("message: text of at most 120 characters"); }
    if (pack.replaces !== undefined && !whole(pack.replaces, 1, 48)) { out.push("replaces: integer from 1 to 48, a pack of the game"); }
    if (pack.look !== undefined && !whole(pack.look, 1, 48)) { out.push("look: integer from 1 to 48"); }
    if (pack.game_card !== undefined) {
      if (!Array.isArray(pack.game_card) || pack.game_card.length > 1000) { out.push("game_card: at most 1000 [[game_card]] tables"); }
      else {
        rows("game_card", ["number", "rarity"], function (r) {
          return !whole(r.number, 4007, 6957) ? "number: integer from 4007 to 6957" : PACK_RARITIES.indexOf(r.rarity) < 0 ? "rarity: not one of " + PACK_RARITIES.join(", ") : null;
        });
      }
    }
    if (!Array.isArray(pack.rarity) || !pack.rarity.length) { out.push("rarity: at least one [[rarity]] table is required"); }
    else {
      rows("rarity", ["name", "weight"], function (r) {
        return PACK_RARITIES.indexOf(r.name) < 0 ? "name: not one of " + PACK_RARITIES.join(", ") : !whole(r.weight, 1, 10000) ? "weight: required integer from 1 to 10000" : null;
      });
    }
    return out;
  }

  function openPacks(files, refused) {
    var packs = [], ids = {};
    files.filter(function (f) { return /(^|\/)pack\.toml$/.test(f.path); }).forEach(function (f) {
      var label = f.path.slice(0, -"/pack.toml".length) || ".", pack;
      try { pack = compiler.parseToml(text(f.bytes)); }
      catch (e) { refused.push([label, "pack.toml: " + (e instanceof compiler.TomlError ? e.message : "not valid UTF-8")]); return; }
      var problems = packProblems(pack);
      if (problems.length) { refused.push([label, "pack.toml: " + problems[0]]); return; }
      if (ids[pack.id]) { refused.push([label, "id " + pack.id + " is also claimed by another pack"]); return; }
      ids[pack.id] = true;
      var folder = f.path.slice(0, -"pack.toml".length), image = files.filter(function (x) { return x.path.indexOf(folder) === 0 && /^picture\.(png|jpg)$/.test(x.path.slice(folder.length)); })[0];
      if (image) {
        try { pack.picture = Object.assign(probeImage(image.bytes), { bytes: image.bytes }); }
        catch (e) { if (!(e instanceof PatchError)) { throw e; } refused.push([label, "the pack works, its picture does not: " + e.message]); }
      }
      packs.push(pack);
    });
    return packs;
  }

  // ---------------------------------------------------------------- videos (docs/features/F458/FEATURE.md, section 5)

  var CLIP_W = 480, CLIP_H = 272, CLIP_SECONDS = 5, CLIP_SOUND_RATE = 22050;

  /* Why these bytes are no video for the game, null when they are one. The checks of clip_open in platform/pc/clip.c; the pictures themselves are not read. */
  function clipProblem(b) {
    var v = new DataView(b.buffer, b.byteOffset, b.byteLength);
    if (b.length < 16 || String.fromCharCode(b[0], b[1], b[2], b[3]) !== "TFCL") { return "it is not a video made by the card editor"; }
    if (v.getUint16(4, true) !== 1) { return "it was made for another version"; }
    var rate = v.getUint16(6, true), frames = v.getUint32(8, true), samples = v.getUint32(12, true), at = 16 + 4 * (frames + 1);
    if ((rate !== 15 && rate !== 30) || frames < 1 || frames > 150 || frames > CLIP_SECONDS * rate || samples > CLIP_SECONDS * CLIP_SOUND_RATE) { return "it is longer than " + CLIP_SECONDS + " seconds or has wrong values"; }
    if (b.length > MAX_FILE_BYTES || b.length < at || v.getUint32(16, true) !== at) { return "it is damaged"; }
    for (var i = 0; i < frames; i++) {
      var next = v.getUint32(20 + 4 * i, true);
      if (next > b.length || next < at + 4 || b[at] !== 0xff || b[at + 1] !== 0xd8) { return "it is damaged"; }
      at = next;
    }
    return b.length - at === 2 * samples ? null : "it is damaged";
  }

  /* The moments that can have a video: a card with head [kind, sub-kind ...] and the names of its scripts. */
  function clipMoments(head, scripts) {
    var out = head[0] === 1 ? ["summon", "attack"] : head[1] === 3 ? ["activate", "field"] : ["activate"];
    return out.concat(scripts.map(function (s) { return s[0]; }).filter(function (n) { return n.indexOf("effect-") === 0; }).map(function (n) { return n.replace(/\.lua$/, ""); }));
  }

  // ---------------------------------------------------------------- patches

  function open(files) {
    var compiled = files.filter(function (f) { return /\.tfcards$/i.test(f.path); });
    if (compiled.length) {
      if (files.length > 1) { fail("a compiled .tfcards file must be alone in a patch"); }
      return { catalog: decode(compiled[0].bytes), art: {}, like: {}, clips: {}, packs: [], decks: [], banlists: [], characters: [], events: [], styles: [], outfits: {}, looks: {}, faces: {}, figures: {}, scenes: {}, refused: [], files: files };
    }
    files = files.filter(function (f) { return !isLitter(f.path); });
    if (!files.some(function (f) { return /(^|\/)(card|pack|deck|banlist|character|event|style)\.toml$/.test(f.path); })) { fail("no card.toml in it: a patch holds card folders"); }
    var built = compiler.compile(files), refused = built.refused.slice(), art = {};
    var catalog = built.bytes ? decode(built.bytes) : { archetypes: [], cards: [] }, known = {};
    catalog.cards.forEach(function (c) { known[c.id] = true; });
    var bad = {}, like = {};
    built.refused.forEach(function (r) { bad[r[0]] = true; });
    var kept = files.filter(function (f) { return /(^|\/)((card|pack|deck|banlist|character|event|style)\.toml|(portrait|figure|figure-[a-z]+)\.(png|jpg)|(map|outfit)\.png|original-effect\.txt|artwork\.[a-z0-9]{1,8}|picture\.(png|jpg)|(effect|summon)-[a-z][a-z0-9-]*\.lua|scene-[a-z]+\.clip|music\/[a-z0-9][a-z0-9-]{0,39}\.(mp3|ogg|m4a|wav|flac)|pictures\/[a-z0-9][a-z0-9-]{0,39}\.(png|jpg)|(summon|attack|activate|field|effect-[a-z][a-z0-9-]*)\.clip)$/.test(f.path); });
    files.forEach(function (f) {
      var m = /^(?:(.*)\/)?artwork\.[a-z0-9]{1,8}$/.exec(f.path);
      if (!m) { return; }
      var folder = m[1] || "", label = folder || ".", at = folder ? folder + "/card.toml" : "card.toml";
      var toml = files.filter(function (x) { return x.path === at; })[0];
      if (!toml || bad[label]) { return; }                 // its card is refused already, or it belongs to no card
      var id = compiler.parseToml(text(toml.bytes)).id;
      if (!known[id]) { return; }
      try { art[id] = Object.assign(probeImage(f.bytes), { bytes: f.bytes }); }
      catch (e) { if (!(e instanceof PatchError)) { throw e; } refused.push([label, "the card works, its picture does not: " + e.message]); }
    });
    files.forEach(function (f) {                           // the compiled form has no rarity: only the look of the name depends on it
      if (!/(^|\/)card\.toml$/.test(f.path)) { return; }
      var t;
      try { t = compiler.parseToml(text(f.bytes)); } catch (e) { return; }
      catalog.cards.forEach(function (c) { if (c.id === t.id && t.rarity) { c.rarity = t.rarity; }
        if (c.id === t.id && Array.isArray(t.filters)) { c.filters = t.filters; }
        if (c.id === t.id && t.token === true) { c.token = true; }
        if (c.id === t.id && t.frame && t.type === "monster") { c.frame = t.frame; }
        if (c.id === t.id && Array.isArray(t.names)) { c.names = t.names; }
        if (c.id === t.id && t.copies < 3) { c.copies = t.copies; }
        if (c.id === t.id && t.replaces) { c.replaces = t.replaces; }
        if (c.id === t.id && t.counters_max) { c.counters_max = t.counters_max; }
        if (c.id === t.id && t.password) { c.password = t.password; }
        if (c.id === t.id && t.obtain === "found") { c.obtain = t.obtain; }
        if (c.id === t.id && t.distribution) { c.distribution = t.distribution; }
        if (c.id === t.id && t.type === "monster") { ["toon", "spirit", "union", "gemini", "flip"].forEach(function (a) { if ((t.abilities || []).indexOf(a) >= 0) { c.ability = a; } }); } });
    });
    files.forEach(function (f) {                           // original-effect.txt: the number of the game's card whose effect this card uses
      var m = /^(?:(.*)\/)?original-effect\.txt$/.exec(f.path);
      if (!m) { return; }
      var folder = m[1] || "", label = folder || ".", at = folder ? folder + "/card.toml" : "card.toml";
      var toml = files.filter(function (x) { return x.path === at; })[0];
      if (!toml || bad[label]) { return; }
      var id = compiler.parseToml(text(toml.bytes)).id;
      if (!known[id]) { return; }
      var word = text(f.bytes).trim();
      if (!/^[0-9]{4}$/.test(word) || Number(word) < 4000 || Number(word) > 6956) {
        refused.push([label, "original-effect.txt must hold one card number from 4000 to 6956"]);
        return;
      }
      like[id] = Number(word);
      catalog.cards.forEach(function (c) { if (c.id === id && c.replaces === like[id]) { c.keeps = true; } });
    });
    var clips = {};
    files.forEach(function (f) {                           // NAME.clip: a video of the card; a wrong one leaves the card as it is
      var m = /^(?:(.*)\/)?([^/]+)\.(clip|mp4|webm|mov|mkv|avi|m4v|ogv)$/i.exec(f.path);
      if (!m) { return; }
      var folder = m[1] || "", label = folder || ".", name = m[2] + "." + m[3], at = folder ? folder + "/card.toml" : "card.toml";
      var toml = files.filter(function (x) { return x.path === at; })[0];
      if (!toml || bad[label]) { return; }
      var id = compiler.parseToml(text(toml.bytes)).id;
      if (!known[id]) { return; }
      var card = catalog.cards.filter(function (c) { return c.id === id; })[0], moments = clipMoments(card.head, card.scripts);
      if (m[3] !== "clip") { refused.push([label, "the card works, " + name + " is not used: choose the video in the card editor, which converts it"]); return; }
      if (moments.indexOf(m[2]) < 0) { refused.push([label, "the card works, " + name + " is not used: this card can have " + moments.map(function (x) { return x + ".clip"; }).join(", ")]); return; }
      var why = clipProblem(f.bytes);
      if (why) { refused.push([label, "the card works, its video " + name + " does not: " + why]); return; }
      (clips[id] = clips[id] || {})[m[2]] = f.bytes;
    });
    files.forEach(function (f) {                           // the same for a script
      var m = /^(?:(.*)\/)?([^/]+\.lua)$/i.exec(f.path);
      if (!m || /^((effect|summon)-[a-z][a-z0-9-]*|ai)\.lua$/.test(m[2])) { return; }
      if (files.some(function (x) { return x.path === (m[1] ? m[1] + "/" : "") + "card.toml"; })) {
        refused.push([m[1] || ".", m[2] + " is not used: call it effect-NAME.lua or summon-NAME.lua, in lower case, NAME starting with a letter"]);
      }
    });
    files.forEach(function (f) {                           // a picture with another name would be missed without a word
      var m = /^(?:(.*)\/)?([^/]+\.(?:png|jpe?g|gif|webp|bmp))$/i.exec(f.path);
      if (!m || /^(artwork|summon|attack)\.[a-z0-9]{1,8}$/.test(m[2])) { return; }
      if (files.some(function (x) { return x.path === (m[1] ? m[1] + "/" : "") + "card.toml"; })) {
        refused.push([m[1] || ".", m[2] + " is not used: the picture of a card must be called artwork.png or artwork.jpg, in lower case"]);
      }
    });
    var people = openCharacters(files, refused);
    var outfits = {};
    return { catalog: catalog, art: art, like: like, clips: clips, packs: openPacks(files, refused), decks: openDecks(files, refused), banlists: openBanlists(files, refused), events: openEvents(files, refused), styles: openStyles(files, refused, outfits), outfits: outfits, looks: people.looks, characters: people.list, faces: people.faces, figures: people.figures, scenes: people.scenes, refused: refused, files: kept };
  }

  var api = { besideEvent: besideEvent, unzip: unzip, zip: zip, open: open, decode: decode, merge: merge, packProblems: packProblems, deckProblems: deckProblems, banlistProblems: banlistProblems, characterProblems: characterProblems, eventProblems: eventProblems, styleProblems: styleProblems, canLend: canLend, ofGame: ofGame, PEOPLE_SAY: PEOPLE_SAY, TASTES: TASTES, SCENES: SCENES, PACK_RARITIES: PACK_RARITIES, clipProblem: clipProblem, clipMoments: clipMoments, CLIP: { width: CLIP_W, height: CLIP_H, seconds: CLIP_SECONDS, soundRate: CLIP_SOUND_RATE }, probeImage: probeImage, crc32: crc32, PatchError: PatchError };
  if (typeof module !== "undefined" && module.exports) { module.exports = api; }
  root.TFPatch = api;
})(typeof globalThis !== "undefined" ? globalThis : this);
