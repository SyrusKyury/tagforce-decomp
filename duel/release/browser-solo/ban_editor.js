/* The banlist builder: which cards are forbidden, limited and semi-limited (docs/banlists.md). cards.js opens it and keeps what it makes.
 * As the pack builder: a row for each limit; the card in front and the search are card_table.js.
 *
 *   TFBanEditor.open(start, host)
 *   start: { list: a table of banlist.toml or null, isNew, title: a list of the game that it is about or "" }
 *   host: { own() -> [{ id, name, extra, card, art }] the author's cards that enter the game, lists: [{ name, card }] the lists one can begin with, save(list), remove(), close() }
 *   TFBanEditor.toToml(list) -> the text of banlist.toml */
"use strict";
const TFBanEditor = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const LIMITS = [["forbidden", "Forbidden", "No"], ["limited", "Limited", "1"], ["semi", "Semi-Limited", "2"]];
  let host, start, cards = [], cover, dirty = false, dressed = false, into = 0;           // cards: those of card_table.js with limit; cover: a number of the game or an id
  const fusion = new Set((typeof TF_GAME_LISTS === "undefined" ? "" : TF_GAME_LISTS).split(/\r?\n/).map((l) => /^fusion (\d+)$/.exec(l)).filter(Boolean).map((m) => Number(m[1])));

  function toToml(list) {
    const value = (v) => (typeof v === "string" ? JSON.stringify(v).replace(/\u007f/g, "\\u007f") : String(v)), lines = [];
    ["schema", "id", "name", "replaces", "cover"].forEach((k) => { if (list[k] !== undefined) { lines.push(k + " = " + value(list[k])); } });
    (list.card || []).forEach((row) => { lines.push("", "[[card]]", ...Object.keys(row).map((x) => x + " = " + value(row[x]))); });
    return lines.join("\n") + "\n";
  }
  const nameOf = (c) => (c.own === null ? c.number : c.own), inList = (key) => cards.find((c) => c.key === key);
  function draft() {
    const old = start.list || {}, name = $("b-name").value.trim();
    return { schema: 1, id: old.id || "custom." + TFWriter.slug(name || "banlist"), name, ...(old.replaces ? { replaces: old.replaces } : {}), ...(cover !== undefined && cards.some((c) => nameOf(c) === cover) ? { cover } : {}),
      card: cards.map((c) => ({ ...(c.own === null ? { number: c.number } : { id: c.own }), limit: c.limit })) };
  }
  function wrong(list) {
    const why = list.name ? TFPatch.banlistProblems(list)[0] : "give the banlist a name";
    return why ? why[0].toUpperCase() + why.slice(1) + "." : null;
  }

  function put(card, limit) {
    const old = inList(card.key);
    if (old && old.limit === limit) { return; }
    T.change(() => { cards = cards.filter((c) => c !== old); cards.push({ ...card, limit }); }, `${card.name}: ${LIMITS[limit][1]}.`);
  }
  const add = (card) => { const old = inList(card.key); if (old) { T.tell(`${card.name} is in the list already: ${LIMITS[old.limit][1]}.`, true); } else { put(card, into); } };
  function take(key) { const c = inList(key); if (c) { T.change(() => { cards = cards.filter((x) => x !== c); }, c.name + ": three copies again."); } }
  function aim(limit) {
    into = limit;
    document.querySelectorAll("#ban [data-into]").forEach((b) => b.setAttribute("aria-pressed", String(Number(b.dataset.into) === limit)));
    document.querySelectorAll("#b-table .p-row").forEach((e) => e.classList.toggle("aim", Number(e.dataset.limit) === limit));
  }
  const rowAt = (el) => el.closest && el.closest(".p-row");
  const buttons = (kind, words) => LIMITS.map(([k, l, s], i) => `<button type="button" data-${kind}="${i}" class="b-${k}" title="${l}" aria-label="${l}">${words ? l : s}</button>`).join("");
  const T = TFCardTable("b", {
    section: $("ban"), extra: (c) => (c.own === null ? fusion.has(c.number) : c.extra), add, take, follow: true,
    controls: `<div class="p-rarities b-limits" role="group" aria-label="Copies in a deck">${buttons("set", true)}</div><button id="b-front-less" type="button" class="ghost">Take out</button><button id="b-front-cover" type="button" class="ghost" title="The card that stands for the list">Put on the cover</button>`,
    above: `<div class="p-into"><span>Add as</span><div role="group" aria-label="Limit of the cards you add">${buttons("into", true)}</div></div>`,
    hint: "Point at a card to read it. Two clicks, the right button or + put it in the list with the limit you chose. Drag it from row to row, or press 0, 1 or 2: the copies a deck can have.",
    badge: (key) => { const c = inList(key); return c ? ["0", "1", "2"][c.limit] : ""; }, closed: (c) => Boolean(inList(c.key)),
    counted: (c) => {
      const now = inList(c.key), on = now && nameOf(c) === cover;
      document.querySelectorAll("#b-front [data-set]").forEach((b) => { b.setAttribute("aria-pressed", String(Boolean(now) && Number(b.dataset.set) === now.limit)); b.disabled = Boolean(c.gone) && !now; });
      $("b-front-less").disabled = !now;
      $("b-front-cover").hidden = !now;
      $("b-front-cover").textContent = on ? "On the cover" : "Put on the cover";
      $("b-front-cover").setAttribute("aria-pressed", String(Boolean(on)));
    },
    key: (e, card, inTable) => { const limit = inTable && /^[012]$/.test(e.key) ? Number(e.key) : -1; if (limit >= 0) { put(card, limit); } return limit >= 0; },
    over: (from, el) => { const row = rowAt(el); return row ? ["", row] : from.hit || $("b-table").contains(el) ? null : ["over-out", null]; },
    drop: (from, el) => { const row = rowAt(el); if (row) { put(from.card, Number(row.dataset.limit)); } else { take(from.card.key); } },
    state: () => cards.map((c) => [c.key, c.limit]),
    restore: (rows) => { cards = rows.map(([key, limit]) => ({ ...T.card(key), limit })); },
    draw: () => { cards.sort(T.inOrder); T.lay(LIMITS.map(([k, l], i) => [$("b-cards-" + k), cards.filter((c) => c.limit === i).map((c) => T.tile(c, `${c.name}, ${l}`))])); },
    changed: () => changed(), show: () => show(),
    bring: (list) => { const fresh = list.map(([c]) => c).filter((c) => !inList(c.key)); T.change(() => { cards.push(...fresh.map((c) => ({ ...c, limit: into }))); }); return fresh.length; },
  });

  function show() {
    const why = wrong(draft());
    LIMITS.forEach(([k], i) => { const n = cards.filter((c) => c.limit === i).length; $("b-n-" + k).textContent = n === 1 ? "1 card" : n + " cards"; });
    $("b-state").className = "badge " + (why ? "bad" : "good");
    $("b-state").textContent = why ? "Not finished" : "Ready";
    $("b-why").textContent = why || "";
    const known = cards.find((c) => nameOf(c) === cover);
    $("b-what").textContent = known ? "Cover: " + known.name : "Cover: the first card";
    $("b-cover").replaceChildren(make("option", { value: "", textContent: "The first forbidden card" }), ...cards.map((c) => make("option", { value: c.key, textContent: c.name, selected: c === known })));
    $("b-clear").disabled = !cards.length;
    T.steps();
  }
  function changed() { dirty = true; delete $("b-cancel").dataset.sure; delete $("b-delete").dataset.sure; $("b-error").textContent = ""; show(); }
  const rowsOf = (list) => (list.card || []).map((c) => ({ ...T.card(c.number !== undefined ? "game:" + c.number : "own:" + c.id), limit: c.limit }));

  function close() { dirty = false; T.end(); host.close(); }
  function dress() {
    if (dressed) { return; }
    dressed = true;
    document.querySelectorAll("#ban [data-into]").forEach((b) => { b.onclick = () => aim(Number(b.dataset.into)); });
    document.querySelectorAll("#b-front [data-set]").forEach((b) => { b.onclick = () => { if (T.chosen()) { put(T.chosen(), Number(b.dataset.set)); } }; });
    $("b-front-less").onclick = () => { if (T.chosen()) { take(T.chosen().key); } };
    $("b-front-cover").onclick = () => { const c = T.chosen(); cover = nameOf(c) === cover ? undefined : nameOf(c); changed(); T.front(c); };
    $("b-cover").onchange = () => { const c = inList($("b-cover").value); cover = c ? nameOf(c) : undefined; changed(); };
    $("b-clear").onclick = () => T.change(() => { cards = []; }, "The list is empty. Undo brings it back.");
    $("b-from").onchange = () => { const l = host.lists[Number($("b-from").value)]; $("b-from").value = ""; if (l) { T.change(() => { cards = rowsOf(l); }, `The cards of ${l.name}: change them as you like. Undo brings yours back.`); } };
    $("b-name").oninput = changed;
    $("b-cancel").onclick = () => { if (!dirty || $("b-cancel").dataset.sure) { close(); } else { $("b-error").textContent = "Your changes are not saved. Press Close again to drop them."; $("b-cancel").dataset.sure = "1"; } };
    $("b-delete").onclick = async () => {
      if (!$("b-delete").dataset.sure) { $("b-error").textContent = start.title ? "Press it again: the list of the game comes back." : "Press Delete banlist again to delete it. Its cards stay."; $("b-delete").dataset.sure = "1"; return; }
      try { await host.remove(); close(); } catch (e) { $("b-error").textContent = e.message || String(e); }
    };
    $("b-form").onsubmit = async (e) => {
      e.preventDefault();
      const list = draft(), why = wrong(list);
      if (why) { $("b-error").textContent = "Not saved. " + why; return; }
      try { await host.save(list); close(); } catch (error) { $("b-error").textContent = error.message || String(error); }
    };
    addEventListener("beforeunload", (e) => { if (dirty) { e.preventDefault(); } });
  }
  function open(what, newHost) {
    host = newHost;
    start = what;
    T.begin(host.own());
    dress();
    const list = start.list || {};
    cards = rowsOf(list);
    cover = list.cover;
    $("b-name").value = list.name || "";
    $("b-about").textContent = start.title ? `It takes the place of ${start.title} of the game.` : "In the game it is one more choice of the Forbidden/Limited list. Which one is the default is chosen in the page of the game: Cards, Banlists.";
    $("b-from").replaceChildren(make("option", { value: "", textContent: "Copy a list…" }), ...host.lists.map((l, i) => make("option", { value: i, textContent: l.name })));
    $("b-from").hidden = !host.lists.length;
    $("b-error").textContent = "";
    $("b-delete").hidden = start.isNew;
    $("b-delete").textContent = start.title ? "Back to the list of the game" : "Delete banlist";
    delete $("b-cancel").dataset.sure;
    delete $("b-delete").dataset.sure;
    aim(0);
    T.begun(cards.length ? "table" : "search");
    show();
    dirty = false;
    if (start.isNew && !start.title) { $("b-name").focus({ preventScroll: true }); }
  }
  return { open, toToml };
})();
