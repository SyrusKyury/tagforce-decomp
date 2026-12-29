/* The form of an event of the story (docs/events.md): when it begins, and its scene as a list of steps, with those of an answer or of a duel inside. cards.js opens it and keeps what it makes.
 * The scene can be played in the form, with the figures and the expressions of the author's disc (disc.js, game_view.js).
 *
 *   TFEventEditor.open(start, host)
 *   start: { event: a table of event.toml or null, isNew }
 *   host: { people: [{ id, name, figure: { bytes, type } or null }] the author's characters, cards: [{ id, name }] his cards, decks: [{ id, name, character }], events: [{ id, name }] the others, save(event), remove(), close() }
 *   TFEventEditor.toToml(event) -> the text of event.toml;  tree(event) and flat(tree): the steps inside each other, and in a row with names of blocks, as the file has them
 *   when(event) -> its days in words */
"use strict";
const TFEventEditor = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids.filter(Boolean)); return e; };
  const MONTHS = ["May", "June", "July", "August", "September", "October", "November", "December"], LAST = [31, 30, 31, 31, 30, 31, 30, 31];
  const TIMES = Array.from({ length: 73 }, (_, i) => { const m = 345 + 15 * i; return `${String(Math.floor(m / 60)).padStart(2, "0")}:${String(m % 60).padStart(2, "0")}`; });
  const KINDS = [["say", "Somebody speaks"], ["tell", "Narrator"], ["ask", "Question"], ["duel", "Duel"], ["card", "Give a card"], ["money", "Give DP"], ["friendship", "Friendship"], ["leave", "The figures leave"]];
  const listed = (word) => (typeof TF_GAME_LISTS === "undefined" ? "" : TF_GAME_LISTS).split(/\r?\n/).map((l) => new RegExp(`^${word} (\\d+) (.+)$`).exec(l)).filter(Boolean).map((m) => [Number(m[1]), m[2].trim()]);
  const GAME = new Map(typeof TF_GAME_CARDS === "undefined" ? [] : TF_GAME_CARDS);
  let host, start, steps = [], dirty = false, dressed = false, folk = [], poses = {}, ofGame = {};      // folk: [[id, name]]; from the disc: poses: { character: [{ face, frame }] }, ofGame: { character: his decks }

  // ---- the file
  function toToml(event) {
    const value = (v) => (typeof v === "string" ? JSON.stringify(v).replace(/\u007f/g, "\\u007f") : Array.isArray(v) ? `[${v.map(value).join(", ")}]` : String(v)), lines = [];
    ["schema", "id", "name", "start", "who", "who_name", "parts", "from", "to", "at", "until", "days", "room", "room_name", "friend", "friendship", "after", "result", "not"].forEach((k) => { if (event[k] !== undefined) { lines.push(k + " = " + value(event[k])); } });
    (event.step || []).forEach((s) => { lines.push("", "[[step]]", ...["block", "kind", "who", "who_name", "side", "face", "say", "answers", "goes", "deck", "won", "lost", "draw", "number", "id", "count", "amount", "points"].filter((k) => s[k] !== undefined).map((k) => k + " = " + value(s[k]))); });
    return lines.join("\n") + "\n";
  }
  /* A question has inside: [steps of each answer], a duel { won, lost, draw }; draw is null when it is as lost. */
  function tree(event, name = "") {
    return (event.step || []).filter((s) => (s.block || "") === name).map(({ block, goes, won, lost, draw, ...s }) => ({ ...s,
      ...(s.kind === "ask" ? { answers: [...s.answers], inside: goes.map((g) => tree(event, g)) } : s.kind === "duel" ? { won: won ? tree(event, won) : [], lost: lost ? tree(event, lost) : [], draw: draw && draw !== lost ? tree(event, draw) : null } : {}) }));
  }
  function flat(list) {
    const out = [];
    let n = 0;
    function put(steps_, block) {
      for (const { inside, won, lost, draw, ...s } of steps_) {
        const row = { ...(block ? { block } : {}), ...s }, more = [];
        out.push(row);
        const into = (word, l) => { const b = `${word}-${++n}`; more.push([l, b]); return b; };
        if (s.kind === "ask") { row.goes = inside.map((l) => into("answer", l)); }
        if (s.kind === "duel") { if (won.length) { row.won = into("won", won); } if (lost.length) { row.lost = into("lost", lost); } if (draw && draw.length) { row.draw = into("draw", draw); } }
        more.forEach(([l, b]) => put(l, b));
      }
    }
    put(list, "");
    return out;
  }

  const day = (s) => `${Number(s.slice(3))} ${MONTHS[Number(s.slice(0, 2)) - 5]}`;
  const when = (e) => (e.from === e.to ? day(e.from) : `${day(e.from)} to ${day(e.to)}`) + (e.at || e.until ? `, ${e.at || "05:45"} to ${e.until || "24:00"}` : "");

  // ---- small parts of the form
  function changed() { dirty = true; delete $("v-cancel").dataset.sure; delete $("v-delete").dataset.sure; $("v-error").textContent = ""; show(); }
  const pick = (list, value, label, set) => { const s = make("select", { ariaLabel: label }, ...list.map(([v, t]) => make("option", { value: v, textContent: t }))); s.value = String(value ?? ""); s.onchange = () => { set(s.value); changed(); }; return s; };
  const idOf = (v) => (/^\d+$/.test(v) ? Number(v) : v || undefined);
  const nameOf = (who) => { const f = folk.find(([id]) => id === who); return f ? f[1] : who ? "Character " + who : ""; };
  /* The one of the list, or none; for step s its name goes with it. */
  const person = (s, label) => pick([["", "Choose…"], ...folk], s.who, label, (v) => { s.who = idOf(v); if (typeof s.who === "number") { s.who_name = nameOf(s.who); } else { delete s.who_name; } delete s.face; draw(); });
  const field = (props, set) => { const e = make(props.rows ? "textarea" : "input", props); e.oninput = () => { set(e.value); changed(); }; return e; };

  /* A card by its name or number, one of the author first. */
  function cardOf(s) {
    const at = s.id !== undefined ? (host.cards.find((c) => c.id === s.id) || { name: s.id }).name : s.number ? `${GAME.get(s.number) || "Card"} (${s.number})` : "";
    const e = make("input", { type: "text", value: at, placeholder: "Name of the card", ariaLabel: "Card" });
    e.setAttribute("list", "v-cards");
    e.onchange = () => {
      const t = e.value.trim(), own = host.cards.find((c) => c.name === t), m = /\((\d{4})\)$/.exec(t), n = m ? Number(m[1]) : ([...GAME].find(([, name]) => name.toLowerCase() === t.toLowerCase()) || [])[0];
      delete s.id; delete s.number;
      if (own) { s.id = own.id; } else if (n) { s.number = n; }
      changed(); draw();
    };
    return e;
  }
  const facesOf = (who) => poses[who] || [];

  const SENTENCE = { say: () => ({ kind: "say", say: "", side: "right" }), tell: () => ({ kind: "tell", say: "" }), ask: () => ({ kind: "ask", answers: ["Yes", "No"], inside: [[], []] }), duel: () => ({ kind: "duel", won: [], lost: [], draw: null }), card: () => ({ kind: "card", count: 1 }), money: () => ({ kind: "money", amount: 500 }), friendship: () => ({ kind: "friendship", points: 500 }), leave: () => ({ kind: "leave" }) };
  /* Who spoke last before the end of this list: the next step begins with him. */
  function speaker(list) { let last; const go = (l) => l.forEach((s) => { if (s.who !== undefined) { last = s; } (s.inside || []).concat(s.won ? [s.won, s.lost] : []).forEach((x) => { if (x === list) { stop = last; } go(x); }); }); let stop; go(steps); return (list.length ? list.filter((s) => s.who !== undefined).pop() : null) || stop || last; }
  function adder(list, dead) {
    if (dead) { return make("p", { className: "help", textContent: "The duel begins here. What comes next is in its boxes." }); }
    const s = make("select", { className: "v-add", ariaLabel: "Add a step" }, make("option", { value: "", textContent: "+ Add a step" }), ...KINDS.map(([v, t]) => make("option", { value: v, textContent: t })));
    s.onchange = () => {
      const now = SENTENCE[s.value](), last = speaker(list);
      if (["say", "duel", "friendship"].includes(now.kind) && last) { now.who = last.who; if (last.who_name) { now.who_name = last.who_name; } }
      if (now.kind === "say" && last && last.side) { now.side = last.side; }
      list.push(now);
      changed(); draw(now);
    };
    return s;
  }
  function body(s) {
    const count = (n, label, set, props) => make("label", {}, label, field({ type: "number", value: n, ...props }, (v) => set(Number(v) || 0)));
    switch (s.kind) {
      case "say": {
        const faces = facesOf(s.who);
        return [make("div", { className: "v-line" }, person(s, "Who speaks"), pick([["right", "On the right"], ["left", "On the left"]], s.side || "right", "Side", (v) => { s.side = v; }),
          faces.length > 1 && pick(faces.map((f, i) => [f.face, i ? "Expression " + (i + 1) : "Normal face"]), s.face || 1, "Expression", (v) => { s.face = Number(v); if (s.face === 1) { delete s.face; } })),
        field({ rows: 2, value: s.say, maxLength: 200, placeholder: "What is said. {player} is the name of the player.", ariaLabel: "What is said" }, (v) => { s.say = v; })];
      }
      case "tell": return [field({ rows: 2, value: s.say, maxLength: 200, placeholder: "A text without a speaker", ariaLabel: "Text of the narrator" }, (v) => { s.say = v; })];
      case "ask": return [...s.answers.map((a, i) => make("div", { className: "v-in" }, make("div", { className: "v-line" }, field({ type: "text", value: a, maxLength: 40, ariaLabel: `Answer ${i + 1}` }, (v) => { s.answers[i] = v; }),
        s.answers.length > 2 && make("button", { type: "button", className: "ghost", textContent: "Remove", ariaLabel: `Remove answer ${i + 1}`, onclick: () => { s.answers.splice(i, 1); s.inside.splice(i, 1); changed(); draw(); } })), listOf(s.inside[i]))),
      s.answers.length < 5 && make("button", { type: "button", className: "ghost", textContent: "Another answer", onclick: () => { s.answers.push(""); s.inside.push([]); changed(); draw(); } }),
      make("p", { className: "help", textContent: "The question stands in the step before. After an answer the scene goes on below." })];
      case "duel": {
        const decks = host.decks.filter((d) => d.character === s.who), real = typeof s.who === "number" ? ofGame[s.who] || [] : [];
        const inside = (title, key) => make("div", { className: "v-in" }, make("b", { textContent: title }), listOf(s[key]));
        return [make("div", { className: "v-line" }, person(s, "Against"), pick([["", "The deck of that day"], ...decks.map((d) => [d.id, d.name]), ...real.map((d) => [d.number, d.name + ", of the game"]), ...(s.deck !== undefined && ![...decks.map((d) => d.id), ...real.map((d) => d.number)].includes(s.deck) ? [[s.deck, "Deck " + s.deck]] : [])], s.deck, "Deck", (v) => { s.deck = idOf(v); if (s.deck === undefined) { delete s.deck; } })),
          inside("If the player wins", "won"), inside("If he loses", "lost"),
          make("label", { className: "check" }, make("input", { type: "checkbox", checked: s.draw !== null, onchange: (e) => { s.draw = e.target.checked ? [] : null; changed(); draw(); } }), "Something else when nobody wins"), s.draw !== null && inside("When nobody wins", "draw")];
      }
      case "card": return [make("div", { className: "v-line" }, cardOf(s), pick([[1, "1 copy"], [2, "2 copies"], [3, "3 copies"]], s.count || 1, "Copies", (v) => { s.count = Number(v); }))];
      case "money": return [make("div", { className: "v-line" }, count(s.amount, "DP", (v) => { s.amount = Math.round(v); }, { min: -60000, max: 60000, step: 100 })), make("p", { className: "help", textContent: "Less than 0 takes them away." })];
      case "friendship": return [make("div", { className: "v-line" }, person(s, "Of whom"), count(s.points, "Points", (v) => { s.points = Math.round(v); }, { min: -8000, max: 8000, step: 50 })), make("p", { className: "help", textContent: "1000 points are a level. Less than 0 takes them away." })];
    }
    return [];
  }
  function listOf(list) {
    const ul = make("ul", { className: "v-steps" });
    list.forEach((s, i) => {
      const move = (d) => { list.splice(i, 1); list.splice(i + d, 0, s); changed(); draw(); }, tool = (textContent, label, off, onclick) => make("button", { type: "button", className: "ghost", textContent, ariaLabel: label, title: label, disabled: off, onclick });
      const li = make("li", { className: "v-step" }, make("div", { className: "v-head" }, make("b", { textContent: KINDS.find(([k]) => k === s.kind)[1] }), tool("↑", "Move up", i === 0, () => move(-1)), tool("↓", "Move down", i === list.length - 1, () => move(1)),
        tool("Play from here", "Play from here", false, () => play(list, i)), tool("Remove", "Remove this step", false, () => { list.splice(i, 1); changed(); draw(); })), ...body(s));
      li.tfStep = s;
      ul.append(li);
    });
    return make("div", {}, ul, adder(list, list.some((s) => s.kind === "duel")));
  }
  function draw(fresh) {
    const at = scrollY;
    $("v-scene").replaceChildren(listOf(steps));
    if (fresh) { const li = [...document.querySelectorAll("#v-scene .v-step")].find((x) => x.tfStep === fresh), first = li && li.querySelector("textarea, input, .v-line select"); if (first) { first.focus(); return; } }
    scrollTo(0, at);
  }

  // ---- the scene, played
  const stage = { queue: [], cast: [], page: 0, step: null, pictures: new Map(), ask: 0 };
  /* What a character looks like with this expression: { image } or { bust }, null for one without a big figure. */
  async function lookOf(who, face) {
    const key = who + "|" + (face || 1);
    if (!stage.pictures.has(key)) {
      stage.pictures.set(key, (async () => {
        const own = host.people.find((p) => p.id === who || p.like === who);
        if (own && own.figure) { return { figure: await createImageBitmap(new Blob([own.figure.bytes], { type: own.figure.type })) }; }
        const file = (await TFDisc.busts()).find(([n]) => n === who), files = file && await TFDisc.bust(file[1]), pose = facesOf(who).find((f) => f.face === (face || 1));
        return files ? { bust: TFView.bust(files, pose ? pose.frame : 0) } : null;
      })().catch(() => null));
    }
    return stage.pictures.get(key);
  }
  /* The place behind the scene, from the author's disc. */
  let ofRoom = { room: 0, picture: null };
  async function ground() {
    const n = Number($("v-room").value);
    if (ofRoom.room !== n) {
      const mine = ofRoom = { room: n, picture: null }, room = n ? await TFRoom.open(n).catch(() => null) : null;
      if (room) { mine.picture = make("canvas", { width: 960, height: 544 }); room.draw(mine.picture, { ...TFRoom.middle(room), zoom: 1 }); }
    }
    return ofRoom.picture;
  }
  function play(list, i = 0) {
    Object.assign(stage, { queue: list.slice(i), cast: [], page: 0, step: null });
    next();
    $("v-stage").scrollIntoView({ block: "nearest" });
  }
  /* One figure stands in the middle; with a second one both go to the sides (stalk_bu_speak). */
  function enter(s) {
    const c = stage.cast.find((x) => x.who === s.who), side = s.side === "left" ? 0 : 2;
    if (c) { c.face = s.face; } else if (stage.cast.length < 2) { stage.cast.push({ who: s.who, face: s.face, at: side }); } else { const k = stage.cast.findIndex((x) => x.at === side); stage.cast[k < 0 ? 1 : k] = { who: s.who, face: s.face, at: side }; }
    if (stage.cast.length === 2 && stage.cast[0].at === stage.cast[1].at) { stage.cast[0].at = 2 - side; stage.cast[1].at = side; }
  }
  function next() {
    const s = stage.queue.shift();
    stage.page = 0;
    stage.step = s || null;
    if (s && s.kind === "leave") { stage.cast = []; next(); return; }
    if (s && s.kind === "say") { enter(s); }
    shown();
  }
  async function shown() {
    const s = stage.step, ask = ++stage.ask, says = s && (s.kind === "say" || s.kind === "tell"), cast = [];
    for (const c of stage.cast) { const look = await lookOf(c.who, c.face); if (look) { cast.push({ ...look, who: c.who, x: [-110, 0, 110][stage.cast.length === 1 ? 1 : c.at] }); } }
    const behind = await ground();
    if (ask !== stage.ask) { return; }
    cast.sort((a, b) => (s && a.who === s.who) - (s && b.who === s.who));          // the one who speaks is in front
    const pages = TFView.talk($("v-screen"), { name: s && s.kind === "say" ? nameOf(s.who) : "", text: says ? s.say || "…" : "", page: stage.page, cast, quiet: !says, behind });
    const button = (textContent, onclick, props) => make("button", { type: "button", textContent, onclick, ...props }), into = (l) => { stage.queue = [...l, ...stage.queue]; next(); }, buttons = [];
    let said = "";
    if (!s) { said = steps.length ? "The scene is over." : "Add a step: the scene is played here."; } else if (says) { said = pages > 1 ? `Page ${stage.page + 1} of ${pages}` : ""; buttons.push(button("Next", () => { if (stage.page < pages - 1) { stage.page++; shown(); } else { next(); } })); } else if (s.kind === "ask") { said = "The player answers:"; s.answers.forEach((a, i) => buttons.push(button(a || "…", () => into(s.inside[i])))); } else if (s.kind === "duel") {
      said = `Duel against ${nameOf(s.who) || "somebody"}. How does it end?`;
      const after = (l) => { stage.queue = [...l]; stage.cast = []; next(); };
      buttons.push(button("Won", () => after(s.won)), button("Lost", () => after(s.lost)), button("Nobody won", () => after(s.draw || s.lost)));
    } else {
      said = s.kind === "card" ? `The player gets ${s.count || 1} × ${s.id !== undefined ? (host.cards.find((c) => c.id === s.id) || { name: s.id }).name : GAME.get(s.number) || "a card"}.` : s.kind === "money" ? `${s.amount} DP.` : `${s.points} points of friendship with ${nameOf(s.who) || "somebody"}.`;
      buttons.push(button("Next", next));
    }
    $("v-said").textContent = said;
    $("v-buttons").replaceChildren(...buttons, button("From the beginning", () => play(steps), { className: "ghost" }));
  }

  // ---- when it begins
  function draft() {
    const get = (id) => $(id).value, date = (w) => get(`v-${w}-month`) + "-" + get(`v-${w}-day`).padStart(2, "0"), who = idOf(get("v-who")), friend = idOf(get("v-friend")), room = Number(get("v-room")), name = get("v-name").trim(), talk = get("v-start") === "talk", parts = [1, 2, 3].filter((n) => $("v-part-" + n).checked);
    return { schema: 1, id: start.event ? start.event.id : "custom." + TFWriter.slug(name || "event"), name, start: talk ? "talk" : "auto", ...(talk && who ? { who, ...(typeof who === "number" ? { who_name: nameOf(who) } : {}) } : {}), ...(parts.length < 3 ? { parts } : {}), from: date("from"), to: date("to"),
      ...(get("v-at") !== TIMES[0] ? { at: get("v-at") } : {}), ...(get("v-until") ? { until: get("v-until") } : {}), ...(get("v-days") !== "all" ? { days: get("v-days") } : {}), ...(room ? { room, room_name: $("v-room").selectedOptions[0].textContent.slice(0, 64) } : {}),
      ...(friend ? { friend, friendship: [Number(get("v-low")), Number(get("v-high"))] } : {}), ...(get("v-after") ? { after: get("v-after"), result: get("v-result"), ...($("v-not").checked ? { not: true } : {}) } : {}), step: flat(steps) };
  }
  function wrong(e) {
    if (!e.name) { return "Give the event a name."; }
    if (e.start === "talk" && !e.who) { return "Choose whom the player talks to."; }
    if (!$("v-part-1").checked && !$("v-part-2").checked && !$("v-part-3").checked) { return "Choose a part of the story."; }
    if (e.from > e.to) { return "The last day is before the first one."; }
    if (e.until && e.until <= (e.at || TIMES[0])) { return "The last hour is not after the first one."; }
    if (e.friendship && e.friendship[0] > e.friendship[1]) { return "The highest friendship is below the lowest one."; }
    if (!e.step.length) { return "The scene has no steps."; }
    const at = (s) => `Step "${KINDS.find(([k]) => k === s.kind)[1]}"`;
    for (const s of e.step) {
      if (["say", "duel", "friendship"].includes(s.kind) && !s.who) { return `${at(s)}: choose who.`; }
      if (["say", "tell"].includes(s.kind) && !s.say.trim()) { return `${at(s)}: the text is empty.`; }
      if (s.kind === "ask" && s.answers.some((a) => !a.trim())) { return `${at(s)}: an answer is empty.`; }
      if (s.kind === "card" && s.id === undefined && !s.number) { return `${at(s)}: choose the card.`; }
    }
    const why = TFPatch.eventProblems(e)[0];
    return why ? why[0].toUpperCase() + why.slice(1) + "." : null;
  }
  function show() {
    const talk = $("v-start").value === "talk";
    $("v-who-row").hidden = !talk;
    $("v-friend-row").hidden = !$("v-friend").value;
    $("v-after-row").hidden = !$("v-after").value;
    $("v-start-help").textContent = talk ? "When the player talks to him, in place of what he would say." : "By itself, while the player walks around: as soon as he is in the place, on these days and hours.";
    const why = wrong(draft());
    $("v-state").className = "badge " + (why ? "bad" : "good");
    $("v-state").textContent = why ? "Not ready" : "Ready";
    $("v-why").textContent = why || "";
  }
  function days(which) {
    const d = $(`v-${which}-day`), last = LAST[Number($(`v-${which}-month`).value) - 5], at = Math.min(Number(d.value) || 1, last);
    d.replaceChildren(...Array.from({ length: last }, (_, i) => make("option", { value: i + 1, textContent: i + 1 })));
    d.value = String(at);
  }
  function close() { dirty = false; $("event").hidden = true; host.close(); }
  function dress() {
    if (dressed) { return; }
    dressed = true;
    for (const w of ["from", "to"]) {
      $(`v-${w}-month`).replaceChildren(...MONTHS.map((m, i) => make("option", { value: String(i + 5).padStart(2, "0"), textContent: m })));
      $(`v-${w}-month`).onchange = () => { days(w); changed(); };
    }
    $("v-at").replaceChildren(...TIMES.map((t) => make("option", { value: t, textContent: t })));
    $("v-until").replaceChildren(make("option", { value: "", textContent: "the end of the day" }), ...TIMES.slice(1).map((t) => make("option", { value: t, textContent: t })));
    for (const id of ["v-low", "v-high"]) { $(id).replaceChildren(...Array.from({ length: 9 }, (_, i) => make("option", { value: i + 1, textContent: i + 1 }))); }
    ["v-name", "v-start", "v-who", "v-from-day", "v-to-day", "v-at", "v-until", "v-days", "v-room", "v-friend", "v-low", "v-high", "v-after", "v-result", "v-not", "v-part-1", "v-part-2", "v-part-3"].forEach((id) => { $(id)[/name$/.test(id) ? "oninput" : "onchange"] = changed; });
    $("v-play").onclick = () => play(steps);
    $("v-room").addEventListener("change", () => shown());
    $("v-cancel").onclick = () => { if (!dirty || $("v-cancel").dataset.sure) { close(); } else { $("v-error").textContent = "Your changes are not saved. Press Close again to drop them."; $("v-cancel").dataset.sure = "1"; } };
    $("v-delete").onclick = async () => {
      if (!$("v-delete").dataset.sure) { $("v-error").textContent = "Press Delete event again to delete it."; $("v-delete").dataset.sure = "1"; return; }
      try { await host.remove(); close(); } catch (e) { $("v-error").textContent = e.message || String(e); }
    };
    $("v-form").onsubmit = async (e) => {
      e.preventDefault();
      const now = draft(), why = wrong(now);
      if (why) { $("v-error").textContent = "Not saved. " + why; return; }
      try { await host.save(now); close(); } catch (error) { $("v-error").textContent = error.message || String(error); }
    };
    addEventListener("beforeunload", (e) => { if (dirty) { e.preventDefault(); } });
  }
  async function open(what, newHost) {
    host = newHost;
    start = what;
    dress();
    const e = start.event || {}, names = listed("character"), same = (n) => names.filter(([, x]) => x === n).length > 1;
    folk = [...host.people.filter((p) => !p.like).map((p) => [p.id, p.name]), ...names.sort((a, b) => a[1].localeCompare(b[1])).map(([id, n]) => { const own = host.people.find((p) => p.like === id); return [id, own ? own.name : same(n) ? `${n} (${id})` : n]; })];
    steps = tree(e);
    $("v-name").value = e.name || "";
    $("v-start").value = e.start || "auto";
    for (const id of ["v-who", "v-friend"]) { $(id).replaceChildren(make("option", { value: "", textContent: id === "v-who" ? "Choose…" : "No matter how close they are" }), ...folk.map(([v, t]) => make("option", { value: v, textContent: t }))); }
    $("v-who").value = String(e.who || "");
    const f = e.friendship ? e.friend || e.who : "";
    $("v-friend").value = String(f);
    $("v-low").value = String((e.friendship || [1])[0]); $("v-high").value = String((e.friendship || [1, 9])[1]);
    [1, 2, 3].forEach((n) => { $("v-part-" + n).checked = (e.parts || [1, 2, 3]).includes(n); });
    for (const [w, v] of [["from", e.from || "05-10"], ["to", e.to || "05-10"]]) { $(`v-${w}-month`).value = v.slice(0, 2); days(w); $(`v-${w}-day`).value = String(Number(v.slice(3))); }
    $("v-at").value = e.at || TIMES[0]; $("v-until").value = e.until || ""; $("v-days").value = e.days || "all";
    const spots = TFRoom.ROOMS, at = e.room && !spots.some(([r]) => r === e.room) ? [[e.room, e.room_name || "Room " + e.room]] : [];
    ofRoom = { room: 0, picture: null };
    $("v-room").replaceChildren(...[["", "Everywhere"], ...at, ...spots].map(([v, t]) => make("option", { value: v, textContent: t })));
    $("v-room").value = String(e.room || "");
    $("v-after").replaceChildren(make("option", { value: "", textContent: "No other event" }), ...host.events.map((x) => make("option", { value: x.id, textContent: x.name })), ...(e.after && !host.events.some((x) => x.id === e.after) ? [make("option", { value: e.after, textContent: e.after })] : []));
    $("v-after").value = e.after || ""; $("v-result").value = e.result || "seen"; $("v-not").checked = e.not === true;
    $("v-cards").replaceChildren(...host.cards.map((c) => make("option", { value: c.name })), ...[...GAME].map(([n, name]) => make("option", { value: `${name} (${n})` })));
    $("v-delete").hidden = start.isNew;
    $("v-error").textContent = "";
    delete $("v-cancel").dataset.sure; delete $("v-delete").dataset.sure;
    $("event").hidden = false;
    stage.pictures.clear();
    draw();
    show();
    play(steps);
    dirty = false;
    scrollTo(0, 0);
    // from the disc: the expressions of each figure and the decks of the game
    const [all, decks] = await Promise.all([TFDisc.poses().catch(() => ({})), TFDisc.allDecks().catch(() => ({}))]);
    poses = all;
    ofGame = decks;
    $("v-stage-help").textContent = Object.keys(all).length ? "" : "With your disc (first page, Add your disc) the figures of the game and their expressions are seen here.";
    if (steps.length && !dirty) { stage.pictures.clear(); draw(); play(steps); scrollTo(0, 0); }
  }
  return { open, toToml, tree, flat, when };
})();
if (typeof module !== "undefined" && module.exports) { module.exports = TFEventEditor; }
