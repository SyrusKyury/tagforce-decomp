/* TFFace: draws a card as the player sees it, and the icons of the editor's lists. No DOM outside of what it is given.
 *
 *   ready                      resolves when the graphics are there
 *   draw(canvas, c, picture)   c: a decoded card (or one in that shape), picture: an image or null. Units: the 108 x 154 of a card on the
 *                              game's screen, with everything where the game puts it (src/BOOT/cardlist.c, card_draw_card)
 *   light(rarity, letters, printed, whole)   the light of a rarity over a card, one element for every place that shows one, null for a common card: put it after the
 *                              picture, in a box with a position. The letters of the name shine (rare, ultra), and the illustration (super, ultra).
 *                              Ultimate (stamped in metal), Secret (glitter all over the picture) and Ghost (a pale picture) need whole, the canvas with the card, to see its picture.
 *                              letters: a mask, name(c) for a card drawn here or printedName(canvas) for the picture of a printed one, null: none
 *   rarity(name)               the rarity as a card has it, also from the names a pack has for them
 *   icon(set, key)             a small element for an option; set: "race", "attribute", "type", "subtype", "category", "frame", "level", "word", "filter"; null: it has none
 *
 * The graphics are card_sheet.png (TF_SHEET, base64, written by build_demo.py): six card frames and the icons of Yu-Gi-Oh! GX Tag Force,
 * (c) Konami, ripped by Phongpon. Those of the filters are filter_icons.png (TF_FILTERS), which tools/filter_icons.py makes; it can be missing. */
