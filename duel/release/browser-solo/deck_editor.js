/* The deck builder: a deck that a character of the game plays on some days of the story (docs/recipes.md). cards.js opens it and keeps what it makes.
 * Three places as in the programs people know: the card in front, the deck, the search. The first and the last are card_table.js.
 *
 *   TFDeckEditor.open(start, host)
 *   start: { deck: a table of deck.toml or null, isNew }
 *   host: { people: [[id, name]] the characters of the author, own() -> [{ id, name, extra, card, art }] the author's cards that enter the game (card: decoded, art: { bytes, type }), taken: { name } others, save(deck), remove(), close() }
 *   TFDeckEditor.toToml(deck) -> the text of deck.toml;  problem(deck) -> why no character plays it, null when one does */
"use strict";
const TFDeckEditor = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const MAIN = [40, 80], EXTRA = 30, COPIES = 3;
  const MONTHS = ["May", "June", "July", "August", "September", "October", "November", "December"];
  let host, start, cards = [], dirty = false, dressed = false;        // cards: those of card_table.js with count
  let cover;                                                                              // the card on the box: a number of the game or an id, undefined: the best one
  let mine = new Map();                                                                  // the characters of the author: id -> name
  const people = new Map(), fusion = new Set();                                          // game_lists.txt

  function toToml(deck) {
    const value = (v) => (typeof v === "string" ? JSON.stringify(v).replace(/\u007f/g, "\\u007f") : Array.isArray(v) ? `[${v.join(", ")}]` : String(v)), lines = [];
    ["schema", "id", "name", "character", "character_name", "parts", "from", "to", "unlocked", "cover"].forEach((k) => { if (deck[k] !== undefined) { lines.push(k + " = " + value(deck[k])); } });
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
    const old = start.deck || {}, name = $("d-name").value.trim(), who = Number($("d-character").value) || $("d-character").value || 0, called = mine.get(who) || people.get(who) || old.character_name;
    return { schema: 1, id: old.id || "custom." + TFWriter.slug(name || "deck"), name, character: who, ...(called ? { character_name: called } : {}),
      parts: [1, 2, 3].filter((p) => $("d-part-" + p).checked), from: date("from"), to: date("to"), unlocked: $("d-unlocked").checked, ...(cover !== undefined && cards.some((c) => nameOf(c) === cover) ? { cover } : {}),
      card: cards.map((c) => ({ ...(c.own === null ? { number: c.number } : { id: c.own }), count: c.count })) };
  }
  /* What no deck can be saved with. */
  function wrong(deck) {
    if (!deck.name) { return "Give the deck a name."; }
    if (!deck.character) { return "Choose a character."; }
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

  const nameOf = (c) => (c.own === null ? c.number : c.own);
  function drawCover() {
    const c = T.chosen(), on = c && nameOf(c) === cover, b = $("d-front-cover");
    b.hidden = !c || !inDeck(c.key);
    b.textContent = on ? "On the box" : "Put on the box";
    b.setAttribute("aria-pressed", String(Boolean(on)));
    const known = cards.some((x) => nameOf(x) === cover);
    $("d-cover").replaceChildren(make("option", { value: "", textContent: "The monster with the most ATK" }), ...cards.map((x) => make("option", { value: x.key, textContent: x.name, selected: known && nameOf(x) === cover })));
  }
  const kindOf = TFCardTable.kindOf, inDeck = (key) => cards.find((c) => c.key === key), copies = (key) => { const c = inDeck(key); return c ? c.count : 0; };
  function full(c) {
    if (copies(c.key) >= COPIES) { return `${c.name}: ${COPIES} copies are the most a deck can have.`; }
    if (extra(c) ? total(true) >= EXTRA : total(false) >= MAIN[1]) { return extra(c) ? `The Extra Deck is full: ${EXTRA} cards.` : `The Main Deck is full: ${MAIN[1]} cards.`; }
    return "";
  }
  function add(card) {
    const why = full(card);
    if (why) { T.tell(why, true); return; }
    T.change(() => { const c = inDeck(card.key); if (c) { c.count++; } else { cards.push({ ...card, count: 1 }); } }, card.name + " added.");
  }
  function take(key) { const c = inDeck(key); if (c) { T.change(() => { c.count--; cards = cards.filter((x) => x.count > 0); }, c.name + " taken out."); } }

  // ---- the deck
  /* Tiles as large as they can be with everything in view: more columns when the deck grows. */
  function fit(phone) {
    const main = $("d-main"), more = $("d-extra"), n = main.children.length, m = more.children.length, room = $("d-table"), width = main.clientWidth;
    if (!width) { return; }
    const gap = 4, height = room.clientHeight - 124;
    let columns = phone ? 5 : 10;
    const tall = (k) => ((width - (k - 1) * gap) / k) * 154 / 108 + gap;
    while (!phone && columns < 20 && (Math.ceil(Math.max(n, MAIN[0]) / columns) + Math.max(1, Math.ceil(m / columns))) * tall(columns) > height) { columns++; }
    room.style.setProperty("--columns", columns);
  }
  const tiles = (which) => cards.filter((c) => Boolean(extra(c)) === which).flatMap((c) => Array.from({ length: c.count }, (_, k) => T.tile(c, `${c.name}, copy ${k + 1} of ${c.count}`)));
  const T = TFCardTable("d", {
    section: $("deck"), extra, add, take, fit,
    controls: '<div class="d-count"><button id="d-front-less" type="button" aria-label="Take one out">−</button><span id="d-front-count"></span><button id="d-front-more" type="button" aria-label="Add one">+</button><button id="d-front-cover" type="button" class="ghost" title="The card that is seen on the box of the deck" hidden>Put on the box</button></div>',
    hint: "Point at a card to read it. Two clicks, the right button or dragging put it in the deck or take it out.",
    badge: (key) => { const n = copies(key); return n ? "×" + n : ""; },
    closed: (c) => copies(c.key) >= COPIES,
    counted: (c) => { const n = copies(c.key); $("d-front-count").textContent = `${n} of ${COPIES}`; $("d-front-less").disabled = !n; $("d-front-more").disabled = Boolean(full(c)) || Boolean(c.gone); drawCover(); },
    over: (from, el) => { const deck = $("d-table").contains(el); return deck !== from.hit ? null : [deck ? "over-deck" : "over-out", null]; },
    drop: (from) => { if (from.hit) { add(from.card); } else { take(from.card.key); } },
    state: () => cards.map((c) => [c.key, c.count]),
    restore: (rows) => { cards = rows.map(([key, count]) => ({ ...T.card(key), count })); },
    draw: () => { cards.sort(T.inOrder); T.lay([[$("d-main"), tiles(false)], [$("d-extra"), tiles(true)]]); $("d-empty").hidden = cards.length > 0; },
    changed: () => changed(), show: () => show(),
    bring: (list) => { T.change(() => { cards = list.map(([c, n]) => ({ ...c, count: Math.min(COPIES, n) })); }); return cards.reduce((n, c) => n + c.count, 0); },
  });

  function save(name, text) {
    const url = URL.createObjectURL(new Blob([text], { type: "text/plain" }));
    make("a", { href: url, download: name }).click();
    setTimeout(() => URL.revokeObjectURL(url), 10000);
  }
  function send() {
    const without = [], part = (which) => cards.filter((c) => Boolean(extra(c)) === which).flatMap((c) => { const p = Number(c.info && c.info.password); if (!p) { without.push(c.name); return []; } return Array(c.count).fill(String(p)); });
    const name = TFWriter.slug($("d-name").value.trim() || "deck");
    if (!T.facts()) { save(name + ".txt", cards.map((c) => `${c.count} ${c.name}`).join("\n") + "\n"); T.tell("Saved as a list of names: the passwords are not here yet."); return; }
    save(name + ".ydk", ["#created by Tag Force card editor", "#main", ...part(false), "#extra", ...part(true), "!side", ""].join("\n"));
    T.tell(without.length ? "Saved without the cards that have no password: " + without.join(", ") : "Saved as " + name + ".ydk.", without.length > 0);
  }
  function hand() {
    const all = cards.filter((c) => !extra(c)).flatMap((c) => Array(c.count).fill(c));
    for (let i = all.length - 1; i > 0; i--) { const k = Math.floor(Math.random() * (i + 1)); [all[i], all[k]] = [all[k], all[i]]; }
    $("d-hand-cards").replaceChildren(...all.slice(0, 5).map((c) => Object.assign(T.tile(c, c.name), { onclick: () => T.front(c) })));
    if (!$("d-hand").open) { $("d-hand").showModal(); }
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
    $("d-kinds").textContent = T.facts() && total(false) ? `${of("monster")} monsters · ${of("spell")} Spells · ${of("trap")} Traps` : "";
    const levels = cards.filter((c) => kindOf(c) === "monster" && !extra(c));
    $("d-curve").textContent = levels.length ? `Level 1–4: ${levels.filter((c) => c.info.head[4] < 5).reduce((n, c) => n + c.count, 0)} · 5–6: ${levels.filter((c) => c.info.head[4] > 4 && c.info.head[4] < 7).reduce((n, c) => n + c.count, 0)} · 7+: ${levels.filter((c) => c.info.head[4] > 6).reduce((n, c) => n + c.count, 0)}` : "";
    const late = { 2: "08-01", 3: "08-03" }, never = deck.parts.filter((p) => late[p] && deck.to < late[p]);
    $("d-days").textContent = never.length ? `Part ${never.join(" and ")} begin${never.length === 1 ? "s" : ""} later: it will not be played there.` : "Part 1 begins on 1 May, part 2 on 1 August, part 3 on 3 August.";
    const day = (s) => `${Number(s.slice(3))} ${MONTHS[Number(s.slice(0, 2)) - 5]}`;
    $("d-settings").classList.toggle("todo", !deck.character);
    $("d-who").textContent = deck.character ? `${deck.character_name || "Character " + deck.character} · ${deck.parts.length ? `part ${deck.parts.join(", ")} · ${day(deck.from)} to ${day(deck.to)}` : "only in events"}` : "Choose who plays it";
    T.steps();
    drawCover();
    $("d-clear").disabled = $("d-send").disabled = !cards.length;
    $("d-draw").disabled = total(false) < 5;
    return why;
  }
  function changed() { dirty = true; delete $("d-cancel").dataset.sure; delete $("d-delete").dataset.sure; $("d-error").textContent = ""; show(); }

  function drawPeople(who) {
    const old = start.deck, all = [...people].sort((a, b) => a[1].localeCompare(b[1]) || a[0] - b[0]), same = (name) => all.filter(([, n]) => n === name).length > 1;
    if (old && old.character && !people.has(old.character) && !mine.has(old.character)) { all.unshift([old.character, old.character_name || "Character " + old.character]); }
    $("d-character").replaceChildren(make("option", { value: "", textContent: "Choose…" }), ...[...mine].map(([id, name]) => make("option", { value: id, textContent: name + ", yours" })), ...all.map(([id, name]) => make("option", { value: id, textContent: same(name) ? `${name} (${id})` : name })));
    $("d-character").value = String(who || "");
  }

  /* The decks he has in the game, from the disc of the author (disc.js): one of them can be the beginning of this one. */
  let asked = 0;
  async function drawReal() {
    const who = Number($("d-character").value), ask = ++asked, real = who ? await TFDisc.decks(who).catch(() => []) : [], day = (s) => `${Number(s.slice(3))} ${MONTHS[Number(s.slice(0, 2)) - 5]}`;
    if (ask !== asked) { return; }
    $("d-real").hidden = !real.length;
    $("d-real-list").replaceChildren(...real.map((d) => {
      const when = `Part ${d.parts.join(" and ")}, ${d.from ? d.from === d.to ? day(d.from) : `${day(d.from)} to ${day(d.to)}` : "the other days"}`;
      const use = make("button", { type: "button", className: "ghost", textContent: "Use its cards", ariaLabel: `Use the cards of ${d.name}, ${when}`, onclick: () => {
        T.change(() => { cards = d.card.map((c) => ({ ...T.card("game:" + c.number), count: c.count })); }, d.name + ": change it as you like. Undo brings your cards back.");
        if (!$("d-name").value.trim()) { $("d-name").value = d.name.slice(0, 31); }
        [1, 2, 3].forEach((p) => { $("d-part-" + p).checked = d.parts.includes(p); });
        for (const [which, value] of [["from", d.from || "05-01"], ["to", d.to || "12-31"]]) { setDay(which, value); }
        changed();
      } });
      return make("li", {}, make("span", {}, d.name, make("span", { className: "muted", textContent: when })), use);
    }));
  }
  function setDay(which, value) {
    $(`d-${which}-month`).value = value.slice(0, 2);
    $(`d-${which}-month`).onchange();
    $(`d-${which}-day`).value = String(Number(value.slice(3)));
  }

  function close() { dirty = false; if ($("d-hand").open) { $("d-hand").close(); } T.end(); host.close(); }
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
    $("d-character").addEventListener("change", drawReal);
    $("d-front-more").onclick = () => { if (T.chosen()) { add(T.chosen()); } };
    $("d-front-less").onclick = () => { if (T.chosen()) { take(T.chosen().key); } };
    $("d-front-cover").onclick = () => { const c = T.chosen(); cover = nameOf(c) === cover ? undefined : nameOf(c); changed(); };
    $("d-cover").onchange = () => { const c = inDeck($("d-cover").value); cover = c ? nameOf(c) : undefined; changed(); };
    $("d-clear").onclick = () => T.change(() => { cards = []; }, "The deck is empty. Undo brings it back.");
    $("d-send").onclick = send;
    $("d-draw").onclick = $("d-hand-again").onclick = hand;
    $("d-hand-close").onclick = () => $("d-hand").close();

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
  function open(what, newHost) {
    host = newHost;
    start = what;
    mine = new Map(host.people || []);
    const deck = start.deck || {};
    T.begin(host.own());
    dress();
    cards = (deck.card || []).map((c) => ({ ...T.card(c.number !== undefined ? "game:" + c.number : "own:" + c.id), count: c.count }));
    cover = deck.cover;
    $("d-name").value = deck.name || "";
    [1, 2, 3].forEach((p) => { $("d-part-" + p).checked = (deck.parts || [1, 2, 3]).includes(p); });
    for (const [which, value] of [["from", deck.from || "05-01"], ["to", deck.to || "12-31"]]) { setDay(which, value); }
    $("d-unlocked").checked = deck.unlocked === true;
    $("d-error").textContent = "";
    $("d-delete").hidden = start.isNew;
    delete $("d-cancel").dataset.sure;
    delete $("d-delete").dataset.sure;
    drawPeople(deck.character);
    drawReal();
    T.begun(cards.length ? "table" : "search");
    show();
    dirty = Boolean(start.dirty);
  }
  return { open, toToml, problem };
})();
