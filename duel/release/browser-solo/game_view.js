/* TFView: what the author makes, on the screen of the game (480x272): a line of dialogue with the figure of who says it, and the panel of a card.
 * The places and sizes are those of the game: src/libfield/f_msg.c, f_bustup.c, src/BOOT/cardlist.c. The window itself is drawn here, plainer than the game's.
 *
 *   TFView.talk(canvas, { name, text, page, figure, bust })  -> the number of pages; figure: an image of the author; bust: TFView.bust; both can be left out
 *   TFView.panel(canvas, card, picture)                      -> { lines, room }: the lines of the text and how many are seen without scrolling
 *   TFView.bust(files)                                       -> a canvas of 480x272 with a figure of the game, from the files of TFDisc.bust
 *   TFView.face(figure, size)                                -> a square canvas with the face of such a figure, or of an image of the author
 *   TFView.gim(bytes)                                        -> { width, height, data } of a texture of the game, or null       (docs/formats.md) */
"use strict";
const TFView = (() => {
  const W = 480, H = 272, SCALE = 2;
  const u16 = (d, o) => d[o] | d[o + 1] << 8, s16 = (d, o) => u16(d, o) << 16 >> 16, u32 = (d, o) => (u16(d, o) | u16(d, o + 2) << 16) >>> 0, i32 = (d, o) => u32(d, o) | 0;
  const f32 = (d, o) => new DataView(d.buffer, d.byteOffset, d.byteLength).getFloat32(o, true);

  // ---- textures
  function colour(format, v) {
    if (format === 0) { return [(v & 31) * 255 / 31, (v >> 5 & 63) * 255 / 63, (v >> 11 & 31) * 255 / 31, 255]; }
    if (format === 1) { return [(v & 31) * 255 / 31, (v >> 5 & 31) * 255 / 31, (v >> 10 & 31) * 255 / 31, v >> 15 ? 255 : 0]; }
    return format === 2 ? [(v & 15) * 17, (v >> 4 & 15) * 17, (v >> 8 & 15) * 17, (v >> 12) * 17] : [v & 255, v >> 8 & 255, v >> 16 & 255, v >>> 24];
  }
  /* set: which of its palettes, for a sheet that has the same people in several colours (gim_set_texture_sub). */
  function gim(d, set = 0) {
    const at = {};
    for (let o = 16; o + 16 <= d.length;) { const id = u16(d, o), size = u32(d, o + 4); if (!size) { break; } at[id] = o + 16; o += id === 2 || id === 3 ? 16 : size; }
    const head = (o) => o && { format: u16(d, o + 4), order: u16(d, o + 6), width: u16(d, o + 8), height: u16(d, o + 10), bits: u16(d, o + 12), wide: u16(d, o + 14) || 1, high: u16(d, o + 16) || 1, at: o + u32(d, o + 28), sets: u16(d, o + 44) === 3 ? u16(d, o + 42) * u16(d, o + 46) : 1, list: o + u32(d, o + 24) };
    const p = head(at[4]), c = head(at[5]);
    if (!p || p.format > 5 || (p.format > 3 && !c) || p.width > 1024 || p.height > 1024) { return null; }
    if (c && set > 0 && set < c.sets) { c.at = at[5] + u32(d, c.list + 4 * set); }
    const pitch = Math.ceil(p.width * p.bits / 8 / p.wide) * p.wide, out = new Uint8ClampedArray(p.width * p.height * 4), step = c && c.bits / 8;
    const read = (o, n) => (n === 4 ? u32(d, o) : n === 2 ? u16(d, o) : d[o]) || 0, palette = c && p.format > 3 ? Array.from({ length: c.width * c.height }, (_, i) => colour(c.format, read(c.at + i * step, step))) : null;
    // order 1: blocks of 16 bytes by 8 rows, one after the other
    const place = (x, y) => p.at + (p.order === 1 ? (y >> 3) * pitch * 8 + (x >> 4) * 128 + (y & 7) * 16 + (x & 15) : y * pitch + x);
    for (let y = 0; y < p.height; y++) {
      for (let x = 0; x < p.width; x++) {
        const o = place(x * p.bits >> 3, y), v = p.format === 4 ? d[o] >> 4 * (x & 1) & 15 : read(o, p.bits / 8);
        out.set((palette ? palette[v] : colour(p.format, v)) || [0, 0, 0, 0], (y * p.width + x) * 4);
      }
    }
    return { width: p.width, height: p.height, data: out };
  }

  // ---- the animations of the game (EHF, src/BOOT/ehf.c): one frame of them, only textured rectangles
  /* -> [[name of the texture, [u, v, w, h] as parts of 1, [a, b, c, d, e, f] that puts that part, 1x1, on the screen]] */
  function frameOf(d, frame) {
    const H0 = 16, movie = i32(d, H0), chars = i32(d, H0 + 24), textures = i32(d, H0 + 32), out = [];
    const sprite = (chr, from, size, tracks, start) => ({ chr, at: from, end: from + size, tracks, start, frame: -1, wait: 0, inside: new Map() });
    const root = sprite(0, i32(d, H0 + 16), i32(d, H0 + 20));
    function step(c) {
      c.frame++;
      if (c.chr && c.frame >= i32(d, c.chr + 4)) { c.at = c.chr + i32(d, c.chr + 8); c.frame = 0; c.wait = 0; c.inside.clear(); }
      if (c.wait > 0) { c.wait--; } else {
        while (c.at < c.end) {
          const id = i32(d, c.at), track = u16(d, c.at + 4), depth = u16(d, c.at + 6), mask = u16(d, c.at + 8), wait = u16(d, c.at + 10);
          c.at += 12;
          if (id === -1) { c.inside.delete(depth); } else {
            const chr = chars + id * 16, type = i32(d, chr), table = chr + i32(d, chr + (type === 0 ? 32 : type === 1 ? 12 : 16));
            const made = type === 3 ? sprite(chr, chr + i32(d, chr + 8), i32(d, chr + 12)) : { chr };
            c.inside.set(depth, Object.assign(made, { type, mask, start: c.frame, track: table + i32(d, table + 4 * track) }));
          }
          if (wait > 0) { c.wait = wait - 1; break; }
        }
      }
      c.inside.forEach((k) => { if (k.type === 3) { step(k); } });
    }
    const times = (m, n) => [m[0] * n[0] + m[2] * n[1], m[1] * n[0] + m[3] * n[1], m[0] * n[2] + m[2] * n[3], m[1] * n[2] + m[3] * n[3], m[0] * n[4] + m[2] * n[5] + m[4], m[1] * n[4] + m[3] * n[5] + m[5]];
    function matrix(t, now) {                                                          // of the last key that has begun
      const m = [0, 4, 8, 12, 16, 20].map((o) => f32(d, t + o)), flags = u16(d, t + 36), n = u16(d, t + 38), size = u16(d, t + 40);
      let k = t + 44;
      for (let i = 1; i < n && u16(d, t + 44 + i * size) <= now; i++) { k = t + 44 + i * size; }
      if (!n) { return m; }
      k += 2;
      for (const [bit, a, b, scale] of [[1, 4, 5, 24], [2, 0, 3, 28], [4, 1, 2, 32]]) { if (flags & bit) { m[a] += s16(d, k) * f32(d, t + scale); m[b] += s16(d, k + 2) * f32(d, t + scale); k += 4; } }
      return m;
    }
    function draw(c, m) {
      [...c.inside.entries()].sort((a, b) => a[0] - b[0]).forEach(([, k]) => {
        const here = times(m, matrix(k.track, c.frame - k.start));
        if (k.type === 3) { draw(k, here); return; }
        if (k.type !== 0 || k.mask) { return; }
        const s = f32(d, k.chr + 12), shape = times(here, [s, 0, 0, s, f32(d, k.chr + 4), f32(d, k.chr + 8)]), meshes = k.chr + i32(d, k.chr + 16), verts = k.chr + i32(d, k.chr + 24);
        for (let o = meshes; o < meshes + i32(d, k.chr + 20); o += 24) {
          const tex = u32(d, o + 12), count = u32(d, o + 20) & 0xFFFF, v = verts + i32(d, o + 16);
          if (!tex || count !== 4 || (u32(d, o + 8) & 0x183) !== 0x102) { continue; }
          const p = Array.from({ length: 4 }, (_, i) => [s16(d, v + 10 * i) / 2048, s16(d, v + 10 * i + 2) / 2048, s16(d, v + 10 * i + 4), s16(d, v + 10 * i + 6)]);
          const us = p.map((q) => q[0]), vs = p.map((q) => q[1]), u = Math.min(...us), w = Math.max(...us) - u, t = Math.min(...vs), h = Math.max(...vs) - t;
          const corner = (cu, cv) => p.find((q) => (q[0] > u + w / 2) === cu && (q[1] > t + h / 2) === cv), a = corner(false, false), b = corner(true, false), e = corner(false, true);
          if (!a || !b || !e || w <= 0 || h <= 0) { continue; }
          let name = "";
          for (let i = 0; i < 12 && d[textures + (tex & 0xFFFF) + i]; i++) { name += String.fromCharCode(d[textures + (tex & 0xFFFF) + i]); }
          out.push([name, [u, t, w, h], times(shape, [b[2] - a[2], b[3] - a[3], e[2] - a[2], e[3] - a[3], a[2], a[3]])]);
        }
      });
    }
    for (let i = 0; i <= frame; i++) { step(root); }
    draw(root, [0.05, 0, 0, 0.05, -0.05 * i32(d, movie + 16), -0.05 * i32(d, movie + 24)]);
    return out;
  }

  const board = (w, h) => Object.assign(document.createElement("canvas"), { width: w, height: h });
  /* What is painted on a canvas: { x, y } its middle and w, its width; null for nothing. */
  function middle(c) {
    const d = c.getContext("2d").getImageData(0, 0, c.width, c.height).data;
    let left = c.width, right = -1, top = c.height, bottom = -1;
    for (let y = 0; y < c.height; y++) { for (let x = 0; x < c.width; x++) { if (d[4 * (y * c.width + x) + 3] > 60) { left = Math.min(left, x); right = Math.max(right, x); top = Math.min(top, y); bottom = Math.max(bottom, y); } } }
    return right < 0 ? null : { x: (left + right + 1) / 2, y: (top + bottom + 1) / 2, w: right + 1 - left };
  }
  /* A figure of the game has its mouth apart: the face is around it, however wide the hair or a raised hand is. In an image of the author the head is taken to be at the top, where most of the picture is. */
  function face(from, size) {
    const k = from.mouth !== undefined ? 1 : Math.min(256 / from.width, 256 / from.height), c = board(Math.ceil(from.width * k), Math.ceil(from.height * k)), g = c.getContext("2d", { willReadFrequently: true });
    g.drawImage(from, 0, 0, c.width, c.height);
    const d = g.getImageData(0, 0, c.width, c.height).data, mouth = from.mouth && from.mouth.w < 90 ? from.mouth : null;
    const solid = (x, y) => d[4 * (c.width * y + x) + 3] > 60, row = (y) => { const l = []; for (let x = mouth ? Math.max(0, Math.round(mouth.x) - 12) : 0; x < (mouth ? Math.min(c.width, Math.round(mouth.x) + 12) : c.width); x++) { if (solid(x, y)) { l.push(x); } } return l; };
    let top = 0;
    while (top < c.height - 1 && row(top).length < 4) { top++; }
    let x, y, wide;
    if (mouth && mouth.y > top + 10) {
      wide = Math.max(70, Math.min(130, (mouth.y - top) * 1.35)); x = mouth.x; y = Math.max(top - 4, mouth.y - wide * 0.72);
    } else {
      const all = [];
      for (let i = top; i < Math.min(c.height, top + 60); i++) { all.push(...row(i)); }
      all.sort((a, b) => a - b);
      const at = (p) => all[Math.floor(p * (all.length - 1))] || 0;
      wide = Math.max(70, Math.min(120, (at(0.9) - at(0.1)) * 1.3)); x = at(0.5); y = Math.max(0, top - 4);
    }
    const out = board(size, size), o = out.getContext("2d");
    o.imageSmoothingQuality = "high";
    o.drawImage(from, (x - wide / 2) / k, y / k, wide / k, wide / k, 0, 0, size, size);
    return out;
  }
  /* The figure looks at us with its mouth closed: frame 4 of a pose, which begins at `pose` (field_anim_frames; TFDisc.poses). First the mouth, then the body, as fld_bu_draw does. */
  function bust(files, pose = 0) {
    const all = board(W, H), g = all.getContext("2d"), made = new Map();
    const texture = (name) => {
      if (!made.has(name)) {
        const p = files[name + ".gim"] && gim(files[name + ".gim"]), c = p && board(p.width, p.height);
        if (c) { c.getContext("2d").putImageData(new ImageData(p.data, p.width, p.height), 0, 0); }
        made.set(name, c);
      }
      return made.get(name);
    };
    for (const file of ["mouth.ehf", "body.ehf"]) {
      for (const [name, [u, v, w, h], m] of files[file] ? frameOf(files[file], pose + 4) : []) {
        const t = texture(name);
        if (!t) { continue; }
        const sw = Math.round(w * t.width), sh = Math.round(h * t.height), x = Math.round(m[4]), y = Math.round(m[5]);
        if (Math.abs(m[1]) < 0.5 && Math.abs(m[2]) < 0.5) { g.drawImage(t, Math.round(u * t.width), Math.round(v * t.height), sw, sh, x, y, Math.round(m[0]), Math.round(m[3])); continue; }
        g.setTransform(m[0] / sw, m[1] / sw, m[2] / sh, m[3] / sh, m[4], m[5]);
        g.drawImage(t, Math.round(u * t.width), Math.round(v * t.height), sw, sh, 0, 0, sw, sh);
        g.setTransform(1, 0, 0, 1, 0, 0);
      }
      if (file === "mouth.ehf") { all.mouth = middle(all); }
    }
    return all;
  }

  // ---- letters: the port draws with Liberation Sans, 18 pixels for the size 20 of the game (platform/pc/font.c)
  const font = (size) => `${size * 0.9}px "Liberation Sans", Arial, Helvetica, sans-serif`;
  /* Lines of at most `width`. A word that is longer than a line is cut. */
  function wrap(g, text, width) {
    const out = [];
    for (const part of String(text).split("\n")) {
      let line = "";
      for (let word of part.split(" ")) {
        if (line && g.measureText(line + " " + word).width <= width) { line += " " + word; continue; }
        if (line) { out.push(line); }
        while (word.length > 1 && g.measureText(word).width > width) { let n = word.length - 1; while (n > 1 && g.measureText(word.slice(0, n)).width > width) { n--; } out.push(word.slice(0, n)); word = word.slice(n); }
        line = word;
      }
      out.push(line);
    }
    return out;
  }
  function begin(canvas, w, h) {
    canvas.width = w * SCALE; canvas.height = h * SCALE;
    const g = canvas.getContext("2d");
    g.scale(SCALE, SCALE);
    g.imageSmoothingQuality = "high";
    g.textBaseline = "alphabetic";
    return g;
  }

  const PLAYER = "Player";                                                             // nobody knows yet how the player calls himself
  /* cast: more figures, those behind first: { bust or figure, x: how far from the middle }. quiet: without the window. behind: a picture of the place (room_view.js). */
  function talk(canvas, { name, text, page = 0, figure, bust: game, cast = [], quiet = false, behind = null }) {
    const g = begin(canvas, W, H), sky = g.createLinearGradient(0, 0, 0, H);
    sky.addColorStop(0, "#5f7f9c"); sky.addColorStop(1, "#33475a");
    g.fillStyle = sky; g.fillRect(0, 0, W, H);
    if (behind) { g.drawImage(behind, 0, 0, W, H); }
    for (const c of [...cast, { bust: game, figure, x: 0 }]) {
      if (c.bust) { g.drawImage(c.bust, c.x, 0); }
      if (c.figure) { const k = Math.min(256 / c.figure.width, 256 / c.figure.height), w = c.figure.width * k, h = c.figure.height * k; g.drawImage(c.figure, 112 + c.x + (256 - w) / 2, H - h, w, h); }
    }
    if (quiet) { return 1; }
    const box = (x, y, w, h, r, fill, line) => { g.beginPath(); g.roundRect(x + 0.5, y + 0.5, w - 1, h - 1, r); g.fillStyle = fill; g.fill(); g.strokeStyle = line; g.stroke(); };
    g.font = font(14);
    if (name) { box(39, 192, Math.ceil(g.measureText(name).width) + 20, 22, 3, "#2c5a8c", "#12263c"); g.fillStyle = "#fff"; g.fillText(name, 45, 207); }
    box(39, 210, 400, 60, 3, "#f4f1e6", "#12263c");
    const lines = wrap(g, String(text || "").replaceAll("{player}", PLAYER), 367), pages = Math.max(1, Math.ceil(lines.length / 3)), at = Math.min(page, pages - 1);
    g.fillStyle = "#000";
    lines.slice(3 * at, 3 * at + 3).forEach((line, i) => g.fillText(line, 47, 228 + 16 * i));
    if (at < pages - 1) { g.beginPath(); g.moveTo(420, 255); g.lineTo(432, 255); g.lineTo(426, 263); g.fillStyle = "#2c5a8c"; g.fill(); }
    return pages;
  }

  /* The panel at the left of a duel and of the deck editor: the card, its values, and the box in which its text scrolls. */
  function panel(canvas, c, picture) {
    const g = begin(canvas, 146, H), face = board(1, 1), stat = (v) => (v < 0 ? "?" : v);
    g.fillStyle = "#1d2b44"; g.fillRect(0, 0, 146, H);
    TFFace.draw(face, c, picture);
    g.drawImage(face, 5, 4, 108, 154);
    g.fillStyle = "#314a75"; g.fillRect(1, 157, 135, 17);
    g.fillStyle = "#fff"; g.font = "bold " + font(12);
    g.fillText(c.head[0] === 1 ? `ATK ${stat(c.atk)}   DEF ${stat(c.def)}` : c.name, 6, 169.5, 126);
    g.fillStyle = "rgba(0,0,0,.6)"; g.fillRect(1, 174, 135, 97);
    g.font = font(12);
    const parts = [["#ffff00", c.name], ["#00ff00", TFFace.typeOf(c)], ["#ffffff", c.description || ""]].filter(([, t]) => t), lines = parts.flatMap(([ink, t]) => wrap(g, t, 132).map((line) => [ink, line])), room = 7;
    g.save(); g.beginPath(); g.rect(3, 177, 132, 91); g.clip();
    lines.slice(0, room + 1).forEach(([ink, line], i) => { g.fillStyle = ink; g.fillText(line, 3, 187 + 12 * i + i); });
    g.restore();
    if (lines.length > room) { g.fillStyle = "#8fa6cc"; g.fillRect(139, 184, 5, 77); g.fillStyle = "#fff"; g.fillRect(139, 184, 5, Math.max(8, 77 * room / lines.length)); }
    return { lines: lines.length, room };
  }
  return { talk, panel, bust, face, gim, frameOf, wrap };
})();
if (typeof module !== "undefined" && module.exports) { module.exports = TFView; }