"use strict";
const TFFace = (() => {
  const W = 108, H = 154, SCALE = 3, SHEET = [790, 154], ICONS = [666, 0], CELL = 17;
  const RACE = ["dragon", "zombie", "fiend", "pyro", "sea-serpent", "rock", "machine", "fish", "dinosaur", "insect", "beast", "beast-warrior", "plant", "aqua",
    "warrior", "winged-beast", "fairy", "spellcaster", "thunder", "reptile", "divine-beast"];
  const ATTRIBUTE = ["light", "dark", "water", "fire", "earth", "wind"], SUBTYPE = ["counter", "field", "equip", "continuous", "quick-play", "ritual"];
  // the place of each frame in the sheet, and a color for the time without it
  const FRAMES = { normal: [0, "#c99e3e"], effect: [1, "#c97533"], ritual: [2, "#4695ca"], spell: [3, "#31a888"], trap: [4, "#c5629c"], fusion: [5, "#9d5eba"], token: [0, "#96979c"] };
  // the colors an author can choose for the frame of a monster: that of a Normal Monster is changed as platform/pc/frames.c does it
  const COLORS = { red: [182, 74, 52], blue: [52, 84, 190], yellow: [226, 214, 62] }, NORMAL = [201, 156, 57], painted = {};
  function inColor(name) {
    if (!painted[name]) {
      const c = painted[name] = Object.assign(document.createElement("canvas"), { width: W, height: H }), g = c.getContext("2d", { willReadFrequently: true });
      g.drawImage(sheet, 0, 0, W, H, 0, 0, W, H);
      const all = g.getImageData(0, 0, W, H), d = all.data, to = COLORS[name];
      for (let i = 0; i < d.length; i += 4) { if (d[i] - d[i + 1] > 50) { continue; } const part = (Math.max(d[i], d[i + 1], d[i + 2]) - Math.min(d[i], d[i + 1], d[i + 2])) / 144; for (let k = 0; k < 3; k++) { d[i + k] += (to[k] - NORMAL[k]) * part; } }
      g.putImageData(all, 0, 0);
    }
    return painted[name];
  }
  // moments, actions, zones, rules, filters and kinds for which the sheet has a fitting icon: [set, key]
  const SPELL = ["attribute", "spell"], TRAP = ["attribute", "trap"], COUNTER = ["subtype", "counter"], STAR = ["level", "star"], CARD = ["frame", "normal"];
  const LIKE = { always: ["subtype", "continuous"], equipped: ["subtype", "equip"], quick: ["subtype", "quick-play"], from_hand_quick: ["subtype", "quick-play"], ritual: ["subtype", "ritual"],
    on_activation: COUNTER, negate: COUNTER, negate_attack: COUNTER, negate_summon: COUNTER, disable: COUNTER, spell: SPELL, spell_trap: SPELL, destroy_spell_trap: SPELL,
    unaffected_by_spells: SPELL, unaffected_by_traps: TRAP, spell_counter: SPELL, equip: ["subtype", "equip"], fusion: ["frame", "fusion"], fusion_material: ["frame", "fusion"],
    token: ["frame", "token"], monster: CARD, destroy_monster: CARD, any_summon: CARD, level: STAR, lv: STAR, attribute: ["attribute", "light"], race: ["race", "dragon"], type: ["race", "dragon"] };
  let sheet = null, sheetUrl = "", filtersUrl = "", choicesUrl = "";
  const ready = (async () => {
    const blob = new Blob([Uint8Array.from(atob(TF_SHEET), (c) => c.charCodeAt(0))], { type: "image/png" });
    sheet = await createImageBitmap(blob);
    sheetUrl = URL.createObjectURL(blob);
    if (typeof TF_FILTERS === "string" && TF_FILTERS) { filtersUrl = "data:image/png;base64," + TF_FILTERS; }
  })();

  /* The place of an icon in the sheet, null when it has none. The rows are those of the game's own atlas (cardlist_rects). */
  function place(set, key) {
    const cell = (n) => [ICONS[0] + n % 7 * CELL, ICONS[1] + Math.floor(n / 7) * CELL, CELL, CELL];
    if (set === "race") { return RACE.includes(key) ? cell(RACE.indexOf(key)) : null; }
    if (set === "subtype") { return key === "normal" ? cell(27) : SUBTYPE.includes(key) ? cell(21 + SUBTYPE.indexOf(key)) : null; }
    if (set === "frame" || set === "category" || (set === "type" && key === "monster")) {      // a whole card, small
      const frame = FRAMES[key === "main" || key === "monster" ? "normal" : key];
      if (COLORS[key]) { return null; }
      return frame ? [111 * frame[0], 0, W, H] : null;
    }
    if (set === "attribute" || (set === "type" && key !== "monster")) { return key === "spell" ? cell(34) : key === "trap" ? cell(40) : key === "divine" ? cell(41) : ATTRIBUTE.includes(key) ? cell(28 + ATTRIBUTE.indexOf(key)) : null; }
    return set === "level" && key ? [ICONS[0] + 48, ICONS[1] + 120, 8, 8] : LIKE[key] ? place(...LIKE[key]) : null;
  }

  /* The icon of a filter of the deck editor: 16x16, 8 in a row, in the order of TFWriter.GENRES from 1. */
  function filterIcon(key) {
    const n = TFWriter.GENRES.findIndex((g) => g.key === key) + 1;
    if (!filtersUrl || !n) { return cut(LIKE[key], key); }
    const e = document.createElement("i");
    e.className = "ico";
    e.setAttribute("aria-hidden", "true");
    e.style.cssText = `width:16px;height:16px;background:url("${filtersUrl}") ${-(n % 8) * 16}px ${-Math.floor(n / 8) * 16}px / 128px 80px no-repeat`;
    return e;
  }

  /* where: the names of the list, from the most exact one; without an icon of the game a choice has one of game-icons.net (choice_icons.json). */
  function icon(set, key, where = []) {
    return (set === "filter" ? filterIcon(key) : cut([set, key], set === "word" ? key : "")) || choiceIcon(key, set === "filter" ? ["filter"] : where);
  }
  function choiceIcon(key, where) {
    const at = typeof TF_CHOICES === "object" ? TF_CHOICES.at : {}, name = [...where.flatMap((w) => [w + ":" + key, w + ":*"]), key].find((n) => n in at && !(n.endsWith(":*") && !key));
    if (name === undefined) { return null; }
    choicesUrl = choicesUrl || "data:image/png;base64," + TF_CHOICES.sheet;
    const e = document.createElement("i"), n = at[name], rows = Math.ceil(TF_CHOICES.count / 12);
    e.className = "ico";
    e.setAttribute("aria-hidden", "true");
    e.style.cssText = `background:url("${choicesUrl}") ${-(n % 12) * CELL}px ${-Math.floor(n / 12) * CELL}px / ${12 * CELL}px ${rows * CELL}px no-repeat;image-rendering:auto`;
    return e;
  }

  function cut(which, name) {
    const at = sheet && which && place(...which);
    if (!at) { return null; }
    const e = document.createElement("i"), k = CELL / at[3], width = Math.round(at[2] * k);
    e.className = "ico";
    e.setAttribute("aria-hidden", "true");
    e.style.cssText = `background:url("${sheetUrl}") ${-at[0] * k}px ${-at[1] * k}px / ${SHEET[0] * k}px ${SHEET[1] * k}px no-repeat`
      + (width < CELL ? `;width:${width}px;margin:0 ${(CELL - width) / 2}px;image-rendering:auto` : "") + (name === "token" || which[1] === "token" ? ";filter:grayscale(1)" : "");
    return e;
  }

  function frameOf(c) {
    if (c.head[0] !== 1) { return c.head[0] === 2 ? "spell" : "trap"; }
    if (c.token) { return "token"; }
    if (c.head[5] & 2) { return "fusion"; }
    if (c.head[5] & 4) { return "ritual"; }
    return c.head[5] & 1 || c.head[6] || (c.scripts || []).length ? "effect" : "normal";
  }

  const SERIF = '"Palatino Linotype", Palatino, "Book Antiqua", "URW Palladio L", "Noto Serif", Georgia, serif';

  /* Breaks text into lines of at most `width`. */
  function lines(g, text, width) {
    const out = [];
    for (const part of text.split("\n")) {
      let line = "";
      for (const word of part.split(" ")) {
        const longer = line ? line + " " + word : word;
        if (line && g.measureText(longer).width > width) { out.push(line); line = word; } else { line = longer; }
      }
      out.push(line);
    }
    return out;
  }

  /* The largest letters with which the text fits its box; at the smallest ones the end is cut. */
  function textBox(g, title, text, x, y, w, h) {
    for (let size = 6; ; size -= 0.25) {
      g.font = `${size}px ${SERIF}`;
      let all = lines(g, text, w);
      const step = size * 1.12, room = Math.floor((h - (title ? step : 0) + 0.01) / step);
      if (all.length > room && size > 3) { continue; }
      if (all.length > room) { all = all.slice(0, room); all[room - 1] = all[room - 1].replace(/.{0,2}$/, "…"); }
      if (title) { g.font = `bold ${size}px ${SERIF}`; g.fillText(title, x, y + size * 0.85, w); }
      g.font = `${size}px ${SERIF}`;
      all.forEach((line, i) => g.fillText(line, x, y + size * 0.85 + step * (i + (title ? 1 : 0)), w));
      return;
    }
  }

  /* "[Warrior/Fusion/Effect]"; nothing for a Spell or a Trap. */
  function typeOf(c) {
    const kind = frameOf(c), monster = c.head[0] === 1, race = TFCompile.tables.RACE[c.head[2]];
    const word = (s) => String(s || "").replace(/(^|-)[a-z]/g, (x) => x.toUpperCase());
    return monster ? `[${[word(race), { fusion: "Fusion", ritual: "Ritual", token: "Token" }[kind], { toon: "Toon", spirit: "Spirit", union: "Union" }[c.ability], kind === "effect" || (kind !== "normal" && c.head[5] & 1) ? "Effect" : ""].filter(Boolean).join("/")}]` : "";
  }

  function draw(canvas, c, picture) {
    for (const kind of ["ultimate", "secret", "ghost"]) { delete canvas["tf-" + kind]; }   // relief() made these of what was drawn before
    canvas.width = W * SCALE; canvas.height = H * SCALE;
    const chosen = c.head[0] === 1 && !c.token && COLORS[c.frame] ? c.frame : "";
    const g = canvas.getContext("2d"), kind = frameOf(c), [at, color] = chosen ? [0, `rgb(${COLORS[chosen]})`] : FRAMES[kind], monster = c.head[0] === 1, names = TFCompile.tables;
    const attribute = monster ? names.ATTRIBUTE[c.head[3]] : kind, subtype = ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][c.head[1]] || "normal";
    g.scale(SCALE, SCALE);
    g.imageSmoothingQuality = "high";
    const fill = (style, ...r) => { g.fillStyle = style; g.fillRect(...r); };
    // the picture first: the frame of the sheet has a hole for it
    fill("#8b8894", 15, 34, 78, 78);
    if (picture) {
      const s = Math.min(picture.width, picture.height);
      g.drawImage(picture, (picture.width - s) / 2, (picture.height - s) / 2, s, s, 15, 34, 78, 78);
    }
    // around the hole of the frame, so that nothing depends on how the PNG fills it
    [[0, 0, W, 34], [0, 34, 15, 78], [93, 34, 15, 78], [0, 112, W, 42]].forEach(([l, t, w, h]) => { if (sheet) { g.filter = kind === "token" ? "grayscale(1)" : "none"; g.drawImage(chosen ? inColor(chosen) : sheet, 111 * at + l, t, w, h, l, t, w, h); g.filter = "none"; } else { fill(color, l, t, w, h); } });
    g.textBaseline = "alphabetic";
    g.font = `600 10.5px ${SERIF}`;
    if ("fontVariantCaps" in g) { g.fontVariantCaps = "small-caps"; }
    const ink = TFWriter.nameInk({ type: monster ? "monster" : kind }, c.rarity);
    g.fillStyle = ink.fill;
    g.fillText(c.name, 10, 18.6, 75);
    if ("fontVariantCaps" in g) { g.fontVariantCaps = "normal"; }
    const symbol = (set, key, x, y, size) => { const p = sheet && place(set, key); if (p) { g.drawImage(sheet, ...p, x, y, size, size); } };
    symbol("attribute", attribute, 87, 8.5, 13);
    if (monster) {
      const n = Math.min(12, c.head[4]), step = n > 11 ? 7 : 8;
      for (let i = 0; i < n; i++) { symbol("level", "star", (n > 11 ? 90 : 88) - i * step, 22, 8); }
    } else {
      const label = subtype === "normal" ? `[${kind === "spell" ? "Spell" : "Trap"} Card]` : `[${kind === "spell" ? "Spell" : "Trap"} Card      ]`;
      g.font = `600 7px ${SERIF}`; g.fillStyle = "#111"; g.textAlign = "right"; g.fillText(label, 97, 29); g.textAlign = "left";
      if (subtype !== "normal") { symbol("subtype", subtype, 86.5, 22.5, 8); }
    }
    g.fillStyle = "#111";
    const type = typeOf(c);
    textBox(g, type, c.description || "", 11, 120.5, 86, monster ? 15.5 : 24);
    if (monster) {
      const stat = (v) => (v < 0 ? "?" : v);
      fill("rgba(0,0,0,.55)", 11, 136.6, 86, 0.4);
      g.fillStyle = "#111"; g.font = `bold 7.5px ${SERIF}`; g.textAlign = "right";
      g.fillText(`ATK/${stat(c.atk)}  DEF/${stat(c.def)}`, 97, 143.8, 86);
      g.textAlign = "left";
    }
  }

  /* Only the letters of the name, on a card of nothing: what creator.js lets shine. A data: address. */
  function name(c) {
    const canvas = document.createElement("canvas");
    canvas.width = W * SCALE; canvas.height = H * SCALE;
    const g = canvas.getContext("2d");
    g.scale(SCALE, SCALE);
    g.textBaseline = "alphabetic";
    g.font = `600 10.5px ${SERIF}`;
    if ("fontVariantCaps" in g) { g.fontVariantCaps = "small-caps"; }
    g.fillText(c.name, 10, 18.6, 75);
    return canvas.toDataURL();
  }

  /* The same from the picture of a printed card: what is much darker, or much lighter, than its strip. null when it cannot be told. */
  function printedName(from) {
    const w = from.width, h = from.height, x0 = Math.round(w * 0.065), x1 = Math.round(w * 0.81), y0 = Math.round(h * 0.045), y1 = Math.round(h * 0.108);
    const canvas = document.createElement("canvas"), g = canvas.getContext("2d");
    canvas.width = w; canvas.height = h;
    try {
      const strip = from.getContext("2d").getImageData(x0, y0, x1 - x0, y1 - y0), d = strip.data, light = [];
      for (let i = 0; i < d.length; i += 4) { light.push((d[i] * 3 + d[i + 1] * 6 + d[i + 2]) / 10); }
      const usual = [...light].sort((a, b) => a - b)[light.length >> 1];
      let n = 0;
      light.forEach((v, i) => { const far = Math.abs(v - usual), a = Math.max(0, Math.min(255, (far - 45) * 6)); n += a > 128; d[4 * i + 3] = a; });
      if (n < light.length * 0.02 || n > light.length * 0.45) { return null; }
      g.putImageData(strip, x0, y0);
      return canvas.toDataURL();
    } catch (e) { return null; }                          // a picture that the browser does not let be read
  }

  const RARE = { "super-rare": "super", "ultra-rare": "ultra", rare: "rare", super: "super", ultra: "ultra", "ultimate-rare": "ultimate", "secret-rare": "secret", "ghost-rare": "ghost", ultimate: "ultimate", secret: "secret", ghost: "ghost" }, rarity = (name) => RARE[name] || "common";
  /* The rarity of a card of the game, with the name a pack has for it, as its shop marks it (game_lists.txt); undefined for a common one. */
  let marked = null;
  function gameRarity(number) {
    marked = marked || new Map((typeof TF_GAME_LISTS === "undefined" ? "" : TF_GAME_LISTS).split(/\r?\n/).map((l) => /^rarity (\S+) (.+)$/.exec(l)).filter(Boolean).flatMap((m) => m[2].split(" ").map((n) => [Number(n), m[1]])));
    return marked.get(number);
  }
  /* Where the illustration is, in parts of the card: of one drawn here, and of the picture of a printed one (web_art.js). */
  const DRAWN = [15 / W, 34 / H, 78 / W, 78 / H], PRINTED = [0.125, 0.1855, 0.75, 0.5161];
  /* The picture of a card as its foil shows it, as addresses, or null. Both begin with its drawing: the lines that are darker than all around them, and its strongest outlines.
     Ghost, { base, colors, calm, lines }: in white and gray; in its own colors, pale; and as masks where there is nothing but background, and its thin lines.
     Secret, { base, back }: in its own colors, darker, most of all behind the figure; and as a mask how strong the glitter is, a little less on the figure.
     Ultimate, { base, shine, lines }: the lines engraved in metal, where a moving light is caught and where the lines are, as masks. */
  function relief(whole, printed, kind) {
    const key = "tf-" + kind, [x, y, w, h] = printed ? PRINTED : DRAWN, W2 = Math.max(60, Math.min(kind === "ultimate" ? 300 : 560, Math.round(whole.width * w))), H2 = Math.round(W2 * h * whole.height / (w * whole.width)), N = W2 * H2;
    if (whole[key] !== undefined) { return whole[key]; }
    try {
      const c = Object.assign(document.createElement("canvas"), { width: W2, height: H2 }), g = c.getContext("2d", { willReadFrequently: true });
      g.imageSmoothingQuality = "high";
      g.drawImage(whole, x * whole.width, y * whole.height, w * whole.width, h * whole.height, 0, 0, W2, H2);
      const image = g.getImageData(0, 0, W2, H2), d = image.data, gray = new Float32Array(N), near = (a, u, v) => a[Math.max(0, Math.min(H2 - 1, v)) * W2 + Math.max(0, Math.min(W2 - 1, u))];
      for (let i = 0; i < N; i++) { gray[i] = 0.3 * d[4 * i] + 0.59 * d[4 * i + 1] + 0.11 * d[4 * i + 2]; }
      const blurred = (from, r) => {                                         // twice a box, in both directions
        let a = from;
        for (let pass = 0; pass < 4; pass++) {
          const b = new Float32Array(N), across = pass % 2 === 0, lines = across ? H2 : W2, long = across ? W2 : H2, step = across ? 1 : W2, next = across ? W2 : 1;
          for (let l = 0; l < lines; l++) {
            const o = l * next, at = (k) => a[o + step * (k < 0 ? 0 : k >= long ? long - 1 : k)];
            let sum = 0;
            for (let k = -r; k <= r; k++) { sum += at(k); }
            for (let k = 0; k < long; k++) { b[o + step * k] = sum / (2 * r + 1); sum += at(k + r + 1) - at(k - r); }
          }
          a = b;
        }
        return a;
      };
      const smooth = blurred(gray, 1), force = new Float32Array(N);
      for (let v = 0; v < H2; v++) {                                         // Sobel: how fast the light changes there
        for (let u = 0; u < W2; u++) {
          const at = (a, b) => near(smooth, u + a, v + b);
          force[v * W2 + u] = Math.hypot(at(1, -1) + 2 * at(1, 0) + at(1, 1) - at(-1, -1) - 2 * at(-1, 0) - at(-1, 1), at(-1, 1) + 2 * at(0, 1) + at(1, 1) - at(-1, -1) - 2 * at(0, -1) - at(1, -1));
        }
      }
      const strong = Math.max(50, [...force].sort((a, b) => a - b)[Math.floor(N * 0.88)]), dark = [...gray].sort((a, b) => a - b), low = dark[Math.floor(N * 0.03)], high = Math.max(low + 30, dark[Math.floor(N * 0.97)]);
      const level = (i) => Math.max(0, Math.min(1, (gray[i] - low) / (high - low)));
      // how far the nearest outline is, and from it the height
      const far = new Float32Array(N), R = W2 / 15;
      for (let i = 0; i < N; i++) { far[i] = force[i] > strong ? 0 : 1e4; }
      for (let v = 0; v < H2; v++) { for (let u = 0; u < W2; u++) { const i = v * W2 + u; if (u) { far[i] = Math.min(far[i], far[i - 1] + 1); } if (v) { far[i] = Math.min(far[i], far[i - W2] + 1); if (u) { far[i] = Math.min(far[i], far[i - W2 - 1] + 1.4); } if (u < W2 - 1) { far[i] = Math.min(far[i], far[i - W2 + 1] + 1.4); } } } }
      for (let v = H2 - 1; v >= 0; v--) { for (let u = W2 - 1; u >= 0; u--) { const i = v * W2 + u; if (u < W2 - 1) { far[i] = Math.min(far[i], far[i + 1] + 1); } if (v < H2 - 1) { far[i] = Math.min(far[i], far[i + W2] + 1); if (u) { far[i] = Math.min(far[i], far[i + W2 - 1] + 1.4); } if (u < W2 - 1) { far[i] = Math.min(far[i], far[i + W2 + 1] + 1.4); } } } }
      // the drawing under the picture: what is darker than all around it, and its strongest outlines
      const wide = blurred(gray, Math.max(2, Math.round(W2 / 120))), line = (i) => Math.min(1, Math.max(0, (wide[i] - gray[i] - 4) / 30) + Math.max(0, Math.min(1, force[i] / strong) - 0.5) * 0.7);
      /* The lines of a pen: one dot wide on the ridge of each outline, and the dark strokes of the drawing where they are. */
      function thinLines() {
        const out = new Float32Array(N), r = Math.max(1, Math.round(W2 / 190)), round = blurred(gray, r), rim = strong * 0.62;
        for (let v = 1; v < H2 - 1; v++) {
          for (let u = 1; u < W2 - 1; u++) {
            const i = v * W2 + u, f = force[i], gx = near(smooth, u + 1, v) - near(smooth, u - 1, v), gy = near(smooth, u, v + 1) - near(smooth, u, v - 1);
            const a = Math.abs(gx) > 2.4 * Math.abs(gy) ? 1 : Math.abs(gy) > 2.4 * Math.abs(gx) ? W2 : gx * gy > 0 ? W2 + 1 : W2 - 1;
            const ridge = f > rim && f >= force[i - a] && f > force[i + a] ? Math.min(1, 0.35 + (f - rim) / strong) : 0;
            out[i] = Math.max(ridge, Math.min(1, Math.max(0, (round[i] - gray[i] - 7) / 16)));
          }
        }
        const soft = new Float32Array(N);                                    // no stairs, and no dot that stands alone
        for (let i = W2 + 1; i < N - W2 - 1; i++) {
          const beside = out[i - 1] + out[i + 1] + out[i - W2] + out[i + W2], corners = out[i - W2 - 1] + out[i - W2 + 1] + out[i + W2 - 1] + out[i + W2 + 1];
          soft[i] = beside + corners < 0.5 ? 0 : Math.min(1, out[i] * 0.78 + beside * 0.09 + corners * 0.03);
        }
        return soft;
      }
      /* What is behind the figure, 0 to 1: the colors of the edge of the picture go on there, and it is away from the middle. */
      function behind(own) {
        const tone = [0, 1, 2].map((k) => blurred(Float32Array.from({ length: N }, (_, i) => own[4 * i + k]), Math.max(2, Math.round(W2 / 50)))), edge = [], rimU = Math.round(W2 * 0.05), rimV = Math.round(H2 * 0.05);
        for (let n = 0; n < 18; n++) {
          const t = (n % 6 + 0.5) / 6, [u, v] = n < 6 ? [t * W2, rimV] : n < 12 ? [rimU, t * 0.8 * H2] : [W2 - rimU, t * 0.8 * H2], i = Math.round(v) * W2 + Math.round(u);
          edge.push([tone[0][i], tone[1][i], tone[2][i], Math.round(u), Math.round(v)]);
        }
        const out = new Float32Array(N);
        for (let v = 0; v < H2; v++) {
          for (let u = 0; u < W2; u++) {
            const i = v * W2 + u, x = (u / W2 - 0.5) * 2, y = (v / H2 - 0.56) * 2, out0 = Math.hypot(x / 0.95, y / 1.05);
            let best = 1e9;
            for (const e of edge) { const q = Math.hypot(tone[0][i] - e[0], tone[1][i] - e[1], tone[2][i] - e[2]) + 46 * Math.hypot(u - e[3], v - e[4]) / W2; if (q < best) { best = q; } }
            out[i] = Math.max(0, Math.min(1, (out0 * 0.85 + 0.62 - best / 62)));
          }
        }
        const soft = blurred(out, Math.max(1, Math.round(W2 / 110)));
        for (let i = 0; i < N; i++) { const t = Math.max(0, Math.min(1, (soft[i] - 0.3) / 0.45)); soft[i] = 0.1 + 0.9 * t * t * (3 - 2 * t); }
        return soft;
      }
      if (kind === "ghost") {
        const own = new Uint8ClampedArray(d), layer = (paint) => { for (let i = 0; i < N; i++) { const q = paint(i); for (let k = 0; k < 4; k++) { d[4 * i + k] = q[k]; } } g.putImageData(image, 0, 0); return c.toDataURL(); };
        const calm = (i) => Math.max(0, Math.min(1, (far[i] - R * 0.5) / R));
        return (whole[key] = {
          base: layer((i) => { const v = 204 + 46 * level(i) ** 0.8; return [v + 3, v, v - 5, 255]; }),
          colors: layer((i) => { const o = 4 * i; return [0, 1, 2].map((k) => 70 + 0.74 * (own[o + k] * 1.25 - 0.25 * gray[i])).concat(255); }),
          calm: layer((i) => [255, 255, 255, 255 * calm(i)]),
          lines: layer(((thin) => (i) => [255, 255, 255, 255 * thin[i]])(thinLines())),
        });
      }
      if (kind === "secret") {
        const own = new Uint8ClampedArray(d), back = behind(own);
        for (let i = 0; i < N; i++) { for (let k = 0; k < 3; k++) { const o = 4 * i + k; d[o] = own[o] * (0.84 - 0.39 * back[i]); } }
        g.putImageData(image, 0, 0);
        const base = c.toDataURL();
        for (let i = 0; i < N; i++) { d[4 * i] = d[4 * i + 1] = d[4 * i + 2] = 255; d[4 * i + 3] = 255 * (0.72 + 0.28 * back[i]); }
        g.putImageData(image, 0, 0);
        return (whole[key] = { base, back: c.toDataURL() });
      }
      // Ultimate: these lines are engraved, each with a lit and a dark side; the surfaces between them are smooth metal with the shades of the picture
      const unit = W2 / 300, cut = new Float32Array(N), ground = blurred(gray, Math.max(2, Math.round(W2 / 45))), shine = new Uint8ClampedArray(4 * N);
      for (let i = 0; i < N; i++) { cut[i] = -3.2 * unit * line(i); }
      const groove = blurred(cut, Math.max(1, Math.round(0.9 * unit)));
      let seed = 7;
      const grain = () => { seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed / 0x7fffffff; };
      for (let v = 0; v < H2; v++) {
        for (let u = 0; u < W2; u++) {
          const i = v * W2 + u, flat = Math.max(0, Math.min(1, (far[i] - R * 0.5) / (R * 0.8))), rough = grain() - 0.5, t = level(i), deep = line(i);
          const nx = near(groove, u - 1, v) - near(groove, u + 1, v) + (near(ground, u - 2, v) - near(ground, u + 2, v)) * 0.045, ny = near(groove, u, v - 1) - near(groove, u, v + 1) + (near(ground, u, v - 2) - near(ground, u, v + 2)) * 0.045, n = Math.hypot(nx, ny, 1);
          const side = (nx * 0.62 - ny * 0.7) / n, metal = 34 + 200 * (t * t * (3 - 2 * t)) ** 0.9, lit = metal * (0.94 + 0.38 * side) + 60 * Math.max(0, side) ** 1.5 + 40 * t ** 5;
          for (let k = 0; k < 3; k++) { const tint = (d[4 * i + k] + 12) / (gray[i] + 12); d[4 * i + k] = lit * (0.5 + 0.5 * Math.min(1.7, tint)) * (1 - 0.3 * deep) * (1 - 0.22 * flat) + flat * (rough > 0.44 ? 60 : 20 * rough); }
          d[4 * i + 3] = 255;
          shine[4 * i] = shine[4 * i + 1] = shine[4 * i + 2] = 255;
          shine[4 * i + 3] = 255 * Math.min(1, (0.1 + 0.62 * t ** 1.4) * (1 - deep) * (1 - 0.6 * flat) + 0.5 * Math.max(0, nx / n) + (flat > 0.3 && rough > 0.45 ? 0.5 : 0));
        }
      }
      g.putImageData(image, 0, 0);
      const base = c.toDataURL(), mask = (alpha) => { for (let i = 0; i < N; i++) { shine.set([255, 255, 255, alpha(i)], 4 * i); } g.putImageData(new ImageData(shine, W2, H2), 0, 0); return c.toDataURL(); };
      whole[key] = { base, shine: mask((i) => shine[4 * i + 3]), lines: mask((i) => 255 * line(i)) };
    } catch (e) { whole[key] = null; }                    // a picture that the browser does not let be read
    return whole[key];
  }
  /* The glitter of a Secret, as on a printed one: small beads of light side by side on slanted lines. They light up in strokes, some lines thick; between the strokes single ones shine, and all the others glow
     a little. Three tiles of the same beads, each with other ones that are lit, and one with their white middles. The beads lie in rows here: CSS turns them. */
  let beads = null;
  function glitter() {
    if (beads) { return beads; }
    let seed = 11;
    const next = () => { seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed / 0x7fffffff; };
    const N = 64, P = 8, lit = [0, 1, 2].map(() => {
      const a = new Float32Array(N * N);
      for (let n = 0; n < 46; n++) {                                       // the strokes
        const x = Math.floor(next() * N), y = Math.floor(next() * N), long = 6 + Math.floor(next() * 22), thick = 1 + Math.floor(next() * 4);
        for (let r = 0; r < thick; r++) { const from = x + Math.round((next() - 0.5) * 5), much = 0.65 + 0.35 * next(); for (let k = 0; k < long - Math.floor(next() * 4); k++) { const i = (y + r) % N * N + (from + k + N) % N; a[i] = Math.max(a[i], much * (0.7 + 0.3 * next())); } }
      }
      for (let i = 0; i < N * N; i++) { const one = next(); a[i] = Math.max(a[i], one < 0.09 ? 0.45 + 0.55 * next() : 0.06 + 0.1 * next()); }
      return a;
    });
    const draw = (values, size, color) => {
      const c = Object.assign(document.createElement("canvas"), { width: N * P, height: N * P }), g = c.getContext("2d");
      for (let i = 0; i < N * N; i++) {
        const x = i % N * P + P / 2, y = Math.floor(i / N) * P + P / 2, glow = g.createRadialGradient(x, y, 0, x, y, size);
        glow.addColorStop(0, `rgba(${color},${values[i]})`); glow.addColorStop(0.55, `rgba(${color},${values[i]})`); glow.addColorStop(1, `rgba(${color},0)`);
        g.fillStyle = glow; g.fillRect(x - P / 2, y - P / 2, P, P);
      }
      return c.toDataURL();
    };
    return (beads = lit.map((a) => [draw(a, 4.4, "255,255,255"), draw(a.map((v) => (v > 0.5 ? (v - 0.5) * 1.5 : 0)), 2.6, "255,255,255")]));
  }
  /* Three curtains of them, which light up one after the other when the card is turned. */
  const sparkle = (add) => glitter().map(([all, middle], n) => { const c = add("light-beads s" + n), color = add("light-colored"), white = add("light-white"); color.style.maskImage = `url(${all})`; white.style.backgroundImage = `url(${middle})`; c.append(color, white); return c; });
  function light(which, letters, printed, whole) {
    const r = rarity(which), add = (name) => { const e = document.createElement("i"); e.className = name; return e; };
    if (r === "common") { return null; }
    const box = add("light r-" + r + (printed ? " printed" : ""));
    box.setAttribute("aria-hidden", "true");
    if (r !== "super" && letters) { const e = add("light-name"); e.style.mask = `url(${letters}) 0 0 / 100% 100% no-repeat`; box.append(e); }
    const stamped = (r === "ultimate" || r === "ghost" || r === "secret") && whole ? relief(whole, Boolean(printed), r) : null;
    if (stamped) {
      const e = add("light-relief");
      e.style.backgroundImage = `url(${stamped.base})`;
      const lines = add("light-lines");
      if (stamped.lines) { lines.style.mask = `url(${stamped.lines}) 0 0 / 100% 100%`; }
      if (stamped.back) {
        const behind = add("light-glitter");
        behind.style.mask = `url(${stamped.back}) 0 0 / 100% 100%`;
        behind.append(...sparkle(add));
        e.append(behind);
        const frame = add("light-glitter light-frame");     // and on the frame of the card, not on its text
        frame.append(...sparkle(add));
        box.prepend(frame);
      }
      if (stamped.shine) { const metal = add("light-metal"); metal.style.mask = `url(${stamped.shine}) 0 0 / 100% 100%`; e.append(metal, lines); box.append(add("light-rim"), add("light-band")); }
      if (stamped.colors) {                                 // one exactly over the other: turning the card only makes them come and go
        const colors = add("light-colors"), calm = add("light-calm");
        colors.style.backgroundImage = `url(${stamped.colors})`; calm.style.mask = `url(${stamped.calm}) 0 0 / 100% 100%`;
        e.append(add("light-spectrum"), calm, colors, lines);
      }
      box.append(e);
    }
    if (r === "super" || r === "ultra" || ((r === "ghost" || r === "secret") && !stamped)) { box.append(add("light-foil")); }
    return box;
  }

  /* A color of its own for a name, always the same one: 0 to 359, from the end of its hash. */
  const hue = (s) => { let n = 0; for (const c of s) { n = (n * 31 + c.charCodeAt(0)) >>> 0; } return n % 360; };

  return { typeOf, ready, draw, name, printedName, light, rarity, gameRarity, icon, frameOf, hue };
})();
