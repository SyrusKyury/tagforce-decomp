/* TFFace: draws a card as the player sees it, and the icons of the editor's lists. No DOM outside of what it is given.
 *
 *   ready                      resolves when the graphics are there
 *   draw(canvas, c, picture)   c: a decoded card (or one in that shape), picture: an image or null. Units: the 108 x 154 of a card on the
 *                              game's screen, with everything where the game puts it (src/BOOT/cardlist.c, card_draw_card)
 *   icon(set, key)             a small element for an option; set: "race", "attribute", "type", "subtype", "category", "level", "word"; null: it has none
 *
 * The graphics are card_sheet.png (TF_SHEET, base64, written by build_demo.py): six card frames and the icons of Yu-Gi-Oh! GX Tag Force,
 * (c) Konami, ripped by Phongpon. */
"use strict";
const TFFace = (() => {
  const W = 108, H = 154, SCALE = 3, SHEET = [790, 154], ICONS = [666, 0], CELL = 17;
  const RACE = ["dragon", "zombie", "fiend", "pyro", "sea-serpent", "rock", "machine", "fish", "dinosaur", "insect", "beast", "beast-warrior", "plant", "aqua",
    "warrior", "winged-beast", "fairy", "spellcaster", "thunder", "reptile"];
  const ATTRIBUTE = ["light", "dark", "water", "fire", "earth", "wind"], SUBTYPE = ["counter", "field", "equip", "continuous", "quick-play", "ritual"];
  // the place of each frame in the sheet, and a color for the time without it
  const FRAMES = { normal: [0, "#c99e3e"], effect: [1, "#c97533"], ritual: [2, "#4695ca"], spell: [3, "#31a888"], trap: [4, "#c5629c"], fusion: [5, "#9d5eba"], token: [0, "#96979c"] };
  // moments, results and kinds for which the game has a fitting icon: [set, key]
  const LIKE = { always: ["subtype", "continuous"], equipped: ["subtype", "equip"], quick: ["subtype", "quick-play"], ritual: ["subtype", "ritual"], on_activation: ["subtype", "counter"],
    negate: ["subtype", "counter"], destroy_spell_trap: ["attribute", "spell"] };
  let sheet = null, sheetUrl = "";
  const ready = (async () => {
    const blob = new Blob([Uint8Array.from(atob(TF_SHEET), (c) => c.charCodeAt(0))], { type: "image/png" });
    sheet = await createImageBitmap(blob);
    sheetUrl = URL.createObjectURL(blob);
  })();

  /* The place of an icon in the sheet, null when it has none. The rows are those of the game's own atlas (cardlist_rects). */
  function place(set, key) {
    const cell = (n) => [ICONS[0] + n % 7 * CELL, ICONS[1] + Math.floor(n / 7) * CELL, CELL, CELL];
    if (set === "race") { return RACE.includes(key) ? cell(RACE.indexOf(key)) : null; }
    if (set === "subtype") { return SUBTYPE.includes(key) ? cell(21 + SUBTYPE.indexOf(key)) : null; }
    if (set === "attribute" || (set === "type" && key !== "monster")) { return key === "spell" ? cell(34) : key === "trap" ? cell(40) : key === "divine" ? cell(41) : ATTRIBUTE.includes(key) ? cell(28 + ATTRIBUTE.indexOf(key)) : null; }
    if (set === "category") { return key === "ritual" ? place("subtype", key) : null; }
    return set === "level" && key ? [ICONS[0] + 48, ICONS[1] + 120, 8, 8] : LIKE[key] ? place(...LIKE[key]) : null;
  }

  function icon(set, key) {
    const at = sheet && place(set, key);
    if (!at) { return null; }
    const e = document.createElement("i"), k = CELL / at[2];
    e.className = "ico";
    e.setAttribute("aria-hidden", "true");
    e.style.cssText = `background:url("${sheetUrl}") ${-at[0] * k}px ${-at[1] * k}px / ${SHEET[0] * k}px ${SHEET[1] * k}px no-repeat`;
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

  function draw(canvas, c, picture) {
    canvas.width = W * SCALE; canvas.height = H * SCALE;
    const g = canvas.getContext("2d"), kind = frameOf(c), [at, color] = FRAMES[kind], monster = c.head[0] === 1, names = TFCompile.tables;
    const race = names.RACE[c.head[2]], attribute = monster ? names.ATTRIBUTE[c.head[3]] : kind, subtype = ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][c.head[1]] || "normal";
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
    [[0, 0, W, 34], [0, 34, 15, 78], [93, 34, 15, 78], [0, 112, W, 42]].forEach(([l, t, w, h]) => { if (sheet) { g.filter = kind === "token" ? "grayscale(1)" : "none"; g.drawImage(sheet, 111 * at + l, t, w, h, l, t, w, h); g.filter = "none"; } else { fill(color, l, t, w, h); } });
    g.textBaseline = "alphabetic";
    g.font = `600 10.5px ${SERIF}`;
    if ("fontVariantCaps" in g) { g.fontVariantCaps = "small-caps"; }
    const ink = TFWriter.nameInk({ type: monster ? "monster" : kind }, c.rarity);
    if (ink.edge) { g.strokeStyle = ink.edge; g.lineWidth = 1.5; g.lineJoin = "round"; g.strokeText(c.name, 10, 18.6, 75); }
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
    const word = (s) => String(s || "").replace(/(^|-)[a-z]/g, (x) => x.toUpperCase());
    const type = monster ? `[${[word(race), { fusion: "Fusion", ritual: "Ritual", token: "Token" }[kind], kind === "effect" || (kind !== "normal" && c.head[5] & 1) ? "Effect" : ""].filter(Boolean).join("/")}]` : "";
    textBox(g, type, c.description || "", 11, 120.5, 86, monster ? 15.5 : 24);
    if (monster) {
      const stat = (v) => (v < 0 ? "?" : v);
      fill("rgba(0,0,0,.55)", 11, 136.6, 86, 0.4);
      g.fillStyle = "#111"; g.font = `bold 7.5px ${SERIF}`; g.textAlign = "right";
      g.fillText(`ATK/${stat(c.atk)}  DEF/${stat(c.def)}`, 97, 143.8, 86);
      g.textAlign = "left";
    }
  }

  return { ready, draw, icon, frameOf };
})();
