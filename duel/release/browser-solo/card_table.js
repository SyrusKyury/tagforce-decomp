/* TFCardTable: what the deck builder and the pack builder share: the card in front, the search with its filters, moving cards with the mouse, a finger or
 * the keyboard, undo, and lists of other programs. The pictures of the game's cards come from web_art.js, their texts and values from card_facts.js;
 * without them the cards have their names.
 *
 *   const T = TFCardTable(prefix, hooks)      its elements have the ids prefix-…; in the page: -front, -find, -build, -table, -said, -undo, -redo, -file,
 *                                             -tab-table, -tab-search, -no-facts, -again, -settings
 *   hooks: { section, controls: HTML below the values of the card in front, above: HTML above the results, hint, file: what a list is read for,
 *            extra(card) -> of the Extra Deck, badge(key) -> the word beside a found card or "", closed(card) -> it cannot be added,
 *            add(card), take(key, the card of its tile), counted(card): after the card in front or the table changed, key(event, card, inTable) -> true when it was used,
 *            over(dragged, element) -> null or [class for the page, element or null], drop(dragged, element)        dragged: { card, hit: from the search },
 *            state() -> [[key, value]], restore(rows), draw(), changed(), bring(list, file name, lost), fit() }
 *   A star marks a card the author likes, in both builders and in every deck; the stars stay in this browser.
 *   card: { key, name, own: id or null, edited: a card of the game that the author has edited, number, extra, info: decoded card or null, art, gone } */
