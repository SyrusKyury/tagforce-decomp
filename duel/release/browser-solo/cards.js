/* The page of custom cards: patches in, kept in this browser, switched on and off, checked by the engine and tried in duels.
 * Reading and merging is duel/content/patch-js/card_patch.js (TFPatch); the engine is solo.js (createSolo); the example cards that
 * complete a deck are in sample_cards.js (TF_SAMPLE, base64), written by build_demo.py. All text of a card goes in as text, never as markup. */
"use strict";
(function () {
  const DECK = 20;                                   // LOCAL_DECK_SIZE of duel/bridge/local
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const plural = (n, word) => n + " " + word + (n === 1 ? "" : "s");
  const RACES = TFCompile.tables.RACE, ATTRIBUTES = TFCompile.tables.ATTRIBUTE;
  const KINDS = ["", "Monster", "Spell", "Trap"], SUBTYPES = ["", "Continuous", "Equip", "Field", "Quick-Play", "Ritual", "Counter"];

  let engine = null, sample = null, patches = [], merged = null, states = {}, urls = [], busy = false;

  // ---- storage: one record per patch in IndexedDB; without it the page works until it is closed
  const store = {
    db: null,
    open() {
      return new Promise((resolve) => {
        let request;
        try { request = indexedDB.open("tagforce-cards", 1); } catch (e) { resolve(); return; }
        request.onupgradeneeded = () => request.result.createObjectStore("patches", { keyPath: "name" });
        request.onsuccess = () => { store.db = request.result; resolve(); };
        request.onerror = () => resolve();
      });
    },
    run(mode, work) {
      return new Promise((resolve, reject) => {
        const t = store.db.transaction("patches", mode), request = work(t.objectStore("patches"));
        t.oncomplete = () => resolve(request.result);
        t.onerror = t.onabort = () => reject(t.error || new Error("the browser refused to store it"));
      });
    },
    all: () => store.db ? store.run("readonly", (s) => s.getAll()) : Promise.resolve([]),
    put: (p) => store.db ? store.run("readwrite", (s) => s.put({ name: p.name, order: p.order, on: p.on, files: p.files })) : Promise.resolve(),
    remove: (name) => store.db ? store.run("readwrite", (s) => s.delete(name)) : Promise.resolve(),
  };

  function say(text, bad) { $("message").textContent = text; $("message").className = bad ? "bad" : "muted"; }

  // ---- engine calls
  function withBytes(bytes, work) {
    const ptr = engine._malloc(bytes.length);
    engine.HEAPU8.set(bytes, ptr);
    try { return work(ptr); } finally { engine._free(ptr); }
  }
  function check(bytes, count) {                      // id -> { state: "deck" | "extra" | "problem", why }
    const room = 1024 + 512 * count, out = engine._malloc(room);
    try {
      const status = withBytes(bytes, (ptr) => engine._tf1_catalog_check(ptr, bytes.length, out, room)), found = {};
      const text = engine.UTF8ToString(out);
      if (status !== 0) { throw new Error(text.trim() || "the engine refused the cards"); }
      text.split("\n").filter(Boolean).forEach((line) => {
        const m = /^(deck|extra|problem) (\S+) ?(.*)$/.exec(line);
        if (m) { found[m[2]] = { state: m[1], why: m[3] }; }
      });
      return found;
    } finally { engine._free(out); }
  }
  const duel = (seed, bytes, seats, deck) => withBytes(bytes, (ptr) =>
    engine.ccall("tf1_deck_run", "string", ["number", "number", "number", "number", "string"], [seed, ptr, bytes.length, seats, deck.join("\n")]));

  // ---- patches
  async function readFile(file) {
    const bytes = new Uint8Array(await file.arrayBuffer());
    return /\.tfcards$/i.test(file.name) ? [{ path: file.name, bytes }] : TFPatch.unzip(bytes);
  }
  const readFolder = (list) => Promise.all(list.map(async (f) => ({
    path: f.webkitRelativePath.split("/").slice(1).join("/"), bytes: new Uint8Array(await f.arrayBuffer()) })));

  async function add(name, reading) {
    try {
      const opened = TFPatch.open(await reading);
      if (!opened.catalog.cards.length) {
        say(name + " was not added. " + opened.refused.map((r) => r.join(": ")).join("; "), true);
        return;
      }
      const old = patches.find((p) => p.name === name);
      const patch = { name, order: old ? old.order : 1 + Math.max(0, ...patches.map((p) => p.order)), on: true, files: opened.files, opened };
      const next = patches.filter((p) => p !== old).concat(patch).sort((a, b) => a.order - b.order);
      TFPatch.merge([sample, ...next.filter((p) => p.on).map((p) => p.opened.catalog)]);      // refuses what cannot go together
      let kept = store.db !== null;
      try { await store.put(patch); } catch (e) { kept = false; }
      patches = next;
      say(name + (old ? " replaced" : " added") + ": " + plural(opened.catalog.cards.length, "card") + "." +
        (kept ? "" : " This browser did not store it: it stays until you close the page."), !kept);
      refresh();
    } catch (e) { say(name + " was not added: " + (e.message || e), true); }
  }

  async function addFiles(list) { for (const f of list) { await add(f.name.replace(/\.(zip|tfcards)$/i, ""), readFile(f)); } }

  // ---- drawing
  function row(p) {
    const { cards } = p.opened.catalog, pictures = Object.keys(p.opened.art).length;
    const box = make("input", { type: "checkbox", checked: p.on, onchange: async () => {
      p.on = box.checked;
      try { TFPatch.merge([sample, ...patches.filter((x) => x.on).map((x) => x.opened.catalog)]); }
      catch (e) { p.on = box.checked = false; say(p.name + " cannot be switched on: " + e.message, true); return; }
      await store.put(p).catch(() => {});
      refresh();
    } });
    const remove = make("button", { type: "button", textContent: "Remove", onclick: async () => {
      await store.remove(p.name).catch(() => {});
      patches = patches.filter((x) => x !== p);
      say(p.name + " removed.");
      refresh();
    } });
    remove.setAttribute("aria-label", "Remove " + p.name);
    const li = make("li", {}, make("div", {}, make("label", {}, box, p.name),
      make("p", { className: "muted", textContent: plural(cards.length, "card") + ", " + (pictures ? plural(pictures, "picture") : "no pictures") })), remove);
    if (p.opened.refused.length) {
      li.append(make("ul", { className: "notes" }, ...p.opened.refused.map((r) => make("li", { style: "display:list-item;border:0;padding:0", textContent: r.join(": ") }))));
    }
    return li;
  }

  function kindLine(c) {
    const [kind, subtype, race, attribute, level] = c.head, word = (s) => s ? s.replace(/(^|-)[a-z]/g, (x) => x.toUpperCase()) : "";
    return kind === 1 ? `Level ${level} ${word(ATTRIBUTES[attribute])} ${word(RACES[race])}` : (SUBTYPES[subtype] + " " + KINDS[kind]).trim();
  }

  function tile(c, art) {
    const frame = make("div", { className: "art" }), state = states[c.id] || { state: "problem", why: "not checked" };
    if (art) {
      const url = URL.createObjectURL(new Blob([art.bytes], { type: art.type }));
      urls.push(url);
      frame.append(make("img", { src: url, alt: "", onerror: () => frame.replaceChildren("The picture cannot be shown") }));
    } else { frame.append("No picture"); }
    const stat = (n) => n < 0 ? "?" : n;
    return make("article", { className: "tile" }, frame, make("h3", { textContent: c.name }),
      make("p", { className: "muted", textContent: kindLine(c) }),
      ...(c.head[0] === 1 ? [make("p", { className: "numbers", textContent: `ATK ${stat(c.atk)}  DEF ${stat(c.def)}` })] : []),
      ...(c.description ? [make("p", { textContent: c.description })] : []),
      state.state === "problem" ? make("p", { className: "bad", textContent: "Cannot be played: " + state.why })
        : make("p", { className: "good", textContent: state.state === "extra" ? "Works, but extra deck monsters are not tried yet" : "Ready" }));
  }

  /* The cards of the patches that are on, as they are after merging: [card, artwork]. */
  function mine() {
    const byId = new Map();
    patches.filter((p) => p.on).forEach((p) => p.opened.catalog.cards.forEach((c) => byId.set(c.id, [c, p.opened.art[c.id]])));
    return [...byId.values()].sort((a, b) => (a[0].id < b[0].id ? -1 : 1));
  }

  function refresh() {
    urls.splice(0).forEach((u) => URL.revokeObjectURL(u));
    $("patches").replaceChildren(...patches.map(row));
    $("patches-section").hidden = !patches.length;
    $("order-note").hidden = patches.length < 2;
    const cards = mine();
    $("cards-section").hidden = $("try-section").hidden = !cards.length;
    merged = null;
    $("result").textContent = "";
    $("errors").hidden = $("last").hidden = true;
    if (cards.length) {
      const all = TFPatch.merge([sample, ...patches.filter((p) => p.on).map((p) => p.opened.catalog)]);
      try { states = check(all.bytes, all.count); merged = all.bytes; } catch (e) { states = {}; say("The engine refused the cards: " + e.message, true); }
    }
    $("cards").replaceChildren(...cards.map(([c, art]) => tile(c, art)));
    $("run").disabled = busy || !cards.some(([c]) => (states[c.id] || {}).state === "deck");
  }

  // ---- duels
  function deckOf(ids, round, fill) {                 // more than a deck of cards: each duel takes the next ones
    const start = ids.length > DECK ? round * DECK % ids.length : 0;
    const deck = ids.length > DECK ? Array.from({ length: DECK }, (_, i) => ids[(start + i) % ids.length]) : ids.slice();
    if (fill) { sample.cards.forEach((c) => { if (deck.length < DECK && states[c.id].state === "deck" && !deck.includes(c.id)) { deck.push(c.id); } }); }
    return deck;
  }

  async function run() {
    const ids = mine().map(([c]) => c.id).filter((id) => states[id].state === "deck"), bytes = merged;
    const rounds = Math.min(500, Math.max(1, Math.floor(Number($("rounds").value)) || 1)), seats = Number($("seats").value), fill = $("fill").checked;
    const errors = new Map(), locked = document.querySelectorAll("main input, main button, main select");
    let text = "", stopped = 0;
    $("rounds").value = rounds;
    busy = true;
    locked.forEach((e) => { e.disabled = true; });
    $("errors").hidden = $("last").hidden = true;
    $("result").className = "";
    try {
      for (let n = 0; n < rounds; n++) {
        if (n % 5 === 0) { $("result").textContent = `Duel ${n + 1} of ${rounds}…`; await new Promise((r) => setTimeout(r)); }
        text = duel(n + 1, bytes, seats, deckOf(ids, n, fill));
        const error = /^script_error (.*)$/m.exec(text);
        if (error) { errors.set(error[1], (errors.get(error[1]) || 0) + 1); }
        if (text.startsWith("FAILED")) { stopped++; errors.set("the duel stopped: " + text.trim(), (errors.get("the duel stopped: " + text.trim()) || 0) + 1); }
      }
      $("result").textContent = errors.size ? `${plural(rounds, "duel")} played, with these mistakes:` : `${plural(rounds, "duel")} played, no script failed.`;
      $("result").className = errors.size ? "bad" : "good";
    } catch (e) {
      $("result").textContent = "The engine stopped: " + (e.message || e) + ". Reload the page before trying again.";
      $("result").className = "bad";
    } finally {
      busy = false;
      locked.forEach((e) => { e.disabled = false; });
    }
    $("errors").replaceChildren(...[...errors].map(([why, times]) => make("li", { textContent: `${why} (${plural(times, "duel")})` })));
    $("errors").hidden = !errors.size;
    $("out").textContent = text;
    $("last").hidden = !text;
  }

  // ---- start
  $("file").onchange = async (e) => { const list = [...e.target.files]; e.target.value = ""; await addFiles(list); };
  $("folder").onchange = async (e) => {
    const list = [...e.target.files];
    e.target.value = "";
    if (list.length) { await add(list[0].webkitRelativePath.split("/")[0], readFolder(list)); }
  };
  ["dragenter", "dragover"].forEach((t) => $("drop").addEventListener(t, (e) => { e.preventDefault(); $("drop").classList.add("over"); }));
  ["dragleave", "drop"].forEach((t) => $("drop").addEventListener(t, (e) => { e.preventDefault(); $("drop").classList.remove("over"); }));
  $("drop").addEventListener("drop", (e) => {
    const list = [...e.dataTransfer.files], good = list.filter((f) => /\.(zip|tfcards)$/i.test(f.name));
    if (good.length < list.length) { say("Drop a .zip or a .tfcards file. For a folder use the button.", true); }
    addFiles(good);
  });
  $("run").onclick = run;

  (async () => {
    $("file").disabled = $("folder").disabled = true;
    engine = await createSolo();
    sample = TFPatch.decode(Uint8Array.from(atob(TF_SAMPLE), (c) => c.charCodeAt(0)));
    await store.open();
    const lost = [];
    for (const p of (await store.all()).sort((a, b) => a.order - b.order)) {
      try { patches.push({ ...p, opened: TFPatch.open(p.files) }); } catch (e) { lost.push(p.name + ": " + e.message); }
    }
    $("file").disabled = $("folder").disabled = false;
    say(lost.length ? "A stored patch cannot be read. " + lost.join("; ") : store.db ? "" : "This browser does not store data here: patches stay until you close the page.", lost.length > 0);
    refresh();
    document.body.dataset.ready = "1";
  })().catch((e) => say("The page could not start: " + (e.message || e), true));
})();
