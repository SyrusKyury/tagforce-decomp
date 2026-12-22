/* The card editor of cards.html: one card at a time, as fields instead of files.
 *
 *   TFEditor.open(start, host)    start: { card, scripts: [[name, text]], art: { type, bytes } | null, isNew }
 *     host.check(draft)           -> { why } where why is null when the engine accepts the card; called while the author types
 *     host.preview(draft, why)    -> an element that shows the card
 *     host.save(draft)            -> Promise; rejects with a message that stays on screen
 *     host.archetypes()           -> the archetypes of those cards, to offer them for a material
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
    const icons = (value) => { const e = set && TFFace.icon(set, value); return e ? [e] : []; };
    select.replaceChildren(make("button", { type: "button" }, document.createElement("selectedcontent")),
      ...list.map(([value, label]) => make("option", { value, selected: value === chosen }, ...icons(value), label)));
  };
  const caption = (label, key) => { const e = key && TFFace.icon("word", key); return make("span", { className: "cap" }, ...(e ? [e] : []), label); };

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
    $("e-toml").textContent = TFWriter.toToml(card);
  }
  /* The names a material can take: those of this card and of the others. */
  function offerArchetypes() {
    const own = $("e-archetypes").value.split(",").map(TFWriter.archetype).filter(Boolean);
    $("e-known-archetypes").replaceChildren(...[...new Set([...own, ...(host.archetypes ? host.archetypes() : [])])].sort().map((value) => make("option", { value })));
  }
  function changed() {
    dirty = true;
    read();
    offerArchetypes();
    clearTimeout(timer);
    timer = setTimeout(show, 250);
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
      if (recipe && !recipe.summon) { s.text = TFWriter.build(TFWriter.normalize(card, recipe)); }
    });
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
  const field = (label, control, key) => make("label", {}, caption(label, key), control);

  function archetypeField(label, chosen, set) {
    const e = make("input", { type: "text", value: chosen || "", maxLength: 32, autocomplete: "off", spellcheck: false, placeholder: "Any", onchange: () => set(e.value) });
    e.dataset.part = "archetype";
    e.setAttribute("list", "e-known-archetypes");
    return field(label, e, "archetype");
  }

  function recipeForm(s, recipe) {
    const box = make("div", { className: "recipe" });
    const put = (change) => {
      const focus = document.activeElement && document.activeElement.dataset.part;
      s.text = TFWriter.build(TFWriter.normalize(card, { ...recipe, ...change }));
      drawScripts();
      const again = focus && document.querySelector(`[data-script="${s.key}"] [data-part="${focus}"]`);
      if (again) { again.focus(); }
      changed();
    };
    const choose = (part, list, chosen) => {
      const e = make("select", { onchange: () => put({ [part]: e.value }) });
      e.dataset.part = part;
      options(e, list.map((o) => [o.key, o.label]), chosen, "word");
      return e;
    };
    const number = (part, rule, n) => {
      const e = make("input", { type: "number", min: rule.low, max: rule.high, step: rule.step, value: n, onchange: () => put({ [part]: e.value }) });
      e.dataset.part = part;
      return field(rule.label, e);
    };
    const timings = TFWriter.timings(card), actions = TFWriter.actions(recipe.timing, card), costs = TFWriter.costs(recipe.timing), counts = TFWriter.counts(recipe.action);
    const action = actions.find((a) => a.key === recipe.action), cost = costs.find((c) => c.key === recipe.cost);
    box.append(field("When", choose("timing", timings, recipe.timing), "when"), field("What happens", choose("action", actions, recipe.action), "effect"));
    if (action.amount) { box.append(number("n", action.amount, recipe.n)); }
    if (action.group) { box.append(archetypeField("Only of the archetype", recipe.archetype, (archetype) => put({ archetype }))); }
    if (counts.length) { box.append(field("How much", choose("per", counts, recipe.per || "fixed"), "count")); }
    if (costs.length) { box.append(field("Cost", choose("cost", costs, recipe.cost || "none"), "cost")); }
    if (cost && cost.amount) { box.append(number("costN", cost.amount, recipe.costN)); }
    if (TFWriter.canBeOptional(recipe.timing)) {
      const e = make("input", { type: "checkbox", checked: Boolean(recipe.optional), onchange: () => put({ optional: e.checked }) });
      e.dataset.part = "optional";
      box.append(make("label", { className: "check" }, e, "The player may choose not to"));
    }
    return box;
  }

  /* The materials of a Summon, one row each. */
  function summonForm(s, recipe) {
    const box = make("div", {}), M = TFWriter.MATERIAL_ZONES, special = recipe.summon === "special", known = host.cards ? host.cards() : [];
    const put = (change) => { s.text = TFWriter.build(TFWriter.normalizeSummon({ ...recipe, ...change })); drawScripts(); changed(); };
    const total = (recipe.materials || []).reduce((n, m) => n + (m.count || 1), 0);
    if (special) {
      const e = make("select", { onchange: () => put({ when: e.value }) });
      e.dataset.part = "when";
      options(e, [["", "Whenever the materials are there"], ...Object.entries(TFWriter.SUMMON_WHENS)], recipe.when || "", "word");
      box.append(field("When", e, "when"));
      if (recipe.when) { box.append(make("p", { className: "muted", textContent: recipe.materials.length ? "The materials are needed too: remove them if the condition is enough." : "It needs no materials." })); }
    }
    (recipe.materials || []).forEach((m, i) => {
      const set = (change) => put({ materials: recipe.materials.map((x, k) => (k === i ? { ...x, ...change } : x)) });
      const choose = (part, label, list, chosen, icons, key) => {
        const e = make("select", { onchange: () => set({ [part]: e.value }) });
        e.dataset.part = part;
        options(e, list, String(chosen || ""), icons);
        return field(label, e, key);
      };
      const row = make("div", { className: "recipe material" });
      row.append(choose("count", "How many", Array.from({ length: TFWriter.MATERIALS_MAX - total + (m.count || 1) }, (_, k) => [String(k + 1), String(k + 1)]), m.count || 1, null, "count"));
      if (special) { row.append(choose("zone", "From", [["", "Anywhere of these"], ...Object.entries(M)], m.zone, "word", "from")); }
      if (!m.original) {
        const names = known.some(([id]) => id === m.named) || !m.named ? known : [[m.named, m.named], ...known];
        const which = choose("named", "Which monster", [["", "Any that fits"], ...names], m.named, null, "which");
        if (!names.length) { which.querySelector("select").append(make("option", { disabled: true, textContent: "Your other monsters appear here" })); }
        row.append(which);
      }
      if (!m.named) {
        const e = make("input", { type: "text", inputMode: "numeric", maxLength: 4, value: m.original || "", autocomplete: "off", placeholder: "4000 to 6956", onchange: () => {
          const v = e.value.trim(), ok = v === "" || (/^\d+$/.test(v) && Number(v) >= 4000 && Number(v) <= 6956);
          e.setCustomValidity(ok ? "" : "A card of the game has a number from 4000 to 6956");
          if (ok) { set({ original: v }); } else { e.reportValidity(); }
        } });
        e.dataset.part = "original";
        row.append(field("Or a card of the game, by number", e, "number"));
      }
      if (!m.named && !m.original) {
        row.append(archetypeField("Archetype", m.archetype, (archetype) => set({ archetype })), choose("attribute", "Attribute", [["", "Any"], ...F.attribute.enum.map((a) => [a, title(a)])], m.attribute, "attribute", "attribute"),
          choose("race", "Type", [["", "Any"], ...F.race.enum.map((r) => [r, title(r)])], m.race, "race", "race"),
          choose("level_min", "Level", [["", "Any"], ...Array.from({ length: F.level.maximum - 1 }, (_, k) => [String(k + 2), `${k + 2} or higher`])], m.level_min, null, "level"));
      }
      const wrap = make("div", { className: "material-row" }, row);
      if (recipe.materials.length > 1 || recipe.when) {
        const remove = make("button", { type: "button", textContent: "Remove", onclick: () => put({ materials: recipe.materials.filter((_, k) => k !== i) }) });
        remove.setAttribute("aria-label", "Remove material " + (i + 1));
        wrap.append(remove);
      }
      box.append(wrap);
    });
    if (recipe.materials && total < TFWriter.MATERIALS_MAX) {
      box.append(make("button", { type: "button", textContent: "Add a material", onclick: () => put({ materials: [...recipe.materials, special ? { zone: "graveyard" } : {}] }) }));
    }
    if (recipe.consume) {
      const e = make("select", { onchange: () => put({ consume: e.value }) });
      e.dataset.part = "consume";
      options(e, Object.entries(TFWriter.CONSUMES), recipe.consume, "word");
      box.append(field("What happens to them", e, "fate"));
    }
    if ((recipe.materials || []).some((m) => m.original)) {
      box.append(make("p", { className: "muted", textContent: "A card of the game can be a material only in the game itself: the test duels here do not have it." }));
    }
    return box;
  }

  function drawScripts() {
    const draw = (summon) => scripts.map((s, i) => [s, i]).filter(([s]) => isSummon(s) === summon).map(([s, i]) => {
      const recipe = s.asCode ? null : TFWriter.parse(s.text);
      const item = make("li", {}), head = make("div", { className: "script-head" }, make("h4", { textContent: summon ? (recipe ? TFWriter.SUMMONS[recipe.summon].label : "Written by hand") : "Effect" }));
      item.dataset.script = s.key;
      if (recipe) { head.append(make("button", { type: "button", textContent: "Edit the script", onclick: () => { s.asCode = true; drawScripts(); } })); }
      else if (TFWriter.parse(s.text)) { head.append(make("button", { type: "button", textContent: "Back to choices", onclick: () => { s.asCode = false; drawScripts(); } })); }
      if (!summon || !recipe) {                      // a way made from choices goes away with the choice
        const remove = make("button", { type: "button", textContent: "Remove", onclick: () => { scripts.splice(i, 1); drawScripts(); changed(); } });
        remove.setAttribute("aria-label", summon ? "Remove " + s.name : "Remove effect " + (i + 1));
        head.append(remove);
      }
      item.append(head);
      if (recipe) { item.append(summon ? summonForm(s, recipe) : recipeForm(s, recipe)); }
      else {
        const area = make("textarea", { value: s.text, spellcheck: false, rows: Math.min(18, s.text.split("\n").length + 1), oninput: () => { s.text = area.value; changed(); } });
        area.setAttribute("aria-label", "Script " + s.name);
        item.append(make("p", { className: "muted", textContent: s.name }), area);
      }
      return item;
    });
    $("e-scripts").replaceChildren(...draw(false));
    $("e-summons").replaceChildren(...draw(true));
    offerArchetypes();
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
    options($("e-level"), Array.from({ length: F.level.maximum }, (_, i) => [String(i + 1), String(i + 1)]), String(card.level || 4));
    options($("e-subtype"), (SUBTYPES[card.type] || SUBTYPES.spell).map((s) => [s, title(s)]), card.subtype || "normal", "subtype");
    $("e-category").value = abilities.includes("fusion") ? "fusion" : abilities.includes("ritual") ? "ritual" : "main";
    $("e-atk").value = card.atk === undefined ? 1500 : card.atk;
    $("e-def").value = card.def === undefined ? 1000 : card.def;
    $("e-text").value = card.description || "";
    $("e-id").value = card.id;
    $("e-archetypes").value = (card.archetypes || []).join(", ");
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
    read();
    drawScripts();
    show();
    dirty = false;
    $("editor").scrollIntoView();
    $("e-name").focus({ preventScroll: true });
  }

  // ---- once
  /* The lists written in the page get their icons too, and the captions of the plain fields. */
  function dress() {
    [["e-type", "type"], ["e-category", "category"], ["e-summon", "word"]].forEach(([id, set]) => {
      const hidden = [...$(id).options].filter((o) => o.hidden).map((o) => o.value);
      options($(id), [...$(id).options].map((o) => [o.value, o.textContent]), $(id).value, set);
      [...$(id).options].forEach((o) => { o.hidden = hidden.includes(o.value); });
    });
    [["e-name", "name"], ["e-type", "card"], ["e-category", "kind"], ["e-subtype", "kind"], ["e-attribute", "attribute"], ["e-race", "race"], ["e-summon", "way"], ["e-atk", "atk"], ["e-def", "def"], ["e-level", "level"], ["e-text", "text"], ["e-archetypes", "archetype"]].forEach(([id, key]) => {
      const label = $(id).closest("label"), text = label.firstChild.textContent;
      label.firstChild.replaceWith(caption(text, key));
    });
  }
  dress();
  /* After the graphics have changed. */
  function redraw() {
    if (!host) { return; }
    dress();
    [["e-race", "race", F.race.enum], ["e-attribute", "attribute", F.attribute.enum]].forEach(([id, set, list]) => options($(id), list.map((v) => [v, title(v)]), $(id).value, set));
    layout();
    show();
  }
  ["e-text", "e-atk", "e-def", "e-archetypes", "e-donor"].forEach((id) => { $(id).oninput = changed; });
  ["e-race", "e-attribute"].forEach((id) => { $(id).onchange = changed; });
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

  return { open, redraw, isOpen: () => !$("editor").hidden };
})();
