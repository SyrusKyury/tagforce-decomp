/* The form of something the player can wear (docs/styles.md): who has it from the start, what unlocks it, and what is read while it is locked. cards.js opens it and keeps what it makes.
 *
 *   TFStyleEditor.open(style, host)     style: one of TFStyles.GAME as the patches leave it, with `own` true when a patch has changed it
 *             an outfit of the author has drawn: true and art: { bytes, type }, its picture (ui/lib/looks.js); save gets the picture too
 *     host: { people, cards: [{ id, name }], events: [{ id, name }], save(table of style.toml), remove(), close() }
 *   TFStyleEditor.toToml(table);  picture(style) -> a promise of a function (direction, step) -> a canvas, as TFDisc.sprite gives it, or null
 *   words(style) -> who can wear it, in a few words */
"use strict";
const TFStyleEditor = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids.filter(Boolean)); return e; };
  const GAME = typeof TF_GAME_CARDS === "undefined" ? new Map() : (TF_GAME_CARDS.live = TF_GAME_CARDS.live || new Map(TF_GAME_CARDS)), listed = () => (typeof TF_GAME_LISTS === "undefined" ? "" : TF_GAME_LISTS).split(/\r?\n/).map((l) => /^character (\d+) (.+)$/.exec(l)).filter(Boolean).map((m) => [Number(m[1]), m[2].trim()]);
  let host, style, asked = { conditions: [] }, folk = [], dirty = false, dressed = false, auto = true, sale = { from: "12-24", to: "12-26" }, look = null, turn = 0, timer = 0;

  function toToml(made) {
    const value = (v) => (typeof v === "string" ? JSON.stringify(v).replace(/\u007f/g, "\\u007f") : String(v)), lines = ["schema", "id", "name", "kind", "open", "any", "hint", "price", "sale_price", "sale_from", "sale_to", "sale_only", "enter", "bought", "poor", "sale"].filter((k) => made[k] !== undefined).map((k) => k + " = " + value(made[k]));
    (made.condition || []).forEach((c) => { lines.push("", "[[condition]]", ...["is", "not", "who", "who_name", "rank", "style", "event", "result", "number", "id", "least", "most", "from", "to", "at", "until"].filter((k) => c[k] !== undefined).map((k) => k + " = " + value(c[k]))); });
    return lines.join("\n") + "\n";
  }
  const NOUN = { full: "outfit", head: "head", hair: "hair", clothes: "clothes" };
  const SIZE = { full: "357 × 336 pixels: 7 × 4 cells of 51 × 84. Or larger with the same shape: 1428 × 1344 is best", clothes: "357 × 336 pixels: 7 × 4 cells of 51 × 84. Or larger with the same shape: 1428 × 1344 is best", head: "204 × 84 pixels: 4 cells of 51 × 84 in a row. Or larger with the same shape: 816 × 336 is best", hair: "204 × 84 pixels: 4 cells of 51 × 84 in a row. Or larger with the same shape: 816 × 336 is best" };
  const ROWS_ = "7 cells in a row (he stands, and six steps), and a row for each way he looks: down left, up left, up right, down right. With two rows (357 × 168) the others are seen in a mirror";
  const ABOUT = { full: `A PNG without a background: ${ROWS_}; one single drawing (51 × 84) bobs while he walks. His portrait in duels is made from the first cell.`, clothes: `A PNG without a background, with the clothes and the arms and legs, without the head: ${ROWS_}.`,
    head: "A PNG without a background, with the head alone, where it is in the template: he looks down left, up left, up right, down right. With the first two (102 × 84) the others are seen in a mirror. The game moves it while he walks. Draw the hair too, or leave it out and make it a piece of its own.",
    hair: "A PNG without a background, with the hair alone, where it is in the template: he looks down left, up left, up right, down right. With the first two (102 × 84) the others are seen in a mirror. The game moves it while he walks. The heads of the game lose their own hair under it. It stands in the PDA behind the colours of the hair." };
  const picture = (s) => (s.drawn ? (!s.art ? Promise.resolve(null) : s.kind === "full" ? TFLooks.open(s.art).then(TFLooks.walker) : TFLooks.open(s.art).then((image) => TFDisc.withOwn({ [s.kind]: TFLooks.piece(image, s.kind) }))) : s.kind === "full" ? TFDisc.sprite(s.made === 1 ? 0 : s.made) : TFDisc.dressed(s.kind === "head" ? s.made : 0, s.kind === "clothes" ? s.made : 0, 0));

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
  const styles = () => TFStyles.all().filter((s) => s.id !== style.id).map((s) => [s.id, s.name]);
  const form = TFEventConditions({ make, pick: (a, b, c, set) => pick(a, b, c, (v) => { set(v); asks(); }), field: (p, set) => field(p, (v) => { set(v); asks(); }), person, card, events: () => host.events.map((x) => [x.id, x.name]), styles, nameOf, cardName, changed: () => asks(), draw: () => rows() });
  /* Words that came with the game are about the conditions of the game. */
  function asks() { const game = TFStyles.all().find((s) => s.id === style.id) || {}; if (game.hint && $("y-hint").value === game.hint) { auto = true; } changed(); }
  const rows = () => $("y-needs").replaceChildren(form.form(asked, false));
  const hint = () => { const t = asked.conditions.map(form.words).join(asked.any ? " or " : ", "); return (t[0] || "").toUpperCase() + t.slice(1); };

  /* A day of the sale: month and day. */
  const MONTHS = ["May", "June", "July", "August", "September", "October", "November", "December"], LAST = [31, 30, 31, 31, 30, 31, 30, 31];
  function days() {
    $("y-dates").replaceChildren(...[["from", "From"], ["to", "To"]].map(([key, label]) => {
      const [m, d] = sale[key].split("-"), put = (month, day) => { sale[key] = month + "-" + String(Math.min(day, LAST[Number(month) - 5])).padStart(2, "0"); };
      return make("label", {}, label, make("div", { className: "v-two" }, pick(Array.from({ length: LAST[Number(m) - 5] }, (_, i) => [i + 1, i + 1]), Number(d), label + ", day", (v) => put(m, Number(v))),
        pick(MONTHS.map((w, i) => [String(i + 5).padStart(2, "0"), w]), m, label + ", month", (v) => { put(v, Number(sale[key].slice(3))); days(); })));
    }));
  }
  function draft() {
    const name = $("y-name").value.trim(), way = $("y-way").value, open = way === "open", sold = way === "sold" || way === "both", needs = way === "needs" || way === "both", t = (auto ? hint() : $("y-hint").value.trim()).slice(0, 63);
    return { schema: 1, id: style.id || "custom." + TFWriter.slug(name || "outfit"), ...(name && (style.drawn || name !== TFStyles.all().find((s) => s.id === style.id).name) ? { name } : {}), ...(style.drawn && style.kind !== "full" ? { kind: style.kind } : {}), ...(open ? { open: true } : {}),
      ...(needs ? { ...(asked.any ? { any: true } : {}), ...(t ? { hint: t } : {}) } : {}),
      ...(sold ? { price: Number($("y-price").value), ...($("y-sale").checked ? { ...($("y-less").value ? { sale_price: Number($("y-less").value) } : {}), sale_from: sale.from, sale_to: sale.to, ...($("y-only").checked ? { sale_only: true } : {}) } : {}) } : {}),
      ...(open ? {} : { condition: needs ? asked.conditions.map((c) => ({ ...c })) : [] }) };
  }
  function wrong(made) {
    if (style.drawn && !made.name) { return `Give the ${NOUN[style.kind]} a name`; }
    if (style.drawn && !style.art) { return `Choose the picture of the ${NOUN[style.kind]}`; }
    const lacks = (made.condition || []).map(form.why).find(Boolean), why = lacks || ($("y-way").value === "both" && !made.condition.length && "without a condition everybody can buy it: choose that above") || (TFPatch.styleProblems(made)[0] || "");
    return why ? why[0].toUpperCase() + why.slice(1) : "";
  }
  function show() {
    const way = $("y-way").value, why = wrong(draft());
    $("y-locked").hidden = way !== "needs" && way !== "both";
    $("y-sell").hidden = way !== "sold" && way !== "both";
    $("y-days").hidden = !$("y-sale").checked;
    if (auto) { $("y-hint").value = hint().slice(0, 63); }
    $("y-never").hidden = way !== "needs" || asked.conditions.length > 0;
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
    $("y-name").oninput = $("y-way").onchange = $("y-price").oninput = $("y-sale").onchange = $("y-less").oninput = $("y-only").onchange = changed;
    $("y-hint").oninput = () => { auto = $("y-hint").value.trim() === ""; changed(); };
    $("y-cancel").onclick = () => { if (!dirty || $("y-cancel").dataset.sure) { close(); } else { $("y-error").textContent = "Your changes are not saved. Press Close again to drop them."; $("y-cancel").dataset.sure = "1"; } };
    $("y-file").onchange = async (e) => {
      const [f] = e.target.files;
      e.target.value = "";
      if (!f) { return; }
      const bytes = new Uint8Array(await f.arrayBuffer());
      try { const art = { bytes, type: TFPatch.probeImage(bytes).type }; if (art.type !== "image/png") { throw new Error("a PNG is needed"); } await TFLooks.open(art); style.art = art; } catch (x) { $("y-error").textContent = f.name + " cannot be used: " + (x.message || "a PNG is needed"); return; }
      changed(); seen();
    };
    $("y-what").onchange = () => { style.kind = $("y-what").value; about(); changed(); seen(); };
    $("y-template").onclick = () => TFLooks.download(TFLooks.template(style.kind), NOUN[style.kind] + ".png");
    $("y-example").onclick = async () => { const him = await (style.kind === "full" ? TFDisc.sprite(0) : TFDisc.only(style.kind)).catch(() => null); if (him) { TFLooks.download(TFLooks.example(him, style.kind === "head" || style.kind === "hair"), style.kind === "full" ? "the-player.png" : NOUN[style.kind] + "-of-the-game.png"); } else { $("y-error").textContent = "With your disc (below, Add your disc) the player of the game can be saved here."; } };
    $("y-reset").onclick = async () => { try { await host.remove(); close(); } catch (e) { $("y-error").textContent = e.message || String(e); } };
    $("y-form").onsubmit = async (e) => {
      e.preventDefault();
      const made = draft(), why = wrong(made);
      if (why) { $("y-error").textContent = "Not saved. " + why; return; }
      try { await host.save(made, style.art); close(); } catch (error) { $("y-error").textContent = error.message || String(error); }
    };
    document.addEventListener("tf-disc", () => { if (!$("style").hidden) { seen(); } });
    addEventListener("beforeunload", (e) => { if (dirty) { e.preventDefault(); } });
  }
  /* What it is, in words. */
  function about() {
    $("y-kind").textContent = { full: "A whole outfit: it is worn as it is.", head: "A head with its hair. The player chooses one of ten colours, and the clothes.", clothes: "Clothes, for every head.", hair: "Hair for every head, in place of its own." }[style.kind];
    if (style.drawn && style.kind === "head") { $("y-kind").textContent = "A head of yours: it goes with all clothes."; }
    $("y-size").textContent = SIZE[style.kind]; $("y-about").textContent = ABOUT[style.kind];
    $("y-what").value = style.kind; $("y-what-row").hidden = !style.drawn || Boolean(style.id);
  }
  async function open(what, newHost) {
    host = newHost; style = { ...what };
    dress();
    folk = [...host.people.map((p) => [p.id, p.name]), ...listed().sort((a, b) => a[1].localeCompare(b[1]))];
    asked = { conditions: style.condition.map((c) => ({ ...c })), ...(style.any ? { any: true } : {}) };
    $("y-name").value = style.name;
    $("y-way").value = style.open ? "open" : !style.price ? "needs" : style.condition.length ? "both" : "sold";
    $("y-price").value = style.price || 1000;
    $("y-sale").checked = Boolean(style.sale_from);
    $("y-less").value = style.sale_price || "";
    $("y-only").checked = Boolean(style.sale_only);
    sale = { from: style.sale_from || "12-24", to: style.sale_to || "12-26" };
    $("y-hint").value = style.hint || "";
    auto = !style.hint;
    about();
    $("y-reset").hidden = !style.own || !style.id;
    $("y-reset").textContent = style.drawn ? "Delete " + NOUN[style.kind] : "As the game has it";
    $("y-own").hidden = !style.drawn;
    $("y-cards").replaceChildren(...host.cards.map((c) => make("option", { value: c.name })), ...[...GAME].map(([n, name]) => make("option", { value: `${name} (${n})` })));
    $("y-error").textContent = "";
    $("style").hidden = false;
    rows(); days(); show();
    dirty = false; look = null; turn = 0;
    draw();
    scrollTo(0, 0);
    await seen();
  }
  async function seen() {
    const mine = style;
    look = await picture(style).catch(() => null);
    if (mine !== style) { return; }
    $("y-none").hidden = Boolean(look) || Boolean(style.drawn);
    $("y-view").hidden = !look;
    clearInterval(timer);
    draw();
    if (look && !matchMedia("(prefers-reduced-motion: reduce)").matches) { timer = setInterval(() => { turn++; draw(); }, 130); }
  }
  const LABELS = TFEventConditions({ make, pick, field, person, card, events: () => [], styles: () => TFStyles.all().map((s) => [s.id, s.name]), nameOf: (who) => (listed().find(([n]) => n === who) || ["", String(who)])[1], cardName: (c) => c.id || GAME.get(c.number), changed, draw: () => {} });
  const words = (s) => {
    const needs = s.condition.length ? s.hint || LABELS.words(s.condition[0]) : "", cost = s.price ? s.price + " DP" + (s.sale_only ? ", only on some days" : s.sale_price ? ", " + s.sale_price + " on some days" : "") : "";
    return s.open ? "From the start" : needs && cost ? needs + ", then " + cost : needs || cost || "Only as a present of an event";
  };
  return { open, toToml, picture, words };
})();
if (typeof module !== "undefined" && module.exports) { module.exports = TFStyleEditor; }
