/* The form of something the player can wear (docs/styles.md): who has it from the start, what unlocks it, and what is read while it is locked. cards.js opens it and keeps what it makes.
 *
 *   TFStyleEditor.open(style, host)     style: one of TFStyles.GAME as the patches leave it, with `own` true when a patch has changed it
 *     host: { people, cards: [{ id, name }], events: [{ id, name }], save(table of style.toml), remove(), close() }
 *   TFStyleEditor.toToml(table);  picture(style) -> a promise of a function (direction, step) -> a canvas, as TFDisc.sprite gives it, or null
 *   words(style) -> who can wear it, in a few words */
"use strict";
const TFStyleEditor = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids.filter(Boolean)); return e; };
  const GAME = new Map(typeof TF_GAME_CARDS === "undefined" ? [] : TF_GAME_CARDS), listed = () => (typeof TF_GAME_LISTS === "undefined" ? "" : TF_GAME_LISTS).split(/\r?\n/).map((l) => /^character (\d+) (.+)$/.exec(l)).filter(Boolean).map((m) => [Number(m[1]), m[2].trim()]);
  let host, style, asked = { conditions: [] }, folk = [], dirty = false, dressed = false, auto = true, look = null, turn = 0, timer = 0;

  function toToml(made) {
    const value = (v) => (typeof v === "string" ? JSON.stringify(v).replace(/\u007f/g, "\\u007f") : String(v)), lines = ["schema", "id", "name", "open", "any", "hint"].filter((k) => made[k] !== undefined).map((k) => k + " = " + value(made[k]));
    (made.condition || []).forEach((c) => { lines.push("", "[[condition]]", ...["is", "not", "who", "who_name", "rank", "style", "event", "result", "number", "id", "least", "most", "from", "to", "at", "until"].filter((k) => c[k] !== undefined).map((k) => k + " = " + value(c[k]))); });
    return lines.join("\n") + "\n";
  }
  const picture = (s) => (s.kind === "full" ? TFDisc.sprite(s.made === 1 ? 0 : s.made) : TFDisc.dressed(s.kind === "head" ? s.made : 0, s.kind === "clothes" ? s.made : 0, 0));

  const nameOf = (who) => { const f = folk.find(([id]) => id === who); return f ? f[1] : who ? "Character " + who : ""; };
  const changed = () => { dirty = true; delete $("y-cancel").dataset.sure; $("y-error").textContent = ""; show(); };
  const pick = (list, value, label, set) => { const s = make("select", { ariaLabel: label }, ...list.map(([v, t]) => make("option", { value: v, textContent: t }))); s.value = String(value ?? ""); s.onchange = () => { set(s.value); changed(); }; return s; };
  const field = (props, set) => { const e = make("input", props); e.oninput = () => { set(e.value); changed(); }; return e; };
  const person = (row, label) => pick([["", "Choose…"], ...folk], row.who, label, (v) => { const who = /^\d+$/.test(v) ? Number(v) : v; if (who) { row.who = who; } else { delete row.who; } if (typeof who === "number" && who) { row.who_name = nameOf(who); } else { delete row.who_name; } });
  const cardName = (c) => (c.id !== undefined ? (host.cards.find((x) => x.id === c.id) || { name: c.id }).name : GAME.get(c.number));
  function card(row) {
    const e = make("input", { type: "text", value: row.number ? `${cardName(row)} (${row.number})` : cardName(row) || "", placeholder: "Name of the card", ariaLabel: "Card" });
    e.setAttribute("list", "y-cards");
    e.onchange = () => {
      const t = e.value.trim(), own = host.cards.find((c) => c.name === t), m = /\((\d{4})\)$/.exec(t), n = m ? Number(m[1]) : ([...GAME].find(([, name]) => name.toLowerCase() === t.toLowerCase()) || [])[0];
      delete row.id; delete row.number;
      if (own) { row.id = own.id; } else if (n) { row.number = n; }
      changed(); rows();
    };
    return e;
  }
  const styles = () => TFStyles.GAME.filter((s) => s.id !== style.id).map((s) => [s.id, s.name]);
  const form = TFEventConditions({ make, pick: (a, b, c, set) => pick(a, b, c, (v) => { set(v); asks(); }), field: (p, set) => field(p, (v) => { set(v); asks(); }), person, card, events: () => host.events.map((x) => [x.id, x.name]), styles, nameOf, cardName, changed: () => asks(), draw: () => rows() });
  /* Words that came with the game are about the conditions of the game. */
  function asks() { const game = TFStyles.GAME.find((s) => s.id === style.id); if (game.hint && $("y-hint").value === game.hint) { auto = true; } changed(); }
  const rows = () => $("y-needs").replaceChildren(form.form(asked, false));
  const hint = () => { const t = asked.conditions.map(form.words).join(asked.any ? " or " : ", "); return (t[0] || "").toUpperCase() + t.slice(1); };

  function draft() {
    const name = $("y-name").value.trim(), open = $("y-open").checked, t = (auto ? hint() : $("y-hint").value.trim()).slice(0, 63);
    return { schema: 1, id: style.id, ...(name && name !== TFStyles.GAME.find((s) => s.id === style.id).name ? { name } : {}), ...(open ? { open: true } : { ...(asked.any ? { any: true } : {}), ...(t ? { hint: t } : {}), condition: asked.conditions.map((c) => ({ ...c })) }) };
  }
  function wrong(made) {
    const lacks = (made.condition || []).map(form.why).find(Boolean), why = lacks || (TFPatch.styleProblems(made)[0] || "");
    return why ? why[0].toUpperCase() + why.slice(1) : "";
  }
  function show() {
    const open = $("y-open").checked, why = wrong(draft());
    $("y-locked").hidden = open;
    if (auto) { $("y-hint").value = hint().slice(0, 63); }
    $("y-never").hidden = open || asked.conditions.length > 0;
    $("y-state").className = "badge " + (why ? "bad" : "good");
    $("y-state").textContent = why ? "Not ready" : "Ready";
    $("y-why").textContent = why;
  }
  /* He turns around and walks a few steps, as in the game. */
  function draw() {
    const c = $("y-view"), g = c.getContext("2d"), dir = [1, 3, 5, 7][Math.floor(turn / 12) % 4], still = matchMedia("(prefers-reduced-motion: reduce)").matches;
    g.clearRect(0, 0, c.width, c.height);
    if (!look) { return; }
    g.imageSmoothingEnabled = false;
    [1, 3, 5, 7].forEach((d, i) => g.drawImage(look(d), 30 + 110 * i, 215, 102, 192));
    g.drawImage(still ? look(1) : look(dir, turn % 12 > 5 ? turn % 6 : undefined), 168, 10, 153, 288 * 0.7);
  }
  function close() { dirty = false; clearInterval(timer); $("style").hidden = true; host.close(); }
  function dress() {
    if (dressed) { return; }
    dressed = true;
    $("y-name").oninput = $("y-open").onchange = changed;
    $("y-hint").oninput = () => { auto = $("y-hint").value.trim() === ""; changed(); };
    $("y-cancel").onclick = () => { if (!dirty || $("y-cancel").dataset.sure) { close(); } else { $("y-error").textContent = "Your changes are not saved. Press Close again to drop them."; $("y-cancel").dataset.sure = "1"; } };
    $("y-reset").onclick = async () => { try { await host.remove(); close(); } catch (e) { $("y-error").textContent = e.message || String(e); } };
    $("y-form").onsubmit = async (e) => {
      e.preventDefault();
      const made = draft(), why = wrong(made);
      if (why) { $("y-error").textContent = "Not saved. " + why; return; }
      try { await host.save(made); close(); } catch (error) { $("y-error").textContent = error.message || String(error); }
    };
    addEventListener("beforeunload", (e) => { if (dirty) { e.preventDefault(); } });
  }
  async function open(what, newHost) {
    host = newHost; style = what;
    dress();
    folk = [...host.people.map((p) => [p.id, p.name]), ...listed().sort((a, b) => a[1].localeCompare(b[1]))];
    asked = { conditions: style.condition.map((c) => ({ ...c })), ...(style.any ? { any: true } : {}) };
    $("y-name").value = style.name;
    $("y-open").checked = style.open;
    $("y-hint").value = style.hint || "";
    auto = !style.hint;
    $("y-kind").textContent = { full: "A whole outfit: it is worn as it is.", head: "A head with its hair. The player chooses one of ten colours, and the clothes.", clothes: "Clothes, for every head." }[style.kind];
    $("y-reset").hidden = !style.own;
    $("y-cards").replaceChildren(...host.cards.map((c) => make("option", { value: c.name })), ...[...GAME].map(([n, name]) => make("option", { value: `${name} (${n})` })));
    $("y-error").textContent = "";
    $("style").hidden = false;
    rows(); show();
    dirty = false; look = null; turn = 0;
    draw();
    scrollTo(0, 0);
    const mine = style;
    look = await picture(style).catch(() => null);
    if (mine !== style) { return; }
    $("y-none").hidden = Boolean(look);
    $("y-view").hidden = !look;
    clearInterval(timer);
    draw();
    if (look && !matchMedia("(prefers-reduced-motion: reduce)").matches) { timer = setInterval(() => { turn++; draw(); }, 130); }
  }
  const LABELS = TFEventConditions({ make, pick, field, person, card, events: () => [], styles: () => TFStyles.GAME.map((s) => [s.id, s.name]), nameOf: (who) => (listed().find(([n]) => n === who) || ["", String(who)])[1], cardName: (c) => c.id || GAME.get(c.number), changed, draw: () => {} });
  const words = (s) => (s.open ? "From the start" : !s.condition.length ? "Nobody can wear it" : s.hint || LABELS.words(s.condition[0]));
  return { open, toToml, picture, words };
})();
if (typeof module !== "undefined" && module.exports) { module.exports = TFStyleEditor; }
