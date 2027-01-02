/* The page of custom cards: cards made in the editor (editor.js) or imported as patches, kept in this browser, switched on and off,
 * checked by the engine, tried in duels and packed as a .zip to share. What the author sees of them is drawn by creator.js, from TFCards.get(). A card made here is saved in a patch like any other.
 * Reading and merging is duel/content/patch-js/card_patch.js (TFPatch); the engine is solo.js (createSolo); the example cards that
 * complete a deck are in sample_cards.js (TF_SAMPLE, base64), written by build_demo.py. All text of a card goes in as text, never as markup. */
"use strict";
(function () {
  /* The patch of what is made here. Its name is that of the .zip, and the author can change it. */
  const NAMED = "tf.card-patch";
  let MINE = "My cards";
  try { MINE = localStorage.getItem(NAMED) || MINE; } catch (e) { /* the usual one */ }
  const DECK = 20;                                   // LOCAL_DECK_SIZE of duel/bridge/local
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const plural = (n, word) => n + " " + word + (n === 1 ? "" : "s");
  const RACES = TFCompile.tables.RACE, ATTRIBUTES = TFCompile.tables.ATTRIBUTE;
  const KINDS = ["", "Monster", "Spell", "Trap"], SUBTYPES = ["", "Continuous", "Equip", "Field", "Quick-Play", "Ritual", "Counter"];

  const RANK = ["common", "rare", "super-rare", "ultra-rare", "ultimate-rare", "secret-rare", "ghost-rare"];
  let engine = null, sample = null, patches = [], merged = null, states = {}, busy = false;
  let now = { ready: false, cards: [], decks: [], packs: [], banlists: [], people: [], events: [], styles: [], patches: [] };        // what creator.js draws: a new object after every change
  const drawn = new Set();

  // ---- storage: one record per patch in IndexedDB; without it the page works until it is closed
  const store = {
    db: null,
    open() {
      return new Promise((resolve) => {
        let request;
        try { request = indexedDB.open("tagforce-cards", 2); } catch (e) { resolve(); return; }
        request.onupgradeneeded = (e) => {
          if (e.oldVersion < 1) { request.result.createObjectStore("patches", { keyPath: "name" }); }
        };
        request.onblocked = () => say("Close the other tabs of this page: they hold your cards in an older version.", true);
        request.onsuccess = () => { store.db = request.result; store.db.onversionchange = () => store.db.close(); resolve(); };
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
      if (!opened.catalog.cards.length && !opened.packs.length && !opened.decks.length && !opened.banlists.length && !opened.characters.length && !opened.events.length) {
        say(name + " was not added. " + opened.refused.map((r) => r.join(": ")).join("; "), true);
        return;
      }
      const old = patches.find((p) => p.name === name), kept = await storeFiles(name, opened);
      say(name + (old ? " replaced" : " added") + ": " + contents(opened) + "." +
        (kept ? "" : " This browser did not store it: it stays until you close the page."), !kept);
      refresh();
    } catch (e) { say(name + " was not added: " + (e.message || e), true); }
  }

  const contents = (opened) => [...(opened.catalog.cards.length || !(opened.packs.length + opened.decks.length + opened.banlists.length + opened.characters.length + opened.events.length + (opened.styles || []).length) ? [plural(opened.catalog.cards.length, "card")] : []), ...(opened.packs.length ? [plural(opened.packs.length, "booster pack")] : []), ...(opened.decks.length ? [plural(opened.decks.length, "deck") + (opened.decks.length === 1 ? " of a character" : " of characters")] : []), ...(opened.banlists.length ? [plural(opened.banlists.length, "banlist")] : []), ...(opened.characters.length ? [plural(opened.characters.length, "character")] : []), ...(opened.events.length ? [plural(opened.events.length, "event")] : []), ...((opened.styles || []).length ? [plural(opened.styles.length, "style")] : [])].join(", ");

  /* Puts what TFPatch.open returned in the place of the patch with this name, or in a new one, after checking that everything still goes together. */
  async function storeFiles(name, opened) {
    const old = patches.find((p) => p.name === name);
    const patch = { name, order: old ? old.order : 1 + Math.max(0, ...patches.map((p) => p.order)), on: true, files: opened.files, opened };
    const list = patches.filter((p) => p !== old).concat(patch).sort((a, b) => a.order - b.order);
    TFPatch.merge([sample, ...list.filter((p) => p.on).map((p) => p.opened.catalog)]);
    let kept = store.db !== null;
    try { await store.put(patch); } catch (e) { kept = false; }
    patches = list;
    return kept;
  }

  async function dropPatch(name) { await store.remove(name).catch(() => {}); patches = patches.filter((p) => p.name !== name); }

  // ---- the editor
  const parse = (f) => TFCompile.parseToml(new TextDecoder().decode(f.bytes));
  const under = (folder, f) => folder === "" || f.path.startsWith(folder + "/");
  /* The folder of the card with this id in the files of a patch; null when there is none, as in a compiled patch. */
  function folderOf(files, id) {
    const f = files.find((x) => { if (!/(^|\/)card\.toml$/.test(x.path)) { return false; } try { return parse(x).id === id; } catch (e) { return false; } });
    return f ? f.path.split("/").slice(0, -1).join("/") : null;
  }

  /* The monsters of the patches that are on, without the one being edited: what a material can name. */
  function monsters(not) {
    const byId = new Map();
    patches.filter((p) => p.on).forEach((p) => p.opened.catalog.cards.forEach((c) => { if (c.head[0] === 1 && c.id !== not) { byId.set(c.id, c.name); } }));
    return [...byId].sort((a, b) => a[1].localeCompare(b[1]));
  }

  /* All cards of the author, but not the one that is open, and no Tokens. */
  const ofMine = (not) => [...new Map(patches.filter((p) => p.on).flatMap((p) => p.opened.catalog.cards.filter((c) => !c.token && c.id !== not).map((c) => [c.id, c.name])))].sort((a, b) => a[1].localeCompare(b[1]));
  const tokens = (not) => [...new Map(patches.filter((p) => p.on).flatMap((p) => p.opened.catalog.cards.filter((c) => c.token && c.id !== not).map((c) => [c.id, c.name])))];

  /* What the cards belong to, in any patch that is on. */
  function archetypes() {
    return [...new Set(patches.filter((p) => p.on).flatMap((p) => p.opened.catalog.cards.flatMap((c) => c.archetypes)))];
  }
  /* What their effects and materials ask for, whether a card belongs to it or not. */
  function asked() {
    const decoder = new TextDecoder(), scripts = patches.filter((p) => p.on).flatMap((p) => p.opened.catalog.cards.flatMap((c) => c.scripts));
    return scripts.flatMap(([, bytes]) => TFWriter.archetypesOf(TFWriter.parse(decoder.decode(bytes))));
  }

  /* A patch that is one card, or one booster pack, without a folder: gives it one, so that others can join it. */
  function ownFolder(files) {
    const f = files.find((x) => x.path === "card.toml" || x.path === "pack.toml" || x.path === "deck.toml" || x.path === "banlist.toml" || x.path === "character.toml" || x.path === "event.toml" || x.path === "style.toml");
    return TFWriter.slug((f && parse(f).name) || "card");
  }
  const inFolder = (files) => (files.some((f) => f.path === "card.toml" || f.path === "pack.toml" || f.path === "deck.toml" || f.path === "banlist.toml" || f.path === "event.toml" || f.path === "style.toml") ? files.map((f) => ({ path: ownFolder(files) + "/" + f.path, bytes: f.bytes })) : files);

  // ---- booster packs
  const sentence = (s) => s[0].toUpperCase() + s.slice(1) + ".";
  /* The packs of the patches that are on: [pack, patch]. As for cards, the patch that is lower in the list wins. */
  const myPacks = () => [...new Map(patches.filter((p) => p.on).flatMap((p) => p.opened.packs.map((x) => [x.id, [x, p]]))).values()];
  /* The cards that can be in a pack: they enter the game and have a card.toml, where the pack is written. */
  function forPacks() {
    const all = mine(), names = new Set(all.filter(([c]) => c.head[0] === 1).map(([c]) => c.id));
    return all.filter(([c, , p]) => !c.token && !GC.refusal(c, names) && folderOf(p.files, c.id) !== null).map(([c]) => c);
  }
  /* What the page of the game will say of these packs with these cards. */
  const inShop = (packs, cards) => GC.shopPacks(packs, cards.map((card, slot) => ({ slot, card })));

  /* seed: a pack of the game as a table of pack.toml (TFPackEditor.ofGame), to be changed for the first time. */
  function editPack(pack, patch, seed) {
    const id = pack ? pack.id : null, others = myPacks().map(([x]) => x).filter((x) => x.id !== id), taken = new Set(patches.flatMap((p) => p.opened.packs.map((x) => x.id)));
    const rowsWith = (c, now) => [...(c.distribution || []).filter((d) => d.pack !== now.pack.id), ...(now.own[c.id] || []).map((rarity) => ({ pack: now.pack.id, rarity }))];
    /* Writes the pack into its patch and its name into the cards, or takes both out (now.own is empty then). */
    async function write(now, gone) {
      const changed = new Map(), name = patch ? patch.name : MINE, filesOf = (n) => changed.get(n) || inFolder((patches.find((p) => p.name === n) || { files: [] }).files);
      let files = filesOf(name);
      const at = files.findIndex((f) => { if (!/(^|\/)pack\.toml$/.test(f.path)) { return false; } try { return parse(f).id === now.pack.id; } catch (e) { return false; } });
      if (gone) {
        const beside = at >= 0 ? files[at].path.slice(0, -"pack.toml".length) : null;
        files = files.filter((f, i) => i !== at && !(at >= 0 && f.path.startsWith(beside) && /^picture\.(png|jpg)$/.test(f.path.slice(beside.length))));
      }
      else {
        const base = "packs/" + TFWriter.slug(now.pack.name);
        let folder = base;
        for (let n = 2; files.some((f) => under(folder, f)); n++) { folder = base + "-" + n; }
        const file = { path: at >= 0 ? files[at].path : folder + "/pack.toml", bytes: new TextEncoder().encode(TFPackEditor.toToml(now.pack)) };
        files = at >= 0 ? files.map((f, i) => (i === at ? file : f)) : [...files, file];
        const beside = file.path.slice(0, -"pack.toml".length);
        files = files.filter((f) => !/^picture\.(png|jpg)$/.test(f.path.startsWith(beside) ? f.path.slice(beside.length) : ""));
        if (now.picture) { files = [...files, { path: beside + "picture.png", bytes: now.picture }]; }
      }
      changed.set(name, files);
      for (const p of patches.filter((x) => x.on)) {
        const list = filesOf(p.name).map((f) => {
          if (!/(^|\/)card\.toml$/.test(f.path)) { return f; }
          let c;
          try { c = parse(f); } catch (e) { return f; }
          const rows = rowsWith(c, now);
          if (JSON.stringify(rows) === JSON.stringify(c.distribution || [])) { return f; }
          if (rows.length) { c.distribution = rows; } else { delete c.distribution; }
          return { path: f.path, bytes: new TextEncoder().encode(TFWriter.toToml(c)) };
        });
        if (p.name === name || list.some((f, i) => f !== filesOf(p.name)[i])) { changed.set(p.name, list); }
      }
      const opened = [...changed].map(([n, list]) => [n, list.length ? TFPatch.open(list) : null]);      // all of them, before any is stored
      let kept = true;
      for (const [n, o] of opened) {
        if (o) { kept = await storeFiles(n, o) && kept; }
        else { await dropPatch(n); }
      }
      return kept;
    }
    document.querySelector("main").classList.add("packing");
    TFPackEditor.open({
      pack: pack || seed || null, isNew: !pack,
      own: Object.fromEntries(pack ? mine().map(([c]) => [c.id, [...new Set((c.distribution || []).filter((d) => d.pack === id).map((d) => d.rarity))]]).filter(([, list]) => list.length) : []),
    }, {
      own: () => { const good = new Set(forPacks().map((c) => c.id)); return mine().filter(([c]) => good.has(c.id)).map(([c, art]) => ({ id: c.id, name: c.name, rarity: c.rarity, extra: Boolean(c.head[5] & 2), card: c, art })); },
      check: (now) => {
        const said = inShop([...others, now.pack], forPacks().map((c) => ({ ...c, distribution: rowsWith(c, now) }))), mineOut = said.out.find(([n]) => n === now.pack.name);
        return mineOut && !said.packs.some((p) => p.id === now.pack.id) ? sentence(mineOut[1]) : null;
      },
      save: async (now) => {
        if (!id) { const base = now.pack.id; for (let n = 2; taken.has(now.pack.id); n++) { now.pack.id = base + "-" + n; } }
        const kept = await write(now, false);
        say(now.pack.name + " saved." + (kept ? "" : " This browser did not store it: download the patch before you close the page."), !kept);
      },
      remove: async () => { await write({ pack, own: {} }, true); say(pack.replaces ? pack.name + " is as the game has it." : pack.name + " deleted. Its cards are still there."); },
      close: () => { document.querySelector("main").classList.remove("packing"); refresh(); TFCreator.closed("packs"); },
    });
  }

  function listPacks() {
    const packs = myPacks(), said = inShop(packs.map(([x]) => x), forPacks()), sold = new Map(said.packs.map((p) => [p.id, p])), reasons = [...said.out], art = new Map(mine().map(([c, a]) => [c.id, a]));
    return packs.map(([x, p]) => {
      const good = sold.get(x.id), why = good ? null : sentence(reasons.splice(reasons.findIndex(([n]) => n === x.name), 1)[0][1]);
      const best = mine().map(([c]) => [c, (c.distribution || []).filter((d) => d.pack === x.id).sort((a, b) => RANK.indexOf(b.rarity) - RANK.indexOf(a.rarity))[0]]).filter(([c, d]) => d && art.get(c.id)).sort(([a, d], [b, e]) => RANK.indexOf(e.rarity) - RANK.indexOf(d.rarity) || b.atk - a.atk)[0];
      return { id: x.id, name: x.name, replaces: x.replaces || 0, small: `${x.replaces ? "Of the game, changed. " : ""}${x.price} DP, ${plural(x.slots, "card")} in a pack` + (good ? `, ${plural(new Set(good.list.flat()).size, "different card")}` : ""), why, picture: x.picture || null, art: best ? art.get(best[0].id) : null, open: () => editPack(x, p) };
    });
  }

  // ---- decks of characters
  const myDecks = () => [...new Map(patches.filter((p) => p.on).flatMap((p) => p.opened.decks.map((x) => [x.id, [x, p]]))).values()];
  /* The author's cards that enter the game: what a deck can have. */
  function forDecks() {
    const all = mine(), names = new Set(all.filter(([c]) => c.head[0] === 1).map(([c]) => c.id));
    return all.filter(([c]) => !c.token && !GC.refusal(c, names)).map(([c, art]) => ({ id: c.id, name: c.name, extra: Boolean(c.head[5] & 2), card: c, art }));
  }
  /* like: a new deck begins with these cards */
  function editDeck(deck, patch, like, who) {
    const taken = new Set(patches.flatMap((p) => p.opened.decks.map((x) => x.id)));
    async function write(now, gone) {
      const name = patch ? patch.name : MINE;
      let files = inFolder((patches.find((p) => p.name === name) || { files: [] }).files);
      const at = files.findIndex((f) => { if (!/(^|\/)deck\.toml$/.test(f.path)) { return false; } try { return parse(f).id === now.id; } catch (e) { return false; } });
      if (gone) { files = files.filter((f, i) => i !== at); }
      else {
        const base = "decks/" + TFWriter.slug(now.name);
        let folder = base;
        for (let n = 2; files.some((f) => under(folder, f)); n++) { folder = base + "-" + n; }
        const file = { path: at >= 0 ? files[at].path : folder + "/deck.toml", bytes: new TextEncoder().encode(TFDeckEditor.toToml(now)) };
        files = at >= 0 ? files.map((f, i) => (i === at ? file : f)) : [...files, file];
      }
      if (!files.length) { await dropPatch(name); return true; }
      return storeFiles(name, TFPatch.open(files));
    }
    document.querySelector("main").classList.add("decking");
    TFDeckEditor.open({ deck: deck || (like ? { ...like, id: undefined, character: 0, character_name: undefined, name: ("Copy of " + like.name).slice(0, 31) } : who ? { name: who.name + "'s deck", character: who.id, unlocked: true } : null), isNew: !deck, dirty: Boolean(like) }, {
      own: forDecks, people: myPeople().filter(([x]) => !x.changes).map(([x]) => [x.id, x.name]),
      save: async (now) => {
        if (!deck) { const base = now.id; for (let n = 2; taken.has(now.id); n++) { now.id = base + "-" + n; } }
        const kept = await write(now, false);
        say(now.name + " saved." + (kept ? "" : " This browser did not store it: download the patch before you close the page."), !kept);
      },
      remove: async () => { await write(deck, true); say(deck.name + " deleted. Its cards are still there."); },
      close: () => { document.querySelector("main").classList.remove("decking"); refresh(); TFCreator.closed("decks"); },
    });
  }
  // ---- banlists
  const myBans = () => [...new Map(patches.filter((p) => p.on).flatMap((p) => p.opened.banlists.map((x) => [x.replaces || x.id, [x, p]]))).values()];
  const cardsOf = (rows) => rows.map(([number, limit]) => ({ number, limit }));
  /* Those of the game as tables of banlist.toml; the first one only with the author's disc. */
  let firstList = null;
  const gameBans = () => TFBanlists.GAME.map((g) => ({ name: g.name, about: g.about, replaces: g.replaces, card: g.rows ? cardsOf(g.rows) : firstList && cardsOf(firstList) }));
  const learnFirst = () => TFDisc.limits().then((rows) => { if (JSON.stringify(rows) !== JSON.stringify(firstList)) { firstList = rows; if (now.ready) { refresh(); } } }, () => {});
  /* real: a list of the game that the new one takes the place of. like: a new list begins with these cards */
  function editBan(list, patch, real, like) {
    const taken = new Set(patches.flatMap((p) => p.opened.banlists.map((x) => x.id))), place = real || (list && list.replaces && gameBans().find((g) => g.replaces === list.replaces));
    async function write(made, gone) {
      const name = patch ? patch.name : MINE;
      let files = inFolder((patches.find((p) => p.name === name) || { files: [] }).files);
      const at = files.findIndex((f) => { if (!/(^|\/)banlist\.toml$/.test(f.path)) { return false; } try { return parse(f).id === made.id; } catch (e) { return false; } });
      if (gone) { files = files.filter((f, i) => i !== at); }
      else {
        const base = "banlists/" + TFWriter.slug(made.name);
        let folder = base;
        for (let n = 2; files.some((f) => under(folder, f)); n++) { folder = base + "-" + n; }
        const file = { path: at >= 0 ? files[at].path : folder + "/banlist.toml", bytes: new TextEncoder().encode(TFBanEditor.toToml(made)) };
        files = at >= 0 ? files.map((f, i) => (i === at ? file : f)) : [...files, file];
      }
      if (!files.length) { await dropPatch(name); return true; }
      return storeFiles(name, TFPatch.open(files));
    }
    document.querySelector("main").classList.add("banning");
    TFBanEditor.open({ list: list || (real ? { name: real.name, replaces: real.replaces, card: real.card } : like ? { name: ("Copy of " + like.name).slice(0, 31), card: like.card, cover: like.cover } : null), isNew: !list, title: place ? place.name : "" }, {
      own: forDecks, lists: [...gameBans().filter((g) => g.card && !(place && g.replaces === place.replaces && !list)), ...myBans().map(([x]) => x).filter((x) => x !== list)].map((x) => ({ name: x.name, card: x.card || [] })),
      save: async (made) => {
        if (!list) { const base = made.id; for (let n = 2; taken.has(made.id); n++) { made.id = base + "-" + n; } }
        const kept = await write(made, false);
        say(made.name + " saved." + (kept ? "" : " This browser did not store it: download the patch before you close the page."), !kept);
      },
      remove: async () => { await write(list, true); say(place ? place.name + " is as the game has it." : list.name + " deleted. Its cards are still there."); },
      close: () => { document.querySelector("main").classList.remove("banning"); refresh(); TFCreator.closed("banlists"); },
    });
  }
  function listBans() {
    const own = new Map(forDecks().map((c) => [c.id, c])), made = myBans(), row = (x, more) => {
      const all = [...(x.card || [])].sort((a, b) => a.limit - b.limit), first = x.cover !== undefined ? x.cover : all.length ? (all[0].number !== undefined ? all[0].number : all[0].id) : undefined, mineOne = own.get(first);
      return { name: x.name, small: x.card ? TFBanlists.counts(all.map((c) => [0, c.limit])) : "", why: null, cover: mineOne && mineOne.art ? { name: mineOne.name, art: mineOne.art } : null,
        gameCover: async () => { const i = typeof first === "number" ? await TFArt.illustration(first) : null; return i ? i.toDataURL("image/png") : null; }, ...more };
    };
    return [...gameBans().map((g) => {
      const mineNow = made.find(([x]) => x.replaces === g.replaces);
      if (mineNow) { const [x, p] = mineNow; return row(x, { id: x.id, small: `In the place of ${g.name} of the game. ` + TFBanlists.counts((x.card || []).map((c) => [0, c.limit])), open: () => editBan(x, p), copy: () => editBan(null, null, null, x) }); }
      return row(g, { id: "game:" + g.replaces, small: "Of the game. " + (g.card ? TFBanlists.counts(g.card.map((c) => [0, c.limit])) : "Add your disc to see its cards"), open: g.card ? () => editBan(null, null, g) : () => say(`The cards of ${g.name} are only on the disc of the game: give yours with "Add your disc", again if you gave it before today.`, true), copy: g.card ? () => editBan(null, null, null, g) : null });
    }), ...made.filter(([x]) => !x.replaces).map(([x, p]) => row(x, { id: x.id, open: () => editBan(x, p), copy: () => editBan(null, null, null, x) }))];
  }

  const nameOf = (deck) => (myPeople().find(([x]) => x.id === deck.character) || [{ name: deck.character_name || "Character " + deck.character }])[0].name;

  // ---- characters of the author
  const myPeople = () => [...new Map(patches.filter((p) => p.on).flatMap((p) => p.opened.characters.map((x) => [x.id, [x, p]]))).values()];
  /* changes: one of the game, not one of his own */
  function editPerson(person, patch, changes = false, like = 0) {
    const name = patch ? patch.name : MINE, taken = new Set(patches.flatMap((p) => p.opened.characters.map((x) => x.id)));
    const now = () => inFolder((patches.find((p) => p.name === name) || { files: [] }).files);
    const folderIn = (files) => { const f = files.find((x) => { if (!/(^|\/)character\.toml$/.test(x.path)) { return false; } try { return parse(x).id === person.id; } catch (e) { return false; } }); return f.path.slice(0, -"/character.toml".length); };
    document.querySelector("main").classList.add("peopling");
    TFPersonEditor.open({ person, changes, like, events: myEvents().map(([x]) => ({ id: x.id, name: x.name })), face: person ? patch.opened.faces[person.id] || null : null, figure: person ? patch.opened.figures[person.id] || null : null, looks: person ? patch.opened.looks[person.id] || null : null, scenes: person ? patch.opened.scenes[person.id] || {} : {}, isNew: !person }, {
      cards: () => forDecks().map((c) => ({ id: c.id, name: c.name })),
      save: async (made, face, videos, figure, looks) => {
        let files = now(), folder;
        if (person) { folder = folderIn(files); files = files.filter((f) => !under(folder, f)); }
        else {
          const id = made.id, base = "characters/" + TFWriter.slug(made.name);
          for (let n = 2; taken.has(made.id); n++) { made.id = id + "-" + n; }
          folder = base;
          for (let n = 2; files.some((f) => under(folder, f)); n++) { folder = base + "-" + n; }
        }
        files.push({ path: folder + "/character.toml", bytes: new TextEncoder().encode(TFPersonEditor.toToml(made)) });
        if (face) { files.push({ path: `${folder}/portrait.${face.type === "image/png" ? "png" : "jpg"}`, bytes: face.bytes }); }
        if (figure) { files.push({ path: `${folder}/figure.${figure.type === "image/png" ? "png" : "jpg"}`, bytes: figure.bytes }); }
        if (looks.sheet) { files.push({ path: folder + "/map.png", bytes: looks.sheet.bytes }); }
        [...TFLooks.FACES, [TFLooks.PAGE, "page"]].forEach(([n, word]) => { const x = looks.faces[n]; if (x) { files.push({ path: `${folder}/figure-${word}.${x.type === "image/png" ? "png" : "jpg"}`, bytes: x.bytes }); } });
        videos.forEach((v) => files.push({ path: `${folder}/scene-${v.path}`, bytes: v.bytes }));
        const kept = await storeFiles(name, TFPatch.open(files));
        say(made.name + " saved." + (kept ? "" : " This browser did not store it: download the patch before you close the page."), !kept);
      },
      remove: async () => {
        const files = now(), folder = folderIn(files), left = files.filter((f) => !under(folder, f));
        if (left.length) { await storeFiles(name, TFPatch.open(left)); } else { await dropPatch(name); }
        say(person.changes ? `${person.like_name || person.name} is as the game has him.` : person.name + " deleted. His decks are still there.");
      },
      close: () => { document.querySelector("main").classList.remove("peopling"); refresh(); TFCreator.closed("people"); },
    });
  }
  function listPeople() {
    const decks = myDecks().map(([x]) => x);
    return myPeople().map(([x, p]) => {
      const own = decks.filter((d) => d.character === (x.changes ? x.like : x.id)), times = (x.place || []).filter((t) => t.room).length;
      return { id: x.id, name: x.name, face: p.opened.faces[x.id] || null, figure: p.opened.figures[x.id] || null, open: () => editPerson(x, p), newDeck: () => editDeck(null, null, null, x.changes ? { id: x.like, name: x.name } : x),
        why: x.changes || own.length ? null : "Needs a deck: until then he plays that of the one who lends what he has not, and is not in Free Duel.",
        small: x.changes ? `${x.name === x.like_name ? "" : x.like_name + ", "}of the game, changed, ${plural(own.length, "deck")} of yours, ${plural(times, "place")}`
          : `Page ${x.page}, ${TFPersonEditor.RANKS[x.rank]}, ${plural(own.length, "deck")}, ${plural(times, "place")}` + (own.length && !times ? ". On no place of the map: only in Free Duel" : "") };
    });
  }
  // ---- events of the story
  const myEvents = () => [...new Map(patches.filter((p) => p.on).flatMap((p) => p.opened.events.map((x) => [x.id, [x, p]]))).values()];
  function editEvent(event, patch) {
    const name = patch ? patch.name : MINE, taken = new Set(patches.flatMap((p) => p.opened.events.map((x) => x.id)));
    const now = () => inFolder((patches.find((p) => p.name === name) || { files: [] }).files);
    const isIt = (f) => { if (!/(^|\/)event\.toml$/.test(f.path)) { return false; } try { return parse(f).id === event.id; } catch (e) { return false; } };
    document.querySelector("main").classList.add("telling");
    const songsOf = (files) => { const f = event && files.find(isIt), at = f && f.path.replace(/event\.toml$/, ""); return (x) => Boolean(at) && ["music/", "pictures/"].some((d) => x.path.startsWith(at + d)); };      // its music and its pictures
    TFEventEditor.open({ event, isNew: !event }, {
      people: myPeople().map(([x, p]) => ({ id: x.id, name: x.name, model: x.like, ...(x.changes ? { like: x.like } : {}), figure: p.opened.figures[x.id] || null, looks: p.opened.looks[x.id] || null })), cards: forDecks().map((c) => ({ id: c.id, name: c.name })),
      decks: myDecks().map(([x]) => ({ id: x.id, name: x.name, character: x.character })), events: myEvents().map(([x]) => ({ id: x.id, name: x.name })).filter((x) => !event || x.id !== event.id),
      save: async (made, songs) => {
        let files = now();
        const file = { path: "", bytes: null }, old = songsOf(files);
        files = files.filter((f) => !old(f));
        if (event) { file.path = files.find(isIt).path; files = files.filter((f) => !isIt(f)); } else {
          const id = made.id, base = "events/" + TFWriter.slug(made.name);
          for (let n = 2; taken.has(made.id); n++) { made.id = id + "-" + n; }
          let folder = base;
          for (let n = 2; files.some((f) => under(folder, f)); n++) { folder = base + "-" + n; }
          file.path = folder + "/event.toml";
        }
        file.bytes = new TextEncoder().encode(TFEventEditor.toToml(made));
        const kept = await storeFiles(name, TFPatch.open([...files, file, ...[...songs].map(([n, bytes]) => ({ path: file.path.replace(/event\.toml$/, TFPatch.besideEvent(n)), bytes }))]));
        say(made.name + " saved." + (kept ? "" : " This browser did not store it: download the patch before you close the page."), !kept);
      },
      remove: async () => {
        const song = songsOf(now()), left = now().filter((f) => !isIt(f) && !song(f));
        if (left.length) { await storeFiles(name, TFPatch.open(left)); } else { await dropPatch(name); }
        say(event.name + " deleted.");
      },
      close: () => { document.querySelector("main").classList.remove("telling"); refresh(); TFCreator.closed("events"); },
    });
  }
  // ---- what the player can wear
  const myStyles = () => new Map(patches.filter((p) => p.on).flatMap((p) => (p.opened.styles || []).map((x) => [x.id, [x, p]])));
  const outfits = () => [...myStyles()].filter(([id]) => !id.startsWith("game."));
  /* style: of the game, or an outfit of the author; without an id a new one. */
  function editStyle(style, patch) {
    const fresh = !style.id, name = patch ? patch.name : MINE, below = (files) => { const f = files.find(isIt); return f ? f.path.slice(0, -"/style.toml".length) : ""; }, now = () => inFolder((patches.find((p) => p.name === name) || { files: [] }).files), isIt = (f) => { if (!/(^|\/)style\.toml$/.test(f.path)) { return false; } try { return parse(f).id === style.id; } catch (e) { return false; } };
    document.querySelector("main").classList.add("dressing");
    TFStyleEditor.open(style, {
      people: myPeople().filter(([x]) => !x.changes).map(([x]) => ({ id: x.id, name: x.name })), cards: forDecks().map((c) => ({ id: c.id, name: c.name })), events: myEvents().map(([x]) => ({ id: x.id, name: x.name })),
      save: async (made, art) => {
        if (style.drawn) {
          const taken = new Set(patches.flatMap((p) => (p.opened.styles || []).map((x) => x.id)));
          let files = now(), folder = below(files);
          if (fresh) {
            const id = "custom." + TFWriter.slug(made.name), base = "styles/" + TFWriter.slug(made.name);
            made.id = id; folder = base;
            for (let n = 2; taken.has(made.id); n++) { made.id = id + "-" + n; }
            for (let n = 2; files.some((f) => under(folder, f)); n++) { folder = base + "-" + n; }
          } else { files = files.filter((f) => !under(folder, f)); }
          const kept = await storeFiles(name, TFPatch.open([...files, { path: folder + "/style.toml", bytes: new TextEncoder().encode(TFStyleEditor.toToml(made)) }, { path: folder + "/outfit.png", bytes: art.bytes }]));
          say(made.name + " saved." + (kept ? "" : " This browser did not store it: download the patch before you close the page."), !kept);
          return;
        }
        const kept = await storeFiles(name, TFPatch.open([...now().filter((f) => !isIt(f)), { path: "styles/" + style.id.replace(/^game\./, "") + "/style.toml", bytes: new TextEncoder().encode(TFStyleEditor.toToml(made)) }]));
        say((made.name || style.name) + " saved." + (kept ? "" : " This browser did not store it: download the patch before you close the page."), !kept);
      },
      remove: async () => {
        const folder = style.drawn && below(now()), left = now().filter((f) => (folder ? !under(folder, f) : !isIt(f)));
        if (left.length) { await storeFiles(name, TFPatch.open(left)); } else { await dropPatch(name); }
        say(style.name + (style.drawn ? " deleted." : " is as the game has it."));
      },
      close: () => { document.querySelector("main").classList.remove("dressing"); refresh(); TFCreator.closed("styles"); },
    });
  }
  /* What the girl of the shop says about them: a style.toml with the id game.shop. */
  function shopWords() {
    const [by, p] = myStyles().get(TFStyles.SHOP) || [], name = p ? p.name : MINE, others = () => inFolder((patches.find((x) => x.name === name) || { files: [] }).files).filter((f) => { if (!/(^|\/)style\.toml$/.test(f.path)) { return true; } try { return parse(f).id !== TFStyles.SHOP; } catch (e) { return true; } });
    return { says: { ...TFStyles.SAYS, ...Object.fromEntries(Object.entries(by || {}).filter(([k]) => k in TFStyles.SAYS)) }, own: Boolean(by),
      save: async (says) => {
        const made = Object.fromEntries(Object.entries(says).map(([k, v]) => [k, v.replace(/\s+/g, " ").trim()]).filter(([k, v]) => v && v !== TFStyles.SAYS[k])), left = others();
        if (Object.keys(made).length) { left.push({ path: "styles/shop/style.toml", bytes: new TextEncoder().encode(TFStyleEditor.toToml({ schema: 1, id: TFStyles.SHOP, ...made })) }); }
        if (left.length) { await storeFiles(name, TFPatch.open(left)); } else if (p) { await dropPatch(name); }
        say("What she says in the shop is saved.");
        refresh();
      } };
  }
  function listStyles() {
    const mine_ = myStyles(), events = new Set(myEvents().map(([x]) => x.id));
    return TFStyles.all().map((game) => {
      const [by, p] = mine_.get(game.id) || [], style = { ...TFStyles.changed(game, by), own: Boolean(by), ...(game.drawn ? { art: p.opened.outfits[game.id] } : {}) };
      return { id: game.id, name: style.name, style, own: Boolean(by), drawn: game.drawn, small: TFStyleEditor.words(style), why: !style.open && style.condition.some((c) => c.is === "event" && !events.has(c.event)) ? "An event it needs is not in a patch that is on." : null, open: () => editStyle(style, p) };
    });
  }
  function listEvents() {
    const events = myEvents(), ids = new Set(events.map(([x]) => x.id)), people = new Set(myPeople().map(([x]) => x.id)), decks = new Set(myDecks().map(([x]) => x.id)), cards = new Set(forDecks().map((c) => c.id));
    return events.map(([x, p]) => {
      const asks = x.condition || [], all = [x, ...x.step, ...asks], others = [x.after, ...asks.filter((c) => c.is === "event").map((c) => c.event)].filter(Boolean), lost = all.some((s) => [s.who, s.friend, s.second, s.partner].some((w) => typeof w === "string" && !people.has(w))) ? "One of its characters is not in a patch that is on." : all.some((s) => [s.deck, s.second_deck, s.partner_deck].some((d) => typeof d === "string" && !decks.has(d))) ? "One of its decks is not in a patch that is on."
        : x.step.some((s) => s.kind === "card" && s.id !== undefined && !cards.has(s.id)) ? "A card that it gives does not enter the game." : asks.some((c) => c.is === "card" && c.id !== undefined && !cards.has(c.id)) ? "A card that it asks for does not enter the game." : others.some((id) => !ids.has(id)) ? "The event it comes after is not in a patch that is on." : "";
      const first = x.after || (asks.find((c) => c.is === "event" && !c.step && !c.not) || {}).event, after = first && events.find(([y]) => y.id === first);
      return { id: x.id, name: x.name, when: TFEventEditor.when(x), why: lost || null, open: () => editEvent(x, p),
        small: (x.start === "partner" ? "When the player asks him to be his partner: " + nameOf({ character: x.who, character_name: x.who_name }) : x.start === "talk" ? "When the player talks to " + (nameOf({ character: x.who, character_name: x.who_name })) : "By itself") + (after ? ", after " + after[0].name : "") };
    });
  }
  /* The card on the box of a deck: the one he chose, else the one with the most ATK, of the author when there is one. */
  function coverOf(deck, own) {
    const chosen = own.get(deck.cover);
    if (chosen && chosen.art) { return { name: chosen.name, art: chosen.art }; }
    const edited = typeof deck.cover === "number" && [...own.values()].find((c) => c.card.replaces === deck.cover && c.art);
    if (edited) { return { name: edited.name, art: edited.art }; }
    if (typeof deck.cover === "number") { return null; }
    const mineIn = (deck.card || []).map((x) => own.get(x.id)).filter((c) => c && c.art).sort((a, b) => b.card.atk - a.card.atk)[0];
    return mineIn ? { name: mineIn.name, art: mineIn.art } : null;
  }
  async function gameCover(deck) {
    const numbers = (deck.card || []).map((x) => x.number).filter(Boolean);
    if (!numbers.length) { return null; }
    const own = await TFDisc.facts().catch(() => null), facts = own || await TFFacts.load(TF_GAME_CARDS.map(([n]) => n)), changed = edits(), atk = (n) => { const e = changed.get(n), c = e ? e.card : facts && facts.cards.get(n); return c && c.head[0] === 1 ? c.atk : -1; };
    for (const n of [...new Set([...(numbers.includes(deck.cover) ? [deck.cover] : []), ...[...new Set(numbers)].sort((a, b) => atk(b) - atk(a)).slice(0, 3)])]) {
      const e = changed.get(n);
      if (e && e.art) { return new Promise((resolve) => { const r = new FileReader(); r.onload = () => resolve(r.result); r.onerror = () => resolve(null); r.readAsDataURL(new Blob([e.art.bytes], { type: e.art.type })); }); }
      const image = e ? null : await TFArt.illustration(n);
      if (image) { return image.toDataURL("image/png"); }
    }
    return null;
  }
  function listDecks() {
    const own = new Map(forDecks().map((c) => [c.id, c])), people = new Set(myPeople().map(([x]) => x.id));
    return myDecks().map(([x, p]) => {
      const day = (s) => Number(s.slice(3)) + " " + ["May", "June", "July", "August", "September", "October", "November", "December"][Number(s.slice(0, 2)) - 5];
      return { id: x.id, name: x.name, why: (typeof x.character === "string" && !people.has(x.character) ? "Its character is not in a patch that is on." : TFDeckEditor.problem(x, (id) => own.get(id).extra, (id) => own.has(id))) || null,
        small: nameOf(x) + (x.parts.length ? `, part ${x.parts.join(", ")}, ${day(x.from)} to ${day(x.to)}` : ", only in events"), cover: coverOf(x, own), gameCover: () => gameCover(x), open: () => editDeck(x, p), copy: () => editDeck(null, null, x) };
    });
  }

  /* A card of the game: as it is, in the form of a new card that takes its place. One that is edited already is opened again. */
  async function editGame(number) {
    const made = mine().find(([c]) => c.replaces === number);
    if (made) { edit(made[2], made[0].id); return; }
    const facts = (await TFDisc.facts().catch(() => null)) || await TFFacts.load(TF_GAME_CARDS.map(([n]) => n)), found = facts && facts.cards.get(number), T = TFCompile.tables;
    const name = (new Map(TF_GAME_CARDS)).get(number) || "Card " + number, rarity = TFFace.gameRarity(number), card = { id: "edit." + number, name: (found ? found.name : name).slice(0, 64), description: found ? found.description.slice(0, 2000) : "", type: "monster", replaces: number };
    if (rarity && rarity !== "common") { card.rarity = rarity; }
    if (found && found.head[0] !== 1) { card.type = found.head[0] === 2 ? "spell" : "trap"; card.subtype = ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"][found.head[1]]; }
    else if (found) {
      const stat = (n) => (n < 0 ? "?" : n);
      Object.assign(card, { level: Math.min(12, found.head[4] || 1), atk: stat(found.atk), def: stat(found.def), ...(T.RACE[found.head[2]] ? { race: T.RACE[found.head[2]] } : {}), ...(T.ATTRIBUTE[found.head[3]] ? { attribute: T.ATTRIBUTE[found.head[3]] } : {}),
        abilities: [...(found.head[5] & 2 ? ["fusion"] : found.head[5] & 4 ? ["ritual"] : []), ...(["toon", "spirit", "union"].includes(found.ability) ? [found.ability] : [])] });
    }
    const picture = await TFArt.illustration(number).catch(() => null) || await TFDisc.image(number).catch(() => null);
    let art = null;
    if (picture) {
      const canvas = Object.assign(make("canvas"), { width: picture.width, height: picture.height });
      canvas.getContext("2d").drawImage(picture, 0, 0);
      const blob = await new Promise((r) => canvas.toBlob(r, "image/png"));
      art = { type: "image/png", bytes: new Uint8Array(await blob.arrayBuffer()) };
    }
    edit(null, null, { card, art, lost: found ? (art ? "" : "Its picture could not be read: choose one.") : "Its text and values could not be read: write them." });
  }

  function edit(patch, id, seed) {
    const name = patch ? patch.name : MINE;
    let files = patch ? patch.files : (patches.find((p) => p.name === MINE) || { files: [] }).files, folder = id ? folderOf(files, id) : null;
    if (files.some((f) => f.path === "card.toml")) {
      const own = ownFolder(files);
      files = inFolder(files);
      if (folder === "") { folder = own; }
    }
    const inside = folder === null ? [] : files.filter((f) => under(folder, f)).map((f) => ({ path: f.path.slice(folder.length + 1), bytes: f.bytes }));
    const others = folder === null ? files : files.filter((f) => !under(folder, f));
    const place = (draft) => {
      let target = folder;
      if (target === null) {
        const base = TFWriter.slug(draft.card.name || "card");
        target = base;
        for (let n = 2; others.some((f) => under(target, f)); n++) { target = base + "-" + n; }
      }
      return [target, [...others, ...draft.files.map((f) => ({ path: target + "/" + f.path, bytes: f.bytes }))]];
    };
    /* [[password, name]] of the other cards. Two cards cannot have the same: the machine of the game would give only one. */
    const passwords = () => patches.flatMap((p) => p.opened.catalog.cards.filter((c) => c.password && !(p.name === name && c.id === id)).map((c) => [c.password, c.name]));
    const taken = async () => { const f = (await TFDisc.facts().catch(() => null)) || await TFFacts.load(TF_GAME_CARDS.map(([n]) => n)); return f ? [...f.byPassword.keys()].map((p) => String(p).padStart(8, "0")) : []; };
    const samePassword = (card) => { const other = card.password && passwords().find(([word]) => word === card.password); return other ? `the password ${card.password} belongs to ${other[1]}` : null; };
    const checkDraft = (draft) => {
      const [target, all] = place(draft), opened = TFPatch.open(all), refused = opened.refused.find((r) => r[0] === target);
      const found = opened.catalog.cards.find((c) => c.id === draft.card.id);
      if (!found) { return { why: refused ? refused[1] : "not a valid card" }; }
      const together = TFPatch.merge([sample, ...patches.filter((p) => p.on && p.name !== name).map((p) => p.opened.catalog), opened.catalog]);
      const state = kept(found) || check(together.bytes, together.count)[draft.card.id];
      return { why: state.state === "problem" ? state.why : refused ? refused[1] : samePassword(draft.card), extra: state.state === "extra" };
    };
    const art = inside.find((f) => /^artwork\./.test(f.path)), scripts = inside.filter((f) => /\.lua$/.test(f.path)).sort((a, b) => (a.path < b.path ? -1 : 1));
    let picture = null;
    try { picture = art ? { type: TFPatch.probeImage(art.bytes).type, bytes: art.bytes } : null; } catch (e) { picture = null; }
    const clips = Object.fromEntries(inside.filter((f) => /^[a-z0-9-]+\.clip$/.test(f.path)).map((f) => [f.path.slice(0, -5), f.bytes]));
    document.querySelector("main").classList.add("editing");
    TFEditor.open({
      card: id ? parse(inside.find((f) => f.path === "card.toml")) : seed ? seed.card : { id: "custom.card", name: "", type: "monster" }, lost: seed ? seed.lost : "",
      scripts: scripts.map((f) => [f.path, new TextDecoder().decode(f.bytes)]), art: seed ? seed.art : picture, clips, isNew: !id,
      donor: ((inside.find((f) => f.path === "original-effect.txt") || {}).bytes ? new TextDecoder().decode(inside.find((f) => f.path === "original-effect.txt").bytes).trim() : seed && seed.card.replaces ? String(seed.card.replaces) : ""),      // a card of the game keeps its effect until the author takes it away
    }, {
      check: checkDraft,
      cards: () => monsters(id), all: () => ofMine(id), tokens: () => tokens(id),
      archetypes, asked, passwords, taken,
      preview: (draft, why) => {
        const c = cardLike(draft.card, draft.files);
        return make("div", {}, tile(c, draft.art, why === null ? { state: "deck" } : { state: "problem", why }), gamePanel(c, draft.art));
      },
      save: async (draft) => {
        if (!draft.card.name) { throw new Error("Give the card a name first."); }
        const [target, all] = place(draft), opened = TFPatch.open(all);
        if (!opened.catalog.cards.some((c) => c.id === draft.card.id)) {        // a script with a mistake can be saved, a wrong card cannot
          const refused = opened.refused.find((r) => r[0] === target);
          throw new Error("Not saved. " + (refused ? refused[1] : "This is not a valid card") + ".");
        }
        if (samePassword(draft.card)) { throw new Error("Not saved. " + samePassword(draft.card).replace(/^t/, "T") + "."); }
        const kept = await storeFiles(name, opened);
        say(draft.card.name + " saved in " + name + "." + (kept ? "" : " This browser did not store it: download the patch before you close the page."), !kept);
      },
      remove: async () => {
        if (others.length) { await storeFiles(name, TFPatch.open(others)); }
        else { await dropPatch(name); }
        say("Card deleted.");
      },
      close: () => { document.querySelector("main").classList.remove("editing"); refresh(); TFCreator.closed("cards"); },
    });
  }

  /* A card table in the shape of a decoded card, for the preview. */
  function cardLike(c, files) {
    const at = (names, v) => Number(Object.keys(names).find((k) => names[k] === v) || 0), sub = ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"];
    return { id: c.id, name: c.name || "Unnamed card", token: c.token === true, ability: TFWriter.classOf(c) || undefined, rarity: c.rarity, frame: c.frame, description: c.description, atk: c.atk === "?" ? -1 : c.atk, def: c.def === "?" ? -1 : c.def,
      head: [["", "monster", "spell", "trap"].indexOf(c.type), Math.max(0, sub.indexOf(c.subtype)), at(RACES, c.race), at(ATTRIBUTES, c.attribute), c.level || 0,
        ["effect", "fusion", "ritual"].reduce((bits, a, i) => bits | ((c.abilities || []).includes(a) ? 1 << i : 0), 0), 0], scripts: files.filter((f) => /\.lua$/.test(f.path)) };
  }

  /* Another name for a patch, and so for its .zip. What is made from now on still goes into the same one. Why not, or null. */
  async function rename(p, to) {
    const name = to.trim().replace(/[\\/:*?"<>|\u0000-\u001f]/g, "_").replace(/\.zip$/i, "").slice(0, 60), from = p.name;
    if (!name || name === from) { return name ? null : "Give it a name."; }
    if (patches.some((x) => x !== p && x.name === name)) { return "There is a patch with this name."; }
    p.name = name;
    try { await store.put(p); await store.remove(from); } catch (e) { p.name = from; return "This browser did not store it."; }
    if (from === MINE) { MINE = name; try { localStorage.setItem(NAMED, name); } catch (e) { /* until the page is closed */ } }
    say(`${from} is called ${name} now: ${name}.zip. In the game, remove ${from} before you install it.`);
    refresh();
    return null;
  }
  function download(p) {
    const url = URL.createObjectURL(new Blob([TFPatch.zip(p.files)], { type: "application/zip" }));
    const a = make("a", { href: url, download: p.name.replace(/[\\/:*?"<>|]/g, "_") + ".zip" });
    document.body.append(a);
    a.click();
    a.remove();
    setTimeout(() => URL.revokeObjectURL(url), 10000);
  }

  async function addFiles(list) { for (const f of list) { await add(f.name.replace(/\.(zip|tfcards)$/i, ""), readFile(f)); } }

  // ---- drawing
  async function turn(p, on) {
    p.on = on;
    try { TFPatch.merge([sample, ...patches.filter((x) => x.on).map((x) => x.opened.catalog)]); }
    catch (e) { p.on = false; say(p.name + " cannot be switched on: " + e.message, true); refresh(); return; }
    await store.put(p).catch(() => {});
    refresh();
  }
  const listPatches = () => patches.map((p) => { const pictures = Object.keys(p.opened.art).length; return { name: p.name, on: p.on, small: contents(p.opened) + ", " + (pictures ? plural(pictures, "picture") : "no pictures"),
    zip: p.files.some((f) => /(^|\/)(card|pack|deck|banlist|character|event)\.toml$/.test(f.path)), refused: p.opened.refused.map((r) => r.join(": ")) }; });

  function kindLine(c) {
    const [kind, subtype, race, attribute, level] = c.head, word = (s) => s ? s.replace(/(^|-)[a-z]/g, (x) => x.toUpperCase()) : "";
    return kind === 1 ? `Level ${level} ${word(ATTRIBUTES[attribute])} ${word(RACES[race])}` : (SUBTYPES[subtype] + " " + KINDS[kind]).trim();
  }

  function tile(c, art, state, patch) {
    const face = make("canvas", { className: "face" });
    face.setAttribute("role", "img");
    face.setAttribute("aria-label", c.name + ", as a card");
    face.dataset.picture = art ? "loading" : "none";
    TFFace.draw(face, c, null);
    const shine = () => { const old = face.nextElementSibling, e = TFFace.light(c.rarity, TFFace.name(c), null, face); if (old && old.classList.contains("light")) { old.remove(); } if (e) { face.after(e); } };
    if (art) {
      createImageBitmap(new Blob([art.bytes], { type: art.type })).then((image) => { TFFace.draw(face, c, image); face.dataset.picture = "shown"; shine(); })
        .catch(() => { face.dataset.picture = "broken"; face.after(make("p", { className: "bad", textContent: "The picture cannot be shown" })); });
    }
    const stat = (n) => n < 0 ? "?" : n;
    // what the drawn card says, for who does not see it
    const words = [kindLine(c), ...(c.head[0] === 1 ? [`ATK ${stat(c.atk)}  DEF ${stat(c.def)}`] : []), ...(c.description ? [c.description] : [])].join("\n");
    const lit = make("span", { className: "lit" }, face);
    shine();
    return make("article", { className: "tile" }, lit,
      make("div", { className: "name" }, make("h3", { textContent: c.name, title: c.name }),
        ...(state.state === "problem" || c.token ? [] : [make("button", { type: "button", className: "ghost try", textContent: "Try", ariaLabel: "Try " + c.name + " in a duel", onclick: () => tryCard(c.id) })]),
        ...(patch ? [make("button", { type: "button", className: "ghost", textContent: "Edit", ariaLabel: "Edit " + c.name, onclick: () => edit(patch, c.id) })] : [])),
      make("p", { className: "sr", textContent: words }),
      ...(state.state === "problem" ? [make("p", { className: "badge bad", textContent: "Cannot be played" }), make("p", { className: "problem muted", textContent: state.why })]
        : [make("p", { className: "badge good", textContent: "Ready" }), ...(c.token ? [make("p", { className: "problem muted", textContent: "A Token: an effect puts it on the field" })] : [])]));
  }

  /* The card beside the field, as a duel and the deck editor of the game show it. */
  function gamePanel(c, art) {
    const canvas = make("canvas", {}), said = make("p", { className: "help" }), full = TFView.panel(canvas, c, null);
    canvas.setAttribute("role", "img");
    canvas.setAttribute("aria-label", c.name + ", in the panel of the game");
    said.textContent = full.lines > full.room ? `The text has ${full.lines} lines, with the name. The game shows ${full.room} at once: the player scrolls for the others.` : "The whole text is seen without scrolling.";
    if (art) { createImageBitmap(new Blob([art.bytes], { type: art.type })).then((image) => TFView.panel(canvas, c, image)).catch(() => {}); }
    return make("div", { className: "game-panel" }, canvas, make("div", {}, make("p", {}, make("b", { textContent: "In the game" })), said));
  }

  /* The cards of the patches that are on, as they are after merging: [card, artwork, patch]. */
  function mine() {
    const byId = new Map();
    patches.filter((p) => p.on).forEach((p) => p.opened.catalog.cards.forEach((c) => byId.set(c.id, [c, p.opened.art[c.id], p])));
    return [...byId.values()].sort(([a], [b]) => a.name.localeCompare(b.name, undefined, { sensitivity: "base", numeric: true }) || (a.id < b.id ? -1 : 1));
  }

  /* An edited card of the game with the effect it has: the new engine, which does not know that, is not asked. */
  const kept = (c) => (GC.keepsEffect(c) && !GC.refusal(c) ? { state: c.head[5] & 2 ? "extra" : "deck" } : null);
  const ready = () => { now = { ...now, ready: true }; drawn.forEach((f) => f()); };
  /* The cards of the game that the author has edited, by number: every screen shows them as he has made them. */
  const numberNow = (n) => (typeof TF_GAME_MOVED !== "undefined" && TF_GAME_MOVED[n]) || n;
  const edits = () => new Map(mine().filter(([c]) => c.replaces).map(([c, art]) => [numberNow(c.replaces), { name: c.name, card: c, art: art || null }]));
  function nameEdits() {
    if (typeof TF_GAME_CARDS === "undefined") { return; }
    const live = TF_GAME_CARDS.live = TF_GAME_CARDS.live || new Map();
    TF_GAME_CARDS.forEach(([n, name]) => live.set(n, name));
    edits().forEach((e, n) => { if (live.has(n)) { live.set(n, e.name); } });
  }
  function refresh() {
    const cards = mine();
    nameEdits();
    $("try-help").hidden = false;
    merged = null;
    $("result").textContent = "";
    $("errors").hidden = $("last").hidden = $("used").hidden = $("watch").hidden = true;
    game = null;
    if (cards.length) {
      const all = TFPatch.merge([sample, ...patches.filter((p) => p.on).map((p) => p.opened.catalog)]);
      try { states = check(all.bytes, all.count); merged = all.bytes; } catch (e) { states = {}; say("The engine refused the cards: " + e.message, true); }
    }
    TFStyles.know(outfits().map(([id, [x]], i) => ({ id, number: 60 + i, name: x.name, kind: x.kind })));      // the numbers are given when the patch is installed
    now = { ...now, packs: listPacks(), banlists: listBans(), people: listPeople(), events: listEvents(), styles: listStyles(), shop: shopWords(), decks: listDecks(), patches: listPatches(), cards: cards.map(([c, art, p]) => {
      const state = kept(c) || states[c.id] || { state: "problem", why: "not checked" };
      return { c, art: art || null, patch: p.name, editable: folderOf(p.files, c.id) !== null, frame: TFFace.frameOf(c), kind: kindLine(c), why: state.state === "problem" ? state.why : null };
    }) };
    drawn.forEach((f) => f());
    canRun();
  }

  const original = () => $("seats").value === "game";
  function canRun() {
    $("run").disabled = busy || !mine().some(([c]) => !c.token && (states[c.id] || { state: "problem" }).state !== "problem" && (original() || states[c.id].state === "deck"));
    $("try-help").textContent = original() ? "Two robots play your cards in the duel engine of the original game. They do what the rules allow, by chance. A card effect that needs the disc's own cards is left out."
      : "The computer plays both sides with your cards in the new engine and reports every script that fails. Effects made with the choices do nothing there.";
  }

  // ---- duels
  function deckOf(ids, round, fill) {                 // more than a deck of cards: each duel takes the next ones
    const start = ids.length > DECK ? round * DECK % ids.length : 0;
    const deck = ids.length > DECK ? Array.from({ length: DECK }, (_, i) => ids[(start + i) % ids.length]) : ids.slice();
    if (fill) { sample.cards.forEach((c) => { if (deck.length < DECK && states[c.id].state === "deck" && !deck.includes(c.id)) { deck.push(c.id); } }); }
    return deck;
  }

  /* The duels of the original game (lab_duel.js). The engine is a file of its own that arrives after the page. */
  let game = null, gameModule = null;
  async function openGame() {
    if (game) { return game; }
    for (let i = 0; typeof TF_LAB === "undefined"; i++) { if (i > 300) { throw new Error("the duel engine of the game did not load"); } await new Promise((r) => setTimeout(r, 100)); }
    gameModule = gameModule || await WebAssembly.compile(Uint8Array.from(atob(TF_LAB), (c) => c.charCodeAt(0)));
    const likes = Object.assign({}, ...patches.filter((p) => p.on).map((p) => p.opened.like));
    game = TFTry.open(gameModule, mine().filter(([c]) => states[c.id].state !== "problem").map(([c]) => ({ ...c, like: likes[c.id] || 0 })));
    return game;
  }

  /* Plays duels and shows, for each card, whether it came into play and what it did. focus: a card to look for, then as many duels as it takes. */
  async function runGame(rounds, fill, focus) {
    const g = await openGame(), errors = new Map(), seen = new Map(g.cards.map((c) => [c.id, { card: c, played: 0, used: 0, first: 0, firstUse: 0 }]));
    let endless = 0, n = 0;
    const found = () => { const s = seen.get(focus); return s && (g.uses(focus) ? s.firstUse : s.first); };
    while (n < rounds && !(focus && found())) {
      n++;
      if (n % 3 === 1) { $("result").textContent = focus ? `Looking for a duel with this card: ${n}…` : `Duel ${n} of ${rounds}…`; await new Promise((r) => setTimeout(r)); }
      const duel = g.play(n, { fill, focus });
      if (duel.result === "endless") { endless++; }
      if (duel.result === "wrong") { errors.set("the duel stopped: " + duel.why, (errors.get("the duel stopped: " + duel.why) || 0) + 1); }
      new Set(g.console().split("\n").filter(Boolean)).forEach((line) => { const why = line.replace(/^cards: /, ""); errors.set(why, (errors.get(why) || 0) + 1); });
      duel.played.forEach((id) => { const s = seen.get(id); if (s) { s.played++; s.first = s.first || n; } });
      duel.used.forEach((id) => { const s = seen.get(id); if (s) { s.used++; s.firstUse = s.firstUse || n; } });
    }
    const left = g.refused.filter(([name]) => !focus || name === seen.get(focus)?.card.name || !seen.has(focus)).map(([name, why]) => make("li", { textContent: `${name}: ${why}` })), show = (id, at) => watch(g, at, { fill, focus }, id);
    const rows = [...seen.values()].filter((s) => !focus || s.card.id === focus).map((s) => {
      const acts = g.uses(s.card.id), at = s.firstUse || s.first, see = make("button", { type: "button", className: "ghost", textContent: "Watch", ariaLabel: `Watch a duel with ${s.card.name}`, disabled: !at, onclick: () => show(s.card.id, at) });
      return make("tr", {}, make("th", { scope: "row", textContent: s.card.name }), make("td", { textContent: s.played ? plural(s.played, "duel") : "never" }),
        make("td", { textContent: s.used ? plural(s.used, "duel") : acts ? "never" : "nothing to activate", className: acts && !s.used ? "bad" : "" }), make("td", {}, see));
    });
    $("used").replaceChildren(...(focus ? [] : [make("table", {}, make("thead", {}, make("tr", {}, ...["Card", "On the field", "Activated", ""].map((t) => make("th", { scope: "col", textContent: t })))), make("tbody", {}, ...rows))]),
      ...(left.length ? [make("p", { className: "muted", textContent: "Not everything can be tried here:" }), make("ul", { className: "notes" }, ...left)] : []));
    $("used").hidden = focus && !left.length;
    const at = focus && (found() || (seen.get(focus) || {}).first);
    $("result").textContent = errors.size ? `${plural(n, "duel")} played, with these mistakes:` : focus && !found() ? `${plural(n, "duel")} played, and the card ${at ? "never used an effect. Look at its condition and cost, or at the cards it needs." : "never reached the field. Are the cards it needs here?"}`
      : focus ? "" : `${plural(n, "duel")} played, nothing went wrong.` + (endless ? ` ${plural(endless, "duel")} did not end: effects kept starting each other, or nobody took damage.` : "");
    $("result").className = errors.size || (focus && !found()) ? "bad" : "good";
    if (at) { show(focus, at); }
    return errors;
  }

  /* A duel in words, from the first line about the card. */
  function watch(g, n, options, id) {
    const box = $("watch"), name = (g.cards.find((c) => c.id === id) || {}).name || "", list = make("ol", { className: "duel", tabIndex: 0, ariaLabel: "What happened" });
    let turn = null, first = null;
    g.lines(g.play(n, options)).forEach((l) => {
      const li = make("li", { className: l.kind }), about = l.ids.includes(id);
      l.text.split(/([\u0001][^\u0002]*[\u0002])/).forEach((part) => li.append(part[0] === "\u0001" ? make("b", { textContent: part.slice(1, -1) }) : part));
      if (about) { li.classList.add("mine"); const says = l.use ? 3 : / draws /.test(l.text) ? 1 : 2; if (!first || says > first.says) { first = { li, says }; } }
      if (l.kind === "turn" || !turn) { turn = make("ol", {}); list.append(make("li", {}, make("h4", { textContent: l.kind === "turn" ? l.text : "The first hands" }), turn)); if (l.kind === "turn") { return; } }
      turn.append(li);
    });
    g.console();                                       // the same mistakes again
    box.replaceChildren(make("header", {}, make("h3", { textContent: `${name}, duel ${n}` }), make("button", { type: "button", className: "ghost", textContent: "Another", onclick: () => again(g, n, options, id) }),
      make("button", { type: "button", className: "ghost", textContent: "Close", onclick: () => { box.hidden = true; } })), list);
    box.hidden = false;
    if (first) { list.scrollTop = first.li.offsetTop - list.offsetTop - list.clientHeight / 3; }
    box.scrollIntoView({ block: "nearest" });
  }
  function again(g, n, options, id) {
    for (let k = n + 1; k < n + 100; k++) { const d = g.play(k, options); if ((g.uses(id) ? d.used : d.played).has(id)) { watch(g, k, options, id); return; } }
    $("result").textContent = "No other duel with this card in the next 100.";
  }

  async function locking(work) {
    const locked = [...document.querySelectorAll("main input, main button, main select")].filter((e) => !e.disabled);
    let errors = new Map();
    busy = true;
    locked.forEach((e) => { e.disabled = true; });
    $("errors").hidden = $("last").hidden = $("used").hidden = $("watch").hidden = true;
    $("result").className = "";
    try { errors = await work(); } catch (e) {
      game = null;
      $("result").textContent = "The engine stopped: " + (e.message || e);
      $("result").className = "bad";
    } finally {
      busy = false;
      locked.forEach((e) => { e.disabled = false; });
      canRun();
    }
    $("errors").replaceChildren(...[...errors].map(([why, times]) => make("li", { textContent: `${why} (${plural(times, "duel")})` })));
    $("errors").hidden = !errors.size;
  }
  const amount = () => { const n = Math.min(500, Math.max(1, Math.floor(Number($("rounds").value)) || 1)); $("rounds").value = n; return n; };
  function tryCard(id) {
    $("seats").value = "game";
    $("try-section").scrollIntoView({ block: "start" });
    return locking(() => runGame(150, true, id));
  }

  async function run() {
    if (original()) { await locking(() => runGame(amount(), $("fill").checked, null)); return; }
    const ids = mine().filter(([c]) => !c.token && states[c.id].state === "deck").map(([c]) => c.id), bytes = merged;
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
  const editing = () => !$("editor").hidden || !$("pack").hidden || !$("ban").hidden || !$("deck").hidden || !$("person").hidden || !$("event").hidden || !$("style").hidden;
  $("file").onchange = async (e) => { const list = [...e.target.files]; e.target.value = ""; await addFiles(list); };
  $("folder").onchange = async (e) => {
    const list = [...e.target.files];
    e.target.value = "";
    if (list.length) { await add(list[0].webkitRelativePath.split("/")[0], readFolder(list)); }
  };
  ["dragenter", "dragover"].forEach((t) => document.addEventListener(t, (e) => { if (e.dataTransfer && [...e.dataTransfer.types].includes("Files")) { e.preventDefault(); document.body.classList.toggle("over", !editing()); } }));
  ["dragleave", "drop"].forEach((t) => document.addEventListener(t, () => document.body.classList.remove("over")));
  document.addEventListener("drop", (e) => {
    if (!e.dataTransfer || !e.dataTransfer.files.length) { return; }
    e.preventDefault();
    if (editing()) { return; }
    const list = [...e.dataTransfer.files], good = list.filter((f) => /\.(zip|tfcards)$/i.test(f.name));
    if (good.length < list.length) { say("Drop a .zip or a .tfcards file. For a folder use the button.", true); }
    addFiles(good);
  });
  $("run").onclick = run;
  $("seats").onchange = canRun;

  // ---- the author's own disc, if he wants to give it (disc.js)
  const WITHOUT = "Optional: with the .iso of your game, or a .zip of its files, the builders have its own texts, values, pictures and figures of the characters, also offline. It stays in this browser.";
  const aboutDisc = async (words) => { const d = await TFDisc.facts(); $("disc-drop").hidden = !d; $("disc-said").textContent = words && d && !(await TFDisc.busts()).length ? words + " It has no figures of the characters." : words || (d ? `Your disc is used: ${d.cards.size} cards with the texts and values of the game.` : WITHOUT); };
  $("disc").onchange = async (e) => {
    const [file] = e.target.files;
    e.target.value = "";
    if (!file) { return; }
    $("disc-said").textContent = "Reading the disc…";
    TFRoom.forget();
    try { const got = await TFDisc.take(file); learnFirst(); await aboutDisc(`Your disc is used: ${got.cards} cards with the texts and values of the game` + (got.decks ? `, the decks of ${got.decks} characters` : "") + (await TFDisc.rooms() ? " and the rooms of the map." : ".") + (got.stored ? "" : " This browser does not keep it: give it again the next time.")); }
    catch (error) { await aboutDisc(error.message || String(error)); }
    document.dispatchEvent(new Event("tf-disc"));          // the form that is open draws again
  };
  $("disc-drop").onclick = async () => { await TFDisc.drop(); learnFirst(); TFRoom.forget(); await aboutDisc(); document.dispatchEvent(new Event("tf-disc")); };
  aboutDisc();
  const patchOf = (name) => patches.find((p) => p.name === name);
  globalThis.TFCards = {
    subscribe: (f) => { drawn.add(f); return () => drawn.delete(f); }, get: () => now,
    edit: (id) => { if (id === null) { edit(null, null); return; } const x = mine().find(([c]) => c.id === id); if (x) { edit(x[2], id); } },
    editGame, edited: edits,
    tryCard: (id) => { TFCreator.go("try"); return tryCard(id); }, newPack: () => editPack(null, null),
    gamePacks: async () => (await TFDisc.packs()).map((p) => { const made = myPacks().find(([x]) => x.replaces === p.number); return { ...p, changed: Boolean(made), now: made ? made[0] : null }; }),
    editGamePack: async (number) => { const made = myPacks().filter(([x]) => x.replaces === number).pop(); if (made) { editPack(...made); return; } const p = (await TFDisc.packs()).find((x) => x.number === number); if (p) { editPack(null, null, TFPackEditor.ofGame(p)); } },
    newBan: () => editBan(null, null), newDeck: () => editDeck(null, null), newEvent: () => editEvent(null, null), newStyle: (kind = "full") => editStyle({ id: "", name: "", kind, drawn: true, open: true, condition: [], own: true }, null), newPerson: () => editPerson(null, null),
    gamePeople: () => TFPersonEditor.ofGame().map(([n, name]) => [n, name, myPeople().some(([x]) => x.changes && x.like === n)]),
    changePerson: (n) => { const made = myPeople().find(([x]) => x.changes && x.like === n); if (made) { editPerson(...made); } else { editPerson(null, null, true, n); } },
    faceOf: async (n) => { const his = (await TFDisc.busts()).find(([k]) => k === n); if (his) { return TFView.face(TFView.bust(await TFDisc.bust(his[1])), 96); } const s = await TFDisc.sprite(n); return s ? s(1) : null; },
    turn: (name, on) => turn(patchOf(name), on), download: (name) => download(patchOf(name)), rename: async (name, to) => { const why = await rename(patchOf(name), to); if (!why) { refresh(); } return why; },
    remove: async (name) => { await dropPatch(name); say(name + " removed."); refresh(); },
  };
  TFCreator.start();

  (async () => {
    $("file").disabled = $("folder").disabled = true;
    engine = await createSolo();
    sample = TFPatch.decode(Uint8Array.from(atob(TF_SAMPLE), (c) => c.charCodeAt(0)));
    await store.open();
    await TFFace.ready.catch(() => {});                 // without its graphics the page still works
    const lost = [];
    for (const p of (await store.all()).sort((a, b) => a.order - b.order)) {
      try { patches.push({ ...p, opened: TFPatch.open(p.files) }); } catch (e) { lost.push(p.name + ": " + e.message); }
    }
    $("file").disabled = $("folder").disabled = false;
    say(lost.length ? "A stored patch cannot be read. " + lost.join("; ") : store.db ? "" : "This browser does not store data here: patches stay until you close the page.", lost.length > 0);
    refresh();
    ready();
    learnFirst();
    document.body.dataset.ready = "1";
  })().catch((e) => say("The page could not start: " + (e.message || e), true));
})();
