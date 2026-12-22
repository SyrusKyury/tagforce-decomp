/* TFFace: draws a card as the player sees it, and the small icons of the editor's fields. No DOM outside of what it is given.
 *
 *   draw(canvas, c, picture)   c: a decoded card (or one in that shape), picture: an image or null. Units: the 108 x 154 of a card on the
 *                              game's screen, with everything where the game puts it (src/BOOT/cardlist.c, card_draw_card)
 *   icon(set, key)             a small element for an option or a field; set: "race", "attribute", "type", "subtype", "category", "word"
 *   useSheet(blob)             the frames and icons of the author's own game from a PNG of SHEET size; null goes back to ours
 *
 * The graphics here are our own. Those of the game belong to its publisher and are never part of the project: an author can choose a PNG of
 * them, which stays in this browser. */
"use strict";
const TFFace = (() => {
  const W = 108, H = 154, SCALE = 3, SHEET = [1017, 303], ICONS = [893, 5], CELL = 17;
  const RACE = ["dragon", "zombie", "fiend", "pyro", "sea-serpent", "rock", "machine", "fish", "dinosaur", "insect", "beast", "beast-warrior", "plant", "aqua",
    "warrior", "winged-beast", "fairy", "spellcaster", "thunder", "reptile"];
  const ATTRIBUTE = ["light", "dark", "water", "fire", "earth", "wind"], SUBTYPE = ["counter", "field", "equip", "continuous", "quick-play", "ritual"];
  // frame, name bar; and the place of the frame in the sheet
  const FRAMES = { normal: ["#d2a24a", "#e6c277", 2], effect: ["#c06f35", "#d98f58", 3], ritual: ["#4f8fc8", "#7db2df", 4], spell: ["#2f9c80", "#5fbba3", 5],
    trap: ["#b8508f", "#d17fb0", 6], fusion: ["#8a5fae", "#aa84c9", 7] };
  const OWN = {
    race: { dragon: "🐉", zombie: "🧟", fiend: "👿", pyro: "🔥", "sea-serpent": "🐍", rock: "🪨", machine: "🤖", fish: "🐟", dinosaur: "🦖", insect: "🪲", beast: "🐗", "beast-warrior": "🦁",
      plant: "🌿", aqua: "💧", warrior: "🗡️", "winged-beast": "🦅", fairy: "👼", spellcaster: "🧙", thunder: "⚡", reptile: "🦎" },
    attribute: { light: "☀️", dark: "🌙", water: "🌊", fire: "🔥", earth: "⛰️", wind: "🍃", divine: "👑", spell: "✨", trap: "🪤" },
    type: { monster: "👾", spell: "✨", trap: "🪤" },
    subtype: { normal: "⚪", continuous: "♾️", equip: "🛡️", field: "🗺️", "quick-play": "⚡", ritual: "🕯️", counter: "↩️" },
    category: { main: "👾", ritual: "🕯️", fusion: "🌀" },
    word: { atk: "⚔️", def: "🛡️", level: "⭐", name: "🏷️", text: "📜", picture: "🖼️", archetype: "👥", summon: "🌟", effect: "💫", when: "⏰", count: "🔢", cost: "🪙", from: "📍", card: "🎴", kind: "🗂️", attribute: "🔆", race: "🧬", which: "👾", number: "🎮", way: "🚪", fate: "🔮",
      // moments
      normal_summon: "🌟", summon: "✨", flipped: "🔄", attacks: "⚔️", destroyed_battle: "💥", to_graveyard: "🪦", standby: "🌅", ignition: "🔘", quick: "⚡", always: "♾️", equipped: "🛡️",
      activate: "▶️", ritual: "🕯️", on_attack: "⚔️", on_summon: "👾", on_activation: "✋",
      // what happens
      damage: "💥", gain_lp: "💚", draw: "🃏", destroy_monster: "☠️", destroy_spell_trap: "🧨", destroy_all: "🌋", banish_monster: "🌌", bounce: "↩️", destroy_attacker: "☠️", destroy_summoned: "☠️",
      negate: "🚫", boost_atk: "⚔️", boost_def: "🛡️", revive: "🪦", search: "🔍", fusion: "🌀", all_atk: "⚔️", all_def: "🛡️", piercing: "🏹", two_attacks: "⚔️", direct_attack: "🎯",
      battle_proof: "🧱", effect_proof: "🔰", untargetable: "👻", cannot_attack: "⛔",
      // costs, places, ways
      none: "➖", life: "💔", discard: "🗑️", tribute: "🩸", graveyard: "🪦", monster: "👾", hand: "✋", banish: "🌌", send_to_graveyard: "🪦", shuffle_into_deck: "🔀",
      normal: "🌟", both: "🔀", own: "🗝️", no_own_monsters: "🈳", only_opponent_monsters: "🆚" },
  };
  let sheet = null, sheetUrl = "";

  async function useSheet(blob) {
    let image = null;
    if (blob) {
      try { image = await createImageBitmap(blob); } catch (e) { throw new Error("this file is not a picture"); }
      if (image.width !== SHEET[0] || image.height !== SHEET[1]) { throw new Error(`the picture is ${image.width} × ${image.height}, the sheet of card frames is ${SHEET.join(" × ")}`); }
    }
    if (sheetUrl) { URL.revokeObjectURL(sheetUrl); }
    sheet = image;
    sheetUrl = image ? URL.createObjectURL(blob) : "";
  }

  /* The place of an icon in the sheet, null when only ours exists. The rows are those of the game's own atlas (cardlist_rects). */
  function place(set, key) {
    const cell = (n) => [ICONS[0] + n % 7 * CELL, ICONS[1] + Math.floor(n / 7) * CELL, CELL, CELL];
    if (set === "race") { return RACE.includes(key) ? cell(RACE.indexOf(key)) : null; }
    if (set === "subtype") { return SUBTYPE.includes(key) ? cell(21 + SUBTYPE.indexOf(key)) : null; }
    if (set === "attribute" || (set === "type" && key !== "monster")) { return key === "spell" ? cell(34) : key === "trap" ? cell(40) : key === "divine" ? cell(41) : ATTRIBUTE.includes(key) ? cell(28 + ATTRIBUTE.indexOf(key)) : null; }
    return set === "word" && key === "level" ? [ICONS[0] + 48, ICONS[1] + 120, 8, 8] : null;
  }

  function icon(set, key) {
    const e = document.createElement("i"), at = sheet && place(set, key), own = (OWN[set] || {})[key];
    e.className = "ico";
    e.setAttribute("aria-hidden", "true");
    if (at) {
      const k = CELL / at[2];
      e.style.cssText = `background:url("${sheetUrl}") ${-at[0] * k}px ${-at[1] * k}px / ${SHEET[0] * k}px ${SHEET[1] * k}px no-repeat`;
      e.classList.add("sheet");
    } else if (own) { e.dataset.ico = own; } else { return null; }
    return e;
  }

  function frameOf(c) {
    if (c.head[0] !== 1) { return c.head[0] === 2 ? "spell" : "trap"; }
    if (c.head[5] & 2) { return "fusion"; }
    if (c.head[5] & 4) { return "ritual"; }
    return c.head[5] & 1 || c.head[6] || (c.scripts || []).length ? "effect" : "normal";
  }

  const SERIF = '"Palatino Linotype", Palatino, "Book Antiqua", "URW Palladio L", "Noto Serif", Georgia, serif', EMOJI = '"Apple Color Emoji", "Segoe UI Emoji", "Noto Color Emoji", sans-serif';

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
    const g = canvas.getContext("2d"), kind = frameOf(c), [color, bar, at] = FRAMES[kind], monster = c.head[0] === 1, names = TFCompile.tables;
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
    if (sheet) {
      const x = 5 + 111 * at;
      // around the hole, so that nothing depends on how the PNG fills it
      [[0, 0, W, 34], [0, 34, 15, 78], [93, 34, 15, 78], [0, 112, W, 42]].forEach(([l, t, w, h]) => g.drawImage(sheet, x + l, 5 + t, w, h, l, t, w, h));
    } else {
      const shade = g.createLinearGradient(0, 0, W, H);
      shade.addColorStop(0, bar); shade.addColorStop(0.5, color); shade.addColorStop(1, bar);
      const around = (style, x, y, w, h) => { g.fillStyle = style; g.beginPath(); g.rect(x, y, w, h); g.rect(15, 34, 78, 78); g.fill("evenodd"); };
      around("#2b2530", 0, 0, W, H); around(shade, 3, 3, W - 6, H - 6); around("#4a434f", 12.5, 31.5, 83, 83);
      fill("rgba(255,255,255,.35)", 8, 8, 92, 14);
      fill("#7c5a34", 8, 118, 92, 29); fill("rgba(255,250,235,.88)", 9, 119, 90, 27);
    }
    g.fillStyle = "#111";
    g.textBaseline = "alphabetic";
    g.font = `600 10.5px ${SERIF}`;
    if ("fontVariantCaps" in g) { g.fontVariantCaps = "small-caps"; }
    g.fillText(c.name, 10, 18.6, 75);
    if ("fontVariantCaps" in g) { g.fontVariantCaps = "normal"; }
    const symbol = (set, key, x, y, size) => {
      const p = sheet && place(set, key);
      if (p) { g.drawImage(sheet, ...p, x, y, size, size); return; }
      const own = OWN[set][key];
      if (own) { g.textAlign = "center"; g.textBaseline = "middle"; g.font = `${size * 0.8}px ${EMOJI}`; g.fillStyle = "#111"; g.fillText(own, x + size / 2, y + size / 2 + size * 0.05); g.textAlign = "left"; g.textBaseline = "alphabetic"; }
    };
    symbol("attribute", attribute, 87, 8.5, 13);
    if (monster) {
      const n = Math.min(12, c.head[4]), step = n > 11 ? 7 : 8;
      for (let i = 0; i < n; i++) { symbol("word", "level", (n > 11 ? 90 : 88) - i * step, 22, 8); }
    } else {
      const label = subtype === "normal" ? `[${kind === "spell" ? "Spell" : "Trap"} Card]` : `[${kind === "spell" ? "Spell" : "Trap"} Card      ]`;
      g.font = `600 7px ${SERIF}`; g.fillStyle = "#111"; g.textAlign = "right"; g.fillText(label, 97, 29); g.textAlign = "left";
      if (subtype !== "normal") { symbol("subtype", subtype, 86.5, 22.5, 8); }
    }
    g.fillStyle = "#111";
    const word = (s) => String(s || "").replace(/(^|-)[a-z]/g, (x) => x.toUpperCase());
    const type = monster ? `[${[word(race), { fusion: "Fusion", ritual: "Ritual" }[kind], kind === "effect" || (kind !== "normal" && c.head[5] & 1) ? "Effect" : ""].filter(Boolean).join("/")}]` : "";
    textBox(g, type, c.description || "", 11, 120.5, 86, monster ? 15.5 : 24);
    if (monster) {
      const stat = (v) => (v < 0 ? "?" : v);
      fill("rgba(0,0,0,.55)", 11, 136.6, 86, 0.4);
      g.fillStyle = "#111"; g.font = `bold 7.5px ${SERIF}`; g.textAlign = "right";
      g.fillText(`ATK/${stat(c.atk)}  DEF/${stat(c.def)}`, 97, 143.8, 86);
      g.textAlign = "left";
    }
  }

  return { SHEET, draw, icon, frameOf, useSheet, get sheet() { return Boolean(sheet); } };
})();
