/* The card editor of cards.html: one card at a time, as fields instead of files.
 *
 *   TFEditor.open(start, host)    start: { card, scripts: [[name, text]], art: { type, bytes } | null, isNew }
 *     host.check(draft)           -> { why } where why is null when the engine accepts the card; called while the author types
 *     host.preview(draft, why)    -> an element that shows the card
 *     host.save(draft)            -> Promise; rejects with a message that stays on screen
 *     host.archetypes()           -> the archetypes of those cards, to offer them while the author types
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
  const MAX_SCRIPTS = 6, BIG_PICTURE = 1024, KEEP_BYTES = 3 * 1024 * 1024;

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
      Object.assign(card, { race: $("e-race").value, attribute: $("e-attribute").value, level: Number($("e-level").value), atk: stat("e-atk"), def: stat("e-def") });
      const other = (old.abilities || []).filter((a) => !["normal", "effect", "fusion", "ritual"].includes(a));
      const hasEffect = scripts.some((s) => s.name.startsWith("effect-"));
      const abilities = [...(category === "fusion" || category === "ritual" ? [category] : []), ...(hasEffect ? ["effect"] : []), ...other];
      card.abilities = abilities.length ? abilities : ["normal"];
      const summon = { ...(old.summon || {}) };
      const way = category === "main" ? $("e-summon").value : "normal";
      if (way !== "written") {
        delete summon.normal; delete summon.set; delete summon.special;
        if (way === "own" || way === "effect") { summon.normal = false; }
        if (way === "own") { summon.special = "restricted"; }
      }
      if (category === "token") { card.token = true; }
      else if (Object.keys(summon).length) { card.summon = summon; }
    } else { card.subtype = $("e-subtype").value; }
    if ($("e-rarity").value !== "common") { card.rarity = $("e-rarity").value; }
    if ($("e-copies").value !== "3" && !card.token) { card.copies = Number($("e-copies").value); }
    if (archetypes.length) { card.archetypes = [...new Set(archetypes)]; }
    const filters = tickedFilters();
    if (filters.length) { card.filters = filters; }
    if (old.distribution) { card.distribution = old.distribution; }
  }

  function draft() {
    const encoder = new TextEncoder(), files = [{ path: "card.toml", bytes: encoder.encode(TFWriter.toToml(card)) }];
    scripts.forEach((s) => files.push({ path: s.name, bytes: encoder.encode(s.text) }));
    if (art) { files.push({ path: art.type === "image/png" ? "artwork.png" : "artwork.jpg", bytes: art.bytes }); }
    const donor = $("e-donor").value.trim();
    if ($("e-type").value === "monster" && donor !== "") { files.push({ path: "original-effect.txt", bytes: encoder.encode(donor + "\n") }); }
    return { card, art, files };
  }

  function show() {
    const now = draft();
    let why;
    try { why = host.check(now).why; } catch (e) { why = e.message || String(e); }
    $("e-preview").replaceChildren(host.preview(now, why));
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
  function suggest(input, several, taken) {
    const list = make("ul", { hidden: true, id: "e-list-" + next++ });
    let shown = [], at = -1;
    list.setAttribute("role", "listbox");
    list.setAttribute("aria-label", "Archetypes");
    Object.entries({ role: "combobox", "aria-autocomplete": "list", "aria-expanded": "false", "aria-controls": list.id }).forEach(([k, v]) => input.setAttribute(k, v));
    const part = () => {                               // where the part with the cursor begins and ends
      if (!several) { return [0, input.value.length]; }
      const cursor = input.selectionStart, end = input.value.indexOf(",", cursor);
      return [input.value.lastIndexOf(",", cursor - 1) + 1, end < 0 ? input.value.length : end];
    };
    const hide = () => { list.hidden = true; at = -1; input.setAttribute("aria-expanded", "false"); input.removeAttribute("aria-activedescendant"); };
    const mark = (n) => {
      at = n;
      [...list.children].forEach((o, i) => o.setAttribute("aria-selected", String(i === at)));
      if (at >= 0) { input.setAttribute("aria-activedescendant", list.children[at].id); list.children[at].scrollIntoView({ block: "nearest" }); }
      else { input.removeAttribute("aria-activedescendant"); }
    };
    const take = ([name]) => {
      const [from, to] = part(), label = TFWriter.archetypeLabel(name);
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
      const mine = new Set([...cardArchetypes(), ...(host.asked ? host.asked() : []), ...scripts.flatMap((s) => TFWriter.archetypesOf(TFWriter.parse(s.text)))]);
      const others = several ? (input.value.slice(0, from) + "," + input.value.slice(to)).split(",").map(TFWriter.archetype).filter(Boolean) : [];
      if (!several) { ownArchetypes().forEach((name) => mine.add(name)); }
      // a field that is filled shows everything when it is opened, not only what it has
      shown = findArchetypes(!several && TFWriter.archetype(typed) === input.dataset.chosen ? "" : typed, others, mine);
      list.replaceChildren(...shown.map((one, i) => {
        const label = TFWriter.archetypeLabel(one[0]), k = typed.trim() ? label.toLowerCase().indexOf(typed.trim().toLowerCase()) : -1, n = typed.trim().length;
        const words = make("b", { style: "font-weight: inherit" }, ...(k < 0 || one[1] === "new" ? [label] : [label.slice(0, k), make("mark", { textContent: label.slice(k, k + n) }), label.slice(k + n)]));
        const o = make("li", { id: list.id + "-" + i, onclick: () => take(one) }, words, make("span", { textContent: one[1] }));
        o.setAttribute("role", "option");
        return o;
      }));
      mark(-1);
      list.scrollTop = 0;
      list.hidden = !shown.length;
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
    explainArchetypes();
    clearTimeout(timer);
    timer = setTimeout(show, 250);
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
    const names = TFWriter.RULES.filter((r) => has.includes(r.key)).map((r) => r.label);
    $("e-rules-chosen").textContent = names.length ? names.join(" · ") : "None. Choose…";
    $("e-rules").replaceChildren(...[["battle", "Battle"], ["protection", "Protection"], ["restriction", "Restrictions"], ["activation", "Activation"]].filter(([group]) => TFWriter.rulesFor(ruleKind()).some((r) => r.group === group)).map(([group, words]) => make("fieldset", {}, make("legend", { textContent: words }),
      ...TFWriter.RULES.filter((r) => r.group === group).map((r) => {
        const e = make("input", { type: "checkbox", checked: has.includes(r.key), onchange: () => {
          setRules([...document.querySelectorAll("#e-rules input:checked")].map((x) => x.dataset.rule));
          drawScripts();
          changed();
        } });
        e.dataset.rule = r.key;
        return make("label", { className: "check" }, e, iconOrRoom("word", r.key), r.label);
      }))));
  }

  // ---- fields that depend on the kind of card
  function layout() {
    const monster = $("e-type").value === "monster";
    document.querySelectorAll("#editor .monster").forEach((e) => { e.hidden = !monster; });
    $("e-subtype-box").hidden = monster;
    $("e-summon-way").hidden = $("e-category").value !== "main";
    const token = monster && $("e-category").value === "token";
    $("e-token-note").hidden = !token;
    $("e-copies").parentElement.hidden = token;
    [$("e-summon-help"), $("e-genres")].forEach((e) => { e.closest(".panel").hidden = token || (e.id === "e-summon-help" && !monster); });
    $("e-contact-box").hidden = $("e-category").value !== "fusion";
    explainSummon();
    if (!monster) { options($("e-subtype"), SUBTYPES[$("e-type").value].map((s) => [s, title(s)]), $("e-subtype").value, "subtype"); }
  }
  /* After the kind changed: choices that no longer fit are replaced, scripts written by hand stay. */
  function refit() {
    scripts.forEach((s) => {
      const recipe = TFWriter.parse(s.text);
      if (recipe && !recipe.summon && !recipe.rules) { s.text = TFWriter.build(TFWriter.compact(card, TFWriter.upgrade(card, recipe))); }
    });
    const rules = rulesScript();
    if (rules) { setRules(TFWriter.parse(rules.text).rules); }
    drawRules();
    const category = card.type === "monster" ? $("e-category").value : "", way = $("e-summon").value;
    needSummon("fusion", category === "fusion");
    needSummon("contact", category === "fusion" && $("e-contact").checked);
    if (category !== "main" || way !== "written") { needSummon("special", category === "main" && (way === "both" || way === "own")); }
    drawScripts();
  }

  // ---- how it is Summoned
  const isSummon = (s) => s.name.startsWith("summon-");
  /* Whether a script is one of the engine's three ways, also when it was written by hand. */
  const isWay = (s, way) => isSummon(s) && new RegExp("\\bSummon\\." + (way === "contact" ? "contact_fusion" : way) + "\\b").test(s.text);
  function needSummon(way, wanted) {
    const have = scripts.some((s) => isWay(s, way));
    if (wanted && !have) { scripts.push({ key: next++, name: TFWriter.SUMMONS[way].file, text: TFWriter.build(TFWriter.normalizeSummon({ summon: way })) }); }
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
      : category === "fusion" ? "By a Fusion Spell, with these materials from your hand or field. It waits in the extra deck and cannot be Normal Summoned."
        : { normal: `Like any monster: ${normally}. Effects can Special Summon it.`,
          both: `Like any monster, ${normally}; or in its own way, as a Special Summon that does not use up the turn's Normal Summon.`,
          own: "Never as a Normal Summon. Effects can bring it back only after it has been Summoned in its own way once.",
          effect: "Never as a Normal Summon, and it has no way of its own: only the effect of another card can Special Summon it.",
          written: "This combination was written by hand in card.toml. It stays as it is until you choose another one." }[$("e-summon").value];
  }

  // ---- effects
  const field = (label, control) => make("label", { textContent: label }, control);

  function archetypeField(label, chosen, set, part = "archetype") {
    const e = make("input", { type: "text", value: chosen ? TFWriter.archetypeLabel(chosen) : "", maxLength: 40, autocomplete: "off", spellcheck: false, placeholder: "Any" });
    let last = chosen || "";
    const take = () => { const now = TFWriter.archetype(e.value); if (now !== last) { last = now; set(now); } };
    e.onchange = take;
    e.dataset.part = part;
    e.dataset.chosen = last;
    return make("div", { className: "combo" }, field(label, e), suggest(e, false, take));
  }
  function aboutArchetype(name) {
    const p = make("p", { className: "about" });
    p.dataset.archetype = name;
    return p;
  }
  /* Draws the choices again and gives the cursor back to the field it was in. */
  function redraw(s) {
    const all = (part) => [...document.querySelectorAll(`[data-script="${s.key}"] [data-part="${part}"]`)];
    const e = document.activeElement, part = e && e.dataset.part, n = part ? all(part).indexOf(e) : -1;
    drawScripts();
    if (n >= 0 && all(part)[n]) { all(part)[n].focus(); }
  }

  // ---- one effect: when, a condition, a cost and up to five actions, with the same card filter everywhere (TFWriter.normalizeProgram)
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

  /* Which cards count. fixed: "monster" where only monsters make sense. */
  function filterBox(s, path, label, filter, fixed, set) {
    const f = filter || {}, put = (change) => set({ ...f, ...change }), kind = fixed || f.card || "";
    const summary = Object.keys(f).filter((k) => k !== "card" || !fixed).length ? TFWriter.filterWords(f, true, "") : fixed === "monster" ? "any monster" : "any card";
    const box = make("details", { className: "filter", open: s.open.has(path) }, make("summary", {}, make("b", { textContent: label + ": " }), summary));
    box.ontoggle = () => { if (box.open) { s.open.add(path); } else { s.open.delete(path); } };
    const grid = make("div", { className: "grid" }), add = (e, size) => { e.classList.add(size || "s4"); grid.append(e); };
    const part = (name) => path + "." + name;
    const less = make("div", { className: "grid" }), addLess = (e, size) => { e.classList.add(size || "s4"); less.append(e); };   // what is seldom asked for
    if (!fixed) { add(control(s, "Kind of card", part("card"), [["", "Any"], ...Object.entries(TFWriter.CARD_TYPES)], f.card, (v) => set({ ...f, card: v }), "type")); }
    if (kind === "monster" || kind === "") {
      add(control(s, "Attribute", part("attribute"), [["", "Any"], ...ATTRIBUTES()], f.attribute, (attribute) => put({ attribute }), "attribute"));
      add(control(s, "Type", part("race"), [["", "Any"], ...RACES()], f.race, (race) => put({ race }), "race"));
      add(control(s, "Level from", part("level_min"), [["", "Any"], ...LEVELS()], f.level_min, (level_min) => put({ level_min }), "level"), "s3");
      add(control(s, "Level up to", part("level_max"), [["", "Any"], ...LEVELS()], f.level_max, (level_max) => put({ level_max }), "level"), "s3");
      [["atk_min", "ATK from"], ["atk_max", "ATK up to"], ["def_min", "DEF from"], ["def_max", "DEF up to"]].forEach(([key, words]) =>
        (key[0] === "a" ? add : addLess)(numberField(words, part(key), f[key], { low: 0, high: 10000, step: 50, any: "Any" }, (v) => put({ [key]: v })), "s3"));
    }
    add(archetypeField("Archetype", f.archetype, (archetype) => put({ archetype }), part("archetype")));
    const known = host.cards ? host.cards() : [], GAME = "#game", numbered = Boolean(f.original) || s.open.has(part("number"));
    addLess(control(s, "One card by name", part("named"), [["", "Any"], ...(f.named && !known.some(([id]) => id === f.named) ? [[f.named, f.named]] : []), ...known, [GAME, "A card of the game…"]],
      numbered ? GAME : f.named, (v) => { if (v === GAME) { s.open.add(part("number")); put({ named: "", original: "" }); } else { s.open.delete(part("number")); put({ named: v, original: "" }); } }, "card"));
    if (numbered) { addLess(numberField("Number of the card", part("original"), f.original, { low: 4000, high: 6956, any: "4000 to 6956" }, (original) => put({ original }))); }
    addLess(control(s, "Face", part("face"), [["", "Any"], ["up", "Face-up"], ["down", "Face-down"]], f.face, (face) => put({ face })));
    addLess(control(s, "Battle position", part("position"), [["", "Any"], ["attack", "Attack"], ["defense", "Defense"]], f.position, (position) => put({ position })));
    const seldom = moreBox(s, part("more"), []);
    seldom.firstChild.textContent = "More";
    if (["def_min", "def_max", "named", "original", "face", "position", "monster", "spell", "other"].some((k) => f[k] !== undefined)) { seldom.open = true; }
    seldom.append(less);
    box.append(grid, seldom);
    if (kind === "monster" || kind === "") { seldom.append(ticks("Monster cards (none ticked: all)", part("monster"), TFWriter.MONSTER_KINDS.map((k) => [k, word(k)]), f.monster, (monster) => put({ monster }), "frame")); }
    if (kind !== "monster") { seldom.append(ticks("Spell and Trap icons (none ticked: all)", part("spell"), TFWriter.SPELL_KINDS.map((k) => [k, word(k)]), f.spell, (spell) => put({ spell }), "subtype")); }
    seldom.append(tick("Not the card itself", part("other"), Boolean(f.other), (other) => put({ other })));
    if (f.archetype) { box.append(aboutArchetype(f.archetype)); }
    return box;
  }

  /* A sentence names cards by their id: here the author sees their names. */
  function withNames(text) {
    const names = new Map([...(host.cards ? host.cards() : []), ...(host.tokens ? host.tokens() : [])]);
    return text.replace(/"([^"]+)"/g, (all, id) => (names.has(id) ? `"${names.get(id)}"` : all));
  }

  /* Fields that are seldom needed, closed; what is set in them is in the title. */
  function moreBox(s, path, set, ...inside) {
    const box = make("details", { className: "filter", open: s.open.has(path) }, make("summary", {}, make("b", { textContent: "More options" + (set.length ? ": " : "") }), set.join(", ")), ...inside);
    box.dataset.more = path;
    box.ontoggle = () => { if (box.open) { s.open.add(path); } else { s.open.delete(path); } };
    return box;
  }

  function stepBox(s, program, passive, step, i, put) {
    const before = !program.one_of && program.do.slice(0, i).some(TFWriter.choosesCards), first = i === 0 || Boolean(program.one_of);
    const set = (change) => put({ do: program.do.map((x, k) => (k === i ? { ...x, ...change } : x)) });
    const path = `do.${i}`, v = TFWriter.VERBS[step.verb], row = make("div", { className: "grid" });
    const add = (e, size) => { e.classList.add(size || "s4"); row.append(e); };
    const can = TFWriter.programVerbs(card, program.timing), more = make("div", { className: "grid" }), rare = [], addMore = (e, size) => { e.classList.add(size || "s4"); more.append(e); };
    const verbs = TFWriter.VERB_GROUPS.flatMap(([group, keys]) => keys.filter((k) => can.includes(k)).map((k) => [k, (!passive && TFWriter.VERBS[k].temporary) || TFWriter.VERBS[k].label, group]));
    add(control(s, "What happens", path + ".verb", verbs, step.verb, (verb) =>
      // an amount and a player mean something else for another action
      set({ verb, n: undefined, ...(["choose", "all", "random"].includes(step.pick) ? {} : { pick: undefined }), ...(v.who || TFWriter.VERBS[verb].who ? { side: undefined } : {}) })), "s6");
    const picks = TFWriter.picksFor(card, program.timing, step.verb, before);
    if (v.who) { add(control(s, "Who", path + ".side", [["self", "You"], ["opponent", "Your opponent"], ...(/^(look|order|win)/.test(step.verb) ? [] : [["both", "Each player"]])], step.side, (side) => set({ side }))); }
    const stat = (step.verb === "atk" || step.verb === "def") && !passive;
    if (step.verb === "level") { add(control(s, "Change", path + ".mode", [["", "Add or take"], ["set", "Becomes"]], step.mode, (mode) => set({ mode, n: undefined }))); }
    if (stat) { add(control(s, "Change", path + ".mode", [["", "Add or take points"], ...Object.entries(TFWriter.MODES)], step.mode, (mode) => set({ mode, n: undefined }))); }
    if (step.verb === "life") { add(control(s, "Change", path + ".mode", [["half", "Halve them"], ["double", "Double them"], ["set", "They become a value"]], step.mode, (mode) => set({ mode, n: undefined, of: undefined }))); }
    const sources = TFWriter.ofCards(card, program.timing, step.verb, before);
    if (sources.length && (!step.mode || step.mode === "set")) {
      add(control(s, "How much", path + ".of.card", [["", "A number"], ...sources.map((k) => [k, TFWriter.OF_CARDS[k]])], step.of && step.of.card, (from) =>
        set({ n: undefined, per: undefined, of: from ? { card: from, stat: step.of && step.of.stat } : undefined })), "s6");
      if (step.of) {
        if (step.of.stat) { add(control(s, "Its", path + ".of.stat", TFWriter.statsFor(program.timing).map((k) => [k, TFWriter.STATS[k]]), step.of.stat, (stat) => set({ n: (stat === "level") === (step.of.stat === "level") ? step.n : undefined, of: { ...step.of, stat } }))); }
        const rule = TFWriter.ofAmount(step.verb, step.of, step.mode);
        add(numberField(rule.label, path + ".n", step.n, rule, (n) => set({ n })));
      }
    }
    if (v.amount && !step.mode && !step.of) { add(numberField(v.amount.label, path + ".n", step.n, v.amount, (n) => set({ n }))); }
    if (step.mode === "set" && !step.of) { add(numberField("New value", path + ".n", step.n, step.verb === "level" ? { low: 1, high: 12 } : { low: 0, high: 10000, step: 100 }, (n) => set({ n }))); }
    if (step.verb === "token") {
      const known = host.tokens ? host.tokens() : [], all = step.token && !known.some(([id]) => id === step.token) ? [[step.token, step.token], ...known] : known;
      const game = TFWriter.GAME_TOKENS.map((t) => ["#" + t.number, `${t.label} Token (${t.from})`]);
      add(control(s, "Which Token", path + ".token", [["", "A plain Token, with these values"], ...all, ...game], step.original ? "#" + step.original : step.token, (v) =>
        set(v[0] === "#" ? { token: "", original: Number(v.slice(1)) } : { token: v, original: "" })), "s6");
      if (!known.length) { row.append(make("p", { className: "muted s12", textContent: "For a Token with its own name and picture make a new card, choose the kind Token, save it, and pick it here." })); }
    }
    if (step.verb === "attribute" || (step.verb === "token" && !step.token && !step.original)) { add(control(s, "Attribute", path + ".attribute", ATTRIBUTES(), step.attribute, (attribute) => set({ attribute }), "attribute")); }
    if (step.verb === "race" || (step.verb === "token" && !step.token && !step.original)) { add(control(s, "Type", path + ".race", RACES(), step.race, (race) => set({ race }), "race")); }
    if (step.verb === "token") {
      add(control(s, "How many", path + ".count", ["1", "2", "3", "4", "5"].map((n) => [n, n]), step.count, (count) => set({ count })));
      if (!step.token && !step.original) {
        add(control(s, "Level", path + ".level", LEVELS(), step.level, (level) => set({ level }), "level"));
        add(numberField("ATK", path + ".n", step.n, { low: 0, high: 10000, step: 100 }, (n) => set({ n })));
        add(numberField("DEF", path + ".def", step.def, { low: 0, high: 10000, step: 100 }, (def) => set({ def })));
      }
    }
    if (picks.length) { add(control(s, "Which cards", path + ".pick", picks.map((k) => [k, TFWriter.PICKS[k]]), step.pick, (pick) => set({ pick }))); }
    const listed = step.pick === "choose" || step.pick === "all" || step.pick === "random";
    if (listed) {
      if (step.pick !== "all") { add(control(s, "How many", path + ".count", ["1", "2", "3", "4", "5"].map((n) => [n, n]), step.count, (count) => set({ count }))); }
      if (!v.theirs) { add(control(s, "Whose", path + ".side", Object.entries(TFWriter.SIDES).map(([k, w]) => [k, word(w)]), step.side, (side) => set({ side }))); }
    }
    if (step.verb === "damage_rule") {
      add(control(s, "Which damage", path + ".damage", [["", "All damage"], ...Object.entries(TFWriter.DAMAGE_KINDS)], step.damage, (damage) => set({ damage })));
      add(control(s, "How", path + ".change", Object.entries(TFWriter.DAMAGE_CHANGES), step.change, (change) => set({ change })));
    }
    const lasts = TFWriter.lasts(program.timing, step.verb);
    if (lasts.length) {
      add(control(s, "How long", path + ".until", lasts.map((k) => [k, k === "field" ? "While it stays on the field" : k ? "In the next turn too" : "Until the end of the turn"]), step.until, (until) => set({ until })), "s6");
    }
    if (v.dest) {
      add(control(s, "Whose field", path + ".dest", [["", "Yours"], ["opponent", "Your opponent's"]], step.dest, (dest) => set({ dest })));
      add(control(s, "Position", path + ".position", step.verb === "token" ? [["", "Attack"], ["defense", "Defense"]] : [["", "As the player chooses"], ...Object.entries(TFWriter.POSITIONS)], step.position, (position) => set({ position })));
    }
    if (step.verb === "to_deck") { add(control(s, "Where", path + ".place", [["", "Shuffled into it"], ...Object.entries(TFWriter.PLACES)], step.place, (place) => set({ place }))); }
    if (listed && step.pick === "choose" && step.verb !== "summon" && !passive) {
      if (step.by) { rare.push("your opponent chooses"); }
      addMore(control(s, "Who chooses", path + ".by", [["", "You"], ["opponent", "Your opponent"]], step.by, (by) => set({ by })));
    }
    if (listed && !passive && step.pick === "choose") {
      if (first && TFWriter.canTarget(step)) {
        if (step.no_target) { rare.push("it does not target"); }
        addMore(control(s, "Targeting", path + ".no_target", [["", "It targets: chosen at the activation"], ["1", "It does not target: chosen when it resolves"]], step.no_target ? "1" : "", (no) => set({ no_target: no === "1" })), "s8");
      } else { more.append(make("p", { className: "muted s12", textContent: "Chosen when the effect resolves: it does not target." })); }
    }
    if (listed && step.from.includes("deck")) { if (step.top) { rare.push("only the top " + step.top); } addMore(numberField("Only the top cards", path + ".top", step.top, { low: 0, high: 20, any: "Whole Deck" }, (top) => set({ top }))); }
    const box = make("div", { className: "material-row" });
    const head = make("header", {}, make("h4", { textContent: program.do.length > 1 ? `Action ${i + 1}` : "Action" }));
    if (program.do.length > 1) {
      const remove = make("button", { type: "button", className: "ghost remove", textContent: "Remove", onclick: () => put({ do: program.do.filter((_, k) => k !== i) }) });
      remove.setAttribute("aria-label", `Remove action ${i + 1}`);
      head.append(remove);
    }
    box.append(head, row);
    if (listed) {
      if (v.from.length > 1) { box.append(ticks("Taken from", path + ".from", v.from.map((z) => [z, TFWriter.ZONES[z]]), step.from, (from) => set({ from }))); }
      const monsters = v.monsters || (step.from.length === 1 && step.from[0] === "monster");
      box.append(filterBox(s, path + ".filter", "Which", step.filter, monsters ? "monster" : "", (filter) => set({ filter })));
    }
    const about = TFWriter.aboutCards(card, program.timing, before), words = { chosen: "The chosen card", self: "This card", culprit: "The card it is about" };
    if (i > 0 && !passive && !program.one_of) {
      const now = step.only ? (step.only.not ? "!" : "") + step.only.card : step.if_did ? "did" : "", line = make("div", { className: "line" });
      line.append(control(s, "Only if", path + ".only", [["", "Always"], ["did", "The action before did something"], ...about.flatMap((k) => [[k, words[k] + " is…"], ["!" + k, words[k] + " is not…"]])], now, (v) =>
        set({ if_did: v === "did", only: !v || v === "did" ? undefined : { card: v.replace("!", ""), not: v[0] === "!", filter: step.only && step.only.filter } })));
      row.before(line);
      if (step.only) {
        if (!s.open.has(path + ".only.shown")) { s.open.add(path + ".only.shown"); s.open.add(path + ".only.filter"); }
        row.before(filterBox(s, path + ".only.filter", words[step.only.card] + (step.only.not ? " is not" : " is"), step.only.filter, step.only.card === "chosen" ? "" : "monster", (filter) => set({ only: { ...step.only, filter } })));
      }
    }
    if (more.childElementCount) { box.append(moreBox(s, path + ".more", rare, more)); }
    if (step.verb === "forbid") { box.append(ticks("What", path + ".forbid", Object.entries(TFWriter.FORBIDS).map(([k, w]) => [k, word(w)]), step.forbid, (forbid) => set({ forbid }))); }
    if (step.verb === "negate") { box.append(tick("Do not destroy the card", path + ".keep", Boolean(step.keep), (keep) => set({ keep }))); }
    if (v.rules) { box.append(ticks("Rules", path + ".rules", TFWriter.RULES.filter((r) => r.group !== "activation").map((r) => [r.key, r.label]), step.rules, (rules) => set({ rules }))); }
    if (v.per && !step.mode && !step.of) {
      box.append(tick("Multiply by a number of cards or counters", path + ".per", Boolean(step.per), (on) => set({ per: on ? { side: "self", from: ["graveyard"], filter: {} } : undefined })));
      if (step.per) { box.append(tick("Count the counters on this card", path + ".per.counters", Boolean(step.per.counters), (on) => set({ per: on ? { counters: true } : { side: "self", from: ["graveyard"], filter: {} } }))); }
      if (step.per && !step.per.counters) {
        const per = (change) => set({ per: { ...step.per, ...change } });
        box.append(control(s, "For each card of", path + ".per.side", Object.entries(TFWriter.SIDES).map(([k, w]) => [k, word(w)]), step.per.side, (side) => per({ side })),
          ticks("In", path + ".per.from", Object.entries(TFWriter.ZONES), step.per.from, (from) => per({ from })),
          filterBox(s, path + ".per.filter", "Counting", step.per.filter, "", (filter) => per({ filter })));
      }
    }
    return box;
  }

  function recipeForm(s, recipe) {
    const program = TFWriter.upgrade(card, recipe);
    s.open = s.open || new Set();                       // the filters that are open
    const put = (change) => {
      s.text = TFWriter.build(TFWriter.compact(card, { ...program, ...change }));
      redraw(s);
      changed();
    };
    let extra = null;
    const out = [], passive = program.timing === "always" || program.timing === "equipped";
    const when_ = control(s, "When", "timing", TFWriter.timings(card).map((t) => [t.key, t.label]), program.timing, (timing) => put({ timing })), turns = TFWriter.TURNS[program.timing], whens = make("div", { className: "line" }, when_);
    if (program.timing === "would_be_destroyed") { whens.append(control(s, "How", "by", [["", "In battle or by an effect"], ...Object.entries(TFWriter.INSTEAD_BY)], program.by, (by) => put({ by }))); }
    if (turns) { whens.append(control(s, "Whose", "turn", [["", turns[0]], ["opponent", turns[1]], ["both", turns[2]]], program.turn, (turn) => put({ turn }))); }
    out.push(whens);

    if (!passive) {
      const when = program.if, row = make("div", { className: "grid" }), add = (e, size) => { e.classList.add(size || "s3"); row.append(e); };
      add(control(s, "Only if", "if.kind", [["", "Always"], ["count", "There are cards"], ["life", "Life points are"], ["counters", "Counters on this card"], ...TFWriter.aboutCards(card, program.timing, false).flatMap((k) => [["card:" + k, k === "self" ? "This card is…" : "The card it is about is…"], ["not:" + k, k === "self" ? "This card is not…" : "The card it is about is not…"]])], when ? (when.kind === "card" ? (when.not ? "not:" : "card:") + when.card : when.kind) : "", (kind) =>
        put({ if: /:/.test(kind) ? { kind: "card", card: kind.split(":")[1], not: kind.startsWith("not"), filter: when && when.kind === "card" ? when.filter : {} } : kind ? { kind, side: kind === "count" ? "opponent" : "self", cmp: "at_least" } : undefined })), when ? "s3" : "s6");
      if (when && when.kind !== "card") {
        const cond = (change) => put({ if: { ...when, ...change } });
        if (when.kind !== "counters") { add(control(s, "Of", "if.side", (when.kind === "life" ? [["self", "You"], ["opponent", "Your opponent"]] : Object.entries(TFWriter.SIDES).map(([k, w]) => [k, word(w)])), when.side, (side) => cond({ side }))); }
        add(control(s, "Compare", "if.cmp", [["at_least", "At least"], ["at_most", "At most"]], when.cmp, (cmp) => cond({ cmp })));
        add(numberField({ life: "Life points", count: "Cards", counters: "Counters" }[when.kind], "if.n", when.n, { low: 0, high: 60000 }, (n) => cond({ n })));
      }
      const seldom = [row];
      if (when && when.kind === "card") { seldom.push(filterBox(s, "if.filter", when.not ? "It is not" : "It is", when.filter, "monster", (filter) => put({ if: { ...when, filter } }))); }
      if (when && when.kind === "count") {
        seldom.push(ticks("In", "if.from", Object.entries(TFWriter.ZONES), when.from, (from) => put({ if: { ...when, from } })),
          filterBox(s, "if.filter", "Which", when.filter, "", (filter) => put({ if: { ...when, filter } })));
      }
      const chance = program.chance, luck = make("div", { className: "line" });
      luck.append(control(s, "Luck", "chance.kind", Object.entries(TFWriter.CHANCES), chance ? chance.kind : "none", (kind) => put({ chance: { kind } })));
      if (chance && chance.kind === "die") { luck.append(control(s, "It happens on", "chance.min", [2, 3, 4, 5, 6].map((n) => [String(n), n === 6 ? "6" : n + " or higher"]), chance.min, (min) => put({ chance: { ...chance, min } }))); }
      const cost = program.cost, kinds = TFWriter.programCosts(card, program.timing).map((k) => [k, k === "tribute_self" ? { label: TFWriter.selfCost(program.timing) } : TFWriter.COST_KINDS[k]]);
      const line = make("div", { className: "line" });
      line.append(control(s, "Cost", "cost.kind", kinds.map(([k, c]) => [k, c.label]), cost ? cost.kind : "none", (kind) => put({ cost: { kind } })));
      if (cost && TFWriter.COST_KINDS[cost.kind].amount) { line.append(numberField(TFWriter.COST_KINDS[cost.kind].amount.label, "cost.n", cost.n, TFWriter.COST_KINDS[cost.kind].amount, (n) => put({ cost: { ...cost, n } }))); }
      const often = make("div", { className: "line" }, control(s, "How often", "limit", [["", /^(ignition|quick|from_)/.test(program.timing) ? "Once per turn, each copy" : program.timing === "would_be_destroyed" ? "Once per turn, each copy" : "Every time"], ...Object.entries(TFWriter.LIMITS)], program.limit, (limit) => put({ limit })));
      seldom.push(often, ...(program.do[0].verb === "nothing" ? [] : [luck]));
      out.push(line);
      if (cost && TFWriter.COST_KINDS[cost.kind].filter) { out.push(filterBox(s, "cost.filter", "Which cards can pay", cost.filter, cost.kind === "tribute" ? "monster" : "", (filter) => put({ cost: { ...cost, filter } }))); }
      const set = [when && "only if…", program.limit && TFWriter.LIMITS[program.limit].toLowerCase(), chance && (chance.kind === "coin" ? "a coin" : "a die")].filter(Boolean);
      extra = moreBox(s, "more", set, ...seldom);
    }

    if (extra) { out.push(extra); }
    if (program.do.length > 1 && !passive) { out.push(tick("The player chooses one of the actions", "one_of", Boolean(program.one_of), (one_of) => put({ one_of }))); }
    program.do.forEach((step, i) => {
      const box = stepBox(s, program, passive, step, i, put);
      out.push(box);
    });
    if (program.do.length < TFWriter.PROGRAM_STEPS && !program.do.some((x) => ["negate", "fusion", "ritual", "nothing"].includes(x.verb))) {
      out.push(make("button", { type: "button", textContent: "Add an action", onclick: () => put({ do: [...program.do, { verb: passive ? "atk" : "draw" }] }) }));
    }
    if (TFWriter.canBeOptional(program.timing)) { out.push(tick("The player may choose not to", "optional", Boolean(program.optional), (optional) => put({ optional }))); }
    out.push(make("p", { className: "sentence", textContent: withNames(TFWriter.describe(program)) }));
    const code = make("details", { className: "filter", open: s.open.has("lua") }, make("summary", {}, make("b", { textContent: "Lua of this effect" })), TFLua.show(s.text.replace(/^-- editor:.*\n/, "").trimEnd()));
    code.ontoggle = () => { if (code.open) { s.open.add("lua"); } else { s.open.delete("lua"); } };
    out.push(code);
    if (recipe.program) { out.push(make("p", { className: "help", textContent: "Save the card and press Try to see it in a duel of the original game. The new engine accepts the card and skips this effect." })); }
    return out;
  }

  // ---- the filters of the deck editor: they change no rule
  const tickedFilters = () => [...document.querySelectorAll("#e-genres input:checked")].map((e) => e.dataset.genre);
  function namesGenres() {
    const names = TFWriter.GENRES.filter((g) => tickedFilters().includes(g.key)).map((g) => g.label);
    $("e-genres-chosen").textContent = names.length ? names.join(" · ") : "None. Choose…";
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
    const out = [], M = TFWriter.MATERIAL_ZONES, special = recipe.summon === "special", known = host.cards ? host.cards() : [], GAME = "#game";
    const put = (change) => { s.text = TFWriter.build(TFWriter.normalizeSummon({ ...recipe, ...change })); redraw(s); changed(); };
    const total = (recipe.materials || []).reduce((n, m) => n + (m.count || 1), 0);
    s.numbered = s.numbered || new Set();              // the materials whose card of the game is about to be written
    if (special) {
      const e = make("select", { onchange: () => put({ when: e.value }) });
      e.dataset.part = "when";
      options(e, [["", "Whenever the materials are there"], ...Object.entries(TFWriter.SUMMON_WHENS)], recipe.when || "", "word", ["when"]);
      out.push(field("When", e));
      if (recipe.when) { out.push(make("p", { className: "help", textContent: recipe.materials.length ? "The materials are needed too: remove them if the condition is enough." : "It needs no materials." })); }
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
      const row = make("div", { className: "grid" }), numbered = Boolean(m.original) || s.numbered.has(i);
      row.append(sized(choose("count", "How many", Array.from({ length: TFWriter.MATERIALS_MAX - total + (m.count || 1) }, (_, k) => [String(k + 1), String(k + 1)]), m.count || 1), special ? "s2" : "s3"));
      if (special) { row.append(sized(choose("zone", "From", [["", "Hand, field or Graveyard"], ...Object.entries(M)], m.zone, "word"), "s4")); }
      const names = known.some(([id]) => id === m.named) || !m.named ? known : [[m.named, m.named], ...known];
      const which = choose("named", "Which monster", [["", "Any that fits"], ...names, [GAME, "A card of the game…"]], numbered ? GAME : m.named), select = which.querySelector("select");
      select.onchange = () => {
        if (select.value === GAME) { s.numbered.add(i); set({ named: "" }); } else { s.numbered.delete(i); set({ named: select.value, original: "" }); }
      };
      row.append(sized(which, special ? "s6" : "s9"));
      if (numbered) {
        const e = make("input", { type: "text", inputMode: "numeric", maxLength: 4, value: m.original || "", autocomplete: "off", placeholder: "4000 to 6956", onchange: () => {
          const v = e.value.trim(), ok = v === "" || (/^\d+$/.test(v) && Number(v) >= 4000 && Number(v) <= 6956);
          e.setCustomValidity(ok ? "" : "A card of the game has a number from 4000 to 6956");
          if (ok) { set({ original: v }); } else { e.reportValidity(); }
        } });
        e.dataset.part = "original";
        row.append(field("Number of the card", e), make("p", { className: "about", textContent: "The Cards menu of the game saves the list of numbers. This works only in the game itself: the test duels here do not have its cards." }));
      }
      if (!m.named && !numbered) {
        row.append(sized(archetypeField("Archetype", m.archetype, (archetype) => set({ archetype })), "s3"), sized(choose("attribute", "Attribute", [["", "Any"], ...F.attribute.enum.map((a) => [a, title(a)])], m.attribute, "attribute"), "s3"),
          sized(choose("race", "Type", [["", "Any"], ...F.race.enum.map((r) => [r, title(r)])], m.race, "race"), "s3"),
          sized(choose("level_min", "Level", [["", "Any"], ...Array.from({ length: F.level.maximum - 1 }, (_, k) => [String(k + 2), `${k + 2} or higher`])], m.level_min, "level"), "s3"));
        if (m.archetype) { row.append(aboutArchetype(m.archetype)); }
      }
      const head = make("header", {}, make("h4", { textContent: "Material " + (i + 1) }));
      if (recipe.materials.length > 1 || recipe.when) {
        const remove = make("button", { type: "button", className: "ghost remove", textContent: "Remove", onclick: () => {
          s.numbered = new Set([...s.numbered].filter((k) => k !== i).map((k) => (k > i ? k - 1 : k)));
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
    if (type === "card id") { return host.cards ? host.cards() : []; }
    return [...new Set([...ownArchetypes(), ...cardArchetypes(), ...TFWriter.ARCHETYPES])].map((name) => [name, ofGame(name) ? "the game's" : "yours"]);
  }

  function drawScripts() {
    const draw = (summon) => scripts.map((s, i) => [s, i]).filter(([s]) => isSummon(s) === summon && s !== rulesScript()).map(([s, i], n) => {
      const recipe = s.asCode ? null : TFWriter.parse(s.text), ghost = (textContent, onclick) => make("button", { type: "button", className: "ghost", textContent, onclick });
      const item = make("li", {}), head = make("div", { className: "script-head" }, make("h4", { textContent: summon ? (recipe ? TFWriter.SUMMONS[recipe.summon].label : "Written by hand") : "Effect " + (n + 1) }));
      item.dataset.script = s.key;
      if (recipe) { head.append(ghost("Edit the script", () => { s.asCode = true; drawScripts(); })); }
      else if (TFWriter.parse(s.text)) { head.append(ghost("Back to choices", () => { s.asCode = false; drawScripts(); })); }
      if (!summon || !recipe) {                      // a way made from choices goes away with the choice
        const remove = ghost("Remove", () => { scripts.splice(i, 1); drawScripts(); changed(); });
        remove.setAttribute("aria-label", summon ? "Remove " + s.name : "Remove effect " + (n + 1));
        head.append(remove);
      }
      const body = make("div", { className: "script-body" });
      s.editor = null;
      if (recipe) { body.append(...(summon ? summonForm(s, recipe) : recipeForm(s, recipe))); }
      else {
        s.editor = TFLua.create({ value: s.text, label: "Script " + s.name, change: (text) => { s.text = text; changed(); }, names });
        body.append(s.editor.element, make("p", { className: "help" }, s.name + ". Ctrl+Space shows what can go here, the pointer on a word explains it. ", ...(TFWriter.parse(s.text) ? ["Once you change it, it stays code: the choices cannot read it back. "] : []),
          make("a", { href: "https://syruskyury.github.io/tagforce-decomp/lua/", target: "_blank", rel: "noopener", textContent: "Lua guide and reference" })));
      }
      item.append(head, body);
      return item;
    });
    $("e-scripts").replaceChildren(...draw(false));
    $("e-summons").replaceChildren(...draw(true));
    explainArchetypes();
    $("e-add").disabled = scripts.length >= MAX_SCRIPTS;
  }

  function addEffect() {
    let n = 1;
    while (scripts.some((s) => s.name === `effect-e${n}.lua`)) { n++; }
    scripts.push({ key: next++, name: `effect-e${n}.lua`, text: TFWriter.build(TFWriter.normalize(card, {})) });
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

  function close() { dirty = false; clearTimeout(timer); $("editor").hidden = true; host.close(); }

  function open(start, newHost) {
    host = newHost;
    dress();
    card = { ...start.card };
    scripts = start.scripts.map(([name, text]) => ({ key: next++, name, text }));
    art = start.art;
    isNew = start.isNew;
    ownId = !isNew;                                  // the id follows the name until the author or a first save fixes it
    const abilities = card.abilities || [], summon = card.summon || {};
    $("h-editor").textContent = isNew ? "New card" : "Edit card";
    $("e-name").value = card.name || "";
    $("e-type").value = card.type;
    options($("e-race"), F.race.enum.map((r) => [r, title(r)]), card.race || "dragon", "race");
    options($("e-attribute"), F.attribute.enum.map((a) => [a, title(a)]), card.attribute || "light", "attribute");
    options($("e-rarity"), Object.entries(TFWriter.RARITIES).map(([key, r]) => [key, r.label]), card.rarity || "common", "word", ["rarity"]);
    options($("e-copies"), TFWriter.COPIES, String(card.copies === undefined ? 3 : card.copies), "word", ["copies"]);
    options($("e-level"), Array.from({ length: F.level.maximum }, (_, i) => [String(i + 1), String(i + 1)]), String(card.level || 4), "level");
    options($("e-subtype"), (SUBTYPES[card.type] || SUBTYPES.spell).map((s) => [s, title(s)]), card.subtype || "normal", "subtype");
    $("e-category").value = abilities.includes("fusion") ? "fusion" : abilities.includes("ritual") ? "ritual" : card.token ? "token" : "main";
    $("e-atk").value = card.atk === undefined ? 1500 : card.atk;
    $("e-def").value = card.def === undefined ? 1000 : card.def;
    $("e-text").value = card.description || "";
    $("e-id").value = card.id;
    $("e-archetypes").value = (card.archetypes || []).map(TFWriter.archetypeLabel).join(", ");
    $("e-summon").querySelector("[value=written]").hidden = true;
    $("e-summon").value = summonChoice(summon);
    if ($("e-summon").value === "written") { $("e-summon").querySelector("[value=written]").hidden = false; }
    $("e-contact").checked = scripts.some((s) => isWay(s, "contact"));
    $("e-donor").value = start.donor || "";
    $("e-art-remove").hidden = !art;
    $("e-delete").hidden = isNew;
    $("e-message").textContent = $("e-art-note").textContent = "";
    delete $("e-cancel").dataset.sure;
    delete $("e-delete").dataset.sure;
    delete $("e-clear").dataset.sure;
    $("e-more").open = $("e-files").open = false;
    $("editor").hidden = false;
    layout();
    gatherRules();
    drawRules();
    drawGenres(start.card.filters || []);
    $("e-genres-note").textContent = "";
    read();
    drawScripts();
    show();
    dirty = false;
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
  ["e-text", "e-atk", "e-def", "e-archetypes", "e-donor"].forEach((id) => { $(id).oninput = changed; });
  ["e-race", "e-attribute", "e-rarity", "e-copies"].forEach((id) => { $(id).onchange = changed; });
  $("e-archetypes").closest(".combo").append(suggest($("e-archetypes"), true, changed));
  $("e-level").onchange = () => { explainSummon(); changed(); };
  $("e-name").oninput = () => { if (!ownId) { $("e-id").value = "custom." + TFWriter.slug($("e-name").value); } changed(); };
  $("e-id").oninput = () => { ownId = true; changed(); };
  ["e-type", "e-subtype", "e-category", "e-summon", "e-contact"].forEach((id) => { $(id).onchange = () => { layout(); changed(); refit(); changed(); }; });
  $("e-add").onclick = addEffect;
  $("e-genres-suggest").onclick = suggestGenres;
  $("e-art").onchange = (e) => { const f = e.target.files[0]; e.target.value = ""; setPicture(f); };
  $("e-art-remove").onclick = () => { art = null; $("e-art-remove").hidden = true; $("e-art-note").textContent = ""; changed(); };
  $("e-cancel").onclick = () => { if (!dirty || $("e-cancel").dataset.sure) { close(); } else { $("e-message").textContent = "Your changes are not saved. Press Cancel again to drop them."; $("e-cancel").dataset.sure = "1"; } };
  $("editor").addEventListener("input", () => { delete $("e-cancel").dataset.sure; delete $("e-delete").dataset.sure; delete $("e-clear").dataset.sure; $("e-message").textContent = ""; });
  /* Every field as for a new card. A card that was saved keeps its id, and stays as it is until the empty one is filled and saved. */
  $("e-clear").onclick = () => {
    if (dirty && !$("e-clear").dataset.sure) { $("e-message").textContent = "Press Clear again to empty every field."; $("e-clear").dataset.sure = "1"; return; }
    open({ card: { id: isNew ? "custom.card" : card.id, name: "", type: "monster" }, scripts: [], art: null, isNew, donor: "" }, host);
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
    const donor = $("e-donor").value.trim();
    if ($("e-type").value === "monster" && donor !== "" && !(/^\d{4}$/.test(donor) && Number(donor) >= 4000 && Number(donor) <= 6956)) {
      $("e-message").textContent = "The number of the game's card is four digits, from 4000 to 6956; or leave it empty.";
      return;
    }
    try { await host.save(draft()); close(); } catch (error) { $("e-message").textContent = error.message || String(error); }
  };
  addEventListener("beforeunload", (e) => { if (dirty) { e.preventDefault(); } });

  return { open, isOpen: () => !$("editor").hidden };
})();
