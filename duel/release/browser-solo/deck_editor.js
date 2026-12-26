/* The form of a deck that a character of the game plays on some days of the story (docs/recipes.md). cards.js opens it and keeps what it makes.
 *
 *   TFDeckEditor.open(start, host)
 *   start: { deck: a table of deck.toml or null, isNew }
 *   host: { own() -> [{ id, name, extra }] the author's cards that enter the game, taken: { name } others, save(deck), remove(), close() }
 *   TFDeckEditor.toToml(deck) -> the text of deck.toml;  problem(deck) -> why no character plays it, null when one does */
"use strict";
const TFDeckEditor = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const GAME = new Map(typeof TF_GAME_CARDS === "undefined" ? [] : TF_GAME_CARDS);
  const HIGHEST = 6957, SHOWN = 40, KEPT = "tagforce-lists";
  let host, start, cards = [], dirty = false, found = new Map(), dressed = false;        // cards: [{ key, name, own: id or null, number, count }]
  let people = new Map(), fusion = new Set();                                            // from the list of the disc (Cards menu of the game)

  function toToml(deck) {
    const value = (v) => (typeof v === "string" ? JSON.stringify(v).replace(/\u007f/g, "\\u007f") : Array.isArray(v) ? `[${v.join(", ")}]` : String(v)), lines = [];
    ["schema", "id", "name", "character", "character_name", "parts", "from", "to", "unlocked"].forEach((k) => { if (deck[k] !== undefined) { lines.push(k + " = " + value(deck[k])); } });
    (deck.card || []).forEach((row) => { lines.push("", "[[card]]", ...Object.keys(row).map((x) => x + " = " + value(row[x]))); });
    return lines.join("\n") + "\n";
  }
  /* "character 5 Name" and "fusion 4100", one in a line. */
  function readLists(text) {
    const names = new Map(), extra = new Set();
    for (const line of text.replace(/^\ufeff/, "").split(/\r?\n/)) {
      const who = /^character (\d+) (.+)$/.exec(line), card = /^fusion (\d+)$/.exec(line);
      if (who && Number(who[1]) >= 2 && Number(who[1]) <= 151) { names.set(Number(who[1]), who[2].trim().slice(0, 64)); }
      if (card) { extra.add(Number(card[1])); }
    }
    if (names.size) { people = names; fusion = extra; }
    return names.size;
  }
  function lists() {
    if (people.size) { return; }
    let kept = "";
    try { kept = localStorage.getItem(KEPT) || ""; } catch (e) { /* not in a private window */ }
    if (!readLists(typeof TF_GAME_LISTS === "undefined" ? "" : TF_GAME_LISTS)) { readLists(kept); }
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
    return main < 40 ? `The Main Deck has ${main} cards: it needs 40 to 80.` : main > 80 ? `The Main Deck has ${main} cards: 80 at most.` : more > 15 ? `The Extra Deck has ${more} cards: 15 at most.` : null;
  }
  /* For the list of the page: isExtra(row) says what belongs to the Extra Deck, there(id) which cards of the author are there. */
  function problem(deck, isExtra, there) {
    lists();
    const gone = (deck.card || []).filter((c) => c.id !== undefined && !there(c.id)), rows = (deck.card || []).filter((c) => !gone.includes(c));
    const sum = (which) => rows.filter((c) => (c.number !== undefined ? fusion.has(c.number) : isExtra(c.id)) === which).reduce((n, c) => n + c.count, 0), why = wrong(deck) || short(sum(false), sum(true));
    return why && gone.length ? `${why} ${gone.length} of its cards ${gone.length === 1 ? "is" : "are"} not in a patch that is on.` : why;
  }

  function show() {
    const now = draft(), why = wrong(now) || short(total(false), total(true));
    $("d-state").className = "badge " + (why ? "bad" : "good");
    $("d-state").textContent = why ? "Not played" : "Ready";
    $("d-why").textContent = why || "";
    $("d-count").textContent = `Main Deck ${total(false)} of 40 to 80 · Extra Deck ${total(true)} of 15 at most` + (fusion.size || !cards.some((c) => c.own === null) ? "" : ". Fusion Monsters of the game are counted in the Main Deck here: load the lists of your disc");
    const late = { 2: "08-01", 3: "08-03" }, never = now.parts.filter((p) => late[p] && now.to < late[p]);
    $("d-days").textContent = never.length ? `Part ${never.join(" and ")} begin${never.length === 1 ? "s" : ""} later: it will not be played there.` : "Part 1 begins on 1 May, part 2 on 1 August, part 3 on 3 August.";
    return why;
  }
  function changed() { dirty = true; delete $("d-cancel").dataset.sure; delete $("d-delete").dataset.sure; $("d-error").textContent = ""; show(); }

  function drawCards() {
    cards.sort((a, b) => Boolean(extra(a)) - Boolean(extra(b)) || a.name.localeCompare(b.name));
    $("d-cards").replaceChildren(...cards.map((c) => {
      const count = make("select", { onchange: () => { c.count = Number(count.value); changed(); } }, ...[1, 2, 3].map((n) => make("option", { value: n, selected: n === c.count, textContent: n === 1 ? "1 copy" : n + " copies" })));
      count.setAttribute("aria-label", "Copies of " + c.name);
      const drop = make("button", { type: "button", className: "ghost drop", textContent: "×", onclick: () => { cards = cards.filter((x) => x !== c); drawCards(); changed(); } });
      drop.setAttribute("aria-label", "Take out " + c.name);
      const li = make("li", {}, make("span", {}, c.name, make("span", { className: "muted", textContent: (c.own === null ? "Card of the game, " + c.number : c.gone ? "Yours, but not in a patch that is on" : "Yours") + (extra(c) ? ", Extra Deck" : "") })), count, drop);
      li.dataset.key = c.key;
      return li;
    }));
  }
  function drawPeople(chosen) {
    const old = start.deck, all = [...people].sort((a, b) => a[1].localeCompare(b[1]) || a[0] - b[0]), same = (name) => all.filter(([, n]) => n === name).length > 1;
    if (old && old.character && !people.has(old.character)) { all.unshift([old.character, old.character_name || "Character " + old.character]); }
    $("d-character").replaceChildren(make("option", { value: "", textContent: all.length ? "Choose…" : "Load the lists of your disc first" }), ...all.map(([id, name]) => make("option", { value: id, textContent: same(name) ? `${name} (${id})` : name })));
    $("d-character").value = String(chosen || "");
    $("d-lists-box").hidden = people.size > 0;
  }

  const ofGame = (number, count = 3) => ({ key: "game:" + number, name: GAME.get(number) || "Card " + number, own: null, number, count });
  const ofMine = (c, count = 3) => ({ key: "own:" + c.id, name: c.name, own: c.id, extra: Boolean(c.extra), count });
  function find(typed) {
    const words = typed.trim().toLowerCase(), has = new Set(cards.map((c) => c.key)), fits = (name) => name.toLowerCase().includes(words), first = (a, b) => b[0].toLowerCase().startsWith(words) - a[0].toLowerCase().startsWith(words);
    const mine = host.own().filter((c) => !has.has("own:" + c.id) && fits(c.name)).map((c) => [c.name, "yours", ofMine(c)]);
    const game = words.length < 2 ? [] : [...GAME].filter(([n, name]) => !has.has("game:" + n) && (fits(name) || String(n) === words)).map(([n, name]) => [name, "the game's, " + n, ofGame(n)]);
    if (/^\d{4}$/.test(words) && Number(words) >= 4007 && Number(words) <= HIGHEST && !GAME.has(Number(words)) && !has.has("game:" + Number(words))) { game.push(["Card " + words, "the game's", ofGame(Number(words))]); }
    found = new Map();
    return [...mine.sort(first), ...game.sort(first)].slice(0, SHOWN).map(([name, where, card]) => {
      const label = found.has(name) ? `${name} (${where})` : name;
      found.set(label, card);
      return [label, where];
    });
  }

  function close() { dirty = false; $("deck").hidden = true; host.close(); }
  function dress() {
    if (dressed) { return; }
    dressed = true;
    const MONTHS = ["May", "June", "July", "August", "September", "October", "November", "December"];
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
    const search = $("d-search");
    search.closest(".combo").append(TFEditor.suggest(search, false, () => {
      const card = found.get(search.value);
      if (card) { search.value = ""; cards.push({ ...card }); drawCards(); changed(); }
    }, { label: "Cards", find }));
    ["d-name", "d-character", "d-part-1", "d-part-2", "d-part-3", "d-unlocked"].forEach((id) => { $(id).oninput = $(id).onchange = changed; });
    $("d-lists").onchange = async (e) => {
      const f = e.target.files[0], chosen = $("d-character").value;
      e.target.value = "";
      if (!f) { return; }
      const text = await f.text();
      if (!readLists(text)) { $("d-lists-note").textContent = "No character is in this file. It is the one saved with “Save the lists for the decks of characters” in the Cards menu of the game."; return; }
      try { localStorage.setItem(KEPT, text); } catch (error) { /* only for now */ }
      drawPeople(chosen);
      drawCards();
      show();
    };
    $("d-cancel").onclick = () => { if (!dirty || $("d-cancel").dataset.sure) { close(); } else { $("d-error").textContent = "Your changes are not saved. Press Cancel again to drop them."; $("d-cancel").dataset.sure = "1"; } };
    $("d-delete").onclick = async () => {
      if (!$("d-delete").dataset.sure) { $("d-error").textContent = "Press Delete deck again to delete it. Its cards stay."; $("d-delete").dataset.sure = "1"; return; }
      try { await host.remove(); close(); } catch (e) { $("d-error").textContent = e.message || String(e); }
    };
    $("d-form").onsubmit = async (e) => {
      e.preventDefault();
      const now = draft(), why = wrong(now);
      if (why) { $("d-error").textContent = "Not saved. " + why; return; }     // one with too few cards can be saved and finished later
      try { await host.save(now); close(); } catch (error) { $("d-error").textContent = error.message || String(error); }
    };
    addEventListener("beforeunload", (e) => { if (dirty) { e.preventDefault(); } });
  }
  function open(what, newHost) {
    host = newHost;
    start = what;
    lists();
    dress();
    const deck = start.deck || {}, mine = new Map(host.own().map((c) => [c.id, c]));
    cards = (deck.card || []).map((c) => (c.number !== undefined ? ofGame(c.number, c.count) : mine.has(c.id) ? ofMine(mine.get(c.id), c.count) : { ...ofMine({ id: c.id, name: c.id }, c.count), gone: true }));
    $("h-deck").textContent = start.isNew ? "New deck of a character" : "Edit deck of a character";
    $("d-name").value = deck.name || "";
    [1, 2, 3].forEach((p) => { $("d-part-" + p).checked = (deck.parts || [1, 2, 3]).includes(p); });
    for (const [which, value] of [["from", deck.from || "05-01"], ["to", deck.to || "12-31"]]) {
      $(`d-${which}-month`).value = value.slice(0, 2);
      $(`d-${which}-month`).onchange();
      $(`d-${which}-day`).value = String(Number(value.slice(3)));
    }
    $("d-unlocked").checked = deck.unlocked === true;
    $("d-search").value = $("d-error").textContent = $("d-lists-note").textContent = "";
    $("d-delete").hidden = start.isNew;
    delete $("d-cancel").dataset.sure;
    delete $("d-delete").dataset.sure;
    drawPeople(deck.character);
    $("deck").hidden = false;
    drawCards();
    show();
    dirty = false;
    window.scrollTo(0, 0);
    $("d-name").focus({ preventScroll: true });
  }
  return { open, toToml, problem };
})();
