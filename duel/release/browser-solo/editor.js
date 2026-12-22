/* The card editor of cards.html: one card at a time, as fields instead of files.
 *
 *   TFEditor.open(start, host)    start: { card, scripts: [[name, text]], art: { type, bytes } | null, isNew }
 *     host.check(draft)           -> { why } where why is null when the engine accepts the card; called while the author types
 *     host.preview(draft, why)    -> an element that shows the card
 *     host.save(draft)            -> Promise; rejects with a message that stays on screen
 *     host.archetypes()           -> the archetypes of those cards, to offer them while the author types
 *     host.asked()                -> those their effects and materials ask for
 *     host.cards()                -> [[id, name]] of the monsters that can be named as materials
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
  const options = (select, list, chosen, set) => {
    // in a list where some have an icon the others keep its room, so that the words stay in line
    const some = set && list.some(([value]) => TFFace.icon(set, value));
    const icons = (value) => (some ? [TFFace.icon(set, value) || make("i", { className: "ico" })] : []);
    select.replaceChildren(make("button", { type: "button" }, document.createElement("selectedcontent")),
      ...list.map(([value, label]) => make("option", { value, selected: value === chosen }, ...icons(value), label)));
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
      if (Object.keys(summon).length) { card.summon = summon; }
    } else { card.subtype = $("e-subtype").value; }
    if ($("e-rarity").value !== "common") { card.rarity = $("e-rarity").value; }
    if (archetypes.length) { card.archetypes = [...new Set(archetypes)]; }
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
  const canHaveRules = () => $("e-type").value === "monster" || ($("e-type").value === "spell" && $("e-subtype").value === "equip");
  function setRules(keys) {
    const old = rulesScript(), { rules } = TFWriter.normalizeRules({ type: $("e-type").value }, keys);
    if (!rules.length || !canHaveRules()) { scripts = scripts.filter((s) => s !== old); return; }
    const text = TFWriter.build(TFWriter.normalizeRules({ type: $("e-type").value }, keys));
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
    $("e-rules-help").textContent = $("e-type").value === "monster" ? "They hold as long as the card is face-up. They do not use up the effects of the card." : "The monster it is equipped to has them.";
    $("e-rules").replaceChildren(...[["battle", "Battle"], ["protection", "Protection"], ["restriction", "Restrictions"]].map(([group, words]) => make("fieldset", {}, make("legend", { textContent: words }),
      ...TFWriter.RULES.filter((r) => r.group === group).map((r) => {
        const e = make("input", { type: "checkbox", checked: has.includes(r.key), onchange: () => {
          setRules([...document.querySelectorAll("#e-rules input:checked")].map((x) => x.dataset.rule));
          drawScripts();
          changed();
        } });
        e.dataset.rule = r.key;
        return make("label", { className: "check" }, e, r.label);
      }))));
  }

  // ---- fields that depend on the kind of card
  function layout() {
    const monster = $("e-type").value === "monster";
    document.querySelectorAll("#editor .monster").forEach((e) => { e.hidden = !monster; });
    $("e-subtype-box").hidden = monster;
    $("e-summon-way").hidden = $("e-category").value !== "main";
    $("e-contact-box").hidden = $("e-category").value !== "fusion";
    explainSummon();
    if (!monster) { options($("e-subtype"), SUBTYPES[$("e-type").value].map((s) => [s, title(s)]), $("e-subtype").value, "subtype"); }
  }
  /* After the kind changed: choices that no longer fit are replaced, scripts written by hand stay. */
  function refit() {
    scripts.forEach((s) => {
      const recipe = TFWriter.parse(s.text);
      if (recipe && !recipe.summon && !recipe.rules) { s.text = TFWriter.build(TFWriter.normalize(card, recipe)); }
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

  function archetypeField(label, chosen, set) {
    const e = make("input", { type: "text", value: chosen ? TFWriter.archetypeLabel(chosen) : "", maxLength: 40, autocomplete: "off", spellcheck: false, placeholder: "Any" });
    let last = chosen || "";
    const take = () => { const now = TFWriter.archetype(e.value); if (now !== last) { last = now; set(now); } };
    e.onchange = take;
    e.dataset.part = "archetype";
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

  function recipeForm(s, recipe) {
    const box = make("div", { className: "line" });
    const put = (change) => {
      s.text = TFWriter.build(TFWriter.normalize(card, { ...recipe, ...change }));
      redraw(s);
      changed();
    };
    const choose = (part, label, list, chosen) => {
      const e = make("select", { onchange: () => put({ [part]: e.value }) });
      e.dataset.part = part;
      options(e, list.map((o) => [o.key, o.label]), chosen, "word");
      return field(label, e);
    };
    const number = (part, rule, n) => {
      const e = make("input", { type: "number", min: rule.low, max: rule.high, step: rule.step, value: n, onchange: () => put({ [part]: e.value }) });
      e.dataset.part = part;
      return field(rule.label, e);
    };
    const timings = TFWriter.timings(card), costs = TFWriter.costs(recipe.timing), counts = TFWriter.counts(recipe.action);
    const actions = TFWriter.actions(recipe.timing, card).filter((a) => a.key === recipe.action || !TFWriter.rulesOf({ action: a.key }).length);      // the rules have their own place
    const action = actions.find((a) => a.key === recipe.action), cost = costs.find((c) => c.key === recipe.cost);
    box.append(choose("timing", "When", timings, recipe.timing), choose("action", "What happens", actions, recipe.action));
    if (action.amount) { box.append(number("n", action.amount, recipe.n)); }
    if (counts.length) { box.append(choose("per", "How much", counts, recipe.per || "fixed")); }
    if (action.group) { box.append(archetypeField("Only of the archetype", recipe.archetype, (archetype) => put({ archetype }))); }
    if (costs.length) { box.append(choose("cost", "Cost", costs, recipe.cost || "none")); }
    if (cost && cost.amount) { box.append(number("costN", cost.amount, recipe.costN)); }
    if (recipe.archetype) { box.append(aboutArchetype(recipe.archetype)); }
    if (TFWriter.canBeOptional(recipe.timing)) {
      const e = make("input", { type: "checkbox", checked: Boolean(recipe.optional), onchange: () => put({ optional: e.checked }) });
      e.dataset.part = "optional";
      box.append(make("label", { className: "check" }, e, "The player may choose not to"));
    }
    return [box];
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
      options(e, [["", "Whenever the materials are there"], ...Object.entries(TFWriter.SUMMON_WHENS)], recipe.when || "", "word");
      out.push(field("When", e));
      if (recipe.when) { out.push(make("p", { className: "help", textContent: recipe.materials.length ? "The materials are needed too: remove them if the condition is enough." : "It needs no materials." })); }
    }
    (recipe.materials || []).forEach((m, i) => {
      const set = (change) => put({ materials: recipe.materials.map((x, k) => (k === i ? { ...x, ...change } : x)) });
      const choose = (part, label, list, chosen, icons) => {
        const e = make("select", { onchange: () => set({ [part]: e.value }) });
        e.dataset.part = part;
        options(e, list, String(chosen || ""), icons);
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
      options(e, Object.entries(TFWriter.CONSUMES), recipe.consume, "word");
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
        body.append(s.editor.element, make("p", { className: "help" }, s.name + ". Ctrl+Space shows what can go here, the pointer on a word explains it. ",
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
    options($("e-rarity"), Object.entries(TFWriter.RARITIES).map(([key, r]) => [key, r.label]), card.rarity || "common");
    options($("e-level"), Array.from({ length: F.level.maximum }, (_, i) => [String(i + 1), String(i + 1)]), String(card.level || 4), "level");
    options($("e-subtype"), (SUBTYPES[card.type] || SUBTYPES.spell).map((s) => [s, title(s)]), card.subtype || "normal", "subtype");
    $("e-category").value = abilities.includes("fusion") ? "fusion" : abilities.includes("ritual") ? "ritual" : "main";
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
    $("e-more").open = $("e-files").open = false;
    $("editor").hidden = false;
    layout();
    gatherRules();
    drawRules();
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
      options($(id), [...$(id).options].map((o) => [o.value, o.textContent]), $(id).value, set);
      [...$(id).options].forEach((o) => { o.hidden = hidden.includes(o.value); });
    });
  }
  ["e-text", "e-atk", "e-def", "e-archetypes", "e-donor"].forEach((id) => { $(id).oninput = changed; });
  ["e-race", "e-attribute", "e-rarity"].forEach((id) => { $(id).onchange = changed; });
  $("e-archetypes").closest(".combo").append(suggest($("e-archetypes"), true, changed));
  $("e-level").onchange = () => { explainSummon(); changed(); };
  $("e-name").oninput = () => { if (!ownId) { $("e-id").value = "custom." + TFWriter.slug($("e-name").value); } changed(); };
  $("e-id").oninput = () => { ownId = true; changed(); };
  ["e-type", "e-subtype", "e-category", "e-summon", "e-contact"].forEach((id) => { $(id).onchange = () => { layout(); changed(); refit(); changed(); }; });
  $("e-add").onclick = addEffect;
  $("e-art").onchange = (e) => { const f = e.target.files[0]; e.target.value = ""; setPicture(f); };
  $("e-art-remove").onclick = () => { art = null; $("e-art-remove").hidden = true; $("e-art-note").textContent = ""; changed(); };
  $("e-cancel").onclick = () => { if (!dirty || $("e-cancel").dataset.sure) { close(); } else { $("e-message").textContent = "Your changes are not saved. Press Cancel again to drop them."; $("e-cancel").dataset.sure = "1"; } };
  $("editor").addEventListener("input", () => { delete $("e-cancel").dataset.sure; delete $("e-delete").dataset.sure; $("e-message").textContent = ""; });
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
