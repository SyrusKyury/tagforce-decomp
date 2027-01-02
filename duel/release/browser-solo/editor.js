/* The card editor of cards.html: one card at a time, as fields instead of files.
 *
 *   TFEditor.open(start, host)    start: { card, scripts: [[name, text]], art: { type, bytes } | null, clips: { moment: bytes }, isNew }
 *     host.check(draft)           -> { why } where why is null when the engine accepts the card; called while the author types
 *     host.preview(draft, why)    -> an element that shows the card
 *     host.save(draft)            -> Promise; rejects with a message that stays on screen
 *     host.archetypes()           -> the archetypes of those cards, to offer them while the author types
 *     host.taken()                -> a promise of the passwords of the game's cards, as strings
 *     host.asked()                -> those their effects and materials ask for
 *     host.cards()                -> [[id, name]] of the monsters that can be named as materials
 *     host.tokens()               -> [[id, name]] of the Token cards, for the action that Summons one
 *     host.remove(), host.close()
 *   draft: { card, scripts, art, files } where files are the files of the card folder, paths relative to it
 *
 * What the fields do not know (other abilities, distribution, scripts written by hand) is kept as it is. */
"use strict";
const TFEditor = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const title = (s) => s.replace(/(^|-)[a-z]/g, (x) => x.toUpperCase());
  const F = TFCompile.tables.SCHEMA.fields, SUBTYPES = TFCompile.tables.SCHEMA.subtypes_by_family;
  const LEVEL = /^([1-9]|1[0-2])$/;
  const MAX_EFFECTS = 8, BIG_PICTURE = 1024, KEEP_BYTES = 3 * 1024 * 1024;

  const videos = TFClip.panel($("e-clips"), () => { $("e-message").textContent = ""; changed(); });
  let host, card, scripts, art, isNew, ownId, dirty = false, timer = 0, next = 0;

  /* set: which icons (TFFace.icon) the values have. The button shows the chosen option with its icon where a browser can. */
  const iconOrRoom = (set, value, where) => TFFace.icon(set, value, where) || make("i", { className: "ico" });
  const options = (select, list, chosen, set, where) => {
    // in a list where some have an icon the others keep its room, so that the words stay in line
    const some = set && list.some(([value]) => TFFace.icon(set, value, where));
    const icons = (value) => (some ? [iconOrRoom(set, value, where)] : []);
    const one = ([value, label]) => make("option", { value, selected: value === chosen }, ...icons(value), label), parts = [];
    for (const x of list) {                              // [value, label, group]
      const last = parts[parts.length - 1];
      if (!x[2]) { parts.push(one(x)); }
      else if (last && last.label === x[2]) { last.append(one(x)); }
      else { parts.push(make("optgroup", { label: x[2] }, one(x))); }
    }
    select.replaceChildren(make("button", { type: "button" }, document.createElement("selectedcontent")), ...parts);
  };

  // ---- the card table from the fields
  function read() {
    const kind = $("e-type").value, old = card, category = $("e-category").value;
    card = { ...(old.schema ? { schema: old.schema } : {}), id: $("e-id").value.trim(), name: $("e-name").value.trim(), description: $("e-text").value.trim(), type: kind };
    const archetypes = $("e-archetypes").value.split(",").map(TFWriter.archetype).filter(Boolean);
    if (kind === "monster") {
      const stat = (id) => { const v = $(id).value.trim(); return v === "?" ? "?" : /^\d+$/.test(v) ? Number(v) : v; };
      Object.assign(card, { race: $("e-race").value, attribute: $("e-attribute").value, level: LEVEL.test($("e-level").value.trim()) ? Number($("e-level").value) : $("e-level").value.trim(), atk: stat("e-atk"), def: stat("e-def") });
      const other = (old.abilities || []).filter((a) => !["normal", "effect", "fusion", "ritual", ...Object.keys(TFWriter.CLASSES)].includes(a));
      if (category === "main" && $("e-class").value) { other.push($("e-class").value); }
      const hasEffect = scripts.some((s) => s.name.startsWith("effect-"));
      const abilities = [...(category === "fusion" || category === "ritual" ? [category] : []), ...(hasEffect || (category === "main" && $("e-class").value) ? ["effect"] : []), ...other];
      card.abilities = abilities.length ? abilities : ["normal"];
      const summon = { ...(old.summon || {}) };
      const way = category === "main" ? $("e-summon").value : "normal";
      if (way !== "written") {
        delete summon.normal; delete summon.set; delete summon.special;
        if (way === "own" || way === "effect") { summon.normal = false; }
        if (way === "own") { summon.special = "restricted"; }
        if (category === "fusion" && $("e-exclusive").checked) { summon.special = "exclusive"; }
      }
      if (category === "token") { card.token = true; }
      else if (Object.keys(summon).length) { card.summon = summon; }
    } else { card.subtype = $("e-subtype").value; }
    if (kind === "monster" && category !== "token" && $("e-frame").value) { card.frame = $("e-frame").value; }
    if ($("e-rarity").value !== "common") { card.rarity = $("e-rarity").value; }
    if (old.replaces) { card.replaces = old.replaces; }
    if ($("e-copies").value !== "3" && !card.token && !card.replaces) { card.copies = Number($("e-copies").value); }
    if ($("e-counters").value.trim()) { card.counters_max = Number($("e-counters").value); }
    if (!card.token && !card.replaces) {
      if ($("e-password").value.trim()) { card.password = $("e-password").value.trim(); }
      if ($("e-obtain").value === "found") { card.obtain = "found"; }
    }
    if (archetypes.length) { card.archetypes = [...new Set(archetypes)]; }
    if (old.names && old.names.length && !card.token) { card.names = old.names; }
    const filters = tickedFilters();
    if (filters.length) { card.filters = filters; }
    if (old.distribution) { card.distribution = old.distribution; }
  }

  /* The number of the card whose effect it uses; what cannot be read stays as it is, for the message at Save. */
  function donorNumber() { if (card.replaces && $("e-keep").checked) { return String(card.replaces); } const text = $("e-donor").value.trim(), found = cardOf(text, []); return found ? String(found.original) : text; }

  function draft() {
    const encoder = new TextEncoder(), files = [{ path: "card.toml", bytes: encoder.encode(TFWriter.toToml(card)) }];
    scripts.forEach((s) => files.push({ path: s.name, bytes: encoder.encode(s.text) }));
    if (art) { files.push({ path: art.type === "image/png" ? "artwork.png" : "artwork.jpg", bytes: art.bytes }); }
    files.push(...videos.files());
    const donor = donorNumber();
    if (($("e-type").value === "monster" || donor === String(card.replaces)) && donor !== "") { files.push({ path: "original-effect.txt", bytes: encoder.encode(donor + "\n") }); }
    return { card, art, files };
  }

  function show() {
    const now = draft();
    let why;
    try { why = host.check(now).why; } catch (e) { why = e.message || String(e); }
    $("e-preview").replaceChildren(host.preview(now, why));
    wrong = why || "";
    drawTree();
    scripts.filter((s) => s.editor).forEach((s) => {   // the engine's message begins with the file and the line
      const at = why && why.startsWith(s.name + ":") ? /^:(\d+)?:? *(.*)/s.exec(why.slice(s.name.length)) : null;
      s.editor.problem(at ? Number(at[1]) || 1 : 0, at ? at[2] : "");
    });
    $("e-toml").textContent = TFWriter.toToml(card);
  }

  // ---- archetypes: the known ones are offered, any other name is as good
  const ownArchetypes = () => $("e-archetypes").value.split(",").map(TFWriter.archetype).filter(Boolean);
  const cardArchetypes = () => new Set(host.archetypes ? host.archetypes() : []);
  const ofGame = (name) => TFWriter.ARCHETYPES.includes(name);
  /* What the author is typing -> [[name, where it comes from]]: first the names that begin with it, then those with a word that does, then the rest. */
  function findArchetypes(typed, except, mine) {
    const query = TFWriter.archetype(typed), rank = (name) => (name.startsWith(query) ? 0 : name.includes("-" + query) ? 1 : name.includes(query) ? 2 : 3);
    const found = [...new Set([...mine, ...TFWriter.ARCHETYPES])].filter((name) => !except.includes(name) && rank(name) < 3)
      .sort((a, b) => rank(a) - rank(b) || mine.has(b) - mine.has(a) || a.localeCompare(b));
    const list = found.map((name) => [name, mine.has(name) ? (ofGame(name) ? "yours and the game's" : "yours") : "the game's"]);
    if (/^[a-z]/.test(query) && !except.includes(query) && !found.includes(query)) { list.push([query, "new"]); }
    return list;
  }
  /* Suggestions under a text field. several: the field holds a list with commas, and they are about the part with the cursor. taken(): after a choice. */
  /* source: other things than archetypes: { label, find(typed) -> [[text for the field, what stands beside it]] }. */
  function suggest(input, several, taken, source) {
    const list = make("ul", { hidden: true, id: "e-list-" + next++, popover: "manual" });
    let shown = [], at = -1;
    list.setAttribute("role", "listbox");
    list.setAttribute("aria-label", source ? source.label : "Archetypes");
    const wordsOf = (name) => (source ? name : TFWriter.archetypeLabel(name));
    Object.entries({ role: "combobox", "aria-autocomplete": "list", "aria-expanded": "false", "aria-controls": list.id }).forEach(([k, v]) => input.setAttribute(k, v));
    const part = () => {                               // where the part with the cursor begins and ends
      if (!several) { return [0, input.value.length]; }
      const cursor = input.selectionStart, end = input.value.indexOf(",", cursor);
      return [input.value.lastIndexOf(",", cursor - 1) + 1, end < 0 ? input.value.length : end];
    };
    /* Above everything, as the lists of select_search.js. */
    const place = () => {
      const r = input.getBoundingClientRect(), below = innerHeight - r.bottom - 8, above = r.top - 8, up = below < 220 && above > below;
      list.style.cssText = `min-width:${Math.max(230, r.width)}px;max-height:${Math.max(90, Math.min(268, up ? above : below))}px;${up ? `bottom:${innerHeight - r.top + 4}px` : `top:${r.bottom + 4}px`}`;
      list.style.left = Math.max(8, Math.min(r.left, innerWidth - list.offsetWidth - 8)) + "px";
    };
    const follow = (e) => { if (!list.contains(e.target)) { place(); } };
    const shut = () => { removeEventListener("scroll", follow, true); if (list.matches(":popover-open")) { list.hidePopover(); } list.hidden = true; };
    const hide = () => { shut(); at = -1; input.setAttribute("aria-expanded", "false"); input.removeAttribute("aria-activedescendant"); };
    const mark = (n) => {
      at = n;
      [...list.children].forEach((o, i) => o.setAttribute("aria-selected", String(i === at)));
      if (at >= 0) { input.setAttribute("aria-activedescendant", list.children[at].id); list.children[at].scrollIntoView({ block: "nearest" }); }
      else { input.removeAttribute("aria-activedescendant"); }
    };
    const take = ([name]) => {
      const [from, to] = part(), label = wordsOf(name);
      if (several) {
        const before = input.value.slice(0, from), after = input.value.slice(to);
        input.value = before + (before ? " " : "") + label + (after || ", ");
        const cursor = input.value.length - after.length;
        input.setSelectionRange(cursor, cursor);
      } else { input.value = label; }
      hide();
      taken();
    };
    const open = () => {
      const [from, to] = part(), typed = input.value.slice(from, to);
      const mine = source ? new Set() : new Set([...cardArchetypes(), ...(host.asked ? host.asked() : []), ...scripts.flatMap((s) => TFWriter.archetypesOf(TFWriter.parse(s.text)))]);
      const others = several ? (input.value.slice(0, from) + "," + input.value.slice(to)).split(",").map(TFWriter.archetype).filter(Boolean) : [];
      if (input.id !== "e-archetypes" && !source) { ownArchetypes().forEach((name) => mine.add(name)); }
      // a field that is filled shows everything when it is opened, not only what it has
      shown = source ? source.find(input.value === input.dataset.chosen ? "" : typed) : findArchetypes(!several && TFWriter.archetype(typed) === input.dataset.chosen ? "" : typed, others, mine);
      list.replaceChildren(...shown.map((one, i) => {
        const label = wordsOf(one[0]), k = typed.trim() ? label.toLowerCase().indexOf(typed.trim().toLowerCase()) : -1, n = typed.trim().length;
        const words = make("b", { style: "font-weight: inherit" }, ...(k < 0 || one[1] === "new" ? [label] : [label.slice(0, k), make("mark", { textContent: label.slice(k, k + n) }), label.slice(k + n)]));
        const o = make("li", { id: list.id + "-" + i, onclick: () => take(one) }, words, make("span", { textContent: one[1] }));
        o.setAttribute("role", "option");
        return o;
      }));
      mark(-1);
      if (shown.length) { list.hidden = false; if (!list.matches(":popover-open")) { list.showPopover(); addEventListener("scroll", follow, true); } place(); } else { shut(); }
      list.scrollTop = 0;
      input.setAttribute("aria-expanded", String(!list.hidden));
    };
    list.onpointerdown = (e) => { if (e.pointerType === "mouse") { e.preventDefault(); } };        // the field keeps the cursor
    input.addEventListener("input", open);
    input.addEventListener("click", open);
    input.addEventListener("blur", (e) => { if (!list.contains(e.relatedTarget)) { setTimeout(hide, 150); } });
    input.addEventListener("keydown", (e) => {
      if (e.isComposing) { return; }
      if (e.key === "ArrowDown" || e.key === "ArrowUp") {
        e.preventDefault();
        if (list.hidden) { open(); }
        if (shown.length) { mark(e.key === "ArrowDown" ? (at + 1) % shown.length : (at < 1 ? shown.length : at) - 1); }
      } else if (e.key === "Enter" && !list.hidden) {
        e.preventDefault();                            // not the form's Save
        if (at >= 0) { take(shown[at]); } else { hide(); taken(); }
      } else if (e.key === "Escape" && !list.hidden) { e.preventDefault(); hide(); }
    });
    return list;
  }
  /* Under each effect and material with an archetype: which cards count. */
  function explainArchetypes() {
    const mine = new Set([...cardArchetypes(), ...ownArchetypes()]);
    document.querySelectorAll("#editor .about[data-archetype]").forEach((p) => {
      const name = p.dataset.archetype, label = TFWriter.archetypeLabel(name);
      p.textContent = ofGame(name) ? `Your cards of ${label} and, in the game itself, the ones it has.`
        : mine.has(name) ? "" : `No card belongs to ${label} yet. Write it in the Archetypes field of the cards that should count.`;
    });
  }
  function changed() {
    dirty = true;
    read();
    drawTags();
    drawTree();
    explainArchetypes();
    explainUnknown();
    drawVideos();
    clearTimeout(timer);
    timer = setTimeout(show, 250);
  }

  /* The archetypes of the card, each in the color its name gives it; the x takes one out. */
  function drawTags() {
    const has = [...new Set(ownArchetypes())];
    $("e-archetypes-tags").replaceChildren(...has.map((name) => {
      const label = TFWriter.archetypeLabel(name), drop = make("button", { type: "button", className: "drop", textContent: "×", onclick: () => { $("e-archetypes").value = has.filter((x) => x !== name).map(TFWriter.archetypeLabel).join(", "); changed(); $("e-archetypes").focus(); } });
      drop.setAttribute("aria-label", "Take out " + label);
      const tag = make("span", { className: "tag" }, label, drop);
      tag.style.setProperty("--hue", TFFace.hue(name));
      return tag;
    }));
  }

  // ---- the parts of the card, as the folders of a disk: one is open at a time
  let page = "general", wrong = "";
  const effectsOf = () => scripts.filter((s) => !isSummon(s) && s !== rulesScript());
  const full = () => scripts.filter((s) => s !== rulesScript() && !(isSummon(s) && !isOwnWay(s))).length >= MAX_EFFECTS;      // the ways of its own count too
  const programOf = (s) => { const r = s.asCode ? null : TFWriter.parse(s.text); return r && !r.summon && !r.rules ? TFWriter.upgrade(r.given ? TFWriter.GIVEN_CARD : card, r) : null; };
  const groupOf = (s) => (programOf(s) || {}).group || 0, inGroup = (n) => effectsOf().filter((s) => groupOf(s) === n);
  const sentenceOf = (s) => { const r = s.asCode ? null : TFWriter.parse(s.text); return r ? withNames(TFWriter.describe(TFWriter.upgrade(card, r))) : "Written by hand"; };
  /* -> [[page, words, what it holds, children]] */
  function parts() {
    const token = card.token, some = (n) => (n ? String(n) : ""), rules = rulesScript();
    return [["general", "General"], ...(card.type === "monster" && !token ? [["summon", "Summon"]] : []), ["rules", "Rules", some(rules ? TFWriter.parse(rules.text).rules.length : 0)],
      ["effects", "Effects", some(effectsOf().length), effectBranches()],
      ["videos", "Videos", some(videos.files().length)], ...(token ? [] : [["filters", "Deck editor filters", some(tickedFilters().length)]]), ["advanced", "Advanced"]];
  }
  /* The effects in their order; those of a group are together, where its first one is. */
  function effectBranches() {
    const from = giver(), mine = given(), line = (s, i) => ["effect:" + s.key, "Effect " + (i + 1), sentenceOf(s), ...(s === from && mine.length ? [mine.map((x) => ["effect:" + x.key, "Its effect " + (effectsOf().indexOf(x) + 1), withNames(TFWriter.describe({ ...programOf(x), given: undefined }))])] : [])];
    const out = [];
    effectsOf().forEach((s, i) => {
      if (from && mine.includes(s)) { return; }                 // below the one that gives it
      const n = groupOf(s), at = out.find((x) => x[0] === "group:" + n);
      if (at) { at[3].push(line(s, i)); } else if (n) { out.push(["group:" + n, "Group " + n, programOf(s).group_more ? "One or more" : "Only one", [line(s, i)]]); } else { out.push(line(s, i)); }
    });
    return out;
  }
  /* The part that the message of the engine is about. */
  function wrongPart() {
    const file = scripts.find((s) => wrong.startsWith(s.name + ":")) || scripts.find((s) => wrong.includes(s.name));
    return !wrong ? "" : file ? (file === rulesScript() ? "rules" : isSummon(file) ? "summon" : "effect:" + file.key) : /counters_max/.test(wrong) ? "rules" : /\.clip\b/.test(wrong) ? "videos" : /^(card\.toml: )?id\b/.test(wrong) ? "advanced" : "general";
  }
  function drawTree() {
    const list = parts(), flat = (x) => [x, ...(x[3] || []).flatMap(flat)], all = list.flatMap(flat), bad = wrongPart(), had = document.activeElement && document.activeElement.closest("#e-tree") ? document.activeElement.dataset.page : "";
    if (!all.some(([key]) => key === page)) { page = page.startsWith("effect:") || page.startsWith("group:") ? "effects" : "general"; showPage(); }
    const line = ([key, words, more, kids]) => {
      const b = make("button", { type: "button", onclick: () => goTo(key) }, make("span", { className: "t-name", textContent: words }), ...(more ? [make("small", { textContent: more })] : []));
      b.dataset.page = key;
      if (key === page) { b.setAttribute("aria-current", "true"); }
      if (key === bad) { b.classList.add("wrong"); b.title = wrong; } else if (key.startsWith("effect:")) { b.title = more; }
      const li = make("li", {}, b);
      if (kids) {
        const add = (textContent, onclick) => make("li", {}, make("button", { type: "button", className: "t-new", textContent, disabled: full(), onclick }));
        li.append(make("ul", {}, ...kids.map(line), ...(key === "effects" ? [add("New effect", () => $("e-add").click())] : [])));
      }
      return li;
    };
    $("e-tree").replaceChildren(make("ul", {}, ...list.map(line)));
    if (had) { const e = $("e-tree").querySelector(`[data-page="${had}"]`); if (e) { e.focus({ preventScroll: true }); } }
  }
  function showPage() {
    const one = page.startsWith("effect:") ? page.slice(7) : "";
    document.querySelectorAll("#editor .fields > [data-page]").forEach((e) => { e.classList.toggle("off", e.dataset.page !== (one ? "effects" : page.split(":")[0])); });
    if (page.startsWith("group:")) { drawGroup(Number(page.slice(6))); }
    $("e-effects-box").classList.toggle("one", Boolean(one));
    document.querySelectorAll("#e-scripts > li").forEach((li) => { li.classList.toggle("off", Boolean(one) && li.dataset.script !== one); });
  }
  function goTo(key) {
    page = key;
    const s = effectsOf().find((x) => "effect:" + x.key === key);
    if (s && s.folded) { s.folded = false; drawScripts(); }
    drawTree();
    showPage();
    const top = $("e-form").getBoundingClientRect().top;
    if (top < 0) { window.scrollTo(0, window.scrollY + top); }
  }

  // ---- groups: effects that are one choice of the player. Each effect says its number, how many can be taken and how often; the three are the same in all of them.
  function setProgram(s, change) {
    const own = programOf(s).given ? TFWriter.GIVEN_CARD : card;
    s.text = TFWriter.build(TFWriter.compact(own, { ...programOf(s), ...change }));
  }
  function join(s, n) {
    const first = inGroup(n)[0], like = first && first !== s ? programOf(first) : {};
    setProgram(s, n ? { group: n, group_more: like.group_more, ...(first && first !== s ? { limit: like.limit } : {}) } : { group: undefined, group_more: undefined });
  }
  const freeGroup = () => { let n = 1; while (inGroup(n).length) { n++; } return n; };
  const canJoin = (s) => { const p = programOf(s); return Boolean(p) && TFWriter.canGroup(p.timing); };
  function newInGroup(n) {                             // like the first of the group, with another action
    const first = inGroup(n)[0], p = first && programOf(first), timing = p ? p.timing : TIMINGS_OF(card).map(([key]) => key).find((key) => key === "ignition" || key === "activate");
    addScript({ program: 1, timing: timing || TIMINGS_OF(card).map(([key]) => key).find(TFWriter.canGroup), turn: p && p.turn, waits: p && p.waits, group: n, group_more: p && p.group_more, limit: p && p.limit, do: [{ verb: "draw" }] });
  }
  function drawGroup(n) {
    const all = effectsOf(), has = inGroup(n), first = has.length ? programOf(has[0]) : {}, fresh = () => { drawScripts(); changed(); }, fake = { open: new Set(), shown: new Set() };
    const one = (label, part, list, chosen, set) => control(fake, label, part, list, chosen || "", (v) => { has.forEach((s) => setProgram(s, set(v))); fresh(); });
    const often = first.limit ? "" : ["ignition", "quick", "from_hand", "from_hand_quick", "from_graveyard", "quick_activation", "from_hand_activation"].includes(first.timing) ? "Once per turn for this copy of the card." : "Every time its moment comes.";
    const words = (first.group_more ? "You can use one or more of these effects" : "You can use one of these effects") + (first.limit ? ", " + TFWriter.LIMITS[first.limit].toLowerCase() : "") + ": " + has.map((s, i) => "(" + (i + 1) + ") " + sentenceOf(s)).join(" ");
    $("e-group-title").textContent = "Group " + n;
    $("e-group-add").disabled = full();
    $("e-group").replaceChildren(make("div", { className: "line" }, one("The player uses", "group_more", [["", TFWriter.GROUPS.one], ["more", TFWriter.GROUPS.more]], first.group_more ? "more" : "", (v) => ({ group_more: v === "more" })),
      one("How often", "group_often", [["", "As usual"], ...Object.entries(TFWriter.LIMITS)], first.limit, (v) => ({ limit: v || undefined }))),
      ...(often ? [make("p", { className: "help", textContent: often }) ] : []),
      ...(first.group_more ? [make("p", { className: "help", textContent: "All that are chosen are paid for when the card is activated, and happen in the order in which they were chosen." })] : []),
      ...(new Set(has.map((s) => programOf(s).timing)).size > 1 ? [make("p", { className: "bad", textContent: "These effects have different moments. Only those of the same moment are offered together." })] : []),
      make("section", { className: "part" }, make("h5", { textContent: "Its effects" }), ...all.map((s, i) => {
        const e = make("input", { type: "checkbox", checked: groupOf(s) === n, disabled: !canJoin(s), onchange: () => { join(s, e.checked ? n : 0); fresh(); } });
        e.dataset.effect = s.key;
        return make("label", { className: "check" }, e, make("span", {}, make("b", { textContent: "Effect " + (i + 1) + ". " }), sentenceOf(s), ...(canJoin(s) ? [] : [make("span", { className: "muted", textContent: " It is not a choice of the player." })])));
      })),
      make("div", { className: "actions" }, make("button", { type: "button", className: "ghost", textContent: "Add to card text", onclick: () => writeText(words, true) }),
        make("button", { type: "button", className: "ghost", textContent: "Undo the group", title: "The effects stay", onclick: () => { has.forEach((s) => join(s, 0)); fresh(); } })));
  }

  // ---- videos: each moment of this card that can have one (docs/features/F458/FEATURE.md)
  function drawVideos() {                              // a background is only kept until the game can show it (F458-W03-A)
    const monster = card.type === "monster", effects = scripts.filter((s) => !isSummon(s) && s !== rulesScript()).map((s, i) => {
      const program = TFWriter.upgrade(card, TFWriter.parse(s.text) || {}) || {};
      return [s.name.replace(/\.lua$/, ""), "Effect " + (i + 1), program.timing === "always" || program.timing === "equipped"];
    }).filter(([name, , passive]) => !passive || videos.has(name));                        // nobody activates what is always there
    videos.show([...(monster ? [["summon", "When it is Summoned"], ["attack", "When it attacks"]] : [["activate", "When it is activated"]]), ...(videos.has("field") && card.subtype === "field" ? [["field", "Background of the field", true]] : []), ...(monster || effects.length > 1 || effects.some(([name]) => videos.has(name)) ? effects.map(([name, words]) => [name, words]) : [])]);
  }

  // ---- rules: what the monster can and cannot do as long as it is face-up, all in one script (TFWriter.RULES_FILE)
  const rulesScript = () => scripts.find((s) => (TFWriter.parse(s.text) || {}).rules);
  const ruleKind = () => ({ type: $("e-type").value, subtype: $("e-subtype").value });
  const canHaveRules = () => TFWriter.rulesFor(ruleKind()).length > 0;
  function setRules(keys) {
    const old = rulesScript(), { rules } = TFWriter.normalizeRules(ruleKind(), keys);
    if (!rules.length || !canHaveRules()) { scripts = scripts.filter((s) => s !== old); return; }
    const text = TFWriter.build(TFWriter.normalizeRules(ruleKind(), keys));
    if (old) { old.text = text; } else { scripts.push({ key: next++, name: TFWriter.RULES_FILE, text }); }
  }
  /* Cards of the time when each rule was an effect of its own: the rules move here. */
  function gatherRules() {
    const has = scripts.map((s) => TFWriter.rulesOf(TFWriter.parse(s.text))), all = has.flat(), own = rulesScript();
    if (!all.length || scripts.some((s) => s !== own && s.name === TFWriter.RULES_FILE)) { return; }
    scripts = scripts.filter((s, i) => s === own || !has[i].length);
    setRules(all);
  }
  function drawRules() {
    const s = rulesScript(), has = s ? TFWriter.parse(s.text).rules : [];
    $("e-rules-box").hidden = !canHaveRules();
    $("e-rules-help").textContent = $("e-type").value === "monster" ? "They hold as long as the card is face-up. They do not use up the effects of the card." : $("e-subtype").value === "equip" ? "The monster it is equipped to has them." : "When this card can be activated.";
    const names = TFWriter.RULES.filter((r) => has.includes(r.key)).map((r) => r.label), KINDS = [["battle", "Battle"], ["protection", "Protection"], ["restriction", "Restriction"], ["activation", "Activation"]];
    $("e-rules-chosen").textContent = names.length ? names.join(" · ") : "None.";
    $("e-rules").replaceChildren(...KINDS.flatMap(([group, words]) => TFWriter.rulesFor(ruleKind()).filter((r) => r.group === group).map((r) => {
      const e = make("input", { type: "checkbox", checked: has.includes(r.key), onchange: () => {
        setRules([...document.querySelectorAll("#e-rules input:checked")].map((x) => x.dataset.rule));
        drawScripts();
        changed();
        const now = rulesScript(), kept = now ? TFWriter.parse(now.text).rules : [];         // some rules hold one another
        document.querySelectorAll("#e-rules input").forEach((x) => { x.checked = kept.includes(x.dataset.rule); });
        $("e-rules-chosen").textContent = TFWriter.RULES.filter((x) => kept.includes(x.key)).map((x) => x.label).join(" · ") || "None.";
      } });
      e.dataset.rule = r.key;
      return make("tr", {}, make("td", {}, make("label", { className: "check" }, e, iconOrRoom("word", r.key), r.label)), make("td", { textContent: words }));
    })));
    searchRules();
  }
  function searchRules() {
    const want = plainText($("e-rules-search").value), rows = [...$("e-rules").rows];
    rows.forEach((row) => { row.hidden = !want.split(/\s+/).every((word) => plainText(row.textContent).includes(word)); });
    $("e-rules-none").hidden = rows.some((row) => !row.hidden);
  }

  /* A card that has to be found and has no password can only come from a pack. */
  function explainObtain() {
    const found = $("e-obtain").value === "found" && !$("e-obtain-box").hidden;
    $("e-obtain-note").hidden = !found;
    $("e-obtain-note").textContent = "You start without it. Its password or a booster pack gives it to you." +
      " A deck that already has the card is not valid until you find it.";
  }

  // ---- fields that depend on the kind of card
  function layout() {
    const monster = $("e-type").value === "monster";
    document.querySelectorAll("#editor .monster").forEach((e) => { e.hidden = !monster; });
    $("e-subtype-box").hidden = monster;
    $("e-summon-way").hidden = $("e-category").value !== "main";
    const token = monster && $("e-category").value === "token";
    $("e-token-note").hidden = !token;
    $("e-frame-box").hidden = !monster || token;
    const main = monster && $("e-category").value === "main", kind = main && TFWriter.CLASSES[$("e-class").value];
    $("e-class-box").hidden = !main;
    $("e-class-note").hidden = !kind;
    $("e-class-note").textContent = kind ? kind.help : "";
    $("e-copies").closest("label").hidden = $("e-obtain-box").hidden = $("e-password-box").hidden = $("e-password-note").hidden = token || Boolean(card.replaces);
    layoutEdited(monster);
    explainObtain();
    [$("e-summon-help"), $("e-genres")].forEach((e) => { e.closest(".panel").hidden = token || (e.id === "e-summon-help" && !monster); });
    $("e-contact-box").hidden = $("e-exclusive-box").hidden = $("e-category").value !== "fusion" || Boolean(card.replaces && $("e-keep").checked);
    $("e-names").hidden = token;
    explainSummon();
    if (!monster) { options($("e-subtype"), SUBTYPES[$("e-type").value].map((s) => [s, title(s)]), $("e-subtype").value, "subtype"); }
  }
  /* A card of the game that is edited: its collection, limit and password stay those of the game, and a Fusion Monster stays one, for the decks that have it. */
  function layoutEdited(monster) {
    const number = card.replaces, keep = $("e-keep").checked, fusion = monster && $("e-category").value === "fusion";
    $("e-edited").hidden = !number;
    $("e-donor").closest(".combo").hidden = !monster || Boolean(number && keep);
    $("e-donor-help").hidden = $("e-donor").closest(".combo").hidden;
    $("e-type").disabled = $("e-category").disabled = Boolean(number && fusion);
    for (const o of $("e-category").options) { if (o.value === "fusion" || o.value === "token") { o.hidden = Boolean(number && !fusion); } }
    if (!number) { return; }
    $("e-edited-what").replaceChildren("This is ", make("b", { textContent: AS_PRINTED.get(Number(number)) || "card " + number }), " of the game. What you change here is seen in every deck, pack and list that has it.");
    $("e-keep-help").textContent = !keep ? `Now it does only what you write in Effects${fusion ? ", and needs the materials you choose in Summon" : ""}, in the place of what it did.` : monster && !fusion ? "It does what it did. If you add effects of yours, of its own only those that the player activates by hand stay." : "It does what it did. To give it effects of yours, take the tick away.";
  }
  const FLIP_EFFECT = { program: 1, timing: "flipped", do: [{ verb: "draw", side: "self", n: 1 }] };
  let flipAdded = null;
  /* After the kind changed: choices that no longer fit are replaced, scripts written by hand stay. */
  function refit() {
    if (TFWriter.classOf(card) !== "gemini") {              // its second Normal Summon goes with the kind
      const wakes = (s) => ((TFWriter.parse(s.text) || {}).do || []).some((x) => x.verb === "wake" && x.pick === "self");
      for (let k = scripts.length - 1; k >= 0; k--) { if (wakes(scripts[k])) { scripts.splice(k, 1); } }
    }
    if (TFWriter.classOf(card) !== "flip" && flipAdded !== null) {      // the one that came with the kind goes with it, if nobody has changed it
      const same = (r) => JSON.stringify(TFWriter.normalizeProgram(card, r)), k = scripts.findIndex((s) => s.key === flipAdded), now = k >= 0 && TFWriter.parse(scripts[k].text);
      if (now && now.do && same(now) === same(FLIP_EFFECT)) { scripts.splice(k, 1); }
      flipAdded = null;
    }
    scripts.forEach((s) => {
      const recipe = TFWriter.parse(s.text);
      if (recipe && !recipe.summon && !recipe.rules) { s.text = TFWriter.build(TFWriter.compact(card, TFWriter.upgrade(card, recipe))); }
    });
    const joins = scripts.filter((s) => ((TFWriter.parse(s.text) || {}).do || []).some((x) => x.verb === "union"));
    if (TFWriter.classOf(card) === "union" && !joins.length) { addScript({ program: 1, timing: "ignition", do: [{ verb: "union" }] }); }
    if (TFWriter.classOf(card) === "gemini" && !scripts.some((s) => ((TFWriter.parse(s.text) || {}).do || []).some((x) => x.verb === "wake" && x.pick === "self"))) { addScript({ program: 1, timing: "ignition", do: [{ verb: "wake", pick: "self" }] }); }
    if (TFWriter.classOf(card) === "flip" && !scripts.some((s) => (TFWriter.parse(s.text) || {}).timing === "flipped")) { addScript(FLIP_EFFECT); flipAdded = scripts[scripts.length - 1].key; }
    const rules = rulesScript();
    if (rules) { setRules(TFWriter.parse(rules.text).rules); }
    drawRules();
    const category = card.type === "monster" ? $("e-category").value : "", way = $("e-summon").value;
    const original = Boolean(card.replaces) && $("e-keep").checked;        // its own materials, which the game knows
    needSummon("fusion", category === "fusion" && !original);
    needSummon("contact", category === "fusion" && !original && $("e-contact").checked);
    if (category !== "main" || way !== "written") { needSummon("special", category === "main" && (way === "both" || way === "own")); }
    drawScripts();
  }

  // ---- how it is Summoned
  /* Its own way is an effect with a cost (own_summon); cards made before can have a file with materials instead. */
  const isOwnWay = (s) => (TFWriter.parse(s.text) || {}).timing === "own_summon" || /\bwhen\s*=\s*["']own_summon["']/.test(s.text);
  const isSummon = (s) => s.name.startsWith("summon-") || isOwnWay(s);
  /* Whether a script is one of the engine's three ways, also when it was written by hand. */
  const isWay = (s, way) => (way === "special" && isOwnWay(s)) || isSummon(s) && new RegExp("\\bSummon\\." + (way === "contact" ? "contact_fusion" : way) + "\\b").test(s.text);
  function needSummon(way, wanted) {
    const have = scripts.some((s) => isWay(s, way));
    if (wanted && !have && way === "special") { addScript({ program: 1, timing: "own_summon", cost: { kind: "move", side: "self", from: ["graveyard"], to: "banished", n: 1, filter: { card: "monster" } } }); return; }
    if (wanted && !have) { scripts.push({ key: next++, name: TFWriter.SUMMONS[way].file, text: TFWriter.build(TFWriter.normalizeSummon({ summon: way, substitutes: way === "fusion" })) }); }
    if (!wanted) { scripts = scripts.filter((s) => !(isWay(s, way) && TFWriter.parse(s.text))); }       // one written by hand stays, to be removed by hand
  }
  /* The choice that says what the card already does. */
  function summonChoice(summon) {
    const own = scripts.some((s) => isWay(s, "special")), normal = summon.normal !== false, restricted = summon.special === "restricted";
    if (normal && !restricted) { return own ? "both" : "normal"; }
    if (!normal && restricted === own) { return own ? "own" : "effect"; }
    return "written";
  }
  function explainSummon() {
    const category = $("e-category").value, level = Number($("e-level").value), tributes = level < 5 ? "without a Tribute" : level < 7 ? "with 1 Tribute" : "with 2 Tributes";
    const normally = `once per turn from the hand, ${tributes} (level ${level}), or Set and flipped later`;
    $("e-summon-help").textContent = category === "ritual" ? "By a Ritual Spell: monsters of your hand or field with at least its level in total are Tributed. It cannot be Normal Summoned."
      : category === "fusion" ? "By a Fusion Spell, with these materials from your hand or field. It waits in the extra deck and cannot be Normal Summoned. "
        + (!$("e-exclusive").checked ? "After a Fusion Summon, effects can bring it back." : "Effects can never Special Summon it, unless they ignore the Summoning conditions." + ($("e-contact").checked ? " Its own way, without a Fusion Spell, still works." : ""))
        : { normal: `Like any monster: ${normally}. Effects can Special Summon it.`,
          both: `Like any monster, ${normally}; or in its own way, as a Special Summon that does not use up the turn's Normal Summon.`,
          own: "Never as a Normal Summon. Effects can bring it back only after it has been Summoned in its own way once.",
          effect: "Never as a Normal Summon, and it has no way of its own: only the effect of another card can Special Summon it.",
          written: "This combination was written by hand in card.toml. It stays as it is until you choose another one." }[$("e-summon").value];
  }

  // ---- effects
  const field = (label, control) => make("label", { textContent: label }, control);

  function archetypeField(label, chosen, set, part = "archetype") {
    const e = make("input", { type: "text", value: TFWriter.listOf(chosen).map(TFWriter.archetypeLabel).join(", "), maxLength: 200, autocomplete: "off", spellcheck: false, placeholder: "Any, or one of: with commas" });
    const read = () => [...new Set(e.value.split(",").map(TFWriter.archetype).filter(Boolean))];
    let last = String(TFWriter.listOf(chosen));
    const take = () => { const now = read(); if (String(now) !== last) { last = String(now); set(now); } };
    e.onchange = take;
    e.dataset.part = part;
    e.dataset.chosen = last;
    return make("div", { className: "combo" }, field(label, e), suggest(e, true, take));
  }
  // ---- one card: those of the author by name or id, those of the game by name or number (game_cards.json)
  const GAME_NAMES = typeof TF_GAME_CARDS === "undefined" ? new Map() : (TF_GAME_CARDS.live = TF_GAME_CARDS.live || new Map(TF_GAME_CARDS)), LAST = 6957;
  const gameName = (n) => GAME_NAMES.get((typeof TF_GAME_MOVED !== "undefined" && TF_GAME_MOVED[n]) || Number(n));      // also for a number the list had wrong once
  const AS_PRINTED = new Map(typeof TF_GAME_CARDS === "undefined" ? [] : TF_GAME_CARDS);      // GAME_NAMES has the new names of those the author has edited (cards.js)
  const plainText = (text) => text.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase().trim();
  const cardWords = (key, name) => (name && name !== String(key) ? `${name} (${key})` : String(key));
  const gameWords = (number) => (number ? cardWords(number, gameName(number)) : "");
  /* At most 60: what begins with the text, then what has it somewhere. Nothing typed: the cards of the author. */
  function findCards(typed, own, ofGameToo) {
    const query = plainText(typed), rank = (key, name) => { const n = plainText(name); return !query ? 0 : n.startsWith(query) || String(key).startsWith(query) ? 0 : n.includes(" " + query) ? 1 : n.includes(query) || plainText(String(key)).includes(query) ? 2 : 3; };
    const old = (x) => (x[2] !== "yours" && AS_PRINTED.get(x[0]) !== x[1] ? rank(x[0], AS_PRINTED.get(x[0])) : 3);      // found by the name of before too
    const list = [...own.map(([id, name]) => [id, name, "yours"]), ...(ofGameToo ? [...GAME_NAMES].map(([n, name]) => [n, name, "the game's"]) : [])];
    return list.map((x) => [x, Math.min(rank(x[0], x[1]), old(x))]).filter(([, r]) => r < 3).sort((a, b) => (b[0][2] === "yours") - (a[0][2] === "yours") || a[1] - b[1] || a[0][1].localeCompare(b[0][1]))
      .slice(0, 60).map(([[key, name, whose]]) => [cardWords(key, name), whose]);
  }
  /* What was written -> { named, original }, one of them set; null: no card has that name. */
  function cardOf(text, own) {
    const key = (/\(([^()]+)\)$/.exec(text.trim()) || [, text.trim()])[1], none = { named: "", original: "" };
    if (!text.trim()) { return none; }
    const mine = own.find(([id]) => id === key) || own.find(([, name]) => plainText(name) === plainText(text));
    if (mine) { return { ...none, named: mine[0] }; }
    if (/^\d+$/.test(key)) { return Number(key) >= 4000 && Number(key) <= LAST ? { ...none, original: Number(key) } : null; }
    const game = [...GAME_NAMES, ...AS_PRINTED].find(([, name]) => plainText(name) === plainText(text));
    return game ? { ...none, original: game[0] } : null;
  }
  function cardField(label, one, own, set, part) {
    const missing = one.named && !own.some(([id]) => id === one.named) ? [[one.named, one.named]] : [], all = [...own, ...missing];
    const now = one.named ? cardWords(one.named, all.find(([id]) => id === one.named)[1]) : gameWords(one.original);
    const e = make("input", { type: "text", value: now, autocomplete: "off", spellcheck: false, placeholder: "Any: write a name or a number" });
    const take = () => {
      if (e.value === e.dataset.chosen) { return; }
      const found = cardOf(e.value, all);
      e.setCustomValidity(found ? "" : "No card has this name or number");
      if (found) { set(found); } else { e.reportValidity(); }
    };
    e.onchange = take;
    e.addEventListener("input", () => e.setCustomValidity(""));
    e.dataset.part = part;
    e.dataset.chosen = now;
    return make("div", { className: "combo" }, field(label, e), suggest(e, false, take, { label: "Cards", find: (typed) => findCards(typed, all, true) }));
  }
  /* The cards an effect can name: this one too, under the name it has now. */
  const everyCard = () => [...(host.all ? [[$("e-id").value.trim(), $("e-name").value.trim() || "This card"]] : []), ...(host.all ? host.all() : [])];
  /* One card, then more of which any will do. set: { named, original, cards } */
  function cardsFields(label, f, own, set, part) {
    const chosen = TFWriter.cardsOf(f), one = (x) => ({ named: typeof x === "string" ? x : "", original: typeof x === "number" ? x : "" });
    const put = (i, found) => set({ named: "", original: "", cards: [...chosen.slice(0, i), found.named || Number(found.original) || "", ...chosen.slice(i + 1)] });
    return [...chosen, ...(chosen.length < TFWriter.CARDS_MAX ? [""] : [])].map((x, i) => cardField(i ? "or" : label, one(x), own, (found) => put(i, found), i ? `${part}.${i}` : part));
  }
  function aboutArchetype(names) {
    return TFWriter.listOf(names).map((name) => {
      const p = make("p", { className: "about" });
      p.dataset.archetype = name;
      return p;
    });
  }
  /* Draws the choices again and gives the cursor back to the field it was in. */
  function redraw(s) {
    const all = (part) => [...document.querySelectorAll(`[data-script="${s.key}"] [data-part="${part}"]`)];
    const e = document.activeElement, part = e && e.dataset.part, n = part ? all(part).indexOf(e) : -1;
    drawScripts();
    if (n >= 0 && all(part)[n]) { all(part)[n].focus(); }
  }

  // ---- the moments, by what they are about
  const TIMING_GROUPS = [["You activate it", "ignition quick quick_activation from_hand from_hand_quick from_hand_activation from_graveyard activate ritual"], ["As long as it is there", "always equipped"], ["It is Summoned or goes somewhere", "normal_summon summon flipped to_graveyard leaves_field banished discarded milled drawn added_to_hand returned_to_deck"],
    ["Something is done to it", "destroyed destroyed_battle destroyed_effect set_destroyed would_be_destroyed targeted negated control_changed position_changed"], ["In battle", "attacks attacked battles battled another_battles on_battle battle_damage destroys equipped_attacks equipped_battled equipped_battle_damage equipped_destroys"],
    ["Other cards", "on_attack on_summon on_summon_try on_activation on_destroyed on_sent_to_graveyard on_banished on_returned_to_hand any_summon spell another_destroyed another_sent_to_graveyard another_banished another_returned_to_hand another_returned_to_deck another_attacks another_position_changed other_destroyed"],
    ["Players and phases", "on_draw on_gain_lp on_damage player_draws player_gains_lp player_damaged draw_phase standby battle_end end_phase chain_over"]].map(([name, keys]) => [name, keys.split(" ")]);
  const GIVEN_TIMINGS = () => TIMINGS_IN(TFWriter.givenTimings());
  const TIMINGS_OF = (c) => TIMINGS_IN(TFWriter.timings(c));
  const TIMINGS_IN = (all) => { return TIMING_GROUPS.flatMap(([name, keys]) => keys.map((k) => all.find((t) => t.key === k)).filter(Boolean).map((t) => [t.key, t.label, name])); };

  // ---- one effect: when, a condition, a cost and up to five actions, with the same card filter everywhere (TFWriter.normalizeProgram)
  const counterKinds = (any) => [...(any ? [["any", "Any counter"]] : []), ...Object.entries(TFWriter.COUNTERS).map(([k, w]) => [k === "spell" ? "" : k, w])];
  const ATTRIBUTES = () => F.attribute.enum.map((a) => [a, title(a)]), RACES = () => F.race.enum.map((r) => [r, title(r)]);
  const LEVELS = () => Array.from({ length: F.level.maximum }, (_, i) => [String(i + 1), String(i + 1)]);
  const word = (s) => title(s).replace(/-/g, " ");

  /* "do.0.cards.side" -> what the icons of a list are looked up by: ["cards.side", "side"] */
  const whereOf = (part) => { const p = part.split(".").filter((x) => !/^\d+$/.test(x)); return [p.slice(-2).join("."), p[p.length - 1]]; };
  function control(s, label, part, list, chosen, set, icons) {
    const e = make("select", { onchange: () => set(e.value) });
    e.dataset.part = part;
    options(e, list, String(chosen === undefined ? "" : chosen), icons || "word", whereOf(part));
    return field(label, e);
  }
  function numberField(label, part, value, rule, set) {
    const e = make("input", { type: "number", min: rule.low, max: rule.high, step: rule.step || 1, value: value === undefined ? "" : value, placeholder: rule.any || "", onchange: () => set(e.value) });
    e.dataset.part = part;
    return field(label, e);
  }
  function tick(label, part, checked, set, icons = []) {
    const e = make("input", { type: "checkbox", checked, onchange: () => set(e.checked) });
    e.dataset.part = part;
    return make("label", { className: "check" }, e, ...icons, label);
  }
  /* Boxes for the values of a list; set() gets those that are ticked, in the order of the choices. */
  function ticks(label, part, list, chosen, set, icons = "word") {
    const some = list.some(([key]) => TFFace.icon(icons, key, whereOf(part)));
    const box = make("fieldset", { className: "ticks" }, make("legend", { textContent: label }));
    list.forEach(([key, words]) => box.append(tick(words, `${part}.${key}`, (chosen || []).includes(key), (on) =>
      set(list.map(([k]) => k).filter((k) => (k === key ? on : (chosen || []).includes(k)))), some ? [iconOrRoom(icons, key, whereOf(part))] : [])));
    return box;
  }

  /* What can be asked, one thing at a time: only what is in use is on the page, the rest is in the list "Add ...".
     groups: [{ key, label, group, parts: the names of its fields, on: it has a value, wide, draw: () => [elements], start: what adding it does, clear }]; empty ones (null) are left out. */
  function criteria(s, path, add, groups) {
    const all = groups.filter(Boolean), id = (g) => path + "." + g.key, used = all.filter((g) => g.on || s.shown.has(id(g))), rest = all.filter((g) => !used.includes(g));
    const box = make("div", { className: "criteria" });
    for (const g of used) {
      const remove = make("button", { type: "button", className: "ghost drop", textContent: "×", title: "Remove", onclick: () => { s.shown.delete(id(g)); if (g.on) { g.clear(); } else { redraw(s); } } });
      remove.setAttribute("aria-label", "Remove: " + g.label);
      box.append(make("div", { className: g.wide ? "criterion wide" : "criterion" }, make("div", { className: "line" }, ...g.draw()), remove));
    }
    if (rest.length) {
      const take = (key) => {
        const g = rest.find((x) => x.key === key);
        s.shown.add(id(g));
        if (g.start) { g.start(); } else { redraw(s); }
        const first = document.querySelector(`[data-script="${s.key}"] [data-part="${path}.${g.parts[0]}"]`);
        if (first) { first.focus(); }
      };
      const single = rest.length === 1, e = single ? make("button", { type: "button", className: "ghost adder", textContent: "+ " + rest[0].label, onclick: () => take(rest[0].key) }) : make("select", { className: "adder", onchange: () => take(e.value) });
      e.dataset.part = path + ".add";
      e.dataset.adds = JSON.stringify(Object.fromEntries(rest.map((g) => [g.key, g.parts.map((p) => path + "." + p)])));
      if (!single) { e.setAttribute("aria-label", add); options(e, [["", add], ...rest.map((g) => [g.key, g.label, g.group])], "", "word", ["add"]); }
      box.append(make("div", { className: "add" }, e));
    }
    return box;
  }
  const headed = (name, words, ...inside) => make("div", { className: "filter" }, make("p", {}, make("b", { textContent: name + ": " }), words), ...inside);

  /* Which cards count. fixed: "monster" where only monsters make sense. likes: the cards it can be compared with (TFWriter.likesOf). */
  function filterBox(s, path, label, filter, fixed, set, likes = [], more = {}) {      // more: { rank, different }, as in TFWriter.normalizeFilter
    const f = filter || {}, put = (change) => set({ ...f, ...change }), kind = fixed || f.card || "", monsters = kind === "monster" || kind === "", part = (name) => path + "." + name, l = f.like;
    const words = Object.keys(f).filter((k) => k !== "card" || !fixed).length ? TFWriter.filterWords(f, true, "") : fixed === "monster" ? "any monster" : "any card";
    const pick = (key, name, list, icons) => () => [control(s, name, part(key), [["", "Any"], ...list], f[key], (v) => put({ [key]: v }), icons)];
    const any = (key, name, list) => () => [ticks(name, part(key), list, TFWriter.listOf(f[key]), (v) => put({ [key]: v }), key)];
    const has = (...keys) => keys.some((k) => f[k] !== undefined), drop = (...keys) => () => put(Object.fromEntries(keys.map((k) => [k, undefined])));
    const one = (key, name, group, draw, more = {}) => ({ key, label: name, group, parts: [key], on: has(key), clear: drop(key), draw, ...more });
    const between = (key, name, field) => ({ key, label: name, group: "Monsters", parts: [key + "_min", key + "_max"], on: has(key + "_min", key + "_max"), clear: drop(key + "_min", key + "_max"), draw: () => [field(key + "_min", name + " from"), field(key + "_max", name + " up to")] });
    const points = (key, name) => numberField(name, part(key), f[key], { low: 0, high: 10000, step: 50, any: "Any" }, (v) => put({ [key]: v }));
    const like = (change) => put({ like: { ...l, ...change } });
    return headed(label, withNames(words), criteria(s, path, "Add a filter…", [
      !fixed && one("card", "Kind of card", "Any card", () => [control(s, "Kind of card", part("card"), [["", "Any"], ...Object.entries(TFWriter.CARD_TYPES)], f.card, (card_) => put({ card: card_ }), "type")]),
      one("archetype", "Archetype", "Any card", () => [archetypeField("Archetype", f.archetype, (archetype) => put({ archetype }), part("archetype")), ...aboutArchetype(f.archetype)]),
      one("named", "One card", "Any card", () => cardsFields("One card", f, everyCard(), put, part("named")), { on: TFWriter.cardsOf(f).length > 0, clear: drop("named", "original", "cards") }),
      one("face", "Face-up or face-down", "Any card", pick("face", "Face", [["up", "Face-up"], ["down", "Face-down"]])),
      kind !== "monster" && one("spell", "Icon of a Spell or Trap", "Any card", () => [ticks("Spell and Trap icons", part("spell"), TFWriter.SPELL_KINDS.map((k) => [k, word(k)]), f.spell, (spell) => put({ spell }), "subtype")], { wide: true, parts: TFWriter.SPELL_KINDS.map((k) => "spell." + k) }),
      one("other", "Not the card itself", "Any card", () => [tick("Not the card itself", part("other"), Boolean(f.other), (other) => put({ other }))], { start: () => put({ other: true }) }),
      monsters && one("race", "Type", "Monsters", any("race", "Type: one of these", RACES()), { wide: true, parts: RACES().map(([k]) => "race." + k) }),
      monsters && one("attribute", "Attribute", "Monsters", any("attribute", "Attribute: one of these", ATTRIBUTES()), { wide: true, parts: ATTRIBUTES().map(([k]) => "attribute." + k) }),
      monsters && between("level", "Level", (key, name) => control(s, name, part(key), [["", "Any"], ...LEVELS()], f[key], (v) => put({ [key]: v }), "level")),
      monsters && between("atk", "ATK", points),
      monsters && between("def", "DEF", points),
      monsters && one("position", "Battle position", "Monsters", pick("position", "Battle position", [["attack", "Attack"], ["defense", "Defense"]])),
      monsters && one("monster", "Normal, Effect, Fusion, Ritual or Flip", "Monsters", () => [ticks("Monster cards", part("monster"), TFWriter.MONSTER_KINDS.map((k) => [k, word(k)]), f.monster, (monster) => put({ monster }), "frame")], { wide: true, parts: TFWriter.MONSTER_KINDS.map((k) => "monster." + k) }),
      monsters && one("material", "Went away as a Fusion Material", "Monsters", () => [tick("Went to the Graveyard, or was banished, as a Fusion Material", part("material"), Boolean(f.material), (material) => put({ material }))], { start: () => put({ material: true }) }),
      more.rank && monsters && one("rank", "Only the highest or the lowest", "Monsters", pick("rank", "Of those that fit", Object.entries(TFWriter.RANKS))),
      more.different && one("different", "With different names", "Any card", () => [tick("Each name counts once", part("different"), Boolean(f.different), (different) => put({ different }))], { start: () => put({ different: true }) }),
      { key: "was", label: "Something has happened to it", group: "Any card", parts: ["was"], on: Boolean(f.was), clear: drop("was", "this_turn", "by_this"), wide: true, start: () => put({ was: "destroyed_battle" }), draw: () => [
        control(s, "It", part("was"), Object.entries(TFWriter.WAS), f.was, (was) => put({ was })),
        ...(f.was === "counters" ? [control(s, "Which counters", part("counter"), counterKinds(true), f.counter || "", (counter) => put({ counter })), numberField("At least", part("counters"), f.counters || 1, { low: 1, high: 16 }, (counters) => put({ counters }))] : []),
        ...(TFWriter.WAS_NOW.includes(f.was) ? [] : [tick("Only in this turn", part("this_turn"), Boolean(f.this_turn), (this_turn) => put({ this_turn })), tick("Only by this card", part("by_this"), Boolean(f.by_this), (by_this) => put({ by_this }))])] },
      likes.length > 0 && { key: "like", label: "Compared with another card, declared, revealed", group: "Another card", parts: ["like.card"], on: Boolean(l), clear: drop("like"), wide: true, start: () => put({ like: { card: likes[0] } }), draw: () => [
        control(s, "Compared with", part("like.card"), likes.map((k) => [k, TFWriter.LIKE_CARDS[k]]), l.card, (v) => like({ card: v })),
        ...(l.card === "declared" && likes.includes("shown") ? [tick("Only revealed cards", part("like.shown"), Boolean(l.shown), (shown) => like({ shown }))] : []),
        ...(["declared", "shown", "column"].includes(l.card) ? [] : [control(s, "Named in a card text", part("like.named"), [["", "Does not matter"], ...Object.entries(TFWriter.LIKE_NAMED)], l.named, (named) => like({ named })),
        ...(monsters ? [["level", "Its Level is"], ["atk", "Its ATK is"], ["def", "Its DEF is"]].map(([k, name]) => control(s, name, part("like." + k), [["", "Any"], ...Object.entries(TFWriter.LIKE_STATS)], l[k], (v) => like({ [k]: v }))) : []),
        ticks("The same as that card", part("like.same"), Object.entries(TFWriter.LIKE_SAME).filter(([k]) => monsters || k === "archetype" || k === "name"), l.same, (same) => like({ same }))])] }]));
  }

  /* Where an event comes from (TFWriter.causeOf, deedCauseOf): the same for the moment of an effect and for something that has happened. */
  function causeBox(s, path, cause, can, timing, set) {
    const c = cause || {}, put = (change) => set({ ...c, ...change }), part = (name) => path + "." + name;
    const one = (key, label, draw, more = {}) => can.fields.includes(key) && { key, label, parts: [key], on: c[key] !== undefined, clear: () => put({ [key]: undefined }), draw, ...more };
    const many = (key, label, list) => one(key, label, () => [ticks(label, part(key), list, c[key], (v) => put({ [key]: v }))], { wide: true, parts: list.map(([k]) => key + "." + k) });
    const cards = (key, label, fixed) => one(key, label, () => [filterBox(s, part(key), label, c[key], fixed, (v) => put({ [key]: v }), ["self"])], { wide: true, parts: ["add", ...["card", "archetype", "named", "race", "attribute"].map((k) => key + "." + k)] });
    const said = cause ? withNames(TFWriter.causeWords(cause)).slice(2, -1) : "in any way";
    return headed("How it happens", said, criteria(s, path, "Add a cause…", [
      cards("card", timing === "destroyed_battle" || timing === "was_attacked" || timing === "took_battle_damage" ? "By which monster" : "By the effect of which card", timing === "destroyed_battle" || timing === "was_attacked" || timing === "took_battle_damage" ? "monster" : ""),
      one("by", "Whose card did it", () => [control(s, "Whose card did it", part("by"), [["", "Any"], ...Object.entries(TFWriter.BYS)], c.by, (by) => put({ by }))]),
      many("why", "For which reason", can.whys.map((k) => [k, TFWriter.WHYS[k]])),
      many("how", "Which kind of Summon", can.hows.map((k) => [k, TFWriter.HOWS[k]])),
      many("from", "Where it came from", can.from.map((z) => [z, TFWriter.ZONES[z]])),
      many("to", "Where it went", TFWriter.CAUSE_TO.map((z) => [z, TFWriter.ZONES[z]])),
      cards("used", "Using which monster", "monster")]));
  }

  /* The sentence of an effect as the text of the card, or after what is there. */
  function writeText(words, after) {
    const e = $("e-text"), old = e.value.trim();
    if (after && old.split("\n").includes(words)) { $("e-text-note").textContent = "The card text has this sentence already."; return; }
    const text = after && old ? old + "\n" + words : words, before = e.value;
    if (text.length > e.maxLength) { $("e-text-note").textContent = "There is no room for it: a card text has at most " + e.maxLength + " letters."; return; }
    e.value = text;
    $("e-text-note").replaceChildren(after ? "Added to the card text. " : "The card text was replaced. ", make("button", { type: "button", className: "ghost", textContent: "Undo", onclick: () => {
      e.value = before;
      $("e-text-note").textContent = "";
      changed();
    } }));
    changed();
  }

  /* A sentence names cards by their id: here the author sees their names. */
  function withNames(text) {
    const names = new Map([...(everyCard()), ...(host.tokens ? host.tokens() : [])]);
    return text.replace(/"([^"]+)"/g, (all, id) => (names.has(id) ? `"${names.get(id)}"` : all)).replace(/(?:copy of )?card (\d{4})/g, (all, n) => (gameName(n) ? `"${gameName(n)}"` : all));
  }

  // ---- what the monster that an action brings gets: the actions right after it that are about that monster, shown inside it
  const BRINGS = ["summon", "fusion", "ritual"];
  const BONUSES = [["atk", "ATK", { n: 500 }], ["def", "DEF", { n: 500 }], ["rule", "A rule"], ["give", "An effect"], ["disable", "No effects"], ["level", "Level"], ["attribute", "Attribute"], ["race", "Type"]];
  const BONUS_HELP = { rule: "It cannot be destroyed in battle, attacks directly, cannot attack…", give: "An effect that you write, and the monster has", disable: "The effects of its own card are negated" };
  /* How the actions after this one call the monster, or null. */
  const comer = (program, i) => { const step = program.do[i]; return program.one_of || step.later || !BRINGS.includes(step.verb) ? null : ["self", "culprit", "chosen"].includes(step.pick) ? step.pick : "chosen"; };
  function bonusesOf(program, i) {
    const pick = comer(program, i), out = [];
    for (let k = i + 1; pick && k < program.do.length && program.do[k].pick === pick && BONUSES.some(([verb]) => verb === program.do[k].verb); k++) { out.push(k); }
    return out;
  }
  const isBonus = (program, k) => program.do.some((x, i) => i < k && bonusesOf(program, i).includes(k));
  const given = () => effectsOf().filter((s) => (programOf(s) || {}).given), giver = () => effectsOf().find((s) => !(programOf(s) || { given: true }).given && programOf(s).do.some((x) => x.verb === "give"));
  const numberOf = (s) => "Effect " + (effectsOf().indexOf(s) + 1);
  function newGiven() {
    addScript({ program: 1, given: true, timing: "always", do: [{ verb: "atk", pick: "self", n: 500 }] });
    const made = scripts[scripts.length - 1];
    drawScripts(); changed(); goTo("effect:" + made.key);
  }
  /* The effects that the monster is given, each with the way to its page. */
  function givenList() {
    const all = given(), add = make("button", { type: "button", className: "ghost adder", textContent: "+ Another effect for it", disabled: full(), onclick: newGiven });
    return make("div", { className: "given-list" }, ...all.map((x) => make("button", { type: "button", className: "ghost given-one", title: "Open it", onclick: () => goTo("effect:" + x.key) }, make("b", { textContent: numberOf(x) }), make("span", { textContent: withNames(TFWriter.describe({ ...programOf(x), given: undefined })) }))), add);
  }
  function bonusBox(s, program, passive, i, put) {
    const pick = comer(program, i);
    if (!pick || passive) { return []; }
    const mine = bonusesOf(program, i), end = i + 1 + mine.length, room = program.do.length < TFWriter.PROGRAM_STEPS, can = TFWriter.programVerbs(card, program.timing);
    const offers = BONUSES.filter(([verb]) => can.includes(verb) && TFWriter.picksFor(card, program.timing, verb, true).includes(pick) && !(verb === "give" && mine.some((k) => program.do[k].verb === "give")));
    const begin = (verb, more) => {
      const step = { verb, pick, ...(TFWriter.lasts(program.timing, verb).includes("field") ? { until: "field" } : {}), ...more };
      put({ do: [...program.do.slice(0, end), step, ...program.do.slice(end)] });
      if (verb === "give" && !given().length) { newGiven(); }
    };
    return [make("section", { className: "gets" }, make("h5", { textContent: "What the summoned monster gets" }),
      ...(mine.length ? [] : [make("p", { className: "muted", textContent: "Nothing: it is as its card says." })]),
      ...mine.map((k) => stepBox(s, program, passive, program.do[k], k, put, true)),
      make("div", { className: "gets-add" }, ...offers.map(([verb, words, more]) => {
        const b = make("button", { type: "button", className: "ghost", textContent: "+ " + words, title: room ? BONUS_HELP[verb] || "" : "An effect has at most " + TFWriter.PROGRAM_STEPS + " actions", disabled: !room || (verb === "give" && !given().length && full()), onclick: () => begin(verb, more) });
        b.dataset.gets = verb;
        return b;
      })))];
  }

  /* inside: it is a bonus of the monster that the action before brings. */
  function stepBox(s, program, passive, step, i, put, inside) {
    const before = !program.one_of && program.do.slice(0, i).some(TFWriter.choosesCards), first = i === 0 || Boolean(program.one_of);
    const set = (change) => put({ do: program.do.map((x, k) => (k === i ? { ...x, ...change } : x)) });
    const likes = TFWriter.likesOf(program.timing, { before, paid: TFWriter.costsOf(program).some(TFWriter.paysCards) });      // what the cards can be compared with
    const path = `do.${i}`, v = TFWriter.VERBS[step.verb], row = make("div", { className: "grid" });
    const add = (e, size) => { e.classList.add(size || "s4"); row.append(e); };
    const can = TFWriter.programVerbs(card, program.timing), extras = [], extra = (key, label, on, draw, more = {}) => extras.push({ key, label, parts: [key], on: Boolean(on), draw, clear: () => set({ [key]: undefined }), ...more });      // what is seldom needed
    // the actions that only differ in where the cards go are one, with the zone beside it
    const goes = Object.keys(TFWriter.MOVES).filter((k) => can.includes(k)), own = (k) => k === "summon" || !TFWriter.MOVES[k];
    const equal = { atk_of_def: ["atk", "def", "Gain ATK equal to DEF"], def_of_atk: ["def", "atk", "Gain DEF equal to ATK"] };        // shorter ways to an action that has them
    const verbs = TFWriter.VERB_GROUPS.flatMap(([group, keys]) => [...(group === "Cards" && goes.length ? [["go", "Move cards from a zone to another", group]] : []),
      ...keys.filter((k) => can.includes(k) && own(k)).map((k) => [k, (!passive && TFWriter.VERBS[k].temporary) || TFWriter.VERBS[k].label, group]),
      ...(group === "Monsters" ? Object.entries(equal).filter(([, [k]]) => can.includes(k)).map(([key, [, , label]]) => [key, label, group]) : [])]);
    const become = (verb) => {
      if (equal[verb]) { set({ verb: equal[verb][0], mode: undefined, per: undefined, n: 100, of: { card: "each", stat: equal[verb][1] } }); return; }
      [...s.shown].filter((k) => k.startsWith(path + ".")).forEach((k) => s.shown.delete(k));
      // an amount and a player mean something else for another action
      set({ verb, n: undefined, ...(verb === "fusion" || verb === "ritual" ? { from: undefined, filter: undefined, fits: undefined } : {}), ...(["choose", "all", "random"].includes(step.pick) ? {} : { pick: undefined }), ...(v.who || TFWriter.VERBS[verb].who ? { side: undefined } : {}), ...(verb === "summon" && step.verb !== "summon" ? { side: "self" } : {}) });
    };
    const attach = step.verb === "attach";                // an Equip Spell: who can have it. Always the first action
    if (!inside) { add(control(s, "What happens", path + ".verb", attach ? [["attach", v.label]] : verbs, own(step.verb) ? step.verb : "go", (verb) => {
      if (verb !== "go") { become(verb); } else { set({ verb: "to_hand", pick: undefined, side: "self", from: ["deck"], n: undefined }); }   // the most common one: a search
    }), "s6"); }
    if (TFWriter.MOVES[step.verb]) { add(control(s, "To", path + ".to", goes.map((k) => [k, TFWriter.MOVES[k]]), step.verb, become), "s6"); }
    const picks = TFWriter.picksFor(card, program.timing, step.verb, before);
    if (v.who) { add(control(s, "Who", path + ".side", [["self", "You"], ["opponent", "Your opponent"], ...(/^(look|order|win|declare|excavate)/.test(step.verb) ? [] : [["both", "Each player"]])], step.side, (side) => set({ side }))); }
    const stat = (step.verb === "atk" || step.verb === "def") && !passive;
    if (step.verb === "tributes") { add(control(s, "How", path + ".mode", [["set", "With this many"], ["fewer", "With so many fewer"]], step.mode, (mode) => set({ mode, n: undefined }))); add(numberField("Tributes", path + ".n", step.n, { low: step.mode === "set" ? 0 : 1, high: 3 }, (n) => set({ n }))); }
    if (step.verb === "level") { add(control(s, "Change", path + ".mode", [["", "Add or take"], ["set", "Becomes"]], step.mode, (mode) => set({ mode, n: undefined }))); }
    if (stat) { add(control(s, "Change", path + ".mode", [["", "Add or take points"], ...Object.entries(TFWriter.MODES)], step.mode, (mode) => set({ mode, n: undefined }))); }
    if (step.verb === "draw") { add(control(s, "Change", path + ".mode", [["", "So many cards"], ["until", "Until the hand has so many"]], step.mode, (mode) => set({ mode, n: undefined, per: undefined }))); }
    if (step.verb === "life") { add(control(s, "Change", path + ".mode", [["half", "Halve them"], ["double", "Double them"], ["set", "They become a value"]], step.mode, (mode) => set({ mode, n: undefined, of: undefined }))); }
    const sources = TFWriter.ofCards(card, program.timing, step.verb, before, TFWriter.costsOf(program).some(TFWriter.paysCards));
    if (sources.length && (!step.mode || step.mode === "set")) {
      add(control(s, "How much", path + ".of.card", [["", "A number"], ...sources.map((k) => [k, k === "other" ? TFWriter.otherOf(program.timing) : TFWriter.OF_CARDS[k]])], step.of && step.of.card, (from) =>
        set({ n: undefined, per: undefined, of: from ? { card: from, stat: step.of && step.of.stat } : undefined })), "s6");
      if (step.of) {
        if (step.of.card === "cards") {
          const of = (change) => set({ of: { ...step.of, ...change } });
          extras.push({ key: "of_cards", label: "Which cards together", parts: ["of.side"], on: true, wide: true, draw: () => [control(s, "Whose", path + ".of.side", Object.entries(TFWriter.SIDES).map(([k, w]) => [k, word(w)]), step.of.side, (side) => of({ side })),
            ticks("In", path + ".of.from", Object.entries(TFWriter.ZONES), step.of.from, (from) => of({ from })), filterBox(s, path + ".of.filter", "Which", step.of.filter, "monster", (filter) => of({ filter }), likes)] });
        }
        if (step.of.stat && step.verb !== "level") { add(control(s, "Its", path + ".of.stat", TFWriter.statsFor(program.timing, step.of.card, step.verb).map((k) => [k, TFWriter.STATS[k]]), step.of.stat, (stat) => set({ n: (stat === "level" || stat === "counters") === (step.of.stat === "level" || step.of.stat === "counters") ? step.n : undefined, of: { ...step.of, stat } }))); }
        if (step.of.stat === "counters") { add(control(s, "Which counters", path + ".of.counter", counterKinds(true), step.of.counter || "", (counter) => set({ of: { ...step.of, counter } }))); }
        const rule = TFWriter.ofAmount(step.verb, step.of, step.mode);
        add(numberField(rule.label, path + ".n", step.n, rule, (n) => set({ n })));
      }
    }
    if (step.of && step.of.card === "used") { extra("of_filter", "Only some of those cards", step.of.filter, () => [filterBox(s, path + ".of.filter", "Which", step.of.filter, "monster", (filter) => set({ of: { ...step.of, filter } }), ["self"])], { wide: true, parts: ["of.filter"], clear: () => set({ of: { ...step.of, filter: undefined } }) }); }
    if (v.amount && !step.mode && !step.of && !step.pay && !step.all) { add(numberField(v.amount.label, path + ".n", step.n, v.amount, (n) => set({ n }))); }
    if (step.mode === "until") { add(numberField("Cards in the hand", path + ".n", step.n, { low: 1, high: 10 }, (n) => set({ n }))); }
    if (step.mode === "set" && !step.of && step.verb !== "tributes") { add(numberField("New value", path + ".n", step.n, step.verb === "level" ? { low: 1, high: 12 } : { low: 0, high: 10000, step: 100 }, (n) => set({ n }))); }
    if (step.verb === "token") {
      const known = host.tokens ? host.tokens() : [], all = step.token && !known.some(([id]) => id === step.token) ? [[step.token, step.token], ...known] : known;
      const game = TFWriter.GAME_TOKENS.map((t) => ["#" + t.number, `${t.label} Token (${t.from})`]);
      add(control(s, "Which Token", path + ".token", [["", "A plain Token, with these values"], ...all, ...game], step.original ? "#" + step.original : step.token, (v) =>
        set(v[0] === "#" ? { token: "", original: Number(v.slice(1)) } : { token: v, original: "" })), "s6");
      if (!known.length) { row.append(make("p", { className: "muted s12", textContent: "For a Token with its own name and picture make a new card, choose the kind Token, save it, and pick it here." })); }
    }
    if (step.verb === "attribute" || step.verb === "become_monster" || (step.verb === "token" && !step.token && !step.original)) { add(control(s, "Attribute", path + ".attribute", [...ATTRIBUTES(), ...(step.verb === "attribute" ? [["declared", "The declared one"]] : [])], step.attribute, (attribute) => set({ attribute }), "attribute")); }
    if (step.verb === "race" || step.verb === "become_monster" || (step.verb === "token" && !step.token && !step.original)) { add(control(s, "Type", path + ".race", [...RACES(), ...(step.verb === "race" ? [["declared", "The declared one"]] : [])], step.race, (race) => set({ race }), "race")); }
    const values = () => {
      add(control(s, "Level", path + ".level", LEVELS(), step.level, (level) => set({ level }), "level"));
      add(numberField("ATK", path + ".n", step.n, { low: 0, high: 10000, step: 100 }, (n) => set({ n })));
      add(numberField("DEF", path + ".def", step.def, { low: 0, high: 10000, step: 100 }, (def) => set({ def })));
    };
    if (step.verb === "counter") {
      add(control(s, "Which counters", path + ".counter", counterKinds(step.all || step.n < 0), step.counter || "", (counter) => set({ counter })));
      add(control(s, "How many", path + ".all", [["", "A number"], ["all", "Remove all of them"]], step.all ? "all" : "", (all) => set({ all: all === "all", n: undefined, of: undefined, per: undefined })));
    }
    if (step.verb === "declare") { add(control(s, "What", path + ".what", Object.entries(TFWriter.DECLARES), step.what, (what) => set({ what }))); }
    if (step.verb === "excavate") {
      extra("stop", "Until cards that fit are found", step.stop, () => [filterBox(s, path + ".filter", "Which", step.filter, "", (filter) => set({ filter }), likes)], { wide: true, parts: ["filter"], start: () => set({ stop: true }), clear: () => set({ stop: undefined, filter: undefined }) });
    }
    if (step.verb === "become_monster") {
      values();
      add(control(s, "Position", path + ".position", [["", "Attack"], ["defense", "Defense"]], step.position, (position) => set({ position })));
    }
    if (step.verb === "token") {
      add(control(s, "How many", path + ".count", ["1", "2", "3", "4", "5"].map((n) => [n, n]), step.count, (count) => set({ count })));
      if (!step.token && !step.original) { values(); }
    }
    if (attach) { add(control(s, "Which monster", path + ".from", [["monster", "One on the field"], ["graveyard", "One of the Graveyard: it is Special Summoned"]], step.from[0], (from) => set({ from: [from], side: from === "monster" ? "both" : "self", position: undefined })), "s6"); }
    if (picks.length && step.verb !== "union" && !attach && !inside) { add(control(s, "Which cards", path + ".pick", picks.map((k) => [k, k === "chosen" && TFWriter.broughtBefore(program, i) ? "The monster it brought" : k === "culprit" ? TFWriter.culpritName(program.timing) : k === "other" ? TFWriter.otherOf(program.timing) : TFWriter.PICKS[k]]), step.pick, (pick) => set({ pick }))); }
    const listed = step.pick === "choose" || step.pick === "all" || step.pick === "random", united = step.verb === "union" || attach;
    if (attach) {
      add(control(s, "Whose", path + ".side", Object.entries(TFWriter.SIDES).map(([k, w]) => [k, word(w)]), step.side, (side) => set({ side })));
      if (step.from[0] === "graveyard") { add(control(s, "Position", path + ".position", [["", "As the player chooses"], ["defense", "Face-up Defense"]], step.position, (position) => set({ position }))); }
    }
    if (listed && !united) {
      if (step.pick !== "all" && step.verb !== "move" && step.verb !== "retarget") {
        const most = step.pick === "choose" ? ["2", "3", "4", "5"].map((n) => ["-" + n, "Up to " + n]) : [];
        add(control(s, "How many", path + ".count", [...["1", "2", "3", "4", "5"].map((n) => [n, n]), ...most], (step.up_to ? "-" : "") + step.count, (n) => set({ count: String(Math.abs(n)), up_to: n < 0 })));
      }
      if (!v.theirs) { add(control(s, "Whose", path + ".side", Object.entries(TFWriter.SIDES).filter(([k]) => step.verb !== "discard" || k !== "both" || step.pick === "all").map(([k, w]) => [k, word(w)]), step.side, (side) => set({ side, ...(step.verb === "discard" ? { by: undefined } : {}) }))); }
    }
    if (step.verb === "damage_rule") {
      add(control(s, "Which damage", path + ".damage", [["", "All damage"], ...Object.entries(TFWriter.DAMAGE_KINDS)], step.damage, (damage) => set({ damage })));
      add(control(s, "How", path + ".change", Object.entries(TFWriter.DAMAGE_RULES), step.change, (change) => set({ change })));
    }
    if (step.verb === "battle_damage") {
      add(control(s, "Which damage", path + ".whose", Object.entries(TFWriter.WHOSE_DAMAGE), step.whose || "inflicts", (whose) => set({ whose })), "s6");
      add(control(s, "How", path + ".change", Object.entries(TFWriter.DAMAGE_CHANGES), step.change, (change) => set({ change })));
    }
    if (step.verb === "attack_cost") { add(control(s, "What is paid", path + ".pay", Object.entries(TFWriter.PAYS), step.pay || "life", (pay) => set({ pay, n: undefined }))); }
    const lasts = TFWriter.lasts(program.timing, step.verb);
    if (lasts.length) {
      add(control(s, "How long", path + ".until", lasts.map((k) => [k, k === "field" ? "While it stays on the field" : k === "damage_step" ? "Until the end of the Damage Step" : k ? (step.verb === "forbid" ? "In the next turn too" : "Until the end of the next turn") : "Until the end of the turn"]), step.until, (until) => set({ until })), "s6");
    }
    if (v.dest) {
      extra("dest", "Onto the opponent's field", step.dest, () => [control(s, "Whose field", path + ".dest", [["", "Yours"], ["opponent", "Your opponent's"]], step.dest, (dest) => set({ dest }))], { start: () => set({ dest: "opponent" }) });
      extra("position", "Its position", step.position, () => [control(s, "Position", path + ".position", step.verb === "token" ? [["", "Attack"], ["defense", "Defense"]] : [["", "As the player chooses"], ...Object.entries(TFWriter.POSITIONS)], step.position, (position) => set({ position }))]);
    }
    if (TFWriter.canWait(program.timing, step.verb, step.pick)) {
      extra("later", "Not now: in a later phase", step.later, () => [control(s, "It happens", path + ".later", [["", "Now"], ...Object.entries(TFWriter.LATERS)], step.later, (later) => set({ later }))], { start: () => set({ later: Object.keys(TFWriter.LATERS)[0] }) });
    }
    if (step.verb === "to_deck") { add(control(s, "Where", path + ".place", [...(step.from && step.from.includes("deck") ? [] : [["", "Shuffled into it"]]), ...Object.entries(TFWriter.PLACES).filter(([k]) => k !== "shuffle" || (step.from && step.from.includes("deck")))], step.place, (place) => set({ place }))); }
    if (listed && step.pick === "choose" && step.verb !== "summon" && !passive && !united) {
      if (step.verb === "discard") {
        if (step.side === "opponent") { add(control(s, "Who chooses", path + ".by", [["", "Your opponent"], ["self", "You"]], step.by, (by) => set({ by }))); }
      } else {
        extra("by", "Your opponent chooses", step.by, () => [control(s, "Who chooses", path + ".by", [["", "You"], ["opponent", "Your opponent"]], step.by, (by) => set({ by }))], { start: () => set({ by: "opponent" }) });
      }
    }
    if (listed && !passive && step.pick === "choose" && !united && first && TFWriter.canTarget(step)) {
      extra("no_target", "It does not target", step.no_target, () => [control(s, "Targeting", path + ".no_target", [["", "It targets: chosen at the activation"], ["1", "It does not target: chosen when it resolves"]], step.no_target ? "1" : "", (no) => set({ no_target: no === "1" }))],
        { wide: true, start: () => set({ no_target: true }) });
    }
    if (listed && step.from.includes("deck")) { extra("top", "Only the top cards of the Deck", step.top, () => [numberField("Only the top cards", path + ".top", step.top, { low: 0, high: 20, any: "Whole Deck" }, (top) => set({ top }))]); }
    const bonus = inside && BONUSES.find(([verb]) => verb === step.verb), own_ = program.do.filter((_, k) => !isBonus(program, k));
    const box = make("div", { className: inside ? "gets-one" : "material-row" });
    const head = make("header", {}, make("h4", { textContent: bonus ? bonus[1] : own_.length > 1 ? `Action ${own_.indexOf(step) + 1}` : "Action" }));
    if ((inside || own_.length > 1) && !attach) {
      const remove = make("button", { type: "button", className: "ghost remove", textContent: "Remove", onclick: () => { const with_ = [i, ...bonusesOf(program, i)]; put({ do: program.do.filter((_, k) => !with_.includes(k)) }); } });
      remove.setAttribute("aria-label", bonus ? "Remove bonus: " + bonus[1] : `Remove action ${own_.indexOf(step) + 1}`);
      head.append(remove);
    }
    box.append(head, row);
    if (listed) {
      if (v.from.length > 1 && !attach) { box.append(ticks(TFWriter.MOVES[step.verb] ? "From" : "Taken from", path + ".from", v.from.map((z) => [z, TFWriter.ZONES[z]]), step.from, (from) => set({ from }))); }
      const monsters = v.monsters || (step.from.length === 1 && step.from[0] === "monster");
      box.append(filterBox(s, path + ".filter", "Which", step.filter, monsters ? "monster" : "", (filter) => set({ filter }),
        likes, { rank: !passive, different: !passive }));
    }
    const about = TFWriter.aboutCards(card, program.timing, before, step.verb), words = { foe: "The monster it battles", chosen: "The chosen card", self: "This card", culprit: TFWriter.culpritName(program.timing), each: "The equipped monster" };
    if (about.length + i > 0 && program.timing !== "ritual" && !["nothing", "throw", "union", "attach"].includes(step.verb)) {
      const did = i > 0 && !passive && !program.one_of, now = step.only ? (step.only.not ? "!" : "") + step.only.card : step.if_did ? "did" : step.maybe ? "maybe" : "", can = did && Boolean(v.from);
      const only = (value) => set({ if_did: value === "did", maybe: value === "maybe", only: !value || value === "did" || value === "maybe" ? undefined : { role: step.only && step.only.role, card: value.replace("!", ""), not: value[0] === "!", filter: step.only && step.only.filter } });
      extras.unshift({ key: "only", label: "Only if…", parts: ["only"], on: Boolean(now), wide: true, clear: () => only(""), start: () => only(did ? "did" : about[0]), draw: () => [
        control(s, "Only if", path + ".only", [["", "Always"], ...(did ? [["did", "The action before did something"]] : []), ...(can ? [["maybe", "It is possible: the effect can be used without it"]] : []), ...about.flatMap((k) => [[k, words[k] + " is…"], ["!" + k, words[k] + " is not…"]])], now, only),
        ...(step.only && step.only.card === "foe" ? [control(s, "Its part in the battle", path + ".only.role", [["", "It attacks or is attacked"], ...Object.entries(TFWriter.ROLES)], step.only.role, (role) => set({ only: { ...step.only, role } })),
          make("p", { className: "muted", textContent: "It holds only while the damage of that battle is calculated." })] : []),
        ...(step.only && step.only.role !== "direct" ? [filterBox(s, path + ".only.filter", words[step.only.card] + (step.only.not ? " is not" : " is"), step.only.filter, step.only.card === "chosen" ? "" : "monster", (filter) => set({ only: { ...step.only, filter } }), step.only.card === "foe" ? ["each", ...likes] : likes.filter((k) => k !== step.only.card))] : [])] });
    }
    const results = program.one_of ? [] : TFWriter.resultsOf(program.chance);
    if (results.length) {
      box.append(ticks("It happens on", path + ".on", results.map((n) => [String(n), program.chance.kind === "die" ? String(n) : TFWriter.resultWords(program.chance, [n]).slice(3)]), (step.on || results).map(String), (on) => set({ on: on.map(Number) })));
    }
    if (step.against) {
      const against = (change) => set({ against: { ...step.against, ...change } });
      box.append(control(s, "Unaffected by the effects of", path + ".against.side", [["opponent", "Your opponent's cards"], ["self", "Your cards"], ["both", "All cards"]], step.against.side, (side) => against({ side })),
        control(s, "Which of them", path + ".except", [["", "Only these. None below: all"], ["1", "All but these"]], step.except ? "1" : "", (x) => set({ except: x === "1", against: x === "1" && !Object.keys(step.against.filter || {}).length ? { ...step.against, filter: { race: "divine-beast" } } : step.against })),
        filterBox(s, path + ".against.filter", step.except ? "All but these" : "Only these", step.against.filter, "", (filter) => against({ filter }), ["self"]));
    }
    if (step.verb === "forbid") { box.append(ticks("What", path + ".forbid", Object.entries(TFWriter.FORBIDS).filter(([k]) => passive ? k !== "next_turn" : !TFWriter.STANDING.includes(k)).map(([k, w]) => [k, word(w)]), step.forbid, (forbid) => set({ forbid })));
      if (TFWriter.forbidsSome(program.timing, step.forbid)) {
        if (step.filter) { box.append(control(s, TFWriter.SUMMON_FORBIDS.includes(step.forbid[0]) ? "For which monsters" : "For which cards", path + ".except", [["", "Only these"], ["1", "All but these"]], step.except ? "1" : "", (x) => set({ except: x === "1" }))); }
        box.append(filterBox(s, path + ".filter", "Which", step.filter, TFWriter.SUMMON_FORBIDS.includes(step.forbid[0]) ? "monster" : "", (filter) => set({ filter }), ["self"]));
      }
    }
    if (step.verb === "tributes") {
      box.append(filterBox(s, path + ".fits", "The Tributes", step.fits, "monster", (fits) => set({ fits }), ["self"]));
      extra("instead", "Only in this way", step.instead, () => [tick("Not with the usual Tributes", path + ".instead", Boolean(step.instead), (instead) => set({ instead }))], { start: () => set({ instead: true }) });
      extra("no_set", "Not to Set it", step.no_set, () => [tick("Only a Normal Summon, not a Set", path + ".no_set", Boolean(step.no_set), (no_set) => set({ no_set }))], { start: () => set({ no_set: true }) });
    }
    if (step.verb === "two_tributes") { box.append(filterBox(s, path + ".fits", "For the Tribute Summon of", step.fits, "monster", (fits) => set({ fits }), ["self"])); }
    if (step.verb === "use_for") {
      box.append(ticks("What it is used for", path + ".uses", Object.entries(TFWriter.USES).map(([k, w]) => [k, word(w)]), step.uses, (uses) => set({ uses })));
      add(control(s, "How", path + ".never", [["", "Only for these"], ["1", "Not for these"]], step.never ? "1" : "", (x) => set({ never: x === "1", alone: false })));
      box.append(filterBox(s, path + ".fits", step.uses.includes("cost") ? "The Summoned monster, or the card that asks" : "The Summoned monster", step.fits, step.uses.includes("cost") ? "" : "monster", (fits) => set({ fits }), ["self"]));
      if (!step.never && step.fits) { box.append(tick("And for nothing else", path + ".alone", Boolean(step.alone), (alone) => set({ alone }))); }
    }
    if (step.verb === "summon_if") { box.append(ticks("Which Summons", path + ".summons", [["normal_summon", "Normal Summon, or Set"], ["special_summon", "Special Summon"]], step.summons, (summons) => set({ summons }))); }
    if (step.verb === "more_summons") { box.append(filterBox(s, path + ".filter", "Only for", step.filter, "monster", (filter) => set({ filter }), ["self"])); }
    if (step.verb === "place") { extra("face_up", "Face-up, not Set", step.face_up, () => [tick("Face-up: only Continuous and Field cards", path + ".face_up", Boolean(step.face_up), (face_up) => set({ face_up }))], { wide: true, start: () => set({ face_up: true }) }); }
    if (step.verb === "one_kind") { add(control(s, "Only one", path + ".what", Object.entries(TFWriter.ONE_KINDS), step.what, (what) => set({ what }))); }
    if (step.verb === "block") { add(control(s, "Which zones", path + ".zone", [["monster", "Monster Zones"], ["spell_trap", "Spell & Trap Zones"]], step.zone || "monster", (zone) => set({ zone }))); }
    if (step.verb === "wear") { box.append(make("p", { className: "muted", textContent: "This card goes there from wherever it is. What it gives is another effect, with the moment To the monster it is equipped to." })); }
    if (step.verb === "copy") { box.append(make("p", { className: "muted", textContent: "Its ATK, DEF, Level, Type and picture do not change. In the Graveyard it is itself again." })); }
    if (step.verb === "lay") { box.append(make("p", { className: "muted", textContent: "There they have no effects of monsters. Special Summon can take them back." })); }
    if (step.verb === "equip" && before) { extra("onto", "To the monster chosen before", step.onto, () => [tick("To the monster chosen before, not to this card", path + ".onto", Boolean(step.onto), (onto) => set({ onto }))], { wide: true, start: () => set({ onto: true }) }); }
    if (step.verb === "move") { box.append(make("p", { className: "muted", textContent: "It goes to the next free zone of the same field." })); }
    if (step.verb === "summon") {
      extra("ignore", "Ignore its Summoning conditions", step.ignore, () => [tick("Ignore its Summoning conditions", path + ".ignore", Boolean(step.ignore), (ignore) => set({ ignore })),
        make("p", { className: "about", textContent: "Any monster can come, also a Fusion or Ritual Monster. It is not properly Summoned: after it leaves the field, other effects cannot bring it back." })], { wide: true, start: () => set({ ignore: true }) });
    }
    if (step.verb === "name") {
      if (before && !passive) { add(control(s, "Which name", path + ".as", [["", "This one"], ["chosen", "That of the card chosen before"]], step.as, (as) => set({ as }))); }
      if (!step.as) { box.append(cardField("The name of", { named: (step.fits || {}).named || "", original: (step.fits || {}).original || "" }, everyCard(), (found) => set({ fits: { named: found.named || "", original: found.original || "" } }), path + ".fits.named")); }
      if (passive) { box.append(ticks("Where", path + ".where", [["field", "On the field"], ["graveyard", "In the Graveyard"]], step.where, (where) => set({ where }))); }
      box.append(make("p", { className: "muted", textContent: "Its archetypes are those of that name too. Its effects stay." }));
    }
    if (step.verb === "ritual_material") {
      add(control(s, "How", path + ".way", Object.entries(TFWriter.RITUAL_MATERIALS), step.way, (way) => set({ way })));
      box.append(filterBox(s, path + ".fits", "For the Ritual Summon of", step.fits, "monster", (fits) => set({ fits }), ["self"]));
    }
    if (step.verb === "fusion" || step.verb === "ritual") {
      const rite = step.verb === "ritual";
      add(control(s, "The materials", path + ".consume", Object.entries(TFWriter.FUSED).map(([k, w]) => [k, rite && !k ? "Are Tributed" : w]), step.consume, (consume) => set({ consume })));
      if (rite) {
        add(control(s, "Their Levels", path + ".exact", [["", "Its Level or more"], ["1", "Exactly its Level"]], step.exact ? "1" : "", (x) => set({ exact: x === "1" })));
        box.append(ticks("The Ritual Monster is in", path + ".where", TFWriter.RITE_ZONES.map((z) => [z, TFWriter.ZONES[z]]), step.where || ["hand"], (where) => set({ where })));
      }
      box.append(ticks("Materials from", path + ".from", TFWriter.FUSION_ZONES.map((z) => [z, TFWriter.ZONES[z]]), step.from || TFWriter.FUSION_FROM, (from) => set({ from })));
      box.append(filterBox(s, path + ".fits", "Which materials", step.fits, "monster", (fits) => set({ fits }), likes));
      if (!rite) { box.append(tick("Also monsters that cannot be Summoned with a Spell, such as XYZ-Dragon Cannon", path + ".without_spell", Boolean(step.without_spell), (without_spell) => set({ without_spell }))); }
      extra("both", "Also monsters of the opponent", step.both, () => [tick("Also face-up monsters of the opponent's field", path + ".both", Boolean(step.both), (both) => set({ both }))], { wide: true, start: () => set({ both: true }) });
      if (card.type === "monster") { extra("itself", "This card is one of them", step.itself, () => [tick("This card has to be one of the materials", path + ".itself", Boolean(step.itself), (itself) => set({ itself }))], { wide: true, start: () => set({ itself: true }) }); }
      if (step.from && step.from.includes("graveyard") && !step.consume) { box.append(make("p", { className: "muted", textContent: "Those of the Graveyard are banished." })); }
      box.append(filterBox(s, path + ".filter", rite ? "Ritual Monsters it can bring" : "Fusion Monsters it can bring", step.filter, "monster", (filter) => set({ filter }), likes));
    }
    if (step.verb === "negate") { extra("keep", "Do not destroy the card", step.keep, () => [tick("Do not destroy the card", path + ".keep", Boolean(step.keep), (keep) => set({ keep }))], { start: () => set({ keep: true }) }); }
    if (v.rules) { box.append(ticks("Rules", path + ".rules", TFWriter.RULES.filter((r) => r.group !== "activation").map((r) => [r.key, r.label]), step.rules, (rules) => set({ rules }))); }
    if (!passive && !united && TFWriter.numbers(step.verb) && step.pick !== "all" && (listed || step.verb === "token")) {
      const pays = TFWriter.costsOf(program).some(TFWriter.paysCards), begin = { side: "self", from: ["monster"], filter: {} }, number = (change) => set({ number: { ...step.number, ...change } });
      const kinds = [["cards", "Cards somewhere"], ...(pays ? [["paid", "The cards that paid the cost"]] : []), ...(before ? [["chosen", "The cards chosen before"]] : []), ...(program.chance && program.chance.kind === "die" ? [["die", "The die"]] : []), ...(card.type === "monster" ? [["used", "The cards used for its Summon"]] : [])];
      extra("number", "As many as other cards", step.number, () => [
        control(s, "As many as", path + ".number.kind", kinds, step.number.from ? "cards" : Object.keys(step.number)[0], (k) => set({ number: k === "cards" ? begin : { [k]: true } })),
        ...(step.number.from ? [control(s, "Whose", path + ".number.side", Object.entries(TFWriter.SIDES).map(([k, w]) => [k, word(w)]), step.number.side, (side) => number({ side })),
          ticks("In", path + ".number.from", Object.entries(TFWriter.ZONES), step.number.from, (from) => number({ from })),
          filterBox(s, path + ".number.filter", "Which", step.number.filter, "", (filter) => number({ filter }), likes, { different: true })] : [])], { wide: true, parts: ["number.kind"], start: () => set({ number: pays ? { paid: true } : begin }) });
    }
    if (v.per && !step.mode && !step.of) {
      const pays = TFWriter.costsOf(program).some(TFWriter.paysCards), kinds = [["cards", "Cards somewhere"], ["counters", "The counters on this card"], ...(card.type === "monster" && program.timing !== "equipped" ? [["used", "The cards used for its Summon"]] : []), ...(pays && !passive ? [["paid", "The cards that paid the cost"]] : []),
        ...(before ? [["chosen", "The cards the action before took"]] : []), ...(program.chance && program.chance.kind === "die" ? [["die", "The result of the die"]] : []), ...(passive ? [] : [["link", "Its number in the chain"]])];
      const begin = { side: "self", from: ["graveyard"], filter: {} }, per = (change) => set({ per: { ...step.per, ...change } });
      extra("per", "Multiplied by a number of cards or counters", step.per, () => [
        control(s, "Multiplied by", path + ".per.kind", kinds, step.per.from ? "cards" : Object.keys(step.per)[0], (k) => set({ per: k === "cards" ? begin : { [k]: true } })),
        ...(step.per.counters ? [control(s, "Which counters", path + ".per.counter", counterKinds(true), step.per.counter || "", (counter) => set({ per: { counters: true, counter } }))] : []),
        ...(step.per.used ? [filterBox(s, path + ".per.filter", "Which", step.per.filter, "monster", (filter) => set({ per: { used: true, filter } }), ["self"])] : []),
        ...(step.per.from ? [control(s, "Whose", path + ".per.side", Object.entries(TFWriter.SIDES).map(([k, w]) => [k, word(w)]), step.per.side, (side) => per({ side })),
          ticks("In", path + ".per.from", Object.entries(TFWriter.ZONES), step.per.from, (from) => per({ from })),
          filterBox(s, path + ".per.filter", "Which", step.per.filter, "", (filter) => per({ filter }), likes, { different: true })] : [])], { wide: true, parts: ["per.kind"], start: () => set({ per: begin }) });
    }
    if (TFWriter.canLink(card, program.timing, step.verb, step.pick)) {
      extra("link", "Link them to this card", step.link, () => [control(s, "When this card leaves the field", path + ".link", Object.entries(TFWriter.LINKS), step.link, (link) => set({ link })),
        make("p", { className: "help", textContent: "Other effects of this card can be about them: in a filter, Something has happened to it, Is linked to this card." })], { wide: true, parts: ["link"], start: () => set({ link: "destroy" }) });
    }
    if (step.verb === "give") { box.append(givenList()); }
    if (extras.length) { box.append(criteria(s, path, "Add an option…", extras)); }
    if (!inside) { box.append(...bonusBox(s, program, passive, i, put)); }
    return box;
  }

  const joinOf = (s, x, path, set) => (x && x.join ? [control(s, "And, or", path + ".join", [["and", "And"], ["or", "Or"]], x.join, (join) => set({ ...x, join }))] : []);
  /* One of the conditions or costs, with its way out. */
  function clause(label, drop, inside) {
    const remove = make("button", { type: "button", className: "ghost drop", textContent: "×", title: "Remove", onclick: drop });
    remove.setAttribute("aria-label", "Remove: " + label);
    return make("div", { className: "clause" }, make("div", {}, ...inside), remove);
  }

  /* One condition. path: "if" or "ifs.N" */
  function conditionBox(s, program, when, path, set) {
    const row = make("div", { className: "grid" }), out = [row], add = (e, size) => { e.classList.add(size || "s4"); row.append(e); }, cond = (change) => set({ ...when, ...change });
    const whose = Object.entries(TFWriter.SIDES).map(([k, w]) => [k, word(w)]), did = when.kind === "did", points = did && Boolean(TFWriter.POINTS[when.what]);
    const about = TFWriter.aboutCards(card, program.timing, false).flatMap((k) => { const name = { self: "This card", each: "The equipped monster" }[k] || "The card it is about"; return [["card:" + k, name + " is…"], ["not:" + k, name + " is not…"]]; });
    const now = when.kind === "card" ? (when.not ? "not:" : "card:") + when.card : when.kind;
    joinOf(s, when, path, set).forEach((e) => add(e));
    add(control(s, "The condition", path + ".kind", [["did", "Something has happened"], ["count", "There are cards"], ["compare", "You have more or fewer than the opponent"], ["life", "Life points are"], ["counters", "There are counters"], ...(card.type === "monster" ? [["used", "Cards used for its Summon"]] : []), ["thrown", "The last throw of this card"], ["battle", "A monster battles now"], ...(program.timing === "always" || program.timing === "equipped" ? [] : [["chain", "Its place in the chain"]]), ["phase", "It is a phase of the turn"], ...about], now, (kind) => {
      const start = when.join ? { join: when.join } : {};
      return set(/:/.test(kind) ? { ...start, kind: "card", card: kind.split(":")[1], not: kind.startsWith("not"), filter: when.kind === "card" ? when.filter : {} } : { ...start, kind, side: kind === "count" ? "opponent" : "self", cmp: kind === "compare" ? "fewer" : "at_least" });
    }), when.join ? "s8" : "s12");
    if (did) {
      add(control(s, "Who", path + ".who", points ? [["self", "You"], ["opponent", "Your opponent"], ["both", "Either player"]] : [...Object.entries(TFWriter.DEED_WHO)], when.who, (who) => cond({ who })), "s6");
      add(control(s, "What", path + ".what", [...Object.entries(TFWriter.DEEDS).map(([k, w]) => [k, w, "A card"]), ...Object.entries(TFWriter.POINTS).map(([k, w]) => [k, w, "A player"])], when.what, (what) => cond({ what, cause: undefined, when: when.who === "this" && /summoned$/.test(what) && what !== when.what ? "summoned" : when.when, n: Boolean(TFWriter.POINTS[what]) === points ? when.n : undefined })), "s6");
      add(control(s, "During", path + ".when", Object.entries(TFWriter.DEED_WHENS).filter(([k]) => k !== "summoned" || when.who === "this"), when.when, (x) => cond({ when: x })), "s12");
    }
    if (when.kind === "compare") {
      add(control(s, "What", path + ".of", [["cards", "Cards"], ["life", "Life points"]], when.of, (of) => cond({ of })), "s6");
      add(control(s, "Compare", path + ".cmp", Object.entries(TFWriter.COMPARES), when.cmp, (cmp) => cond({ cmp })), "s6");
    }
    if (when.kind === "phase") { add(control(s, "Whose turn", path + ".side", [["self", "Yours"], ["opponent", "Your opponent's"], ["both", "Any"]], when.side, (side) => cond({ side })), "s6"); }
    if (when.kind === "battle") {
      add(control(s, "Which monster", path + ".who", [...(card.type === "monster" || card.subtype === "equip" ? [["this", card.type === "monster" ? "This card" : "The equipped monster"]] : []), ["self", "One of yours"], ["opponent", "One of your opponent's"], ["both", "Any"]], when.who, (who) => cond({ who })), "s6");
      add(control(s, "Its part", path + ".role", [["", "It attacks or is attacked"], ...Object.entries(TFWriter.ROLES)], when.role, (role) => cond({ role })), "s6");
      if (when.who !== "this") { out.push(filterBox(s, path + ".filter", "Which", when.filter, "monster", (filter) => cond({ filter }), ["self"])); }
    }
    if (when.kind === "life" || when.kind === "count") { add(control(s, "Of", path + ".side", when.kind === "life" ? [["self", "You"], ["opponent", "Your opponent"]] : whose, when.side, (side) => cond({ side })), "s6"); }
    if (when.kind === "counters") {
      add(control(s, "Which counters", path + ".counter", counterKinds(true), when.counter || "", (counter) => cond({ counter })), "s6");
      add(control(s, "On", path + ".on", Object.entries(TFWriter.COUNTERS_ON).map(([k, w]) => [k === "this" ? "" : k, word(w)]), when.on || "", (on) => cond({ on })), "s6");
    }
    const amount = [control(s, "Compare", path + ".cmp", [["at_least", "At least"], ["at_most", "At most"]], when.cmp, (cmp) => cond({ cmp })),
      numberField(did ? (points ? "Points" : "Times (at most 0: never)") : { life: "Life points", count: "Cards", counters: "Counters", used: "Cards", chain: "Chain Link", thrown: "Result (heads 1, tails 0)" }[when.kind], path + ".n", when.n, { low: 0, high: 60000 }, (n) => cond({ n }))];
    if (points || ["life", "count", "counters", "used", "chain", "thrown"].includes(when.kind)) { amount.forEach((e) => add(e, "s6")); }
    if (when.kind === "phase") { out.push(ticks("Which phases", path + ".phases", Object.entries(TFWriter.PHASES), when.phases, (phases) => cond({ phases }))); }
    if (when.kind === "card") { out.push(filterBox(s, path + ".filter", when.not ? "It is not" : "It is", when.filter, "monster", (filter) => cond({ filter }), TFWriter.likesOf(program.timing).filter((k) => k !== when.card))); }
    if (when.kind === "count" || (when.kind === "compare" && when.of === "cards")) { out.push(ticks("In", path + ".from", Object.entries(TFWriter.ZONES), when.from, (from) => cond({ from }))); }
    if (["count", "used"].includes(when.kind) || (when.kind === "compare" && when.of === "cards") || (did && !points && when.who !== "this")) { out.push(filterBox(s, path + ".filter", "Which", when.filter, when.kind === "used" ? "monster" : "", (filter) => cond({ filter }), TFWriter.likesOf(program.timing), { different: when.kind === "count" })); }
    if (did) {
      const can = TFWriter.deedCauseOf(when.what);
      if (can) { out.push(causeBox(s, path + ".cause", when.cause, can, when.what, (cause) => cond({ cause }))); }
      if (!points) { out.push(criteria(s, path, "Add how many times…", [{ key: "times", label: "A number of times, or never", parts: ["cmp", "n"], on: when.cmp !== "at_least" || when.n !== 1, clear: () => cond({ cmp: "at_least", n: 1 }), draw: () => amount }])); }
    }
    return out;
  }

  /* One cost. path: "cost" or "costs.N" */
  function costBox(s, program, cost, path, set) {
    const kinds = TFWriter.programCosts(card, program.timing, program.waits).filter((k) => k !== "none").map((k) => [k, k === "tribute_self" ? TFWriter.selfCost(program.timing, program.waits) : TFWriter.COST_KINDS[k].label]);
    const line = make("div", { className: "line" }), rule = TFWriter.COST_KINDS[cost.kind], out = [line];
    line.append(...joinOf(s, cost, path, set), control(s, "What is paid", path + ".kind", kinds, cost.kind, (kind) => set({ ...(cost.join ? { join: cost.join } : {}), kind })));
    if (rule.amount) { line.append(numberField(rule.amount.label, path + ".n", cost.n, rule.amount, (n) => set({ ...cost, n }))); }
    if (cost.kind === "counters") {
      line.append(control(s, "Which counters", path + ".counter", counterKinds(true), cost.counter || "", (counter) => set({ ...cost, counter })),
        control(s, "From", path + ".on", Object.entries(TFWriter.COUNTERS_ON).filter(([k]) => k !== "this" || !TFWriter.placeOfCost(program.timing, program.waits)).map(([k, w]) => [k === "this" ? "" : k, word(w)]), cost.on || "", (on) => set({ ...cost, on })));
    }
    if (cost.kind === "move") {
      line.append(control(s, "Whose", path + ".side", Object.entries(TFWriter.SIDES).map(([k, w]) => [k, word(w)]), cost.side, (side) => set({ ...cost, side })),
        control(s, "Where they go", path + ".to", Object.entries(TFWriter.GOES), cost.to, (to) => set({ ...cost, to })));
      if (cost.to !== "tribute") { out.push(ticks("From", path + ".from", Object.entries(TFWriter.ZONES).filter(([k]) => k !== cost.to), cost.from, (from) => set({ ...cost, from }))); }
    }
    if (rule.filter) {
      if (cost.n > 1) { out.push(tick(`As many as the player wants, from 1 to ${cost.n}`, path + ".up_to", Boolean(cost.up_to), (up_to) => set({ ...cost, up_to }))); }
      out.push(filterBox(s, path + ".filter", "Which cards can pay", cost.filter, cost.kind === "tribute" || (cost.from && cost.from.join() === "monster") ? "monster" : "", (filter) => set({ ...cost, filter }), TFWriter.likesOf(program.timing)));
    }
    return out;
  }

  /* An effect that is for other monsters has the choices of a monster. */
  function recipeForm(s, recipe) {
    const own = card;
    if (!recipe.given) { return ownForm(s, recipe); }
    card = TFWriter.GIVEN_CARD;
    try { return ownForm(s, recipe, own); } finally { card = own; }
  }
  function ownForm(s, recipe, own = card) {
    const program = TFWriter.upgrade(card, recipe);
    s.open = s.open || new Set();                       // what is open
    s.shown = s.shown || new Set();                     // fields that were added and have no value yet
    const put = (change) => {
      if ("timing" in change || "one_of" in change || (change.do && change.do.length !== program.do.length)) { s.shown.clear(); }     // what was added was for another effect
      s.text = TFWriter.build(TFWriter.compact(card, { ...program, ...change }));
      if (program.group && "limit" in change) { inGroup(program.group).forEach((x) => setProgram(x, { limit: change.limit })); drawScripts(); }
      redraw(s);
      changed();
    };
    /* list: the conditions or the costs, x the one at i, null to take it out; the first of them has a name of its own */
    const putList = (list, i, x, first, rest) => {
      const all = list.slice();
      all.splice(i, 1, ...(x ? [x] : []));
      put({ [first]: all[0], [rest]: all.slice(1) });
    };
    const another = (text, onclick) => make("button", { type: "button", className: "ghost", textContent: text, onclick });
    /* The activation of an Equip Spell begins with the monster it goes to; no other moment has that action. */
    const equipping = (timing) => (card.type === "spell" && card.subtype === "equip" && (timing === "activate") !== (program.do[0].verb === "attach")
      ? { do: timing === "activate" ? [{ verb: "attach", side: "both", from: ["monster"] }] : program.do.length > 1 ? program.do.slice(1) : [{}] } : {});
    const out = [], passive = program.timing === "always" || program.timing === "equipped";
    const when_ = control(s, "When", "timing", program.given ? GIVEN_TIMINGS() : TIMINGS_OF(card), program.timing, (timing) => put({ timing, ...equipping(timing) })), turns = TFWriter.TURNS[program.timing], whens = make("div", { className: "line" }, when_);
    if (program.timing === "would_be_destroyed" || program.timing === "other_destroyed") { whens.append(control(s, "How", "by", [["", "In battle or by an effect"], ...Object.entries(TFWriter.INSTEAD_BY)], program.by, (by) => put({ by }))); }
    if (turns) { whens.append(control(s, "Whose", "turn", [["", turns[0]], ["opponent", turns[1]], ["both", turns[2]]], program.turn, (turn) => put({ turn }))); }
    if (TFWriter.DOES.includes(program.timing)) { whens.append(control(s, "Who does it", "turn", Object.entries(TFWriter.DOERS), program.turn, (turn) => put({ turn }))); }
    const aims = TFWriter.aimsOf(card, program.timing);
    const attack = TFWriter.ATTACK_TIMINGS.includes(program.timing);
    if (aims.length) { whens.append(control(s, attack ? "What is attacked" : "What it targets", "aims", [["", attack ? "A monster or the player" : "Anything, or nothing"], ...aims.map((k) => [k, (attack ? TFWriter.ATTACK_AIMS : TFWriter.AIMS)[k]])], program.aims && program.aims.card, (k) => put({ aims: k ? { ...program.aims, card: k } : undefined }))); }
    if (TFWriter.ROLE_TIMINGS.includes(program.timing)) { whens.append(control(s, "Its part", "role", [["", "It attacks or is attacked"], ...Object.entries(TFWriter.ROLES).filter(([k]) => k !== "direct")], program.role, (role) => put({ role }))); }
    const places = TFWriter.waitsIn(card, program.timing);
    if (places.length) { whens.append(control(s, "Where this card waits for it", "waits", [["", "On the field"], ...places.map((k) => [k, { hand: "In the hand", graveyard: "In the Graveyard", banished: "Banished" }[k]])], program.waits, (waits) => put({ waits }))); }
    const comes = program.timing === "own_summon";
    if (!comes) { out.push(whens); }
    if (!own.token && !comes && (program.given || given().length || giver()) && !(given().length && s === giver())) {
      const from = giver();
      out.push(control(s, "Whose effect it is", "given", [["", "This card's"], ["1", "Of the monster that this card gives it to"]], program.given ? "1" : "", (x) => { put({ given: x === "1", do: x === "1" ? [{}] : program.do }); drawScripts(); }));
      if (program.given) {
        out.push(make("p", { className: "help" }, "Here \"This card\" is the monster that has the effect. ", ...(from ? [make("button", { type: "button", className: "ghost", textContent: "Given by " + numberOf(from), onclick: () => goTo("effect:" + from.key) })]
          : [make("span", { className: "bad", textContent: "No effect gives it yet: open the one that Summons the monster and press + An effect." })])));
      }
    }
    const about_ = TFWriter.WHICH[program.timing], cause = TFWriter.causeOf(program.timing);
    if (about_ !== undefined) { out.push(filterBox(s, "which", about_ ? "Which monster" : "Which card", program.which, about_, (which) => put({ which }), ["self"])); }
    if (aims.length && !attack) { out.push(ticks("Only when it does one of these things. None: whatever it does", "does", Object.entries(TFWriter.EFFECTS).map(([k, w]) => [k, w[0]]), program.does || [], (does) => put({ does }))); }
    if (program.aims && program.aims.card !== "this" && program.aims.card !== "player") { out.push(filterBox(s, "aims.filter", attack ? "Which monster is attacked" : "Which card it targets", program.aims.filter, attack ? "monster" : "", (filter) => put({ aims: { ...program.aims, filter } }), ["self"])); }
    if (cause) { out.push(causeBox(s, "cause", program.cause, cause, program.timing, (c) => put({ cause: c }))); }

    const ifs = TFWriter.ifsOf(program), costs = passive ? [] : TFWriter.costsOf(program), chance = program.chance, adds = [], only = program.do[0].verb === "nothing", attached = program.do[0].verb === "attach";
    const section = (name, ...inside) => out.push(make("section", { className: "part" }, make("h5", { textContent: name }), ...inside));
    const start = (label, parts, onclick) => { const e = another("+ " + label, onclick); e.dataset.adds = JSON.stringify({ "": parts }); return e; };
    const kindOf = (list) => (list.some((c) => c.kind === "life") ? "discard" : "life");
    if (ifs.length) {
      section("Only if", ...ifs.map((x, i) => clause("condition " + (i + 1), () => putList(ifs, i, null, "if", "ifs"), conditionBox(s, program, x, i ? `ifs.${i - 1}` : "if", (y) => putList(ifs, i, y, "if", "ifs")))),
        ...(ifs.length < TFWriter.CLAUSES ? [another("Add another condition", () => putList(ifs, ifs.length, { join: "and", kind: "did" }, "if", "ifs"))] : []));
    } else { adds.push(start("Condition", ["if.kind"], () => put({ if: { kind: "did" } }))); }
    if (costs.length) {
      section("Cost", ...costs.map((x, i) => clause("cost " + (i + 1), () => putList(costs, i, null, "cost", "costs"), costBox(s, program, x, i ? `costs.${i - 1}` : "cost", (y) => putList(costs, i, y, "cost", "costs")))),
        ...(costs.length < TFWriter.CLAUSES ? [another("Add another cost", () => putList(costs, costs.length, { join: "and", kind: kindOf(costs) }, "cost", "costs"))] : []));
    } else if (!passive) { adds.push(start("Cost", ["cost.kind"], () => put({ cost: { kind: "life" } }))); }
    if (chance) {
      section("Luck", clause("luck", () => put({ chance: undefined }), [make("div", { className: "line" }, control(s, "Luck", "chance.kind", Object.entries(TFWriter.CHANCES).filter(([k]) => k !== "none"), chance.kind, (kind) => put({ chance: { kind } })),
        control(s, "What it decides", "chance.each", [["", "Whether all of it happens"], ["each", "Each action says when it happens"]], chance.each ? "each" : "", (x) => put({ chance: { kind: chance.kind, each: x === "each" } })),
        ...(chance.each && chance.kind === "coin" ? [control(s, "How many coins", "chance.coins", [["1", "1"], ["2", "2"], ["3", "3"]], String(chance.coins), (n) => put({ chance: { ...chance, coins: Number(n) } }))] : []),
        ...(chance.kind === "die" && !chance.each ? [control(s, "It happens on", "chance.min", [1, 2, 3, 4, 5, 6].map((n) => [String(n), n === 1 ? "Any result" : n === 6 ? "6" : n + " or higher"]), chance.min, (min) => put({ chance: { ...chance, min } }))] : []))]));
    } else if (!passive && !only && !attached && !comes) { adds.push(start("Coin or die", ["chance.kind"], () => put({ chance: { kind: "coin" } }))); }
    if (!passive && TFWriter.canGroup(program.timing)) {
      const known = [...new Set(effectsOf().map(groupOf).filter(Boolean))].sort(), move = (n) => { join(s, n); redraw(s); changed(); drawScripts(); };
      if (program.group) { section("Group", clause("group", () => move(0), [control(s, "One choice with the other effects of", "group", [...new Set([...known, program.group])].map((n) => [String(n), "Group " + n]), String(program.group), (n) => move(Number(n))),
        make("button", { type: "button", className: "ghost", textContent: "Open the group", onclick: () => goTo("group:" + program.group) })])); }
      else { adds.push(another("+ Group", () => { const n = known[0] || freeGroup(); move(n); goTo("group:" + n); })); }
    }
    if (program.limit) { section("How often", clause("limit", () => put({ limit: undefined }), [control(s, "How often", "limit", Object.entries(TFWriter.LIMITS), program.limit, (limit) => put({ limit }))])); }
    else if (!passive) { adds.push(start("Limit for all copies", ["limit"], () => put({ limit: "name" }))); }
    if (adds.length) { out.push(make("div", { className: "actions" }, ...adds)); }
    if (comes) { out.push(control(s, "It comes to", "do.0.dest", [["", "Your field"], ["opponent", "Your opponent's field"]], program.do[0].dest, (dest) => put({ do: [{ ...program.do[0], dest }] })),
      tick("You cannot Normal Summon or Set in that turn", "do.0.alone", Boolean(program.do[0].alone), (alone) => put({ do: [{ ...program.do[0], alone }] }))); return out; }
    if ((program.one_of || program.do.filter((_, k) => !isBonus(program, k)).length > 1) && !passive && !attached) { out.push(tick("The player chooses one of the actions", "one_of", Boolean(program.one_of), (one_of) => put({ one_of })));
      if (program.one_of) { out.push(control(s, "Who chooses", "chooser", [["", "You"], ["opponent", "Your opponent"]], program.chooser, (chooser) => put({ chooser }))); } }
    program.do.forEach((step, i) => { if (!isBonus(program, i)) { out.push(stepBox(s, program, passive, step, i, put)); } });
    if (program.do.length < TFWriter.PROGRAM_STEPS && program.timing !== "ritual" && !program.do.some((x) => ["negate", "nothing", "throw", "union"].includes(x.verb))) {
      out.push(make("button", { type: "button", textContent: "Add an action", onclick: () => put({ do: [...program.do, { verb: passive ? "atk" : "draw" }] }) }));
    }
    if (TFWriter.canBeOptional(program.timing)) {
      out.push(tick("The player may choose not to", "optional", Boolean(program.optional), (optional) => put({ optional, in_time: undefined })));
      if (program.optional && program.timing !== "draw_phase") { out.push(tick("Never misses the timing", "in_time", Boolean(program.in_time), (in_time) => put({ in_time }))); }
      out.push(make("p", { className: "help", textContent: !program.optional ? "It has to happen, and never misses its timing."
        : program.timing === "draw_phase" ? "" : program.in_time ? "\"If... you can\": it can be used even when something else has happened since."
          : "\"When... you can\": it misses its timing when something else has happened since, for example when this card was the cost of an effect." }));
    }
    const words = withNames(TFWriter.describe(program));
    out.push(make("div", { className: "actions" },
      make("button", { type: "button", className: "ghost", textContent: "Add to card text", onclick: () => writeText(words, true) }),
      make("button", { type: "button", className: "ghost", textContent: "Replace card text", onclick: () => writeText(words, false) })));
    const code = make("details", { className: "filter", open: s.open.has("lua") }, make("summary", {}, make("b", { textContent: "Lua of this effect" })), TFLua.show(s.text.replace(/^-- editor:.*\n/, "").trimEnd()));
    code.ontoggle = () => { if (code.open) { s.open.add("lua"); } else { s.open.delete("lua"); } };
    out.push(code);
    if (recipe.program) { out.push(make("p", { className: "help", textContent: "Save the card and press Try to see it in a duel of the original game. The new engine accepts the card and skips this effect." })); }
    return out;
  }

  // ---- the cards the text of this one names (include/host_cards.h, host_card_names)
  const NAMES = F.names.maxItems;
  function drawNames() {
    const names = card.names || [], own = everyCard(), say = (k) => { const mine = own.find(([id]) => id === k); return mine ? mine[1] : gameName(k) || k; };
    $("e-names-now").textContent = names.length ? names.map(say).join(", ") : "none";
    const one = (i) => cardField(i < names.length ? "Card" : "Add a card", /^\d+$/.test(names[i] || "") ? { original: names[i] } : { named: names[i] || "" }, own, (found) => {
      const all = names.slice();
      all[i] = String(found.named || found.original || "");
      card.names = [...new Set(all.filter(Boolean))];
      if (!card.names.length) { delete card.names; }
      drawNames();
      changed();
    }, "names." + i);
    $("e-names-list").replaceChildren(...Array.from({ length: Math.min(NAMES, names.length + 1) }, (_, i) => one(i)));
    $("e-names-list").querySelectorAll("input").forEach((e) => { e.placeholder = "Write a name or a number"; });
  }

  // ---- the filters of the deck editor: they change no rule
  const tickedFilters = () => [...document.querySelectorAll("#e-genres input:checked")].map((e) => e.dataset.genre);
  function namesGenres() {
    const names = TFWriter.GENRES.filter((g) => tickedFilters().includes(g.key)).map((g) => g.label);
    $("e-genres-chosen").textContent = names.length ? names.join(" · ") : "None.";
  }
  function drawGenres(chosen) {
    $("e-genres").replaceChildren(...TFWriter.GENRES.map((g) => {
      const e = make("input", { type: "checkbox", checked: chosen.includes(g.key), onchange: () => { namesGenres(); changed(); } });
      e.dataset.genre = g.key;
      return make("label", { className: "check" }, e, iconOrRoom("filter", g.key), g.label);
    }));
    namesGenres();
  }
  function suggestGenres() {
    read();
    const programs = [], rules = [];
    let materials = false;
    scripts.forEach((s) => {
      const r = TFWriter.parse(s.text);
      if (!r) { return; }
      if (r.summon) { materials = materials || r.summon !== "special"; return; }
      rules.push(...TFWriter.rulesOf(r));
      const p = r.rules ? null : TFWriter.upgrade(card, r);
      if (p) { programs.push(p); }
    });
    const found = TFWriter.suggestFilters(card, programs, rules, materials), all = new Set([...tickedFilters(), ...found]);
    drawGenres([...all]);
    changed();
    $("e-genres-note").textContent = found.length ? "Ticked: " + found.map((k) => TFWriter.GENRES.find((g) => g.key === k).label).join(", ") + "." : "The effects of this card suggest none.";
  }

  /* The materials of a Summon, one box each. */
  function summonForm(s, recipe) {
    s.shown = s.shown || new Set();                     // the boxes of a material that were opened and have nothing ticked yet
    const out = [], M = TFWriter.MATERIAL_ZONES, special = recipe.summon === "special", known = host.cards ? host.cards() : [];
    const put = (change) => { s.text = TFWriter.build(TFWriter.normalizeSummon({ ...recipe, ...change })); redraw(s); changed(); };
    const total = (recipe.materials || []).reduce((n, m) => n + (m.count || 1), 0);
    if (special) {
      const e = make("select", { onchange: () => put({ when: e.value }) });
      e.dataset.part = "when";
      options(e, [["", "Whenever the materials are there"], ...Object.entries(TFWriter.SUMMON_WHENS)], recipe.when || "", "word", ["when"]);
      out.push(field("When", e));
      if (recipe.when) { out.push(make("p", { className: "help", textContent: recipe.materials.length ? "The materials are needed too: remove them if the condition is enough." : "It needs no materials." })); }
    }
    if (special) {
      out.push(make("button", { type: "button", className: "ghost", textContent: "Several costs, each its own way: 1 card from the hand, 1 from the Graveyard and 1 from the field, discards, life points…", onclick: () => {
        scripts.splice(scripts.indexOf(s), 1);
        addScript(TFWriter.costsOfSummon(recipe));
        drawScripts();
        changed();
      } }));
    }
    (recipe.materials || []).forEach((m, i) => {
      const set = (change) => put({ materials: recipe.materials.map((x, k) => (k === i ? { ...x, ...change } : x)) });
      const choose = (part, label, list, chosen, icons) => {
        const e = make("select", { onchange: () => set({ [part]: e.value }) });
        e.dataset.part = part;
        options(e, list, String(chosen || ""), icons || "word", [part]);
        return field(label, e);
      };
      const sized = (e, size) => { e.classList.add(size); return e; };
      const row = make("div", { className: "grid" });
      row.append(sized(choose("count", "How many", Array.from({ length: TFWriter.MATERIALS_MAX - total + (m.count || 1) }, (_, k) => [String(k + 1), String(k + 1)]), m.count || 1), special ? "s2" : "s3"));
      if (special) { row.append(sized(choose("zone", "From", [["", "Hand, field or Graveyard"], ...Object.entries(M)], m.zone, "word"), "s4")); }
      row.append(sized(cardField("Which monster", m, known, (one) => set(one), "named"), special ? "s6" : "s9"));
      if (m.original) { row.append(make("p", { className: "about", textContent: "This works only in the game itself: the test duels here do not have its cards." })); }
      if (!m.named && !m.original) {
        row.append(sized(archetypeField("Archetype", m.archetype, (archetype) => set({ archetype })), "s9"),
          sized(choose("level_min", "Level", [["", "Any"], ...Array.from({ length: F.level.maximum - 1 }, (_, k) => [String(k + 2), `${k + 2} or higher`])], m.level_min, "level"), "s3"));
        row.append(...aboutArchetype(m.archetype));
        for (const [key, name, list] of [["attribute", "Attribute", ATTRIBUTES()], ["race", "Type", RACES()]]) {
          const chosen = TFWriter.listOf(m[key]), shown = `material.${i}.${key}`;
          if (chosen.length || s.shown.has(shown)) { row.append(ticks(name + ": any, or one of these", key, list, chosen, (v) => set({ [key]: v }), key)); }
          else { row.append(make("button", { type: "button", className: "ghost adder", textContent: "+ " + name, onclick: () => { s.shown.add(shown); redraw(s); } })); }
        }
      }
      const head = make("header", {}, make("h4", { textContent: "Material " + (i + 1) }));
      if (recipe.materials.length > 1 || recipe.when) {
        const remove = make("button", { type: "button", className: "ghost remove", textContent: "Remove", onclick: () => {
          put({ materials: recipe.materials.filter((_, k) => k !== i) });
        } });
        remove.setAttribute("aria-label", "Remove material " + (i + 1));
        head.append(remove);
      }
      out.push(make("div", { className: "material-row" }, head, row));
    });
    if (recipe.materials && total < TFWriter.MATERIALS_MAX) {
      out.push(make("button", { type: "button", textContent: "Add a material", onclick: () => put({ materials: [...recipe.materials, special ? { zone: "graveyard" } : {}] }) }));
    }
    if (recipe.summon === "fusion") {
      const named = (recipe.materials || []).some((m) => m.named || m.original);
      out.push(tick("One named material can be replaced by a monster like King of the Swamp", "substitutes", Boolean(recipe.substitutes), (substitutes) => put({ substitutes })));
      out.push(make("p", { className: "help", textContent: recipe.substitutes && !named ? "It has no effect yet: only a material that names one monster can be replaced, not one asked for by Type, Attribute or archetype."
        : recipe.substitutes ? "At most one of them, and only a material that names one monster." : "Only with the materials above." }));
    }
    if (recipe.consume) {
      const e = make("select", { onchange: () => put({ consume: e.value }) });
      e.dataset.part = "consume";
      options(e, Object.entries(TFWriter.CONSUMES), recipe.consume, "word", ["consume"]);
      out.push(field("What happens to the materials", e));
    }
    return out;
  }

  /* What only this page knows, for the suggestions in a script: names of archetypes and of cards. */
  function names(type) {
    if (type === "card id") { return everyCard(); }
    return [...new Set([...ownArchetypes(), ...cardArchetypes(), ...TFWriter.ARCHETYPES])].map((name) => [name, ofGame(name) ? "the game's" : "yours"]);
  }

  function drawScripts() {
    const draw = (summon) => scripts.map((s, i) => [s, i]).filter(([s]) => isSummon(s) === summon && s !== rulesScript()).map(([s, i], n) => {
      const recipe = s.asCode ? null : TFWriter.parse(s.text), ghost = (textContent, onclick) => make("button", { type: "button", className: "ghost", textContent, onclick });
      const item = make("li", {}), head = make("div", { className: "script-head" }, make("h4", { textContent: summon ? (recipe ? (recipe.summon ? TFWriter.SUMMONS[recipe.summon].label : (scripts.filter(isOwnWay).length > 1 ? "Way " + (n + 1) + ": from" : "From") + " the " + ($("e-category").value === "fusion" ? "extra deck" : "hand") + ", as a Special Summon") : "Written by hand") : "Effect " + (n + 1) }));
      item.dataset.script = s.key;
      if (recipe) { head.append(ghost("Edit the script", () => { s.asCode = true; drawScripts(); })); }
      else if (TFWriter.parse(s.text)) { head.append(ghost("Back to choices", () => { s.asCode = false; drawScripts(); })); }
      const others = summon && isOwnWay(s) ? scripts.filter(isOwnWay).length - 1 : 0;
      if (!summon || !recipe || others > 0) {        // the only way made from choices goes away with the choice
        const remove = ghost("Remove", () => { scripts.splice(i, 1); videos.drop(s.name.replace(/\.lua$/, "")); drawScripts(); changed(); });
        remove.setAttribute("aria-label", summon ? "Remove " + (others > 0 ? "way " + (n + 1) : s.name) : "Remove effect " + (n + 1));
        head.append(remove);
      }
      const body = make("div", { className: "script-body" });
      s.editor = null;
      if (recipe && !summon) {                         // what it does, always there; the choices can be folded away
        const fold = make("button", { type: "button", className: "ghost fold", onclick: () => { s.folded = !s.folded; drawScripts(); } }, head.firstChild);
        fold.setAttribute("aria-expanded", String(!s.folded));
        head.prepend(fold);
        item.append(head, make("p", { className: "sentence", textContent: withNames(TFWriter.describe(TFWriter.upgrade(card, recipe))) }));
        if (s.folded) { return item; }
        item.append(body);
      } else { item.append(head, body); }
      if (summon && recipe && !recipe.summon) { body.append(make("p", { className: "sentence", textContent: withNames(TFWriter.describe(TFWriter.upgrade(card, recipe))) })); }
      if (recipe) { body.append(...(recipe.summon ? summonForm(s, recipe) : recipeForm(s, recipe))); }
      else {
        s.editor = TFLua.create({ value: s.text, label: "Script " + s.name, change: (text) => { s.text = text; changed(); }, names });
        body.append(s.editor.element, make("p", { className: "help" }, s.name + ". Ctrl+Space shows what can go here, the pointer on a word explains it. ", ...(TFWriter.parse(s.text) ? ["Once you change it, it stays code: the choices cannot read it back. "] : []),
          make("a", { href: "https://syruskyury.github.io/tagforce-decomp/lua/", target: "_blank", rel: "noopener", textContent: "Lua guide and reference" })));
      }
      return item;
    });
    $("e-scripts").replaceChildren(...draw(false));
    $("e-summons").replaceChildren(...draw(true));
    explainArchetypes();
    drawVideos();
    $("e-add").disabled = $("e-add-group").disabled = full();
    const ways = scripts.filter(isOwnWay).length;
    $("e-add-way").hidden = !ways;
    $("e-ways-help").hidden = ways < 2;
    $("e-add-way").disabled = full();
    drawTree();
    showPage();
  }

  function addScript(program) {
    let n = 1;
    while (scripts.some((s) => s.name === `effect-e${n}.lua`)) { n++; }
    scripts.push({ key: next++, name: `effect-e${n}.lua`, text: TFWriter.build(program ? TFWriter.normalizeProgram(card, program) : TFWriter.normalize(card, {})) });
  }
  function addEffect(program) {
    addScript(program);
    drawScripts();
    changed();
  }

  // ---- picture: kept as it is when the rules allow it, otherwise drawn again as a PNG the engine takes
  async function setPicture(file) {
    if (!file) { return; }
    let bytes = new Uint8Array(await file.arrayBuffer()), type = null;
    try { if (bytes.length <= KEEP_BYTES) { type = TFPatch.probeImage(bytes).type; } } catch (e) { type = null; }
    $("e-art-note").textContent = "";
    if (!type) {
      let image;
      try { image = await createImageBitmap(file); } catch (e) { $("e-art-note").textContent = "This file is not a picture the browser can read."; return; }
      const scale = Math.min(1, BIG_PICTURE / Math.max(image.width, image.height)), canvas = make("canvas", {});
      canvas.width = Math.max(1, Math.round(image.width * scale));
      canvas.height = Math.max(1, Math.round(image.height * scale));
      canvas.getContext("2d").drawImage(image, 0, 0, canvas.width, canvas.height);
      const blob = await new Promise((r) => canvas.toBlob(r, "image/png"));
      bytes = new Uint8Array(await blob.arrayBuffer());
      type = "image/png";
      $("e-art-note").textContent = `Converted to a PNG of ${canvas.width} × ${canvas.height}.`;
    }
    art = { type, bytes };
    $("e-art-remove").hidden = false;
    changed();
  }

  function close() { dirty = false; clearTimeout(timer); videos.close(); $("editor").hidden = true; host.close(); }

  function open(start, newHost) {
    host = newHost;
    dress();
    card = { ...start.card };
    scripts = start.scripts.map(([name, text]) => ({ key: next++, name, text }));
    const effects = scripts.filter((s) => !isSummon(s) && s !== rulesScript());
    if (effects.length > 1) { effects.forEach((s) => { s.folded = true; }); }      // first of all what the card does
    art = start.art;
    videos.open(start.clips || {});
    isNew = start.isNew;
    ownId = !isNew || Boolean(card.replaces);                                  // the id follows the name until the author or a first save fixes it
    const abilities = card.abilities || [], summon = card.summon || {};
    $("h-editor").textContent = card.replaces ? "Edit a card of the game" : isNew ? "New card" : "Edit card";
    $("e-name").value = card.name || "";
    $("e-type").value = card.type;
    options($("e-race"), F.race.enum.map((r) => [r, title(r)]), card.race || "dragon", "race");
    options($("e-attribute"), F.attribute.enum.map((a) => [a, title(a)]), card.attribute || "light", "attribute");
    options($("e-rarity"), Object.entries(TFWriter.RARITIES).map(([key, r]) => [key, r.label]), card.rarity || "common", "word", ["rarity"]);
    options($("e-frame"), [["", "Of its kind"], ["red", "Red"], ["blue", "Blue"], ["yellow", "Yellow"]], card.frame || "", "word", ["frame"]);
    options($("e-copies"), TFWriter.COPIES, String(card.copies === undefined ? 3 : card.copies), "word", ["copies"]);
    options($("e-obtain"), TFWriter.OBTAINS, card.obtain || "start", "word", ["obtain"]);
    $("e-password").value = card.password || "";
    if (!card.token && !card.replaces) { givePassword(); }
    $("e-counters").value = card.counters_max || "";
    $("e-level").value = card.level || 4;
    options($("e-subtype"), (SUBTYPES[card.type] || SUBTYPES.spell).map((s) => [s, title(s)]), card.subtype || "normal", "subtype");
    $("e-category").value = abilities.includes("fusion") ? "fusion" : abilities.includes("ritual") ? "ritual" : card.token ? "token" : "main";
    options($("e-class"), [["", "None"], ...Object.entries(TFWriter.CLASSES).map(([k, c]) => [k, c.label])], TFWriter.classOf(card), "word", ["class"]);
    $("e-atk").value = card.atk === undefined ? 1500 : card.atk;
    $("e-def").value = card.def === undefined ? 1000 : card.def;
    $("e-text").value = card.description || "";
    $("e-id").value = card.id;
    $("e-archetypes").value = (card.archetypes || []).map(TFWriter.archetypeLabel).join(", ");
    $("e-summon").querySelector("[value=written]").hidden = true;
    $("e-summon").value = summonChoice(summon);
    if ($("e-summon").value === "written") { $("e-summon").querySelector("[value=written]").hidden = false; }
    $("e-contact").checked = scripts.some((s) => isWay(s, "contact"));
    $("e-exclusive").checked = summon.special === "exclusive";
    $("e-keep").checked = Boolean(card.replaces) && Number(start.donor) === card.replaces;
    $("e-donor").value = start.donor && !$("e-keep").checked ? gameWords(start.donor) : "";
    $("e-art-remove").hidden = !art;
    $("e-delete").hidden = isNew;
    $("e-message").textContent = $("e-art-note").textContent = $("e-text-note").textContent = "";
    delete $("e-cancel").dataset.sure;
    delete $("e-delete").dataset.sure;
    delete $("e-clear").dataset.sure;
    $("e-files").open = false;
    $("e-rules-search").value = wrong = "";
    page = "general";
    $("editor").hidden = false;
    layout();
    gatherRules();
    drawRules();
    drawGenres(start.card.filters || []);
    drawNames();
    $("e-genres-note").textContent = "";
    read();
    drawTags();
    drawScripts();
    if (isNew && card.replaces) { refit(); read(); drawScripts(); }          // a Fusion Monster gets the place for its materials
    explainUnknown();
    show();
    dirty = isNew && Boolean(card.replaces);
    $("e-message").textContent = start.lost || "";
    window.scrollTo(0, 0);
    $("e-name").focus({ preventScroll: true });
  }

  // ---- once
  /* The lists written in the page get their icons when the editor opens the first time. */
  function dress() {
    [["e-type", "type"], ["e-category", "category"], ["e-summon", "word"]].forEach(([id, set]) => {
      const hidden = [...$(id).options].filter((o) => o.hidden).map((o) => o.value);
      options($(id), [...$(id).options].map((o) => [o.value, o.textContent]), $(id).value, set, [id]);
      [...$(id).options].forEach((o) => { o.hidden = hidden.includes(o.value); });
    });
  }
  /* A card with ? : on the field it is worth 0, and an effect that holds says how much more. */
  const unknown = () => ["atk", "def"].filter((k) => $("e-" + k).value.trim() === "?");
  function explainUnknown() {
    const said = scripts.map((s) => TFWriter.parse(s.text)).filter((r) => r && r.timing === "always" && r.do).flatMap((r) => r.do.filter((x) => x.pick === "self").map((x) => x.verb)), open = unknown().filter((k) => !said.includes(k));
    $("e-unknown-note").textContent = !unknown().length ? "Does it depend on something?" : open.length ? `${open.map((k) => k.toUpperCase()).join(" and ")} ? is worth 0 until an effect says how much.` : "An effect says how much the ? is worth.";
    $("e-unknown-atk").hidden = unknown().includes("atk");
    $("e-unknown-def").hidden = unknown().includes("def");
    $("e-unknown-rule").hidden = !open.length;
    return open;
  }
  ["atk", "def"].forEach((k) => { $("e-unknown-" + k).onclick = () => { $("e-" + k).value = "?"; changed(); }; });
  $("e-unknown-rule").onclick = () => { addEffect({ program: 1, timing: "always", do: explainUnknown().map((verb) => ({ verb, pick: "self", n: 1000, per: { side: "self", from: ["hand"], filter: {} } })) }); goTo("effect:" + scripts[scripts.length - 1].key); };
  ["e-text", "e-atk", "e-def", "e-counters", "e-archetypes", "e-donor"].forEach((id) => { $(id).oninput = changed; });
  $("e-text").addEventListener("input", () => { $("e-text-note").textContent = ""; });
  ["e-race", "e-attribute", "e-frame", "e-rarity", "e-copies"].forEach((id) => { $(id).onchange = changed; });
  $("e-keep").onchange = () => { layout(); changed(); refit(); changed(); };
  $("e-obtain").onchange = $("e-password").oninput = () => { explainObtain(); changed(); };
  $("e-archetypes").closest(".combo").append(suggest($("e-archetypes"), true, changed));
  $("e-level").oninput = () => { explainSummon(); changed(); };
  $("e-rules-search").oninput = (e) => { e.stopPropagation(); searchRules(); };
  $("e-rules-search").onkeydown = (e) => { if (e.key === "Enter") { e.preventDefault(); } };
  /* A card without a password gets one that no card of yours has, and none of the game's as soon as those are known. A card that has one keeps it. */
  function givePassword() {
    if ($("e-password").value) { return; }
    const own = host.passwords().map(([word]) => word), word = $("e-password").value = TFWriter.freePassword(own, Math.random);
    (host.taken ? host.taken() : Promise.resolve([])).then((game) => {
      if ($("e-password").value !== word || !game.includes(word)) { return; }
      $("e-password").value = TFWriter.freePassword([...own, ...game], Math.random);
      read();
      show();
    }).catch(() => {});
  }
  /* The scripts that name this card follow its id. */
  let lastId = "";
  const sameId = () => {
    const id = $("e-id").value.trim();
    if (id === lastId) { return; }
    let any = false;
    scripts.forEach((s) => { const text = lastId ? s.text.split(JSON.stringify(lastId)).join(JSON.stringify(id)) : s.text; any = any || text !== s.text; s.text = text; });
    lastId = id;
    if (any) { drawScripts(); }
  };
  $("e-name").onfocus = $("e-id").onfocus = () => { lastId = $("e-id").value.trim(); };
  $("e-name").oninput = () => { if (!ownId) { lastId = lastId || $("e-id").value.trim(); $("e-id").value = "custom." + TFWriter.slug($("e-name").value); sameId(); } changed(); };
  $("e-id").oninput = () => { ownId = true; sameId(); changed(); };
  ["e-type", "e-subtype", "e-category", "e-class", "e-summon", "e-contact", "e-exclusive"].forEach((id) => { $(id).onchange = () => { layout(); if ($("e-category").value !== "token" || $("e-type").value !== "monster") { if (!card.replaces) { givePassword(); } } changed(); refit(); changed(); }; });
  $("e-add").onclick = () => { addEffect(); goTo("effect:" + scripts[scripts.length - 1].key); };
  $("e-add-group").onclick = () => { const n = freeGroup(); newInGroup(n); if (!full()) { newInGroup(n); } drawScripts(); changed(); goTo("group:" + n); };
  $("e-add-way").onclick = () => addEffect({ program: 1, timing: "own_summon", cost: { kind: "life", n: 1000 } });
  $("e-group-add").onclick = () => { newInGroup(Number(page.slice(6))); drawScripts(); changed(); };
  $("e-genres-suggest").onclick = suggestGenres;
  { const box = $("e-donor").closest("label"), combo = make("div", { className: "combo s6 monster" }); box.classList.remove("s6", "monster"); box.replaceWith(combo);
    combo.append(box);
    combo.append(suggest($("e-donor"), false, changed, { label: "Cards", find: (typed) => findCards(typed, [], true) })); }
  $("e-art").onchange = (e) => { const f = e.target.files[0]; e.target.value = ""; setPicture(f); };
  $("e-art-remove").onclick = () => { art = null; $("e-art-remove").hidden = true; $("e-art-note").textContent = ""; changed(); };
  $("e-cancel").onclick = () => { if (!dirty || $("e-cancel").dataset.sure) { close(); } else { $("e-message").textContent = "Your changes are not saved. Press Cancel again to drop them."; $("e-cancel").dataset.sure = "1"; } };
  $("editor").addEventListener("input", () => { delete $("e-cancel").dataset.sure; delete $("e-delete").dataset.sure; delete $("e-clear").dataset.sure; $("e-message").textContent = ""; });
  /* Every field as for a new card. A card that was saved keeps its id, and stays as it is until the empty one is filled and saved. */
  $("e-clear").onclick = () => {
    if (dirty && !$("e-clear").dataset.sure) { $("e-message").textContent = "Press Clear again to empty every field."; $("e-clear").dataset.sure = "1"; return; }
    open({ card: { id: isNew && !card.replaces ? "custom.card" : card.id, name: "", type: "monster", ...(card.replaces ? { replaces: card.replaces } : {}) }, scripts: [], art: null, isNew, donor: "" }, host);
    if (!isNew) { dirty = true; $("e-message").textContent = "Emptied. The saved card changes only when you press Save card."; }
  };
  $("e-delete").onclick = async () => {
    if (!$("e-delete").dataset.sure) { $("e-message").textContent = "Press Delete card again to delete it."; $("e-delete").dataset.sure = "1"; return; }
    await host.remove();
    close();
  };
  $("e-form").onsubmit = async (e) => {
    e.preventDefault();
    read();
    const donor = donorNumber();
    if ($("e-type").value === "monster" && donor !== "" && !(/^\d{4}$/.test(donor) && Number(donor) >= 4000 && Number(donor) <= LAST)) {
      $("e-message").textContent = "No card of the game has the name or number written at Effect of a card of the game.";
      return;
    }
    if (videos.busy()) { $("e-message").textContent = "A video is still being converted. Wait for it, or cancel it."; return; }
    try { await host.save(draft()); close(); } catch (error) { $("e-message").textContent = error.message || String(error); }
  };
  addEventListener("beforeunload", (e) => { if (dirty) { e.preventDefault(); } });

  return { open, suggest, isOpen: () => !$("editor").hidden };
})();
