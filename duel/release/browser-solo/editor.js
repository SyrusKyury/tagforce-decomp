/* The card editor of cards.html: one card at a time, as fields instead of files.
 *
 *   TFEditor.open(start, host)    start: { card, scripts: [[name, text]], art: { type, bytes } | null, isNew }
 *     host.check(draft)           -> { why } where why is null when the engine accepts the card; called while the author types
 *     host.preview(draft, why)    -> an element that shows the card
 *     host.save(draft)            -> Promise; rejects with a message that stays on screen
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

  const options = (select, list, chosen) => {
    select.replaceChildren(...list.map(([value, label]) => make("option", { value, textContent: label, selected: value === chosen })));
  };

  // ---- the card table from the fields
  function read() {
    const kind = $("e-type").value, old = card, category = $("e-category").value;
    card = { ...(old.schema ? { schema: old.schema } : {}), id: $("e-id").value.trim(), name: $("e-name").value.trim(), description: $("e-text").value.trim(), type: kind };
    const archetypes = $("e-archetypes").value.split(",").map((s) => s.trim().toLowerCase().replace(/\s+/g, "-")).filter(Boolean);
    if (kind === "monster") {
      const stat = (id) => { const v = $(id).value.trim(); return v === "?" ? "?" : /^\d+$/.test(v) ? Number(v) : v; };
      Object.assign(card, { race: $("e-race").value, attribute: $("e-attribute").value, level: Number($("e-level").value), atk: stat("e-atk"), def: stat("e-def") });
      const other = (old.abilities || []).filter((a) => !["normal", "effect", "fusion", "ritual"].includes(a));
      const hasEffect = scripts.some((s) => s.name.startsWith("effect-"));
      const abilities = [...(category === "fusion" || category === "ritual" ? [category] : []), ...(hasEffect ? ["effect"] : []), ...other];
      card.abilities = abilities.length ? abilities : ["normal"];
      const summon = { ...(old.summon || {}) };
      delete summon.normal; delete summon.set; delete summon.special;
      if ($("e-no-summon").checked) { summon.normal = false; }
      if ($("e-restricted").checked) { summon.special = "restricted"; }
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
  function changed() {
    dirty = true;
    read();
    clearTimeout(timer);
    timer = setTimeout(show, 250);
  }

  // ---- fields that depend on the kind of card
  function layout() {
    const monster = $("e-type").value === "monster";
    document.querySelectorAll("#editor .monster").forEach((e) => { e.hidden = !monster; });
    $("e-subtype-box").hidden = monster;
    if (!monster) { options($("e-subtype"), SUBTYPES[$("e-type").value].map((s) => [s, title(s)]), $("e-subtype").value); }
  }
  /* After the kind changed: choices that no longer fit are replaced, scripts written by hand stay. */
  function refit() {
    scripts.forEach((s) => {
      const recipe = TFWriter.parse(s.text);
      if (recipe) { s.text = TFWriter.build(TFWriter.normalize(card, recipe)); }
    });
    const fusion = card.type === "monster" && $("e-category").value === "fusion", at = scripts.findIndex((s) => s.name === "summon-fusion.lua");
    if (fusion && at < 0) { scripts.push({ key: next++, name: "summon-fusion.lua", text: TFWriter.FUSION_SCRIPT }); }
    if (!fusion && at >= 0 && scripts[at].text === TFWriter.FUSION_SCRIPT) { scripts.splice(at, 1); }
    drawScripts();
  }

  // ---- effects
  const field = (label, control) => make("label", { textContent: label }, control);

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
      options(e, list.map((o) => [o.key, o.label]), chosen);
      return e;
    };
    const number = (part, rule, n) => {
      const e = make("input", { type: "number", min: rule.low, max: rule.high, step: rule.step, value: n, onchange: () => put({ [part]: e.value }) });
      e.dataset.part = part;
      return field(rule.label, e);
    };
    const timings = TFWriter.timings(card), actions = TFWriter.actions(recipe.timing, card), costs = TFWriter.costs(recipe.timing), counts = TFWriter.counts(recipe.action);
    const action = actions.find((a) => a.key === recipe.action), cost = costs.find((c) => c.key === recipe.cost);
    box.append(field("When", choose("timing", timings, recipe.timing)), field("What happens", choose("action", actions, recipe.action)));
    if (action.amount) { box.append(number("n", action.amount, recipe.n)); }
    if (counts.length) { box.append(field("How much", choose("per", counts, recipe.per || "fixed"))); }
    if (costs.length) { box.append(field("Cost", choose("cost", costs, recipe.cost || "none"))); }
    if (cost && cost.amount) { box.append(number("costN", cost.amount, recipe.costN)); }
    if (TFWriter.canBeOptional(recipe.timing)) {
      const e = make("input", { type: "checkbox", checked: Boolean(recipe.optional), onchange: () => put({ optional: e.checked }) });
      e.dataset.part = "optional";
      box.append(make("label", { className: "check" }, e, "The player may choose not to"));
    }
    return box;
  }

  function drawScripts() {
    $("e-scripts").replaceChildren(...scripts.map((s, i) => {
      const recipe = s.asCode ? null : TFWriter.parse(s.text), summon = s.name.startsWith("summon-");
      const item = make("li", {}), head = make("div", { className: "script-head" }, make("h4", { textContent: summon ? "How it is Summoned" : "Effect" }));
      item.dataset.script = s.key;
      if (recipe) { head.append(make("button", { type: "button", textContent: "Edit the script", onclick: () => { s.asCode = true; drawScripts(); } })); }
      else if (TFWriter.parse(s.text)) { head.append(make("button", { type: "button", textContent: "Back to choices", onclick: () => { s.asCode = false; drawScripts(); } })); }
      const remove = make("button", { type: "button", textContent: "Remove", onclick: () => { scripts.splice(i, 1); drawScripts(); changed(); } });
      remove.setAttribute("aria-label", "Remove effect " + (i + 1));
      head.append(remove);
      item.append(head);
      if (recipe) { item.append(recipeForm(s, recipe)); }
      else {
        const area = make("textarea", { value: s.text, spellcheck: false, rows: Math.min(18, s.text.split("\n").length + 1), oninput: () => { s.text = area.value; changed(); } });
        area.setAttribute("aria-label", "Script " + s.name);
        item.append(make("p", { className: "muted", textContent: s.name }), area);
      }
      return item;
    }));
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
    options($("e-race"), F.race.enum.map((r) => [r, title(r)]), card.race || "dragon");
    options($("e-attribute"), F.attribute.enum.map((a) => [a, title(a)]), card.attribute || "light");
    options($("e-level"), Array.from({ length: F.level.maximum }, (_, i) => [String(i + 1), String(i + 1)]), String(card.level || 4));
    options($("e-subtype"), (SUBTYPES[card.type] || SUBTYPES.spell).map((s) => [s, title(s)]), card.subtype || "normal");
    $("e-category").value = abilities.includes("fusion") ? "fusion" : abilities.includes("ritual") ? "ritual" : "main";
    $("e-atk").value = card.atk === undefined ? 1500 : card.atk;
    $("e-def").value = card.def === undefined ? 1000 : card.def;
    $("e-text").value = card.description || "";
    $("e-id").value = card.id;
    $("e-archetypes").value = (card.archetypes || []).join(", ");
    $("e-no-summon").checked = summon.normal === false;
    $("e-restricted").checked = summon.special === "restricted";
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
  ["e-text", "e-atk", "e-def", "e-archetypes", "e-donor"].forEach((id) => { $(id).oninput = changed; });
  ["e-race", "e-attribute", "e-level", "e-no-summon", "e-restricted"].forEach((id) => { $(id).onchange = changed; });
  $("e-name").oninput = () => { if (!ownId) { $("e-id").value = "custom." + TFWriter.slug($("e-name").value); } changed(); };
  $("e-id").oninput = () => { ownId = true; changed(); };
  ["e-type", "e-subtype", "e-category"].forEach((id) => { $(id).onchange = () => { layout(); changed(); refit(); changed(); }; });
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
