/* The deck builder: a deck that a character of the game plays on some days of the story (docs/recipes.md). cards.js opens it and keeps what it makes.
 * Three places as in the programs people know: the card in front, the deck, the search. The pictures of the game's cards come
 * from web_art.js, or from the owner's disc (disc_cards.js); their texts and values only from the disc.
 *
 *   TFDeckEditor.open(start, host)
 *   start: { deck: a table of deck.toml or null, isNew }
 *   host: { own() -> [{ id, name, extra, card, art }] the author's cards that enter the game (card: decoded, art: { bytes, type }), taken: { name } others, save(deck), remove(), close() }
 *   TFDeckEditor.toToml(deck) -> the text of deck.toml;  problem(deck) -> why no character plays it, null when one does */
"use strict";
const TFDeckEditor = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const GAME = new Map(typeof TF_GAME_CARDS === "undefined" ? [] : TF_GAME_CARDS);
  const now = (number) => (typeof TF_GAME_MOVED !== "undefined" && TF_GAME_MOVED[number]) || number;      // the number of the disc for one the list had wrong
  const MAIN = [40, 80], EXTRA = 30, COPIES = 3, PAGE = 60;
  const MONTHS = ["May", "June", "July", "August", "September", "October", "November", "December"];
  let host, start, cards = [], dirty = false, dressed = false;        // cards: [{ key, name, own: id or null, number, count, info: decoded card or null }]
  let disc = null, mine = new Map(), pool = [], hits = [], shown = 0, chosen = null, past = [], future = [];
  const people = new Map(), fusion = new Set();                                          // game_lists.txt

  function toToml(deck) {
    const value = (v) => (typeof v === "string" ? JSON.stringify(v).replace(/\u007f/g, "\\u007f") : Array.isArray(v) ? `[${v.join(", ")}]` : String(v)), lines = [];
    ["schema", "id", "name", "character", "character_name", "parts", "from", "to", "unlocked"].forEach((k) => { if (deck[k] !== undefined) { lines.push(k + " = " + value(deck[k])); } });
    (deck.card || []).forEach((row) => { lines.push("", "[[card]]", ...Object.keys(row).map((x) => x + " = " + value(row[x]))); });
    return lines.join("\n") + "\n";
  }
  /* "character 5 Name" and "fusion 4100", one in a line. */
  for (const line of (typeof TF_GAME_LISTS === "undefined" ? "" : TF_GAME_LISTS).split(/\r?\n/)) {
    const who = /^character (\d+) (.+)$/.exec(line), card = /^fusion (\d+)$/.exec(line);
    if (who) { people.set(Number(who[1]), who[2].trim()); }
    if (card) { fusion.add(Number(card[1])); }
  }

  const extra = (c) => (c.own === null ? fusion.has(c.number) : c.extra);
  const total = (which) => cards.filter((c) => Boolean(extra(c)) === which).reduce((n, c) => n + c.count, 0);
  const date = (which) => $(`d-${which}-month`).value + "-" + $(`d-${which}-day`).value.padStart(2, "0");
  function draft() {
    const old = start.deck || {}, name = $("d-name").value.trim(), who = Number($("d-character").value) || 0;
    return { schema: 1, id: old.id || "custom." + TFWriter.slug(name || "deck"), name, character: who, ...(people.get(who) || old.character_name ? { character_name: people.get(who) || old.character_name } : {}),
      parts: [1, 2, 3].filter((p) => $("d-part-" + p).checked), from: date("from"), to: date("to"), unlocked: $("d-unlocked").checked,
      card: cards.map((c) => ({ ...(c.own === null ? { number: c.number } : { id: c.own }), count: c.count })) };
  }
  /* What no deck can be saved with. */
  function wrong(deck) {
    if (!deck.name) { return "Give the deck a name."; }
    if (!deck.character) { return "Choose a character."; }
    if (!deck.parts.length) { return "Choose a part of the story."; }
    if (deck.from > deck.to) { return "The last day is before the first one."; }
    const why = TFPatch.deckProblems(deck)[0];
    return why ? why[0].toUpperCase() + why.slice(1) + "." : null;
  }
  function short(main, more) {
    return main < 40 ? `The Main Deck has ${main} cards: it needs 40 to 80.` : main > 80 ? `The Main Deck has ${main} cards: 80 at most.` : more > 30 ? `The Extra Deck has ${more} cards: 30 at most.` : null;
  }
  /* For the list of the page: isExtra(row) says what belongs to the Extra Deck, there(id) which cards of the author are there. */
  function problem(deck, isExtra, there) {
    const gone = (deck.card || []).filter((c) => c.id !== undefined && !there(c.id)), rows = (deck.card || []).filter((c) => !gone.includes(c));
    const sum = (which) => rows.filter((c) => (c.number !== undefined ? fusion.has(c.number) : isExtra(c.id)) === which).reduce((n, c) => n + c.count, 0), why = wrong(deck) || short(sum(false), sum(true));
    return why && gone.length ? `${why} ${gone.length} of its cards ${gone.length === 1 ? "is" : "are"} not in a patch that is on.` : why;
  }

  // ---- cards: [key, name, number or id, what is known of it]
  const known = (card) => card.info && TFFace.frameOf(card.info);
  const kindOf = (c) => (!c.info ? "" : c.info.head[0] === 1 ? "monster" : c.info.head[0] === 2 ? "spell" : "trap");
  function ofGame(listed, count = 0) {
    const number = now(listed), info = (disc && disc.cards.get(number)) || null;
    return { key: "game:" + number, name: (info && info.name) || GAME.get(number) || "Card " + number, own: null, number, count, info };
  }
  const ofMine = (c, count = 0) => ({ key: "own:" + c.id, name: c.name, own: c.id, extra: Boolean(c.extra), count, info: c.card || null, art: c.art || null });
  function gather() {
    mine = new Map(host.own().map((c) => [c.id, c]));
    const game = disc ? [...disc.cards.values()].filter((c) => !c.token).map((c) => c.number) : [...GAME.keys()];
    pool = [...[...mine.values()].map((c) => ofMine(c)), ...game.map((n) => ofGame(n))];
    pool.forEach((c) => { c.plain = plain(c.name); c.words = plain(c.info ? c.info.description || "" : ""); });
  }
  const plain = (s) => s.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase();
  const inDeck = (key) => cards.find((c) => c.key === key);
  const copies = (key) => { const c = inDeck(key); return c ? c.count : 0; };

  /* The order of a deck: monsters by kind and Level, then Spells, then Traps. */
  const RANK = { normal: 0, effect: 1, token: 1, ritual: 2, fusion: 3, spell: 4, trap: 5 };
  const inOrder = (a, b) => Boolean(extra(a)) - Boolean(extra(b)) || (RANK[known(a)] ?? 9) - (RANK[known(b)] ?? 9) || (a.info && b.info ? b.info.head[4] - a.info.head[4] : 0) || a.name.localeCompare(b.name);

  // ---- changes, with undo
  const snapshot = () => JSON.stringify(cards.map((c) => [c.key, c.count]));
  function restore(text) {
    const old = new Map(cards.map((c) => [c.key, c]));
    cards = JSON.parse(text).map(([key, count]) => ({ ...(old.get(key) || pool.find((c) => c.key === key) || (key.startsWith("own:") ? { ...ofMine({ id: key.slice(4), name: key.slice(4) }), gone: true } : ofGame(Number(key.slice(5))))), count }));
  }
  function change(work, words) {
    const before = snapshot();
    work();
    cards = cards.filter((c) => c.count > 0);
    if (snapshot() === before) { return false; }
    past.push(before); future = [];
    drawDeck(); changed();
    if (words) { tell(words); }
    return true;
  }
  function travel(from, to) {
    if (!from.length) { return; }
    to.push(snapshot()); restore(from.pop()); drawDeck(); changed();
  }
  function tell(words, bad) { $("d-said").textContent = words; $("d-said").className = bad ? "bad" : "muted"; }
  function full(c) {
    if (copies(c.key) >= COPIES) { return `${c.name}: ${COPIES} copies are the most a deck can have.`; }
    if (extra(c) ? total(true) >= EXTRA : total(false) >= MAIN[1]) { return extra(c) ? `The Extra Deck is full: ${EXTRA} cards.` : `The Main Deck is full: ${MAIN[1]} cards.`; }
    return "";
  }
  function add(card) {
    const why = full(card);
    if (why) { tell(why, true); return; }
    change(() => { const c = inDeck(card.key); if (c) { c.count++; } else { cards.push({ ...card, count: 1 }); } }, card.name + " added.");
  }
  function take(key) { const c = inDeck(key); if (c) { change(() => { c.count--; }, c.name + " taken out."); } }

  // ---- pictures: a small canvas for each card, drawn when it comes into view
  const faces = new Map();
  function paint(canvas, image) { canvas.width = image.width; canvas.height = image.height; canvas.getContext("2d").putImageData(new ImageData(image.rgba, image.width, image.height), 0, 0); }
  const bitmap = (c) => (c.art ? createImageBitmap(new Blob([c.art.bytes], { type: c.art.type })).catch(() => null) : Promise.resolve(null));
  async function face(c) {                                // the whole card as large as TFFace draws it, or null
    const canvas = document.createElement("canvas");
    let image = c.own === null ? await TFArt.image(c.number) : null;
    if (!c.info) { return image && named(canvas, c, image); }
    const art = !image && c.own === null && disc ? disc.art(c.number) : null;
    if (art) { image = document.createElement("canvas"); paint(image, art); } else if (c.own !== null) { image = await bitmap(c); }
    TFFace.draw(canvas, c.info, image);
    return canvas;
  }
  /* A card of which only the name and the picture are known. */
  function named(canvas, c, image) {
    canvas.width = 324; canvas.height = 462;
    const g = canvas.getContext("2d"), side = Math.min(image.width, image.height);
    g.fillStyle = extra(c) ? "#68398a" : "#55565c"; g.fillRect(0, 0, 324, 462);
    g.imageSmoothingQuality = "high";
    g.drawImage(image, (image.width - side) / 2, (image.height - side) / 2, side, side, 18, 120, 288, 288);
    g.fillStyle = "#fff"; g.textBaseline = "top"; g.font = "600 32px Inter, system-ui, sans-serif";
    const lines = [""];
    for (const w of c.name.split(" ")) { const longer = (lines[lines.length - 1] + " " + w).trim(); if (g.measureText(longer).width > 288 && lines[lines.length - 1]) { lines.push(w); } else { lines[lines.length - 1] = longer; } }
    lines.slice(0, 3).forEach((l, i) => g.fillText(l, 18, 14 + 34 * i, 288));
    return canvas;
  }
  /* large: for the deck, drawn like the card in front; the lists have the game's own small pictures. */
  async function small(c, large) {
    const key = c.key + (large ? " large" : "");
    if (!faces.has(key)) {
      faces.set(key, (async () => {
        const image = c.own === null && disc ? disc.thumb(c.number) : null, canvas = document.createElement("canvas");
        if (image && !large) { paint(canvas, image); return canvas; }
        const whole = await face(c);
        if (!whole) { if (image) { paint(canvas, image); return canvas; } return null; }
        canvas.width = 216; canvas.height = 308;
        const g = canvas.getContext("2d");
        g.imageSmoothingQuality = "high";
        g.drawImage(whole, 0, 0, 216, 308);
        return canvas;
      })().catch(() => null).then((made) => { if (!made) { faces.delete(key); } return made; }));      // tried again when it is seen again
    }
    return faces.get(key);
  }
  const seen = new IntersectionObserver((all) => all.forEach(async (e) => {
    if (!e.isIntersecting) { return; }
    seen.unobserve(e.target);
    const from = await small(e.target.tfCard, e.target.tfLarge);
    if (from) { e.target.width = from.width; e.target.height = from.height; e.target.getContext("2d").drawImage(from, 0, 0); e.target.parentElement.classList.add("drawn"); }
  }), { rootMargin: "300px" });
  function picture(c, large) {                                   // the name stands there until the picture does, and stays when there is none
    const canvas = make("canvas", { width: 1, height: 1 }), box = make("span", { className: "d-pic " + (known(c) || (extra(c) ? "fusion" : "plain")) }, make("span", { textContent: c.name }), canvas);
    box.setAttribute("aria-hidden", "true");
    canvas.tfCard = c; canvas.tfLarge = large;
    if (c.info || c.own === null) { seen.observe(canvas); }
    return box;
  }

  // ---- the card in front
  const word = (s) => String(s || "").replace(/(^|-)[a-z]/g, (x) => x.toUpperCase());
  const stat = (n) => (n < 0 ? "?" : n);
  const SUBTYPE = ["Normal", "Continuous", "Equip", "Field", "Quick-Play", "Ritual", "Counter"];
  function line(c) {
    const i = c.info, t = TFCompile.tables;
    if (!i) { return c.own === null ? (extra(c) ? "Fusion Monster" : "Card of the game") : "Your card"; }
    if (i.head[0] !== 1) { return `${SUBTYPE[i.head[1]]} ${i.head[0] === 2 ? "Spell" : "Trap"}`; }
    return `${word(t.ATTRIBUTE[i.head[3]])} ${word(t.RACE[i.head[2]])}, Level ${i.head[4]}`;
  }
  const kindWords = (c) => { const k = known(c); return !k || c.info.head[0] !== 1 ? "" : [{ normal: "Normal", effect: "Effect", fusion: "Fusion", ritual: "Ritual", token: "Token" }[k], word(c.info.ability)].filter(Boolean).join(" / "); };
  async function front(c, open) {
    chosen = c;
    document.querySelectorAll("#d-build .now").forEach((e) => e.classList.remove("now"));
    document.querySelectorAll("#d-build [data-key]").forEach((e) => { if (e.dataset.key === c.key) { e.classList.add("now"); } });
    $("d-front-name").textContent = c.name;
    $("d-front-line").textContent = [line(c), kindWords(c)].filter(Boolean).join(" · ");
    $("d-front-stats").textContent = kindOf(c) === "monster" ? `ATK ${stat(c.info.atk)}   DEF ${stat(c.info.def)}` : "";
    $("d-front-text").textContent = c.info ? c.info.description || "" : c.gone ? "Yours, but not in a patch that is on." : "Choose your disc to read this card.";
    counted();
    $("d-front").classList.add("filled");
    if (open) { $("d-front").classList.add("open"); }
    const canvas = await face(c).catch(() => null);
    if (chosen !== c) { return; }
    $("d-front-face").replaceChildren(canvas || make("span", { className: "d-pic " + (known(c) || "plain") }, make("span", { textContent: c.name })));
  }
  function counted() {
    if (!chosen) { return; }
    const n = copies(chosen.key);
    $("d-front-count").textContent = `${n} of ${COPIES}`;
    $("d-front-less").disabled = !n;
    $("d-front-more").disabled = Boolean(full(chosen)) || Boolean(chosen.gone);
  }

  // ---- the deck
  /* Tiles as large as they can be with everything in view: more columns when the deck grows. */
  function fit() {
    const main = $("d-main"), more = $("d-extra"), n = main.children.length, m = more.children.length, room = $("d-table"), width = main.clientWidth;
    if (!width) { return; }
    const phone = matchMedia("(max-width: 900px)").matches, gap = 4, height = room.clientHeight - 124;
    let columns = phone ? 5 : 10;
    const tall = (k) => ((width - (k - 1) * gap) / k) * 154 / 108 + gap;
    while (!phone && columns < 20 && (Math.ceil(Math.max(n, MAIN[0]) / columns) + Math.max(1, Math.ceil(m / columns))) * tall(columns) > height) { columns++; }
    room.style.setProperty("--columns", columns);
  }
  function tile(c, k) {
    const b = make("button", { type: "button", className: "d-tile", title: c.name }, picture(c, true));
    b.dataset.key = c.key;
    b.setAttribute("aria-label", `${c.name}, copy ${k + 1} of ${c.count}`);
    if (c.gone) { b.classList.add("gone"); }
    return b;
  }
  function drawDeck() {
    const at = document.activeElement && document.activeElement.dataset.key && $("d-table").contains(document.activeElement) ? [...document.querySelectorAll("#d-table .d-tile")].indexOf(document.activeElement) : -1;
    cards.sort(inOrder);
    for (const [id, which] of [["d-main", false], ["d-extra", true]]) {
      $(id).replaceChildren(...cards.filter((c) => Boolean(extra(c)) === which).flatMap((c) => Array.from({ length: c.count }, (_, k) => tile(c, k))));
    }
    if (at >= 0) { const all = document.querySelectorAll("#d-table .d-tile"); if (all.length) { all[Math.min(at, all.length - 1)].focus(); } }
    $("d-empty").hidden = cards.length > 0;
    document.querySelectorAll("#d-hits [data-key]").forEach(badge);
    if (chosen) { document.querySelectorAll("#d-table .d-tile").forEach((e) => { if (e.dataset.key === chosen.key) { e.classList.add("now"); } }); }
    counted();
    fit();
  }

  // ---- the search
  const FILTERS = ["d-f-text", "d-f-frame", "d-f-attribute", "d-f-race", "d-f-subtype", "d-f-level-min", "d-f-level-max", "d-f-atk-min", "d-f-atk-max", "d-f-def-min", "d-f-def-max"];
  let kind = "all";
  function matches() {
    const v = (id) => $(id).value.trim(), num = (id) => (v(id) === "" ? null : Number(v(id))), typed = plain(v("d-search")).split(/\s+/).filter(Boolean), inText = $("d-f-text").checked;
    const [frame, attribute, race, subtype] = ["d-f-frame", "d-f-attribute", "d-f-race", "d-f-subtype"].map(v);
    const ranges = [["d-f-level-min", "d-f-level-max", (i) => i.head[4]], ["d-f-atk-min", "d-f-atk-max", (i) => i.atk], ["d-f-def-min", "d-f-def-max", (i) => i.def]].map(([a, b, of]) => [num(a), num(b), of]).filter(([a, b]) => a !== null || b !== null);
    return pool.filter((c) => {
      if (kind === "mine" ? c.own === null : kind === "extra" ? !extra(c) : kind !== "all" && kindOf(c) !== kind) { return false; }
      if (!typed.every((t) => c.plain.includes(t) || (inText && c.words.includes(t)) || (c.own === null && String(c.number) === t))) { return false; }
      const i = c.info, monster = i && i.head[0] === 1;
      if (frame && !(monster && (known(c) === frame || i.ability === frame))) { return false; }
      if (attribute && !(monster && i.head[3] === Number(attribute))) { return false; }
      if (race && !(monster && i.head[2] === Number(race))) { return false; }
      if (subtype && !(i && !monster && i.head[1] === Number(subtype))) { return false; }
      return ranges.every(([low, high, of]) => monster && of(i) >= (low ?? 0) && (high === null || of(i) <= high));
    });
  }
  function find() {
    const typed = plain($("d-search").value.trim()), by = $("d-sort").value, name = (a, b) => a.name.localeCompare(b.name);
    const value = { atk: (c) => c.info.atk, def: (c) => c.info.def, level: (c) => c.info.head[4] }[by];
    hits = matches().sort((a, b) => (typed ? b.plain.startsWith(typed) - a.plain.startsWith(typed) : 0)
      || (value ? (kindOf(b) === "monster") - (kindOf(a) === "monster") || (kindOf(a) === "monster" && kindOf(b) === "monster" ? value(b) - value(a) : 0) : by === "kind" ? inOrder(a, b) : 0) || name(a, b));
    shown = 0;
    $("d-hits").replaceChildren();
    $("d-hits").scrollTop = 0;
    more();
    $("d-found").textContent = hits.length === 1 ? "1 card" : hits.length + " cards";
    const set = FILTERS.filter((id) => (id === "d-f-text" ? $(id).checked : $(id).value !== "")).length;
    $("d-filters-count").textContent = set ? ` (${set})` : "";
    $("d-clear-filters").disabled = !set;
  }
  function badge(li) { const n = copies(li.dataset.key); li.querySelector(".d-n").textContent = n ? "×" + n : ""; li.querySelector(".d-add").disabled = n >= COPIES; }
  function more() {
    const from = shown;
    shown = Math.min(hits.length, shown + PAGE);
    $("d-hits").append(...hits.slice(from, shown).map((c) => {
      const plus = make("button", { type: "button", className: "ghost d-add", textContent: "+", title: "Add" }), main = make("button", { type: "button", className: "d-hit" }, picture(c),
        make("span", {}, make("b", { textContent: c.name }), make("span", { className: "muted", textContent: line(c) }), make("span", { className: "muted", textContent: kindOf(c) === "monster" ? `${stat(c.info.atk)} / ${stat(c.info.def)}` : "" })));
      plus.setAttribute("aria-label", "Add " + c.name);
      const li = make("li", { draggable: true }, main, make("span", { className: "d-n" }), plus);
      li.dataset.key = c.key;
      li.tfCard = c;
      if (c.own !== null) { li.classList.add("mine"); }
      if (chosen && chosen.key === c.key) { li.classList.add("now"); }
      badge(li);
      return li;
    }));
    if (!hits.length) { $("d-hits").append(make("li", { className: "none muted", textContent: disc || kind === "all" || kind === "mine" || kind === "extra" ? "No card fits." : "Kinds and filters need your disc: only names are known without it." })); }
  }

  // ---- decks from and to other programs
  /* A .ydk has passwords; other lines are "3 Name", "3x Name" or "Name x3". -> [added cards, lines nobody knows] */
  function readList(text) {
    const byName = new Map(pool.map((c) => [c.plain, c])), byPassword = new Map(), out = new Map(), lost = [];
    if (disc) { disc.byPassword.forEach((number, p) => byPassword.set(p, "game:" + number)); }
    mine.forEach((c) => { if (c.card && c.card.password) { byPassword.set(Number(c.card.password), "own:" + c.id); } });
    const byKey = new Map(pool.map((c) => [c.key, c]));
    let side = false;
    for (const raw of text.split(/\r?\n/)) {
      const l = raw.trim();
      if (!l) { continue; }
      if (/^(#|!)/.test(l)) { side = /^!side/i.test(l); continue; }
      if (side) { continue; }                             // a deck of a character has no Side Deck
      let card, n = 1;
      if (/^\d{3,10}$/.test(l)) { card = byKey.get(byPassword.get(Number(l))); } else {
        const m = /^(\d)\s*x?\s+(.+)$/i.exec(l) || (/^(.+?)\s+x\s*(\d)$/i.exec(l) || []).map((x, i, all) => (i === 1 ? all[2] : i === 2 ? all[1] : x));
        n = m[1] ? Number(m[1]) : 1;
        card = byName.get(plain(m[2] || l));
      }
      if (!card) { lost.push(l); continue; }
      out.set(card.key, { ...card, count: Math.min(COPIES, (out.get(card.key) || { count: 0 }).count + n) });
    }
    return [[...out.values()], lost];
  }
  async function bring(file) {
    if (/\.iso$/i.test(file.name)) { await takeDisc(file); return; }
    const text = await file.text(), ydk = /^#main/m.test(text) || /^\d{5,8}\s*$/m.test(text);
    if (ydk && !disc) { tell("A .ydk names cards by password: choose your disc first.", true); return; }
    const [got, lost] = readList(text);
    if (!got.length) { tell("No card of this file is in the game.", true); return; }
    change(() => { cards = got; });
    tell(`${got.reduce((n, c) => n + c.count, 0)} cards from ${file.name}.` + (lost.length ? ` ${lost.length} not in the game, left out: ${[...new Set(lost)].slice(0, 8).join(", ")}${new Set(lost).size > 8 ? "…" : ""}` : ""), lost.length > 0);
  }
  function save(name, text) {
    const url = URL.createObjectURL(new Blob([text], { type: "text/plain" }));
    make("a", { href: url, download: name }).click();
    setTimeout(() => URL.revokeObjectURL(url), 10000);
  }
  function send() {
    const without = [], part = (which) => cards.filter((c) => Boolean(extra(c)) === which).flatMap((c) => { const p = Number(c.info && c.info.password); if (!p) { without.push(c.name); return []; } return Array(c.count).fill(String(p)); });
    const name = TFWriter.slug($("d-name").value.trim() || "deck");
    if (!disc) { save(name + ".txt", cards.map((c) => `${c.count} ${c.name}`).join("\n") + "\n"); tell("Saved as a list of names: passwords need your disc."); return; }
    save(name + ".ydk", ["#created by Tag Force card editor", "#main", ...part(false), "#extra", ...part(true), "!side", ""].join("\n"));
    tell(without.length ? "Saved without the cards that have no password: " + without.join(", ") : "Saved as " + name + ".ydk.", without.length > 0);
  }
  function hand() {
    const all = cards.filter((c) => !extra(c)).flatMap((c) => Array(c.count).fill(c));
    for (let i = all.length - 1; i > 0; i--) { const k = Math.floor(Math.random() * (i + 1)); [all[i], all[k]] = [all[k], all[i]]; }
    $("d-hand-cards").replaceChildren(...all.slice(0, 5).map((c) => { const t = tile(c, 0); t.setAttribute("aria-label", c.name); t.onclick = () => front(c); return t; }));
    if (!$("d-hand").open) { $("d-hand").showModal(); }
  }

  // ---- the disc
  async function takeDisc(file) {
    tell("Reading the disc…");
    try {
      const [got, kept] = await TFDisc.choose(file);
      useDisc(got);
      tell(`${got.cards.size} cards read.` + (kept ? " This browser keeps them: you will not be asked again." : " This browser did not keep them: choose the disc again next time."), !kept);
    } catch (e) { tell(e.message || String(e), true); }
  }
  function useDisc(got) {
    disc = got;
    faces.clear();
    const old = snapshot();
    gather();
    cards = [];
    restore(old);
    $("d-no-disc").hidden = Boolean(disc);
    $("d-build").classList.toggle("names", !disc);
    drawDeck(); find(); show();
    if (chosen) { const c = pool.find((x) => x.key === chosen.key); if (c) { front(c); } }
  }

  // ---- who plays it, and the state
  function show() {
    const deck = draft(), why = wrong(deck) || short(total(false), total(true)), of = (which) => cards.filter((c) => kindOf(c) === which && !extra(c)).reduce((n, c) => n + c.count, 0);
    $("d-state").className = "badge " + (why ? "bad" : "good");
    $("d-state").textContent = why ? "Not played" : "Ready";
    $("d-why").textContent = why || "";
    $("d-count-main").textContent = `${total(false)}`;
    $("d-count-extra").textContent = `${total(true)}`;
    $("d-count-main").className = total(false) < MAIN[0] || total(false) > MAIN[1] ? "bad" : "";
    $("d-kinds").textContent = disc && total(false) ? `${of("monster")} monsters · ${of("spell")} Spells · ${of("trap")} Traps` : "";
    const levels = cards.filter((c) => kindOf(c) === "monster" && !extra(c));
    $("d-curve").textContent = levels.length ? `Level 1–4: ${levels.filter((c) => c.info.head[4] < 5).reduce((n, c) => n + c.count, 0)} · 5–6: ${levels.filter((c) => c.info.head[4] > 4 && c.info.head[4] < 7).reduce((n, c) => n + c.count, 0)} · 7+: ${levels.filter((c) => c.info.head[4] > 6).reduce((n, c) => n + c.count, 0)}` : "";
    const late = { 2: "08-01", 3: "08-03" }, never = deck.parts.filter((p) => late[p] && deck.to < late[p]);
    $("d-days").textContent = never.length ? `Part ${never.join(" and ")} begin${never.length === 1 ? "s" : ""} later: it will not be played there.` : "Part 1 begins on 1 May, part 2 on 1 August, part 3 on 3 August.";
    const day = (s) => `${Number(s.slice(3))} ${MONTHS[Number(s.slice(0, 2)) - 5]}`;
    $("d-settings").classList.toggle("todo", !deck.character);
    $("d-who").textContent = deck.character ? `${deck.character_name || "Character " + deck.character} · part ${deck.parts.join(", ") || "?"} · ${day(deck.from)} to ${day(deck.to)}` : "Choose who plays it";
    $("d-undo").disabled = !past.length; $("d-redo").disabled = !future.length;
    $("d-clear").disabled = $("d-send").disabled = !cards.length;
    $("d-draw").disabled = total(false) < 5;
    return why;
  }
  function changed() { dirty = true; delete $("d-cancel").dataset.sure; delete $("d-delete").dataset.sure; $("d-error").textContent = ""; show(); }

  function drawPeople(who) {
    const old = start.deck, all = [...people].sort((a, b) => a[1].localeCompare(b[1]) || a[0] - b[0]), same = (name) => all.filter(([, n]) => n === name).length > 1;
    if (old && old.character && !people.has(old.character)) { all.unshift([old.character, old.character_name || "Character " + old.character]); }
    $("d-character").replaceChildren(make("option", { value: "", textContent: "Choose…" }), ...all.map(([id, name]) => make("option", { value: id, textContent: same(name) ? `${name} (${id})` : name })));
    $("d-character").value = String(who || "");
  }

  function close() { dirty = false; $("deck").hidden = true; if ($("d-hand").open) { $("d-hand").close(); } document.body.classList.remove("building"); host.close(); }
  const pane = (name) => { $("d-build").dataset.pane = name; ["deck", "search"].forEach((n) => $("d-tab-" + n).setAttribute("aria-pressed", String(n === name))); fit(); };
  function dress() {
    if (dressed) { return; }
    dressed = true;
    for (const which of ["from", "to"]) {
      $(`d-${which}-month`).replaceChildren(...MONTHS.map((m, i) => make("option", { value: String(i + 5).padStart(2, "0"), textContent: m })));
      const days = () => {
        const day = $(`d-${which}-day`), last = [31, 30, 31, 31, 30, 31, 30, 31][Number($(`d-${which}-month`).value) - 5], at = Math.min(Number(day.value) || 1, last);
        day.replaceChildren(...Array.from({ length: last }, (_, i) => make("option", { value: i + 1, textContent: i + 1 })));
        day.value = String(at);
      };
      days();
      $(`d-${which}-month`).onchange = () => { days(); changed(); };
      $(`d-${which}-day`).onchange = changed;
    }
    ["d-name", "d-character", "d-part-1", "d-part-2", "d-part-3", "d-unlocked"].forEach((id) => { $(id).oninput = $(id).onchange = changed; });
    const t = TFCompile.tables, options = (id, all, list) => $(id).replaceChildren(make("option", { value: "", textContent: all }), ...list.map(([value, textContent]) => make("option", { value, textContent })));
    options("d-f-attribute", "Any attribute", Object.entries(t.ATTRIBUTE).map(([k, n]) => [k, word(n)]));
    options("d-f-race", "Any type", Object.entries(t.RACE).map(([k, n]) => [k, word(n)]).sort((a, b) => a[1].localeCompare(b[1])));
    options("d-f-frame", "Any monster", [["normal", "Normal"], ["effect", "Effect"], ["fusion", "Fusion"], ["ritual", "Ritual"], ["toon", "Toon"], ["spirit", "Spirit"], ["union", "Union"]]);
    options("d-f-subtype", "Any Spell/Trap", SUBTYPE.map((n, k) => [k, n]));

    // the search
    let wait = 0;
    const soon = () => { clearTimeout(wait); wait = setTimeout(find, 90); };
    ["d-search", "d-sort", ...FILTERS].forEach((id) => { $(id).oninput = soon; $(id).onchange = soon; });
    document.querySelectorAll("#d-chips button").forEach((b) => { b.onclick = () => { kind = b.value; document.querySelectorAll("#d-chips button").forEach((x) => x.setAttribute("aria-pressed", String(x === b))); find(); }; });
    $("d-clear-filters").onclick = () => { FILTERS.forEach((id) => { if (id === "d-f-text") { $(id).checked = false; } else { $(id).value = ""; } }); find(); };
    $("d-hits").onscroll = () => { const l = $("d-hits"); if (shown < hits.length && l.scrollTop + l.clientHeight > l.scrollHeight - 600) { more(); } };
    $("d-search").onkeydown = (e) => {
      if (e.key === "Enter") { e.preventDefault(); clearTimeout(wait); find(); if (hits.length) { front(hits[0]); add(hits[0]); } }
      if (e.key === "ArrowDown") { const first = document.querySelector("#d-hits .d-hit"); if (first) { e.preventDefault(); first.focus(); } }
    };
    // cards of both lists: point or focus shows one, + , two clicks, the right button and dragging move it
    const cardAt = (e) => { const el = e.target.closest && e.target.closest("[data-key]"); return el && $("d-build").contains(el) ? el : null; };
    const cardOf = (el) => el.tfCard || inDeck(el.dataset.key);
    const ofHits = (el) => $("d-hits").contains(el);
    const touch = () => matchMedia("(hover: none)").matches, build = $("d-build");
    build.addEventListener("pointerover", (e) => { const el = cardAt(e); if (el && e.pointerType === "mouse" && !(chosen && chosen.key === el.dataset.key)) { front(cardOf(el)); } });
    build.addEventListener("focusin", (e) => { const el = cardAt(e); if (el && !(chosen && chosen.key === el.dataset.key)) { front(cardOf(el)); } });
    build.addEventListener("click", (e) => {
      const el = cardAt(e);
      if (!el) { return; }
      const c = cardOf(el);
      if (e.target.closest(".d-add")) { add(c); } else if (e.detail === 0) { if (ofHits(el)) { add(c); } else { front(c, true); } } else { front(c, touch() || matchMedia("(max-width: 900px)").matches); }
    });
    build.addEventListener("dblclick", (e) => { const el = cardAt(e); if (el && !e.target.closest(".d-add")) { if (ofHits(el)) { add(cardOf(el)); } else { take(el.dataset.key); } } });
    build.addEventListener("contextmenu", (e) => { const el = cardAt(e); if (el) { e.preventDefault(); if (e.pointerType === "touch") { front(cardOf(el), true); return; } if (ofHits(el)) { add(cardOf(el)); } else { take(el.dataset.key); } } });
    build.addEventListener("keydown", (e) => {
      const el = cardAt(e), list = el && el.closest("#d-hits, #d-main, #d-extra");
      if (!el) { return; }
      if ((e.key === "Delete" || e.key === "Backspace" || e.key === "-") ) { e.preventDefault(); take(el.dataset.key); }
      if (e.key === "+") { e.preventDefault(); add(cardOf(el)); }
      const all = [...list.querySelectorAll(ofHits(el) ? ".d-hit" : ".d-tile")], i = all.indexOf(e.target), columns = ofHits(el) ? 1 : Number(getComputedStyle($("d-table")).getPropertyValue("--columns"));
      const to = { ArrowDown: i + columns, ArrowUp: i - columns, ...(ofHits(el) ? {} : { ArrowRight: i + 1, ArrowLeft: i - 1 }) }[e.key];
      if (i >= 0 && to !== undefined && all[to]) { e.preventDefault(); all[to].focus(); }
    });
    let carried = null;
    build.addEventListener("dragstart", (e) => { const el = cardAt(e); if (!el) { return; } carried = { card: cardOf(el), hit: ofHits(el) }; e.dataTransfer.effectAllowed = "copyMove"; e.dataTransfer.setData("text/plain", carried.card.name); });
    build.addEventListener("dragend", () => { carried = null; build.classList.remove("over-deck", "over-out"); });
    build.addEventListener("dragover", (e) => {
      if (!carried) { return; }
      const deck = $("d-table").contains(e.target);
      if (deck === carried.hit) { e.preventDefault(); }
      build.classList.toggle("over-deck", carried.hit && deck); build.classList.toggle("over-out", !carried.hit && !deck);
    });
    build.addEventListener("drop", (e) => {
      if (!carried) { return; }
      e.preventDefault(); e.stopPropagation();
      if (carried.hit) { if ($("d-table").contains(e.target)) { add(carried.card); } } else if (!$("d-table").contains(e.target)) { take(carried.card.key); }
    });
    $("deck").addEventListener("drop", (e) => { const file = e.dataTransfer && e.dataTransfer.files[0]; if (file) { e.preventDefault(); e.stopPropagation(); bring(file); } });
    $("deck").addEventListener("dragover", (e) => { if (e.dataTransfer && [...e.dataTransfer.types].includes("Files")) { e.preventDefault(); e.stopPropagation(); } });

    $("d-front-more").onclick = () => { if (chosen) { add(chosen); } };
    $("d-front-less").onclick = () => { if (chosen) { take(chosen.key); } };
    $("d-front-close").onclick = () => $("d-front").classList.remove("open");
    $("d-undo").onclick = () => travel(past, future);
    $("d-redo").onclick = () => travel(future, past);
    document.addEventListener("keydown", (e) => {
      if ($("deck").hidden || !(e.ctrlKey || e.metaKey) || /^(INPUT|TEXTAREA)$/.test(document.activeElement.tagName)) { return; }
      const k = e.key.toLowerCase();
      if (k === "z" || k === "y") { e.preventDefault(); if (k === "y" || e.shiftKey) { travel(future, past); } else { travel(past, future); } }
    });
    document.addEventListener("pointerdown", (e) => { if ($("d-settings").open && !$("d-settings").contains(e.target)) { $("d-settings").open = false; } });
    $("d-clear").onclick = () => change(() => { cards = []; }, "The deck is empty. Undo brings it back.");
    $("d-file").onchange = async () => { const f = $("d-file").files[0]; $("d-file").value = ""; if (f) { await bring(f); } };
    $("d-iso").onchange = async () => { const f = $("d-iso").files[0]; $("d-iso").value = ""; if (f) { await takeDisc(f); } };
    $("d-send").onclick = send;
    $("d-draw").onclick = $("d-hand-again").onclick = hand;
    $("d-hand-close").onclick = () => $("d-hand").close();
    $("d-tab-deck").onclick = () => pane("deck"); $("d-tab-search").onclick = () => pane("search");
    new ResizeObserver(fit).observe($("d-table"));

    $("d-cancel").onclick = () => { if (!dirty || $("d-cancel").dataset.sure) { close(); } else { $("d-error").textContent = "Your changes are not saved. Press Close again to drop them."; $("d-cancel").dataset.sure = "1"; } };
    $("d-delete").onclick = async () => {
      if (!$("d-delete").dataset.sure) { $("d-error").textContent = "Press Delete deck again to delete it. Its cards stay."; $("d-delete").dataset.sure = "1"; return; }
      try { await host.remove(); close(); } catch (e) { $("d-error").textContent = e.message || String(e); }
    };
    $("d-form").onsubmit = async (e) => {
      e.preventDefault();
      const deck = draft(), why = wrong(deck);
      if (why) { $("d-error").textContent = "Not saved. " + why; $("d-settings").open = true; return; }     // one with too few cards can be saved and finished later
      try { await host.save(deck); close(); } catch (error) { $("d-error").textContent = error.message || String(error); }
    };
    addEventListener("beforeunload", (e) => { if (dirty) { e.preventDefault(); } });
  }
  async function open(what, newHost) {
    host = newHost;
    start = what;
    dress();
    const deck = start.deck || {};
    past = []; future = []; chosen = null; faces.clear();
    disc = await TFDisc.load();
    gather();
    cards = (deck.card || []).map((c) => (c.number !== undefined ? ofGame(c.number, c.count) : mine.has(c.id) ? ofMine(mine.get(c.id), c.count) : { ...ofMine({ id: c.id, name: c.id }, c.count), gone: true }));
    $("d-name").value = deck.name || "";
    [1, 2, 3].forEach((p) => { $("d-part-" + p).checked = (deck.parts || [1, 2, 3]).includes(p); });
    for (const [which, value] of [["from", deck.from || "05-01"], ["to", deck.to || "12-31"]]) {
      $(`d-${which}-month`).value = value.slice(0, 2);
      $(`d-${which}-month`).onchange();
      $(`d-${which}-day`).value = String(Number(value.slice(3)));
    }
    $("d-unlocked").checked = deck.unlocked === true;
    $("d-search").value = $("d-error").textContent = "";
    tell("");
    FILTERS.forEach((id) => { if (id === "d-f-text") { $(id).checked = false; } else { $(id).value = ""; } });
    $("d-delete").hidden = start.isNew;
    delete $("d-cancel").dataset.sure;
    delete $("d-delete").dataset.sure;
    drawPeople(deck.character);
    $("d-settings").open = false;
    $("d-front").classList.remove("filled", "open");
    $("d-front-name").textContent = $("d-front-line").textContent = $("d-front-stats").textContent = $("d-front-text").textContent = "";
    $("d-front-face").replaceChildren();
    $("d-no-disc").hidden = Boolean(disc);
    $("d-build").classList.toggle("names", !disc);
    document.body.classList.add("building");
    $("deck").hidden = false;
    pane(cards.length ? "deck" : "search");
    document.querySelector("#d-chips button").click();
    drawDeck();
    show();
    dirty = Boolean(start.dirty);
    window.scrollTo(0, 0);
    if (matchMedia("(hover: hover)").matches) { $("d-search").focus({ preventScroll: true }); }
  }
  return { open, toToml, problem };
})();