"use strict";
const TFCardTable = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const GAME = new Map(typeof TF_GAME_CARDS === "undefined" ? [] : TF_GAME_CARDS);
  const now = (number) => (typeof TF_GAME_MOVED !== "undefined" && TF_GAME_MOVED[number]) || number;      // the number of the game for one the list had wrong
  const plain = (s) => s.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase();
  const word = (s) => String(s || "").replace(/(^|-)[a-z]/g, (x) => x.toUpperCase());
  const stat = (n) => (n < 0 ? "?" : n);
  const SUBTYPE = ["Normal", "Continuous", "Equip", "Field", "Quick-Play", "Ritual", "Counter"], PAGE = 60;
  const narrow = () => matchMedia("(max-width: 900px)").matches;
  let facts = null;                                                                    // the same for both builders

  const known = (card) => card.info && TFFace.frameOf(card.info);
  const kindOf = (c) => (!c.info ? "" : c.info.head[0] === 1 ? "monster" : c.info.head[0] === 2 ? "spell" : "trap");
  const ofGame = (listed) => { const number = now(listed); return { key: "game:" + number, name: GAME.get(number) || "Card " + number, own: null, number, info: (facts && facts.cards.get(number)) || null }; };
  const ofMine = (c) => ({ key: "own:" + c.id, name: c.name, own: c.id, extra: Boolean(c.extra), info: c.card || null, art: c.art || null, rarity: c.rarity });

  // ---- stars: the keys of the cards, the same for both builders
  const STARS = "tagforce.stars", stars = new Set();
  const readStars = () => { try { const l = JSON.parse(localStorage.getItem(STARS) || "[]"); stars.clear(); if (Array.isArray(l)) { l.forEach((k) => stars.add(String(k))); } } catch (e) { /* no storage: they last as long as the page */ } };
  const starOf = (c) => make("button", { type: "button", className: "ghost d-star", tfStar: c });
  function drawStar(b) {
    const on = stars.has(b.tfStar.key);
    b.textContent = on ? "★" : "☆";
    b.title = on ? "Take the star away" : "Star this card";
    b.setAttribute("aria-label", "Star " + b.tfStar.name);
    b.setAttribute("aria-pressed", String(on));
  }

  // ---- pictures: a small canvas for each card, drawn when it comes into view
  const faces = new Map();
  const bitmap = (c) => (c.art ? createImageBitmap(new Blob([c.art.bytes], { type: c.art.type })).catch(() => null) : Promise.resolve(null));
  function shrunk(from, width) {
    const canvas = make("canvas", { width, height: Math.round(width * 154 / 108) }), g = canvas.getContext("2d");
    g.imageSmoothingQuality = "high";
    g.drawImage(from, 0, 0, canvas.width, canvas.height);
    return canvas;
  }
  /* The whole card, or null. One of the game is a picture of the card as it was printed; one of the author, or one without a picture, is drawn. */
  async function face(c) {
    const printed = c.own === null && !c.edited ? await TFArt.image(c.number) : null;
    if (printed) { const canvas = shrunk(printed, 432); canvas.tfPrinted = canvas; return canvas; }         // tfPrinted: where its letters can be read
    if (!c.info) { return null; }
    const canvas = make("canvas");
    TFFace.draw(canvas, c.info, c.own === null && !c.edited ? await TFDisc.image(c.number) : await bitmap(c));
    return canvas;
  }
  /* The light of its rarity: in a pack the one it has there, else its own; for a card of the game as its shop marks it (game_lists.txt). */
  const rarityOf = (c) => TFFace.rarity(c.rarity || (c.own === null && TFFace.gameRarity(c.number)));
  function light(c, whole) {
    const rarity = rarityOf(c);
    if (rarity === "common") { return null; }
    if (whole.tfLetters === undefined) { whole.tfLetters = whole.tfPrinted ? TFFace.printedName(whole.tfPrinted) : c.info ? TFFace.name(c.info) : null; }
    return TFFace.light(rarity, whole.tfLetters, whole.tfPrinted, whole);
  }
  /* large: for the table; the search has small ones. */
  function small(c, large) {
    const key = c.key + (large ? " large" : "");
    if (!faces.has(key)) {
      faces.set(key, face(c).catch(() => null).then((whole) => { if (!whole) { faces.delete(key); return null; } return Object.assign(shrunk(whole, large ? 216 : 108), { tfPrinted: whole.tfPrinted }); }));      // tried again when it is seen again
    }
    return faces.get(key);
  }
  const seen = new IntersectionObserver((all) => all.forEach(async (e) => {
    if (!e.isIntersecting) { return; }
    seen.unobserve(e.target);
    const from = await small(e.target.tfCard, e.target.tfLarge);
    if (from) { e.target.width = from.width; e.target.height = from.height; e.target.getContext("2d").drawImage(from, 0, 0); e.target.parentElement.classList.add("drawn"); const l = e.target.nextSibling ? null : light(e.target.tfCard, from); if (l) { e.target.after(l); } }
  }), { rootMargin: "300px" });

  const search = (p, above) => `
    <input id="${p}-search" class="d-typed" type="text" autocomplete="off" spellcheck="false" aria-label="Search a card" placeholder="Name or effect">
    <div id="${p}-chips" class="d-chips" role="group" aria-label="Kind of card">${[["all", "All"], ["monster", "Monsters"], ["spell", "Spells"], ["trap", "Traps"], ["extra", "Fusions"], ["mine", "Mine"]].map(([v, l]) => `<button type="button" value="${v}">${l}</button>`).join("")}</div>
    <details class="d-filters"><summary>Filters<span id="${p}-filters-count"></span></summary><div>
      <label class="check"><input id="${p}-f-text" type="checkbox" checked>Search in the effects too</label>
      <div class="d-two"><select id="${p}-f-frame" aria-label="Kind of monster"></select><select id="${p}-f-subtype" aria-label="Kind of Spell or Trap"></select></div>
      <div class="d-two"><select id="${p}-f-attribute" aria-label="Attribute"></select><select id="${p}-f-race" aria-label="Type"></select></div>
      ${[["level", "Level", 'min="1" max="12"'], ["atk", "ATK", 'min="0" step="100"'], ["def", "DEF", 'min="0" step="100"']].map(([k, l, more]) => `<div class="d-range"><span>${l}</span><input id="${p}-f-${k}-min" type="number" ${more} aria-label="Lowest ${l}" placeholder="from"><input id="${p}-f-${k}-max" type="number" ${more} aria-label="Highest ${l}" placeholder="to"></div>`).join("")}
      <button id="${p}-clear-filters" type="button" class="ghost">Clear filters</button></div></details>
    ${above || ""}
    <div class="d-order"><span id="${p}-found" role="status"></span><button id="${p}-starred" type="button" class="d-only" title="Only the cards with a star" aria-pressed="false">★ Starred</button><select id="${p}-sort" aria-label="Order"><option value="name">Name</option><option value="kind">Kind</option><option value="atk">ATK</option><option value="def">DEF</option><option value="level">Level</option></select></div>
    <ul id="${p}-hits" class="d-hits"></ul>`;
  const inFront = (p, controls, hint) => `
    <button id="${p}-front-close" type="button" class="ghost d-front-close">Close</button>
    <div id="${p}-front-face" class="d-front-face"></div>
    <div class="d-front-words"><div class="d-front-head"><h3 id="${p}-front-name"></h3><span id="${p}-front-star"></span></div><p id="${p}-front-line" class="muted"></p><p id="${p}-front-stats" class="d-front-stats"></p>${controls}
      <p id="${p}-front-text" class="d-front-text"></p><p id="${p}-front-today" class="d-front-today muted" hidden>The text of today: the one in the game can differ.</p></div>
    <p class="d-hint muted">${hint}</p>`;

  return (p, hooks) => {
    const at = (name) => $(p + "-" + name);
    let mine = new Map(), pool = [], byKey = new Map(), hits = [], shown = 0, chosen = null, past = [], future = [], kind = "all", starred = false, dressed = false, turn = 0;
    const FILTERS = ["text", "frame", "attribute", "race", "subtype", "level-min", "level-max", "atk-min", "atk-max", "def-min", "def-max"].map((n) => "f-" + n);

    function gather(own) {
      if (own) { mine = new Map(own.map((c) => [c.id, c])); }
      const edits = new Map([...mine.values()].filter((c) => c.card && c.card.replaces).map((c) => [now(c.card.replaces), c]));       // a card of the game that the author has edited: there is only that one, with its new look
      pool = [...[...mine.values()].filter((c) => !(c.card && c.card.replaces)).map(ofMine), ...[...GAME.keys()].map((n) => { const c = ofGame(n), e = edits.get(now(n)); return e ? { ...c, name: e.name, info: e.card, art: e.art || null, edited: true, rarity: e.rarity } : c; })];
      pool.forEach((c) => { c.plain = plain(c.name); c.words = plain(c.info ? `${c.info.name} ${c.info.description || ""}` : ""); });
      byKey = new Map(pool.map((c) => [c.key, c]));
    }
    function mark(c) {
      readStars();                                                 // another tab may have changed them
      if (!stars.delete(c.key)) { stars.add(c.key); }
      try { localStorage.setItem(STARS, JSON.stringify([...stars])); } catch (e) { /* as above */ }
      at("build").querySelectorAll(".d-star").forEach(drawStar);   // a card that loses its star stays in the list until the next search, to undo a slip
      tell(c.name + (stars.has(c.key) ? " has a star." : " has no star any more."));
    }
    /* The card of a key, also of one that is not there now. */
    const card = (key) => ({ ...(byKey.get(key) || (key.startsWith("own:") ? { ...ofMine({ id: key.slice(4), name: key.slice(4) }), gone: true } : ofGame(Number(key.slice(5))))) });

    /* The order of a deck: monsters by kind and Level, then Spells, then Traps. */
    const RANK = { normal: 0, effect: 1, token: 1, ritual: 2, fusion: 3, spell: 4, trap: 5 };
    const inOrder = (a, b) => Boolean(hooks.extra(a)) - Boolean(hooks.extra(b)) || (RANK[known(a)] ?? 9) - (RANK[known(b)] ?? 9) || (a.info && b.info ? b.info.head[4] - a.info.head[4] : 0) || a.name.localeCompare(b.name);

    // ---- changes, with undo
    const snapshot = () => JSON.stringify(hooks.state());
    function change(work, words) {
      const before = snapshot();
      work();
      if (snapshot() === before) { return false; }
      past.push(before); future = [];
      hooks.draw(); hooks.changed();
      if (words) { tell(words); }
      return true;
    }
    function travel(from, to) {
      if (!from.length) { return; }
      to.push(snapshot()); hooks.restore(JSON.parse(from.pop())); hooks.draw(); hooks.changed(); tell("");
    }
    function tell(words, bad) { at("said").textContent = words; at("said").className = "d-said " + (bad ? "bad" : "muted"); }
    const steps = () => { at("undo").disabled = !past.length; at("redo").disabled = !future.length; };

    function picture(c, large) {                                   // the name stands there until the picture does, and stays when there is none
      const canvas = make("canvas", { width: 1, height: 1 }), box = make("span", { className: "d-pic " + (known(c) || (hooks.extra(c) ? "fusion" : "plain")) }, make("span", { textContent: c.name }), canvas);
      box.setAttribute("aria-hidden", "true");
      canvas.tfCard = c; canvas.tfLarge = large;
      if (c.info || c.own === null) { seen.observe(canvas); }
      return box;
    }
    function tile(c, label) {
      const b = make("button", { type: "button", className: "d-tile", title: c.name, draggable: true }, picture(c, true));
      b.dataset.key = c.key;
      b.tfCard = c;
      b.setAttribute("aria-label", label);
      if (c.gone) { b.classList.add("gone"); }
      return b;
    }

    // ---- the card in front
    function line(c) {
      const i = c.info, t = TFCompile.tables;
      if (!i) { return c.own === null ? (hooks.extra(c) ? "Fusion Monster" : "Card of the game") : "Your card"; }
      if (i.head[0] !== 1) { return `${SUBTYPE[i.head[1]]} ${i.head[0] === 2 ? "Spell" : "Trap"}`; }
      return `${word(t.ATTRIBUTE[i.head[3]])} ${word(t.RACE[i.head[2]])}, Level ${i.head[4]}`;
    }
    const kindWords = (c) => { const k = known(c); return !k || c.info.head[0] !== 1 ? "" : [{ normal: "Normal", effect: "Effect", fusion: "Fusion", ritual: "Ritual", token: "Token" }[k], word(c.info.ability)].filter(Boolean).join(" / "); };
    async function front(c, open) {
      chosen = c;
      at("build").querySelectorAll(".now").forEach((e) => e.classList.remove("now"));
      at("build").querySelectorAll("[data-key]").forEach((e) => { if (e.dataset.key === c.key) { e.classList.add("now"); } });
      at("front-name").textContent = c.name;
      at("front-star").replaceChildren(starOf(c));
      drawStar(at("front-star").firstChild);
      at("front-line").textContent = [line(c), kindWords(c)].filter(Boolean).join(" · ");
      at("front-stats").textContent = kindOf(c) === "monster" ? `ATK ${stat(c.info.atk)}   DEF ${stat(c.info.def)}` : "";
      at("front-text").textContent = c.info ? c.info.description || "" : c.gone ? "Yours, but not in a patch that is on." : "";
      at("front-today").hidden = !c.info || c.own !== null || Boolean(c.edited);
      hooks.counted(c);
      at("front").classList.add("filled");
      if (open) { at("front").classList.add("open"); }
      const canvas = await face(c).catch(() => null);
      if (chosen !== c) { return; }
      const lit = canvas && light(c, canvas);
      at("front-face").replaceChildren(...(lit ? [canvas, lit] : [canvas || make("span", { className: "d-pic " + (known(c) || "plain") }, make("span", { textContent: c.name }))]));
    }

    /* Puts tiles into the grids: [[element, [tile]]]. The focus stays where it was. */
    function lay(grids) {
      const table = at("table"), all = () => [...table.querySelectorAll(".d-tile")], old = all().indexOf(document.activeElement), key = old >= 0 ? document.activeElement.dataset.key : "";
      grids.forEach(([e, tiles]) => e.replaceChildren(...tiles));
      if (old >= 0) { const tiles = all(), to = (tiles[old] && tiles[old].dataset.key === key && tiles[old]) || (hooks.follow && tiles.find((e) => e.dataset.key === key)) || tiles[Math.min(old, tiles.length - 1)]; if (to) { to.focus(); } }
      at("hits").querySelectorAll("[data-key]").forEach(badge);
      if (chosen) { all().forEach((e) => { if (e.dataset.key === chosen.key) { e.classList.add("now"); } }); hooks.counted(chosen); }
      fit();
    }
    const fit = () => { if (hooks.fit) { hooks.fit(narrow()); } };

    // ---- the search
    function matches() {
      const v = (n) => at(n).value.trim(), num = (n) => (v(n) === "" ? null : Number(v(n))), typed = plain(v("search")).split(/\s+/).filter(Boolean), inText = at("f-text").checked;
      const [frame, attribute, race, subtype] = ["f-frame", "f-attribute", "f-race", "f-subtype"].map(v);
      const ranges = [["level", (i) => i.head[4]], ["atk", (i) => i.atk], ["def", (i) => i.def]].map(([k, of]) => [num(`f-${k}-min`), num(`f-${k}-max`), of]).filter(([a, b]) => a !== null || b !== null);
      return pool.filter((c) => {
        if (starred && !stars.has(c.key)) { return false; }
        if (kind === "mine" ? c.own === null && !c.edited : kind === "extra" ? !hooks.extra(c) : kind !== "all" && kindOf(c) !== kind) { return false; }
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
      const typed = plain(at("search").value.trim()), by = at("sort").value, name = (a, b) => a.name.localeCompare(b.name);
      const value = { atk: (c) => c.info.atk, def: (c) => c.info.def, level: (c) => c.info.head[4] }[by];
      hits = matches().sort((a, b) => (typed ? (b.plain === typed) - (a.plain === typed) || b.plain.startsWith(typed) - a.plain.startsWith(typed) || b.plain.includes(typed) - a.plain.includes(typed) || b.words.includes(typed) - a.words.includes(typed) : 0)
        || (value ? (kindOf(b) === "monster") - (kindOf(a) === "monster") || (kindOf(a) === "monster" && kindOf(b) === "monster" ? value(b) - value(a) : 0) : by === "kind" ? inOrder(a, b) : 0) || name(a, b));
      shown = 0;
      at("hits").replaceChildren();
      at("hits").scrollTop = 0;
      more();
      at("found").textContent = hits.length === 1 ? "1 card" : hits.length + " cards";
      const set = FILTERS.filter((n) => (n === "f-text" ? !at(n).checked : at(n).value !== "")).length;
      at("filters-count").textContent = set ? ` (${set})` : "";
      at("clear-filters").disabled = !set;
    }
    function badge(li) { li.querySelector(".d-n").textContent = hooks.badge(li.dataset.key); li.querySelector(".d-add").disabled = hooks.closed(li.tfCard); }
    function more() {
      const from = shown;
      shown = Math.min(hits.length, shown + PAGE);
      at("hits").append(...hits.slice(from, shown).map((c) => {
        const plus = make("button", { type: "button", className: "ghost d-add", textContent: "+", title: "Add" }), main = make("button", { type: "button", className: "d-hit" }, picture(c),
          make("span", {}, make("b", { textContent: c.name }), make("span", { className: "muted", textContent: line(c) }), make("span", { className: "muted", textContent: kindOf(c) === "monster" ? `${stat(c.info.atk)} / ${stat(c.info.def)}` : "" })));
        plus.setAttribute("aria-label", "Add " + c.name);
        const star = starOf(c), li = make("li", { draggable: true }, main, make("span", { className: "d-n" }), star, plus);
        drawStar(star);
        li.dataset.key = c.key;
        li.tfCard = c;
        if (c.own !== null || c.edited) { li.classList.add("mine"); }
        if (chosen && chosen.key === c.key) { li.classList.add("now"); }
        badge(li);
        return li;
      }));
      if (!hits.length) { at("hits").append(make("li", { className: "none muted", textContent: starred && !stars.size ? "No card has a star yet. Press ☆ beside a card." : facts || kind === "all" || kind === "mine" || kind === "extra" ? "No card fits." : "Kinds and filters need the texts of the cards, which are not here yet." })); }
    }

    // ---- lists of other programs
    /* A .ydk has passwords; other lines are "3 Name", "3x Name" or "Name x3". -> [[card, copies]], lines nobody knows */
    function readList(text) {
      const byName = new Map(pool.map((c) => [c.plain, c])), byPassword = new Map(), out = new Map(), lost = [];
      if (facts) { facts.byPassword.forEach((number, w) => byPassword.set(w, "game:" + number)); }
      mine.forEach((c) => { if (c.card && c.card.password && !c.card.replaces) { byPassword.set(Number(c.card.password), "own:" + c.id); } });
      let side = false;
      for (const raw of text.split(/\r?\n/)) {
        const l = raw.trim();
        if (!l) { continue; }
        if (/^(#|!)/.test(l)) { side = /^!side/i.test(l); continue; }
        if (side) { continue; }                             // a deck of a character has no Side Deck
        let c, n = 1;
        if (/^\d{3,10}$/.test(l)) { c = byKey.get(byPassword.get(Number(l))); } else {
          const m = /^(\d)\s*x?\s+(.+)$/i.exec(l) || (/^(.+?)\s+x\s*(\d)$/i.exec(l) || []).map((x, i, all) => (i === 1 ? all[2] : i === 2 ? all[1] : x));
          n = m[1] ? Number(m[1]) : 1;
          c = byName.get(plain(m[2] || l));
        }
        if (!c) { lost.push(l); continue; }
        out.set(c.key, [c, (out.get(c.key) || [c, 0])[1] + n]);
      }
      return [[...out.values()], lost];
    }
    async function bring(file) {
      const text = await file.text(), ydk = /^#main/m.test(text) || /^\d{5,8}\s*$/m.test(text);
      if (ydk && !facts) { tell("A .ydk names cards by password, and the passwords are not here yet. Try again.", true); return; }
      const [got, lost] = readList(text), out = new Set(lost);
      if (!got.length) { tell("No card of this file is in the game.", true); return; }
      const n = hooks.bring(got);
      tell(`${n} cards from ${file.name}.` + (lost.length ? ` ${lost.length} not in the game, left out: ${[...out].slice(0, 8).join(", ")}${out.size > 8 ? "…" : ""}` : ""), lost.length > 0);
    }

    // ---- texts and values of the cards of the game: they come after the page is there, the first time with some seconds
    async function learn(again) {
      const mineNow = turn, reading = "Reading the texts of the cards…";
      at("no-facts").hidden = true;
      if (!facts) { tell(reading); }
      const had = facts, got = (await TFDisc.facts()) || await TFFacts.load([...GAME.keys()], again);
      if (turn !== mineNow || hooks.section.hidden) { return; }
      if (got && got !== had) {
        facts = got;
        faces.clear();
        const old = hooks.state(), top = at("hits").scrollTop;
        gather();
        hooks.restore(old);
        at("build").classList.remove("names");
        hooks.draw(); find(); hooks.show();
        at("hits").scrollTop = top;
        if (chosen) { front(card(chosen.key)); }
      }
      at("no-facts").hidden = Boolean(got);
      if (at("said").textContent === reading) { tell(""); }
    }

    const pane = (name) => { at("build").dataset.pane = name; ["table", "search"].forEach((n) => at("tab-" + n).setAttribute("aria-pressed", String(n === name))); fit(); };
    function dress() {
      if (dressed) { return; }
      dressed = true;
      at("front").innerHTML = inFront(p, hooks.controls, hooks.hint);
      at("find").innerHTML = search(p, hooks.above);
      const t = TFCompile.tables, options = (n, all, list) => at(n).replaceChildren(make("option", { value: "", textContent: all }), ...list.map(([value, textContent]) => make("option", { value, textContent })));
      options("f-attribute", "Any attribute", Object.entries(t.ATTRIBUTE).map(([k, n]) => [k, word(n)]));
      options("f-race", "Any type", Object.entries(t.RACE).map(([k, n]) => [k, word(n)]).sort((a, b) => a[1].localeCompare(b[1])));
      options("f-frame", "Any monster", [["normal", "Normal"], ["effect", "Effect"], ["fusion", "Fusion"], ["ritual", "Ritual"], ["toon", "Toon"], ["spirit", "Spirit"], ["union", "Union"]]);
      options("f-subtype", "Any Spell/Trap", SUBTYPE.map((n, k) => [k, n]));

      let wait = 0;
      const soon = () => { clearTimeout(wait); wait = setTimeout(find, 90); }, chips = [...at("chips").children];
      ["search", "sort", ...FILTERS].forEach((n) => { at(n).oninput = soon; at(n).onchange = soon; });
      chips.forEach((b) => { b.onclick = () => { kind = b.value; chips.forEach((x) => x.setAttribute("aria-pressed", String(x === b))); find(); }; });
      at("starred").onclick = () => { starred = !starred; at("starred").setAttribute("aria-pressed", String(starred)); find(); };
      at("clear-filters").onclick = () => { unfilter(); find(); };
      at("hits").onscroll = () => { const l = at("hits"); if (shown < hits.length && l.scrollTop + l.clientHeight > l.scrollHeight - 600) { more(); } };
      at("search").onkeydown = (e) => {
        if (e.key === "Enter") { e.preventDefault(); clearTimeout(wait); find(); if (hits.length) { front(hits[0]); hooks.add(hits[0]); } }
        if (e.key === "ArrowDown") { const first = at("hits").querySelector(".d-hit"); if (first) { e.preventDefault(); first.focus(); } }
      };

      // cards of both lists: point or focus shows one; + , two clicks, the right button and dragging move it
      const build = at("build"), table = at("table"), cardAt = (e) => { const el = e.target.closest && e.target.closest("[data-key]"); return el && build.contains(el) ? el : null; };
      const ofHits = (el) => at("hits").contains(el), touch = () => matchMedia("(hover: none)").matches, move = (el) => { if (ofHits(el)) { hooks.add(el.tfCard); } else { hooks.take(el.dataset.key, el.tfCard); } };
      const look = (el) => { if (el && !(chosen && chosen.key === el.dataset.key)) { front(el.tfCard); } };
      build.addEventListener("pointerover", (e) => { if (e.pointerType === "mouse") { look(cardAt(e)); } });
      build.addEventListener("focusin", (e) => look(cardAt(e)));
      build.addEventListener("click", (e) => {
        const el = cardAt(e), star = e.target.closest(".d-star");
        if (star) { mark(star.tfStar); return; }
        if (!el) { return; }
        if (e.target.closest(".d-add")) { hooks.add(el.tfCard); } else if (e.detail === 0) { if (ofHits(el)) { hooks.add(el.tfCard); } else { front(el.tfCard, true); } } else { front(el.tfCard, touch() || narrow()); }
      });
      build.addEventListener("dblclick", (e) => { const el = cardAt(e); if (el && !e.target.closest(".d-add, .d-star")) { move(el); } });
      build.addEventListener("contextmenu", (e) => { const el = cardAt(e); if (el) { e.preventDefault(); if (e.pointerType === "touch") { front(el.tfCard, true); } else { move(el); } } });
      build.addEventListener("keydown", (e) => {
        const el = cardAt(e);
        if (!el || e.ctrlKey || e.metaKey || e.altKey) { return; }
        if (hooks.key && hooks.key(e, el.tfCard, !ofHits(el))) { e.preventDefault(); return; }
        if (e.key === "Delete" || e.key === "Backspace" || e.key === "-") { e.preventDefault(); hooks.take(el.dataset.key, el.tfCard); }
        if (e.key === "*") { e.preventDefault(); mark(el.tfCard); }
        if (e.key === "+") { e.preventDefault(); hooks.add(el.tfCard); }
        const list = el.parentElement, inHits = ofHits(el), all = [...(inHits ? list : table).querySelectorAll(inHits ? ".d-hit" : ".d-tile")], i = all.indexOf(e.target), columns = inHits ? 1 : getComputedStyle(list).gridTemplateColumns.split(" ").length;
        const to = { ArrowDown: i + columns, ArrowUp: i - columns, ...(inHits ? {} : { ArrowRight: i + 1, ArrowLeft: i - 1 }) }[e.key];
        if (i >= 0 && to !== undefined && all[to]) { e.preventDefault(); all[to].focus(); }
      });
      let carried = null, lit = null;
      const light = (name, el) => { build.classList.remove("over-deck", "over-out"); if (lit) { lit.classList.remove("over"); } lit = el || null; if (name) { build.classList.add(name); } if (lit) { lit.classList.add("over"); } };
      build.addEventListener("dragstart", (e) => { const el = cardAt(e); if (!el) { return; } carried = { card: el.tfCard, hit: ofHits(el) }; e.dataTransfer.effectAllowed = "copyMove"; e.dataTransfer.setData("text/plain", carried.card.name); });
      build.addEventListener("dragend", () => { carried = null; light(); });
      build.addEventListener("dragover", (e) => { if (!carried) { return; } const over = hooks.over(carried, e.target); if (over) { e.preventDefault(); } light(...(over || [])); });
      build.addEventListener("drop", (e) => { if (!carried) { return; } e.preventDefault(); e.stopPropagation(); if (hooks.over(carried, e.target)) { hooks.drop(carried, e.target); } });
      hooks.section.addEventListener("dragover", (e) => { if (e.dataTransfer && [...e.dataTransfer.types].includes("Files")) { e.preventDefault(); e.stopPropagation(); } });
      hooks.section.addEventListener("drop", (e) => { const file = e.dataTransfer && e.dataTransfer.files[0]; if (file) { e.preventDefault(); e.stopPropagation(); (hooks.file || bring)(file, bring); } });

      at("front-close").onclick = () => at("front").classList.remove("open");
      at("undo").onclick = () => travel(past, future);
      at("redo").onclick = () => travel(future, past);
      document.addEventListener("keydown", (e) => {
        if (hooks.section.hidden || !(e.ctrlKey || e.metaKey) || /^(INPUT|TEXTAREA)$/.test(document.activeElement.tagName)) { return; }
        const k = e.key.toLowerCase();
        if (k === "z" || k === "y") { e.preventDefault(); if (k === "y" || e.shiftKey) { travel(future, past); } else { travel(past, future); } }
      });
      document.addEventListener("pointerdown", (e) => { if (at("settings").open && !at("settings").contains(e.target)) { at("settings").open = false; } });
      at("file").onchange = async () => { const f = at("file").files[0]; at("file").value = ""; if (f) { await bring(f); } };
      at("again").onclick = () => learn(true);
      at("tab-table").onclick = () => pane("table"); at("tab-search").onclick = () => pane("search");
      new ResizeObserver(fit).observe(table);
    }
    const unfilter = () => FILTERS.forEach((n) => { if (n === "f-text") { at(n).checked = true; } else { at(n).value = ""; } });

    /* Begins with the author's cards; restore the cards of the table after it, then call begun. */
    function begin(own) {
      turn++;
      past = []; future = []; chosen = null; faces.clear();
      dress();
      gather(own);
      readStars();
      starred = false;
      at("starred").setAttribute("aria-pressed", "false");
    }
    function begun(first) {
      at("search").value = "";
      tell("");
      unfilter();
      at("settings").open = false;
      at("front").classList.remove("filled", "open");
      ["name", "line", "stats", "text"].forEach((n) => { at("front-" + n).textContent = ""; });
      at("front-face").replaceChildren();
      at("build").classList.toggle("names", !facts);
      document.body.classList.add("building");
      hooks.section.hidden = false;
      pane(first);
      at("chips").firstElementChild.click();
      hooks.draw();
      window.scrollTo(0, 0);
      learn();
      if (matchMedia("(hover: hover)").matches) { at("search").focus({ preventScroll: true }); }
    }
    function end() { document.body.classList.remove("building"); hooks.section.hidden = true; }
    return { begin, begun, end, card, change, tell, steps, tile, front, lay, find, inOrder, facts: () => facts, chosen: () => chosen };
  };
})();
TFCardTable.kindOf = (c) => (!c.info ? "" : c.info.head[0] === 1 ? "monster" : c.info.head[0] === 2 ? "spell" : "trap");
