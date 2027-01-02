/* TFCreator: the frame of TF-Patch Creator, in React (third_party/react): the sections at the top, and in each what the author has: cards, decks, booster packs,
 * characters, events, patches. What there is comes from cards.js (TFCards), which also opens the forms; this file changes nothing by itself.
 *
 *   TFCreator.go(page)      page: "cards", "decks", "packs", "banlists", "people", "events", "styles", "patches", "try". With a form open it asks that form to close first
 *   TFCreator.tilt(element) an element that turns a little towards the pointer
 *   TFCreator.folders(nav, root, key)   the panels of a form (data-folder, data-name) as a tree at its left, one open at a time; a hidden panel is not in it
 *
 * No build step and no JSX: h(type, props, ...children) makes an element. */
"use strict";
const TFCreator = (() => {
  const { useState, useEffect, useRef, useMemo, useId, useSyncExternalStore } = React, h = React.createElement;
  const $ = (id) => document.getElementById(id);
  const plain = (s) => s.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase();
  const word = (s) => String(s || "").replace(/(^|-)[a-z]/g, (x) => x.toUpperCase());
  const plural = (n, what) => n + " " + what + (n === 1 ? "" : "s");
  const PAGES = [["cards", "Cards"], ["decks", "Decks"], ["packs", "Booster Packs"], ["banlists", "Banlists"], ["people", "Characters"], ["events", "Events"], ["styles", "Styles"]], MORE = [["patches", "Patches"], ["try", "Test duels"]];
  const FORMS = [["editor", "e-cancel"], ["pack", "p-cancel"], ["ban", "b-cancel"], ["deck", "d-cancel"], ["person", "w-cancel"], ["event", "v-cancel"], ["style", "y-cancel"]];
  const RARITY = { common: ["C", "Common"], rare: ["R", "Rare"], super: ["SR", "Super Rare"], ultra: ["UR", "Ultra Rare"], ultimate: ["UtR", "Ultimate Rare"], secret: ["ScR", "Secret Rare"], ghost: ["GR", "Ghost Rare"] }, ORDER = Object.keys(RARITY);
  const rarityOf = (c) => (RARITY[c.rarity] ? c.rarity : "common");
  const still = matchMedia("(prefers-reduced-motion: reduce)");

  // ---- which page: kept in the address, so that the browser's back button works
  const known = (name) => [...PAGES, ...MORE].some(([k]) => k === name);
  const fromHash = () => (known(location.hash.slice(1)) ? location.hash.slice(1) : "cards");
  let page = fromHash(), waiting = null;
  const listeners = new Set();
  function show(name) {
    page = name;
    document.body.dataset.page = name;
    if (location.hash.slice(1) !== name) { history.pushState(null, "", "#" + name); }
    listeners.forEach((f) => f());
  }
  function go(name) {
    const form = FORMS.find(([id]) => !$(id).hidden);
    if (!form) { show(name); return; }
    waiting = name;
    $(form[1]).click();                                    // it closes, or says that there is something to save
    if ($(form[0]).hidden) { show(name); waiting = null; }
  }
  addEventListener("popstate", () => { page = fromHash(); document.body.dataset.page = page; listeners.forEach((f) => f()); });
  const usePage = () => useSyncExternalStore((f) => { listeners.add(f); return () => listeners.delete(f); }, () => page);
  const useAll = () => useSyncExternalStore(TFCards.subscribe, TFCards.get);

  // ---- small parts
  /* Turns towards the pointer. */
  /* Where the pointer is on a card, -0.5 to 0.5: what the foils of Ultimate and Ghost follow (creator.css). Without a pointer they sway by themselves. */
  const LIT = ".c-open, .d-front-face, .lit";
  let held = null;
  addEventListener("pointermove", (m) => {
    const e = m.target.closest ? m.target.closest(LIT) : null;
    if (held && held !== e) { held.classList.remove("held"); if (!held.matches(".c-open")) { held.style.transform = ""; } held = null; }
    if (!e || still.matches) { return; }
    const r = e.getBoundingClientRect(), x = Math.max(-0.5, Math.min(0.5, (m.clientX - r.left) / r.width - 0.5)), y = Math.max(-0.5, Math.min(0.5, (m.clientY - r.top) / r.height - 0.5));
    held = e;
    e.classList.add("held"); e.style.setProperty("--mx", x.toFixed(3)); e.style.setProperty("--my", y.toFixed(3));
    if (!e.matches(".c-open")) { e.style.transform = `perspective(900px) rotateY(${(x * 20).toFixed(1)}deg) rotateX(${(-y * 16).toFixed(1)}deg)`; }
  }, { passive: true });
  function tilt(e) {
    e.addEventListener("pointermove", (m) => {
      if (m.pointerType !== "mouse" || still.matches) { return; }
      const r = e.parentNode.getBoundingClientRect(), x = (m.clientX - r.left) / r.width - 0.5, y = (m.clientY - r.top) / r.height - 0.5;
      e.style.transform = `perspective(900px) rotateY(${(x * 22).toFixed(1)}deg) rotateX(${(-y * 18).toFixed(1)}deg) scale(1.05)`;
    });
    e.addEventListener("pointerleave", () => { e.style.transform = ""; });
  }
  const useTilt = () => { const ref = useRef(null); useEffect(() => { if (ref.current) { tilt(ref.current); } }, []); return ref; };

  /* A field to write in, with the choices that fit below it. options: [[value, words, small words]]; free: what is written counts too, as in a search. */
  function Combo({ label, options, value, onChange, onType, text, placeholder, free, className, id }) {
    const [open, setOpen] = useState(false), [typed, setTyped] = useState(null), [at, setAt] = useState(0), list = useId(), box = useRef(null);
    const chosen = options.find(([v]) => v === value), shown = typed !== null ? typed : free ? text : chosen && value !== "" ? chosen[1] : "";
    const want = plain(typed !== null || free ? shown : ""), hits = useMemo(() => {
      const all = options.filter(([, w, s]) => plain(w + " " + (s || "")).includes(want));
      return (want ? all.sort((a, b) => Number(plain(b[1]).startsWith(want)) - Number(plain(a[1]).startsWith(want))) : all).slice(0, free ? 8 : 200);
    }, [options, want, free]);
    const close = () => { setOpen(false); setTyped(null); setAt(0); };
    const take = (o) => { close(); onChange(o[0], o[1]); };
    const visible = open && hits.length > 0 && !(free && !want);
    useEffect(() => { const e = visible && box.current && box.current.querySelector("[data-on]"); if (e) { e.scrollIntoView({ block: "nearest" }); } }, [at, visible]);
    const keys = (e) => {
      if (e.key === "ArrowDown" || e.key === "ArrowUp") { e.preventDefault(); if (!open) { setOpen(true); return; } setAt((at + (e.key === "ArrowDown" ? 1 : -1) + hits.length) % Math.max(1, hits.length)); }
      else if (e.key === "Enter" && visible) { e.preventDefault(); take(hits[Math.min(at, hits.length - 1)]); }
      else if (e.key === "Escape" && open) { e.stopPropagation(); close(); }
    };
    return h("div", { className: "combo-box " + (className || ""), ref: box, onBlur: (e) => { if (!box.current.contains(e.relatedTarget)) { close(); } } },
      h("input", { id, type: "text", role: "combobox", autoComplete: "off", spellCheck: false, "aria-label": label, "aria-expanded": visible, "aria-controls": list, "aria-autocomplete": "list", placeholder: placeholder || label, value: shown, "data-set": value ? "" : undefined,
        onFocus: (e) => { e.target.select(); if (!free) { setOpen(true); } }, onClick: () => setOpen(true), onKeyDown: keys,
        onChange: (e) => { setTyped(free ? null : e.target.value); setAt(0); setOpen(true); if (onType) { onType(e.target.value); } } }),
      visible && h("ul", { className: "combo-list", role: "listbox", id: list, "aria-label": label }, hits.map((o, i) => h("li", { key: o[0], role: "option", "aria-selected": o[0] === value, "data-on": i === Math.min(at, hits.length - 1) ? "" : undefined,
        onPointerDown: (e) => { e.preventDefault(); take(o); }, onPointerEnter: () => setAt(i) }, h("span", null, o[1]), o[2] && h("small", null, o[2])))));
  }
  const Rarity = ({ of }) => h("span", { className: "rar rar-" + of, title: RARITY[of][1] }, RARITY[of][0]);
  const Search = ({ value, onType, options, label }) => h("div", { className: "search" }, h("svg", { viewBox: "0 0 20 20", width: 18, height: 18, fill: "none", stroke: "currentColor", strokeWidth: 2, "aria-hidden": true }, h("circle", { cx: 8, cy: 8, r: 5.5 }), h("path", { d: "m12.5 12.5 5 5" })),
    h(Combo, { label, free: true, options, text: value, value: "", onType, onChange: (_v, words) => onType(words) }), value && h("button", { type: "button", className: "ghost clear", "aria-label": "Clear the search", onClick: () => onType("") }, "×"));
  const Empty = ({ title, children }) => h("div", { className: "empty" }, h("h2", null, title), h("p", { className: "muted" }, children));
  const Head = ({ title, children }) => h("header", { className: "c-head" }, h("h1", null, title), h("div", { className: "actions" }, children));

  /* A panel with several words in data-folder is seen with each of them. */
  const watched = new WeakSet();
  function folders(nav, root, first) {
    const panels = [...root.querySelectorAll(":scope > [data-folder]")], draw = () => {
      const there = panels.filter((e) => e.dataset.name && !e.hidden);
      if (!there.some((e) => e.dataset.folder === nav.dataset.open)) { nav.dataset.open = there[0].dataset.folder; }
      const ul = document.createElement("ul");
      ul.append(...there.map((e) => {
        const li = document.createElement("li"), b = Object.assign(document.createElement("button"), { type: "button", textContent: e.dataset.name, onclick: () => { nav.dataset.open = e.dataset.folder; draw(); nav.querySelector("[aria-current]").focus({ preventScroll: true }); if (root.getBoundingClientRect().top < 0) { window.scrollTo(0, 0); } } });
        b.dataset.open = e.dataset.folder;
        if (e.dataset.folder === nav.dataset.open) { b.setAttribute("aria-current", "true"); }
        li.append(b);
        return li;
      }));
      nav.replaceChildren(ul);
      panels.forEach((e) => { e.classList.toggle("off", !e.dataset.folder.split(" ").includes(nav.dataset.open)); });
    };
    nav.dataset.open = first;
    if (!watched.has(nav)) { watched.add(nav); const seen = new MutationObserver(draw); panels.forEach((e) => seen.observe(e, { attributes: true, attributeFilter: ["hidden"] })); }
    draw();
  }

  // ---- a card as the player sees it; the letters of its name shine by its rarity, and so does the picture
  function Face({ c, art, bad }) {
    const canvas = useRef(null), box = useRef(null), [picture, setPicture] = useState(art ? "loading" : "none"), rarity = rarityOf(c);
    useEffect(() => {
      let gone = false;
      TFFace.draw(canvas.current, c, null);
      if (art) {
        setPicture("loading");
        createImageBitmap(new Blob([art.bytes], { type: art.type })).then((image) => { if (!gone) { TFFace.draw(canvas.current, c, image); setPicture("shown"); } }, () => { if (!gone) { setPicture("broken"); } });
      } else { setPicture("none"); }
      return () => { gone = true; };
    }, [c, art]);
    useEffect(() => {
      const e = bad ? null : TFFace.light(rarity, TFFace.name(c), null, picture === "loading" ? null : canvas.current);
      if (e) { box.current.append(e); }
      return () => { if (e) { e.remove(); } };
    }, [c, rarity, bad, picture]);
    return h("span", { className: "c-face", ref: box }, h("canvas", { className: "face", ref: canvas, role: "img", "aria-label": c.name + ", as a card", "data-picture": picture }),
      picture === "broken" && h("span", { className: "bad c-broken" }, "The picture cannot be shown"));
  }
  function CardTile({ x }) {
    const { c, art, why } = x, ref = useTilt(), stat = (n) => (n < 0 ? "?" : n), id = useId();
    const words = [x.kind, ...(c.head[0] === 1 ? [`ATK ${stat(c.atk)}  DEF ${stat(c.def)}`] : []), ...(c.description ? [c.description] : [])].join("\n");
    return h("article", { className: "c-card" + (why ? " not-ready" : "") },
      h("button", { type: "button", className: "c-open", ref, "aria-label": (x.editable ? "Edit " : "") + c.name, "aria-describedby": id, "aria-disabled": x.editable ? undefined : true, onClick: () => { if (x.editable) { TFCards.edit(c.id); } } },
        h(Face, { c, art, bad: Boolean(why) }), why && h("span", { className: "c-why" }, why)),
      h("div", { className: "c-under" }, h(Rarity, { of: rarityOf(c) }), c.replaces && h("span", { className: "rar edited", title: "A card of the game, edited" }, "Edited"), h("h3", { title: c.name }, c.name),
        !why && !c.token && h("button", { type: "button", className: "ghost try", "aria-label": "Try " + c.name + " in a duel", onClick: () => TFCards.tryCard(c.id) }, "Try")),
      h("p", { className: "sr", id }, words + (why ? "\nNot ready: " + why : "\nReady") + (c.token ? "\nA Token: an effect puts it on the field" : "")));
  }

  // ---- Cards
  const FRAMES = [["normal", "Normal Monster"], ["effect", "Effect Monster"], ["fusion", "Fusion Monster"], ["ritual", "Ritual Monster"], ["token", "Token"], ["spell", "Spell"], ["trap", "Trap"]];
  const byName = (a, b) => a.c.name.localeCompare(b.c.name, undefined, { sensitivity: "base", numeric: true }) || (a.c.id < b.c.id ? -1 : 1);
  const down = (f) => (a, b) => f(b) - f(a) || byName(a, b);
  const SORTS = { name: ["Name, A to Z", byName], back: ["Name, Z to A", (a, b) => byName(b, a)], atk: ["ATK, highest first", down((x) => (x.c.head[0] === 1 ? x.c.atk : -9))], def: ["DEF, highest first", down((x) => (x.c.head[0] === 1 ? x.c.def : -9))],
    level: ["Level, highest first", down((x) => (x.c.head[0] === 1 ? x.c.head[4] : -1))], rarity: ["Rarity, best first", down((x) => ORDER.indexOf(rarityOf(x.c)))], kind: ["Kind of card", (a, b) => FRAMES.findIndex(([k]) => k === a.frame) - FRAMES.findIndex(([k]) => k === b.frame) || byName(a, b)],
    problem: ["Not ready first", down((x) => (x.why ? 1 : 0))] };
  const FILTERS = [
    ["frame", "Kind", (x) => [x.frame], (k) => FRAMES.find(([f]) => f === k)[1]], ["attribute", "Attribute", (x) => (x.c.head[0] === 1 ? [TFCompile.tables.ATTRIBUTE[x.c.head[3]]] : []), word], ["race", "Type", (x) => (x.c.head[0] === 1 ? [TFCompile.tables.RACE[x.c.head[2]]] : []), word],
    ["level", "Level", (x) => (x.c.head[0] === 1 ? [String(x.c.head[4])] : []), (k) => "Level " + k], ["rarity", "Rarity", (x) => [rarityOf(x.c)], (k) => RARITY[k][1]], ["archetype", "Archetype", (x) => x.c.archetypes || [], (k) => TFWriter.archetypeLabel(k)],
    ["patch", "Patch", (x) => [x.patch], (k) => k], ["state", "State", (x) => [x.why ? "problem" : "ready"], (k) => (k === "ready" ? "Ready" : "Not ready")]];
  const read = (key, usual) => { try { return JSON.parse(localStorage.getItem(key)) || usual; } catch (e) { return usual; } };
  const keep = (key, value) => { try { localStorage.setItem(key, JSON.stringify(value)); } catch (e) { /* as long as the page is open */ } };
  /* A card of the game to edit: its name and the picture it has. Those that are edited already come first when nothing is written. */
  const GAME = typeof TF_GAME_CARDS === "undefined" ? [] : TF_GAME_CARDS.map(([n, name]) => [n, name, plain(name)]).sort((a, b) => a[1].localeCompare(b[1]));
  function GameCard({ n, name, edited, take, busy }) {
    const ref = useRef(null), [src, setSrc] = useState(null);
    useEffect(() => {
      if (edited) { return undefined; }
      let gone = false;
      const seen = new IntersectionObserver((es) => { if (es.some((e) => e.isIntersecting)) { seen.disconnect(); TFArt.image(n).then((i) => { if (!gone && i) { setSrc(i.src); } }, () => {}); } }, { rootMargin: "200px" });
      seen.observe(ref.current);
      return () => { gone = true; seen.disconnect(); };
    }, [n]);
    return h("li", null, h("button", { type: "button", ref, className: "g-card", disabled: busy, onClick: () => take(n) }, h("span", { className: "g-pic" }, edited ? h(Face, { c: edited.card, art: edited.art }) : src ? h("img", { src, alt: "" }) : null), h("span", { className: "g-name" }, edited ? edited.name : name), edited && h("small", null, "Edited")));
  }
  function GamePicker({ close }) {
    const ref = useRef(null), [search, setSearch] = useState(""), [most, setMost] = useState(60), [busy, setBusy] = useState(false), edited = useMemo(() => TFCards.edited(), []), want = plain(search.trim());
    const found = useMemo(() => GAME.filter(([n, , p]) => !want || p.includes(want) || (edited.has(n) && plain(edited.get(n).name).includes(want)) || String(n) === want).sort((a, b) => (want ? Number(b[2].startsWith(want)) - Number(a[2].startsWith(want)) : Number(edited.has(b[0])) - Number(edited.has(a[0])))), [want, edited]);
    useEffect(() => { if (!ref.current.open) { ref.current.showModal(); } }, []);
    useEffect(() => setMost(60), [want]);
    const take = async (n) => { setBusy(true); await TFCards.editGame(n); close(); };
    return h("dialog", { ref, className: "g-pick", "aria-label": "Edit existing card", onClose: close, onClick: (e) => { if (e.target === ref.current) { close(); } } },
      h("header", null, h("h2", null, "Edit existing card"), h("button", { type: "button", className: "ghost", onClick: close }, "Close")),
      h("input", { type: "text", "aria-label": "Search a card of the game", placeholder: "Name of the card", autoComplete: "off", spellCheck: false, autoFocus: true, value: search, onChange: (e) => setSearch(e.target.value),
        onKeyDown: (e) => { if (e.key === "Enter" && found.length && want) { e.preventDefault(); take(found[0][0]); } } }),
      h("p", { className: "muted", role: "status" }, busy ? "Reading the card…" : plural(found.length, "card")),
      h("ul", { className: "g-list", onScroll: (e) => { const t = e.currentTarget; if (most < found.length && t.scrollTop + t.clientHeight > t.scrollHeight - 400) { setMost(most + 60); } } }, found.slice(0, most).map(([n, name]) => h(GameCard, { key: n, n, name, edited: edited.get(n), take, busy }))));
  }
  /* Somebody of the game, with his face: from the author's disc, else his initials. */
  function GameFace({ n, name, edited, take }) {
    const ref = useRef(null);
    useEffect(() => {
      let on = true;
      const near = new IntersectionObserver((es) => { if (es.some((e) => e.isIntersecting)) { near.disconnect(); TFCards.faceOf(n).then((from) => { if (on && from) { const g = ref.current.getContext("2d"), k = Math.min(96 / from.width, 96 / from.height); g.imageSmoothingEnabled = k < 1; g.clearRect(0, 0, 96, 96); g.drawImage(from, (96 - from.width * k) / 2, 96 - from.height * k, from.width * k, from.height * k); } }, () => {}); } }, { rootMargin: "200px" });
      near.observe(ref.current);
      return () => { on = false; near.disconnect(); };
    }, [n]);
    return h("li", null, h("button", { type: "button", className: "g-card g-who", onClick: () => take(n) }, h("canvas", { ref, width: 96, height: 96, "aria-hidden": true }), h("span", { className: "g-name" }, name), edited && h("small", { className: "muted" }, "Changed")));
  }
  function PersonPicker({ close }) {
    const ref = useRef(null), [search, setSearch] = useState(""), all = useMemo(() => TFCards.gamePeople(), []), want = plain(search.trim()), found = all.filter(([n, name]) => !want || plain(name).includes(want) || String(n) === want);
    const take = (n) => { close(); TFCards.changePerson(n); };
    useEffect(() => { if (!ref.current.open) { ref.current.showModal(); } }, []);
    return h("dialog", { ref, className: "g-pick", "aria-label": "Edit existing character", onClose: close, onClick: (e) => { if (e.target === ref.current) { close(); } } },
      h("header", null, h("h2", null, "Edit existing character"), h("button", { type: "button", className: "ghost", onClick: close }, "Close")),
      h("input", { type: "text", "aria-label": "Search a character of the game", placeholder: "Name of the character", autoComplete: "off", spellCheck: false, autoFocus: true, value: search, onChange: (e) => setSearch(e.target.value),
        onKeyDown: (e) => { if (e.key === "Enter" && found.length && want) { e.preventDefault(); take(found[0][0]); } } }),
      h("p", { className: "muted", role: "status" }, plural(found.length, "character")),
      h("ul", { className: "g-list" }, found.map(([n, name, edited]) => h(GameFace, { key: n, n, name, edited, take }))));
  }
  function Cards({ all, hidden }) {
    const [picking, setPicking] = useState(false), [search, setSearch] = useState(""), [filters, setFilters] = useState({}), [sort, setSort] = useState(() => { const s = read("tf.creator.sort", "name"); return SORTS[s] ? s : "name"; });
    const names = useMemo(() => [...all.cards].sort(byName).map((x) => [x.c.id, x.c.name, x.kind]), [all.cards]);
    const choices = useMemo(() => FILTERS.map(([key, label, of, say]) => [key, label, [...new Set(all.cards.flatMap(of))].filter(Boolean).sort((a, b) => a.localeCompare(b, undefined, { numeric: true })).map((k) => [k, say(k)])]), [all.cards]);
    const used = FILTERS.filter(([key]) => filters[key]), want = plain(search.trim());
    const cards = useMemo(() => all.cards.filter((x) => (!want || plain(x.c.name).includes(want) || plain(x.c.description || "").includes(want) || x.c.password === want) && used.every(([key, , of]) => of(x).includes(filters[key]))).sort(SORTS[sort][1]), [all.cards, want, filters, sort]);
    return h("section", { id: "cards-section", "aria-label": "Cards", hidden },
      h(Head, { title: "Cards" }, h("button", { id: "new", type: "button", className: "main", disabled: !all.ready, onClick: () => TFCards.edit(null) }, "New card"), h("button", { id: "edit-game", type: "button", disabled: !all.ready, onClick: () => setPicking(true) }, "Edit existing card")),
      picking && h(GamePicker, { close: () => setPicking(false) }),
      all.ready && !all.cards.length ? h(Empty, { title: "No cards yet" }, "Create one, or drop a .zip of cards here.") : h(React.Fragment, null,
        h("div", { className: "c-tools" }, h(Search, { label: "Search cards", value: search, onType: setSearch, options: names }),
          h(Combo, { label: "Sort by", className: "sort", value: sort, options: Object.entries(SORTS).map(([k, [w]]) => [k, w]), onChange: (v) => { setSort(v); keep("tf.creator.sort", v); } })),
        h("div", { className: "c-filters" }, choices.filter(([key, , list]) => list.length > 1 || filters[key]).map(([key, label, list]) => h(Combo, { key, label, value: filters[key] || "", options: [["", "Any " + label.toLowerCase()], ...list], onChange: (v) => setFilters({ ...filters, [key]: v }) })),
          h("span", { className: "muted", role: "status" }, cards.length === all.cards.length ? plural(cards.length, "card") : `${cards.length} of ${plural(all.cards.length, "card")}`),
          (used.length > 0 || search) && h("button", { type: "button", className: "ghost", onClick: () => { setFilters({}); setSearch(""); } }, "Clear all")),
        h("div", { id: "cards" }, cards.map((x) => h(CardTile, { key: x.c.id, x }))), all.cards.length > 0 && !cards.length && h(Empty, { title: "No card fits" }, "Clear a filter, or write less in the search.")));
  }

  // ---- boxes in three dimensions
  const useImage = (picture) => { const [url, setUrl] = useState(null); useEffect(() => { if (!picture) { setUrl(null); return undefined; } const u = URL.createObjectURL(new Blob([picture.bytes], { type: picture.type })); setUrl(u); return () => URL.revokeObjectURL(u); }, [picture]); return url; };
  const hue = TFFace.hue;
  function Box({ kind, name, small, why, cover, whole, label, onOpen, children }) {
    return h("article", { className: `c-box ${kind}` + (why ? " not-ready" : "") },
      h("button", { type: "button", className: "c-open", "aria-label": label, onClick: onOpen }, h("span", { className: "solid", style: { "--hue": hue(name) } }, kind === "deckbox" && h("i", { className: "edge" }), kind === "deckbox" && h("i", { className: "lid" }),
        h("span", { className: "front" + (whole ? " whole" : ""), style: cover ? { backgroundImage: `url("${cover}")` } : null }, h("i", { className: "gloss" }), !whole && h("b", null, name)))),
      h("div", { className: "c-words" }, h("h3", null, name), h("p", { className: "muted" }, small), h("p", { className: "sr" }, why ? "" : "Ready"), why && h("p", { className: "bad problem" }, why), children));
  }
  const fits = (want, ...words) => !want || words.some((w) => plain(w || "").includes(want));
  function Shelf({ id, title, label, list, hidden, add, empty, row }) {
    const [search, setSearch] = useState(""), want = plain(search.trim()), found = list.filter((x) => fits(want, x.name, x.small));
    return h("section", { id: id + "-section", "aria-label": title, hidden }, h(Head, { title }, add), !list.length ? h(Empty, { title: empty[0] }, empty[1]) : h(React.Fragment, null,
      list.length > 5 && h("div", { className: "c-tools one" }, h(Search, { label, value: search, onType: setSearch, options: list.map((x) => [x.id, x.name, ""]) })), h("div", { id, className: "c-shelf" }, found.map(row)), !found.length && h(Empty, { title: "Nothing fits" }, "Write less in the search.")));
  }
  const useGamePack = (number) => { const [url, setUrl] = useState(null); useEffect(() => { let on = true; setUrl(null); if (number) { TFDisc.packPicture(number).then((c) => { if (on && c) { setUrl(c.toDataURL()); } }, () => {}); } return () => { on = false; }; }, [number]); return url; };
  /* The packs of the game, from the author's disc: what is in them, and which one to change. */
  function GamePack({ p, take }) {
    const url = useGamePack(p.number), n = p.list.map((l) => new Set(l).size);
    return h("li", null, h("button", { type: "button", className: "g-card g-pack", onClick: () => take(p.number) }, h("span", { className: "g-pic" }, url ? h("img", { src: url, alt: "" }) : null), h("span", { className: "g-name" }, p.name), h("small", { className: "muted" }, `${p.price} DP, ${plural(p.slots, "card")} a pack`),
      h("small", { className: "muted" }, ["Common", "Rare", "Super", "Ultra"].map((w, k) => (n[k] ? `${n[k]} ${w}` : "")).filter(Boolean).join(", ")), p.changed && h("small", null, "Changed")));
  }
  function PackPicker({ close }) {
    const ref = useRef(null), [all, setAll] = useState(null), [search, setSearch] = useState(""), want = plain(search.trim()), names = useMemo(() => new Map(GAME.map(([n, , p]) => [n, p])), []);
    const found = (all || []).filter((p) => !want || plain(p.name).includes(want) || p.list.flat().some((n) => (names.get(n) || "").includes(want)));
    const take = (n) => { close(); TFCards.editGamePack(n); };
    useEffect(() => { if (!ref.current.open) { ref.current.showModal(); } }, []);
    useEffect(() => { let on = true; const read_ = () => TFCards.gamePacks().then((l) => { if (on) { setAll(l); } }, () => { if (on) { setAll([]); } }); read_(); document.addEventListener("tf-disc", read_); return () => { on = false; document.removeEventListener("tf-disc", read_); }; }, []);
    return h("dialog", { ref, className: "g-pick", "aria-label": "Edit existing pack", onClose: close, onClick: (e) => { if (e.target === ref.current) { close(); } } },
      h("header", null, h("h2", null, "Edit existing pack"), h("button", { type: "button", className: "ghost", onClick: close }, "Close")),
      h("input", { type: "text", "aria-label": "Search a pack of the game", placeholder: "Name of a pack, or of a card in it", autoComplete: "off", spellCheck: false, autoFocus: true, value: search, onChange: (e) => setSearch(e.target.value) }),
      h("p", { className: "muted", role: "status" }, !all ? "Reading the disc…" : all.length ? plural(found.length, "pack") : "The packs of the game are read from your disc. If you gave it before this page knew them, add it once more."),
      all && !all.length ? h("div", null, h("label", { htmlFor: "disc", className: "pick" }, "Add your disc")) : h("ul", { className: "g-list" }, found.map((p) => h(GamePack, { key: p.number, p, take }))));
  }
  function PackBox({ x }) { const mine = useImage(x.picture), real = useGamePack(x.picture ? 0 : x.replaces), own = mine || real, card = useImage(x.picture || x.replaces ? null : x.art); return h(Box, { kind: "packbox", name: x.name, small: x.small, why: x.why, cover: own || card, whole: Boolean(own), label: "Edit " + x.name, onOpen: x.open }); }
  function DeckBox({ x, seen }) {
    const own = useImage(x.cover && x.cover.art), [game, setGame] = useState(null);
    useEffect(() => {                                      // a card of the game: its picture from the web or the author's disc, only when the page is seen
      let gone = false;
      if (seen && !(x.cover && x.cover.art)) { x.gameCover().then((src) => { if (!gone) { setGame(src); } }, () => {}); }
      return () => { gone = true; };
    }, [seen, x]);
    return h(Box, { kind: "deckbox", name: x.name, small: x.small, why: x.why, cover: own || game, label: "Edit " + x.name, onOpen: x.open }, h("button", { type: "button", className: "ghost", title: x.copyTitle || "The same cards for another character", "aria-label": "Copy " + x.name, disabled: !x.copy, onClick: x.copy }, "Copy"));
  }

  // ---- characters and events
  function Person({ x }) {
    const face = useImage(x.figure || x.face), ref = useTilt();
    return h("article", { className: "c-person" + (x.why ? " not-ready" : "") }, h("button", { type: "button", className: "c-open", ref, "aria-label": "Edit " + x.name, onClick: x.open }, h("span", { className: "portrait" + (x.figure ? " whole" : ""), style: { "--hue": hue(x.name), ...(face ? { backgroundImage: `url("${face}")` } : {}) } }, !face && h("b", null, x.name.slice(0, 1))), h("span", { className: "plate" }, x.name)),
      h("p", { className: "muted" }, x.small), x.why ? h("p", { className: "bad problem" }, x.why) : h("p", { className: "sr" }, "Ready"), h("button", { type: "button", className: "ghost", "aria-label": "New deck of " + x.name, onClick: x.newDeck }, "New deck"));
  }
  const EventRow = ({ x }) => h("article", { className: "c-event" + (x.why ? " not-ready" : "") }, h("button", { type: "button", className: "c-open", "aria-label": "Edit " + x.name, onClick: x.open }, h("span", { className: "when" }, x.when), h("span", { className: "what" }, h("b", null, x.name), h("span", { className: "muted" }, x.small), x.why ? h("span", { className: "bad problem" }, x.why) : h("span", { className: "sr" }, "Ready"))));

  // ---- patches: switched on and off, renamed, downloaded, removed
  function Patch({ p }) {
    const [name, setName] = useState(null), [why, setWhy] = useState("");
    if (name !== null) {
      return h("li", null, h("form", { className: "rename", onSubmit: async (e) => { e.preventDefault(); const no = await TFCards.rename(p.name, e.target.elements.name.value); if (no) { setWhy(no); } else { setName(null); setWhy(""); } } },
        h("input", { type: "text", name: "name", defaultValue: name, maxLength: 60, autoFocus: true, "aria-label": "Name of the patch and of its .zip", onFocus: (e) => e.target.select() }), h("span", { className: "muted" }, ".zip"), h("button", { type: "submit", className: "main" }, "Save name"), h("button", { type: "button", className: "ghost", onClick: () => { setName(null); setWhy(""); } }, "Cancel"), h("span", { className: "bad" }, why)));
    }
    return h("li", null, h("label", null, h("input", { type: "checkbox", className: "switch", checked: p.on, onChange: (e) => TFCards.turn(p.name, e.target.checked) }), h("span", null, p.name, h("span", { className: "muted" }, p.small))),
      h("div", { className: "actions" }, h("button", { type: "button", className: "ghost", "aria-label": "Rename " + p.name, onClick: () => setName(p.name) }, "Rename"), p.zip && h("button", { type: "button", className: "ghost", "aria-label": "Download " + p.name, onClick: () => TFCards.download(p.name) }, "Download"),
        h("button", { type: "button", className: "ghost", "aria-label": "Remove " + p.name, onClick: () => TFCards.remove(p.name) }, "Remove")), p.refused.length > 0 && h("ul", { className: "notes" }, p.refused.map((r, i) => h("li", { key: i }, r))));
  }
  const Patches = ({ all, hidden }) => h("section", { id: "patches-section", "aria-label": "Patches", hidden }, h(Head, { title: "Patches" }, h("button", { type: "button", disabled: !all.ready, onClick: () => $("file").click() }, "Import .zip"), h("button", { type: "button", disabled: !all.ready, onClick: () => $("folder").click() }, "Import folder")),
    h("p", { className: "muted c-lead" }, "A patch is a .zip of cards, booster packs, banlists, characters, their decks and events. Download it and install it from the Cards menu of the game. Everything stays in this browser."),
    all.patches.length ? h("ul", { id: "patches", className: "panel" }, all.patches.map((p) => h(Patch, { key: p.name, p }))) : h("ul", { id: "patches", hidden: true }), !all.patches.length && h(Empty, { title: "No patches yet" }, "What you make goes into one. You can also drop a .zip here."), all.patches.length > 1 && h("p", { className: "help", id: "order-note" }, "When two patches have a card with the same id, the lower one in the list wins."));

  function Top({ all }) {
    const now = usePage(), button = ([key, name]) => h("button", { key, type: "button", "aria-current": now === key ? "page" : undefined, onClick: () => go(key) }, name);
    return h(React.Fragment, null, h("strong", { className: "c-brand" }, h("b", null, "TF"), "-Patch Creator"), h("nav", { className: "c-pages", "aria-label": "Sections" }, PAGES.map(button)), h("nav", { className: "c-more", "aria-label": "Patches and tests" }, MORE.map(button), h("a", { href: "https://syruskyury.github.io/tagforce-decomp/lua/", target: "_blank", rel: "noopener" }, "Lua reference")));
  }
  /* What the player can wear. */
  function StyleTile({ x, seen }) {
    const view = useRef(null), ref = useTilt(), [there, setThere] = useState(false);
    useEffect(() => {
      let gone = false;
      if (seen) { TFStyleEditor.picture(x.style).then((look) => { if (gone || !look || !view.current) { return; } const g = view.current.getContext("2d"); g.imageSmoothingEnabled = false; g.clearRect(0, 0, 102, 192); g.drawImage(look(1), 0, 0, 102, 192); setThere(true); }, () => {}); }
      return () => { gone = true; };
    }, [seen, x]);
    return h("article", { className: "c-person c-style" + (x.why ? " not-ready" : "") }, h("button", { type: "button", className: "c-open", ref, "aria-label": "Edit " + x.name, onClick: x.open }, h("span", { className: "portrait", style: { "--hue": hue(x.name) } }, h("canvas", { ref: view, width: 102, height: 192, hidden: !there }), !there && h("b", null, x.name.slice(0, 1))), h("span", { className: "plate" }, x.name)),
      h("p", { className: "muted" }, x.small), x.why && h("p", { className: "bad problem" }, x.why), x.own && h("span", { className: "rar edited" }, x.drawn ? "Yours" : "Changed"));
  }
  /* What the girl of the card shop says when he looks at the styles. */
  const SHE = [["enter", "When he comes to the styles"], ["sale", "When he comes and something is special"], ["bought", "When he has bought one"], ["poor", "When he has too few DP"]];
  function ShopWords({ shop }) {
    const [says, setSays] = useState(shop.says);
    useEffect(() => setSays(shop.says), [shop]);
    return h("details", { id: "shop-words", className: "panel" }, h("summary", null, "What the girl of the shop says" + (shop.own ? " (changed)" : "")),
      h("form", { onSubmit: (e) => { e.preventDefault(); shop.save(says); } }, SHE.map(([k, label]) => h("label", { key: k }, label, h("textarea", { rows: 2, maxLength: 127, name: k, value: says[k], onChange: (e) => setSays({ ...says, [k]: e.target.value }) }))),
        h("p", { className: "help" }, "Empty: what the game has."), h("button", { type: "submit", className: "main" }, "Save")));
  }
  function Styles({ all, hidden }) {
    const list = all.styles || [], group = (title, kind, about) => h(React.Fragment, null, h("h3", { className: "c-group" }, title), h("p", { className: "muted c-lead" }, about), h("div", { className: "c-shelf" }, list.filter((x) => x.style.kind === kind).map((x) => h(StyleTile, { key: x.id, x, seen: !hidden }))));
    return h("section", { id: "styles-section", "aria-label": "Styles", hidden }, h(Head, { title: "Styles" }, h("button", { id: "new-style", type: "button", className: "main", disabled: !all.ready, onClick: () => TFCards.newStyle() }, "New piece or outfit")), h("p", { className: "muted c-lead" }, "What the player can wear: he chooses it in the game, in the PDA under Style. New piece or outfit adds a head, hair, clothes or a whole outfit that you have drawn. Open one to say how he gets it: from the start, by what he does, or for DP in the card shop. With your disc you see them here."), all.shop && h(ShopWords, { shop: all.shop }),
      h("div", { id: "styles" }, group("Whole outfits", "full", "Worn as they are: nothing of them is combined."), group("Heads", "head", "With their hair, in ten colours. They go with all clothes."), group("Clothes", "clothes", "They go with all heads."), list.some((x) => x.style.kind === "hair") && group("Hair", "hair", "Yours, for every head in place of its own.")));
  }
  function Home() {
    const [picking, setPicking] = useState(false), [packing, setPacking] = useState(false);
    const all = useAll(), now = usePage(), off = !all.ready;
    const make = (id, words, run, main) => h("button", { id, type: "button", className: main ? "main" : "", disabled: off, onClick: run }, words);
    return h(React.Fragment, null, h(Cards, { all, hidden: now !== "cards" }),
      h(Shelf, { id: "decks", title: "Decks", label: "Search decks", hidden: now !== "decks", list: all.decks, empty: ["No decks yet", "A deck that a character plays, on some days of the story or in an event."], add: make("new-deck", "New deck", () => TFCards.newDeck(), true), row: (x) => h(DeckBox, { key: x.id, x, seen: now === "decks" }) }),
      h(Shelf, { id: "packs", title: "Booster Packs", label: "Search booster packs", hidden: now !== "packs", list: all.packs, empty: ["No booster packs yet", "They are sold in the shop of the game, on the second page of the shelf."], add: [h(React.Fragment, { key: "p" }, make("edit-pack", "Edit existing pack", () => setPacking(true)), make("new-pack", "New booster pack", () => TFCards.newPack(), true))], row: (x) => h(PackBox, { key: x.id, x }) }),
      h(Shelf, { id: "banlists", title: "Banlists", label: "Search banlists", hidden: now !== "banlists", list: all.banlists, empty: ["No banlists", ""], add: make("new-ban", "New banlist", () => TFCards.newBan(), true), row: (x) => h(DeckBox, { key: x.id, x: { ...x, copyTitle: "A new banlist with the same cards" }, seen: now === "banlists" }) }),
      packing && h(PackPicker, { close: () => setPacking(false) }),
      picking && h(PersonPicker, { close: () => setPicking(false) }),
      h(Shelf, { id: "people", title: "Characters", label: "Search characters", hidden: now !== "people", list: all.people, empty: ["No characters yet", "Duelists of your own, in the list of the game, in Free Duel and in the story."], add: [h(React.Fragment, { key: "p" }, make("change-person", "Edit existing character", () => setPicking(true)), make("new-person", "New character", () => TFCards.newPerson(false), true))], row: (x) => h(Person, { key: x.id, x }) }),
      h(Shelf, { id: "events", title: "Events", label: "Search events", hidden: now !== "events", list: all.events, empty: ["No events yet", "Scenes of the story, on some of its days, with your characters and those of the game."], add: make("new-event", "New event", () => TFCards.newEvent(), true), row: (x) => h(EventRow, { key: x.id, x }) }),
      h(Styles, { all, hidden: now !== "styles" }),
      h(Patches, { all, hidden: now !== "patches" }));
  }

  function start() {
    document.body.dataset.page = page;
    ReactDOM.createRoot($("shell")).render(h(Top, { all: null }));
    ReactDOM.createRoot($("home")).render(h(Home));
  }
  /* cards.js: a form was closed. where: the page of what it made. */
  function closed(where) { const to = waiting || where; waiting = null; show(to); }
  return { start, go, closed, tilt, folders, page: () => page };
})();
