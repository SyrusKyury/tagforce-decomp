/* The form of an event of the story (docs/events.md): when it begins, and its scene as a list of steps, with those of an answer or of a duel inside. cards.js opens it and keeps what it makes.
 * The scene can be played in the form, with the figures and the expressions of the author's disc (disc.js, game_view.js).
 *
 *   TFEventEditor.open(start, host)
 *   start: { event: a table of event.toml or null, isNew }
 *   host: { people: [{ id, name, figure: { bytes, type } or null, looks: { sheet, faces } or null }] the author's characters, cards: [{ id, name }] his cards, decks: [{ id, name, character }], events: [{ id, name }] the others, save(event), remove(), close() }
 *   TFEventEditor.toToml(event) -> the text of event.toml;  tree(event) and flat(tree): the steps inside each other, and in a row with names of blocks, as the file has them
 *   when(event) -> its days in words */
"use strict";
const TFEventEditor = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids.filter(Boolean)); return e; };
  const MONTHS = ["May", "June", "July", "August", "September", "October", "November", "December"], LAST = [31, 30, 31, 31, 30, 31, 30, 31];
  const TIMES = Array.from({ length: 73 }, (_, i) => { const m = 345 + 15 * i; return `${String(Math.floor(m / 60)).padStart(2, "0")}:${String(m % 60).padStart(2, "0")}`; });
  const KINDS = [["say", "Somebody speaks", "Words"], ["tell", "Narrator", "Words"], ["ask", "Question", "Words"], ["leave", "The figures leave", "Words"],
    ["place", "Somebody stands on the map", "Map"], ["walk", "Somebody walks", "Map"], ["turn", "Somebody turns", "Map"], ["gone", "Somebody goes away", "Map"],
    ["wait", "Wait", "Screen"], ["fade", "Dark or light", "Screen"], ["shake", "The picture shakes", "Screen"], ["music", "Music", "Screen"], ["picture", "A picture over the screen", "Screen"], ["room", "Another room, or the map of the island", "Map"],
    ["if", "Only if…", "Words"], ["duel", "Duel", "Game"], ["card", "Give a card", "Game"], ["take", "Take a card or a sandwich away", "Game"], ["join", "He becomes the partner", "Game"], ["money", "Give DP", "Game"], ["style", "Give something to wear", "Game"], ["friendship", "Friendship", "Game"]], ON_MAP = ["place", "walk", "turn", "gone"];
  const LOOKS = [[1, "Down left"], [3, "Up left"], [5, "Up right"], [7, "Down right"]];          // people of the map have pictures for these
  const listed = (word) => (typeof TF_GAME_LISTS === "undefined" ? "" : TF_GAME_LISTS).split(/\r?\n/).map((l) => new RegExp(`^${word} (\\d+) (.+)$`).exec(l)).filter(Boolean).map((m) => [Number(m[1]), m[2].trim()]);
  const GAME = typeof TF_GAME_CARDS === "undefined" ? new Map() : (TF_GAME_CARDS.live = TF_GAME_CARDS.live || new Map(TF_GAME_CARDS));
  let songs = new Map(), heard = null;                     // music of this event: name of the file -> its bytes; what plays in the page
  let host, start, steps = [], begins = { conditions: [] }, now = null, area = null, map = null, held = null, dirty = false, dressed = false, folk = [], poses = {}, ofGame = {};      // folk: [[id, name]]; from the disc: poses: { character: [{ face, frame }] }, ofGame: { character: his decks }

  // ---- the file
  function toToml(event) {
    const value = (v) => (typeof v === "string" ? JSON.stringify(v).replace(/\u007f/g, "\\u007f") : Array.isArray(v) ? `[${v.map(value).join(", ")}]` : String(v)), lines = [];
    ["schema", "id", "name", "start", "who", "who_name", "parts", "from", "to", "at", "until", "days", "room", "room_name", "area", "happens", "friend", "friendship", "after", "result", "not", "calendar", "mark", "any"].forEach((k) => { if (event[k] !== undefined) { lines.push(k + " = " + value(event[k])); } });
    (event.condition || []).forEach((c) => { lines.push("", "[[condition]]", ...["step", "is", "not", "who", "who_name", "rank", "style", "event", "result", "number", "id", "sandwich", "least", "most", "from", "to", "at", "until", "percent"].filter((k) => c[k] !== undefined).map((k) => k + " = " + value(c[k]))); });
    (event.step || []).forEach((s) => { lines.push("", "[[step]]", ...["block", "kind", "who", "who_name", "side", "face", "say", "answers", "goes", "when", "any", "yes", "no", "deck", "second", "second_deck", "partner", "partner_deck", "again", "won", "lost", "draw", "number", "id", "sandwich", "count", "amount", "style", "wear", "track", "file", "points", "x", "z", "dir", "run", "meanwhile", "to", "seconds", "strength", "room", "room_name"].filter((k) => s[k] !== undefined).map((k) => k + " = " + value(s[k]))); });
    return lines.join("\n") + "\n";
  }
  /* A question has inside: [steps of each answer], a duel { won, lost, draw }; draw is null when it is as lost. An "only if" { conditions, yes, no }. */
  const inner = (s) => [...(s.inside || []), s.yes, s.no, s.won, s.lost, s.draw].filter(Boolean);
  const ofStep = (event, name) => (event.condition || []).filter((c) => (c.step || "") === name).map(({ step, ...c }) => ({ ...c }));
  function tree(event, name = "") {
    return (event.step || []).filter((s) => (s.block || "") === name).map(({ block, goes, won, lost, draw, when: of, yes, no, ...s }) => ({ ...s,
      ...(s.kind === "if" ? { conditions: ofStep(event, of), yes: yes ? tree(event, yes) : [], no: no ? tree(event, no) : [] } : {}),
      ...(s.kind === "ask" ? { answers: [...s.answers], inside: goes.map((g) => tree(event, g)) } : s.kind === "duel" ? { won: won ? tree(event, won) : [], lost: lost ? tree(event, lost) : [], draw: draw && draw !== lost ? tree(event, draw) : null } : {}) }));
  }
  /* asked: where the conditions of the steps go. */
  function flat(list, asked = []) {
    const out = [];
    let n = 0;
    function put(steps_, block) {
      for (const { inside, won, lost, draw, conditions, yes, no, tag, ...s } of steps_) {
        const row = { ...(block ? { block } : {}), ...s }, more = [];
        out.push(row);
        const into = (word, l) => { const b = `${word}-${++n}`; more.push([l, b]); return b; };
        if (s.kind === "if") { row.when = `if-${++n}`; asked.push(...conditions.map((c) => ({ step: row.when, ...c }))); if (yes.length) { row.yes = into("yes", yes); } if (no.length) { row.no = into("no", no); } }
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
  function changed() { dirty = true; delete $("v-cancel").dataset.sure; delete $("v-delete").dataset.sure; $("v-error").textContent = ""; show(); if (!held) { outline(); } }
  const pick = (list, value, label, set) => { const s = make("select", { ariaLabel: label }, ...list.map(([v, t]) => make("option", { value: v, textContent: t }))); s.value = String(value ?? ""); s.onchange = () => { set(s.value); changed(); }; return s; };
  const idOf = (v) => (/^\d+$/.test(v) ? Number(v) : v || undefined);
  const nameOf = (who) => { if (who === 0) { return "The player"; } const f = folk.find(([id]) => id === who); return f ? f[1] : who ? "Character " + who : ""; };
  /* The one of the list, or none; for step s its name goes with it. */
  const setWho = (s, who) => { s.who = who; if (typeof who === "number" && who) { s.who_name = nameOf(who); } else { delete s.who_name; } delete s.face; };
  /* Those of the scene, the last one that was used first. */
  function used(player) {
    const list = [], go = (l) => l.forEach((s) => { [s.who, s.second, s.partner, s.kind === "turn" ? s.to : undefined].forEach((w) => { if (w !== undefined && (w !== 0 || player)) { const at = list.indexOf(w); if (at >= 0) { list.splice(at, 1); } list.unshift(w); } }); inner(s).forEach(go); });
    go(steps);
    if (["talk", "partner"].includes($("v-start").value) && $("v-who").value && !list.includes(idOf($("v-who").value))) { list.push(idOf($("v-who").value)); }
    return list;
  }
  /* A list of everybody, with those of the scene in a group of their own at the top. player: he can be chosen too. */
  function everybody(value, label, set, player) {
    const mine = used(player).filter((w) => w !== 0), rest = folk.filter(([id]) => !mine.includes(id)), option = ([v, t]) => make("option", { value: v, textContent: t }), group = (name, list) => list.length && make("optgroup", { label: name }, ...list.map(option));
    const s = make("select", { ariaLabel: label }, option(["", "Choose…"]), player ? option([0, "The player"]) : null, group("In this scene", mine.map((w) => [w, nameOf(w)])), group(mine.length ? "Everybody else" : "Everybody", rest));
    s.value = String(value ?? "");
    s.onchange = () => { set(idOf(s.value)); changed(); draw(); };
    return s;
  }
  const person = (s, label, player) => everybody(s.who, label, (who) => setWho(s, who), player);
  /* The same as buttons, for a dialogue: one click for who speaks next. */
  function quick(s) {
    const mine = used().slice(0, 6);
    return mine.length > 1 && make("div", { className: "v-quick", role: "group", ariaLabel: "Those of this scene" }, ...mine.map((w) => { const b = make("button", { type: "button", textContent: nameOf(w), onclick: () => { setWho(s, w); const last = sideOf(s, w); if (last) { s.side = last; } changed(); draw(); } }); b.setAttribute("aria-pressed", String(s.who === w)); return b; }));
  }
  /* The side where he spoke the last time. */
  function sideOf(not, who) { let side; const go = (l) => l.forEach((s) => { if (s !== not && s.kind === "say" && s.who === who) { side = s.side; } inner(s).forEach(go); }); go(steps); return side; }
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
  /* A sandwich by its name; before: other choices, which are no sandwich. */
  const sandwichOf = (s, before = []) => pick([...before, ...TFPersonEditor.SANDWICHES.map((name, i) => [i + 1, name]).filter(([, name]) => name)], s.sandwich ?? "", "Sandwich", (v) => { if (v) { s.sandwich = Number(v); delete s.id; delete s.number; } else { delete s.sandwich; } draw(); });
  const SONG = /\.(mp3|ogg|m4a|wav|flac)$/i, SONG_BYTES = 8 << 20;
  /* Asks for a sound file, and makes it the music of step s. */
  function song(s) {
    const e = make("input", { type: "file", accept: ".mp3,.ogg,.m4a,.wav,.flac" });
    e.onchange = async () => {
      const f = e.files[0], end = f && SONG.exec(f.name);
      if (!f) { return; }
      if (!end || f.size > SONG_BYTES) { $("v-error").textContent = end ? `${f.name} has ${(f.size / 1048576).toFixed(1)} MB, 8 at most. Save it as an MP3.` : "The music can be an MP3, OGG, M4A, WAV or FLAC file."; draw(); return; }
      const base = (TFWriter.slug(f.name.slice(0, -end[0].length)) || "music").slice(0, 36), bytes = new Uint8Array(await f.arrayBuffer());
      let name = base + end[0].toLowerCase();
      for (let n = 2; songs.has(name); n++) { name = base + "-" + n + end[0].toLowerCase(); }
      songs.set(name, bytes);
      delete s.to; delete s.track; s.file = name;
      changed(); draw();
    };
    e.oncancel = () => draw();
    e.click();
  }
  /* Asks for a picture, and makes it that of step s: cut to the screen of the game and kept at twice its size. */
  function choosePicture(s) {
    const e = make("input", { type: "file", accept: "image/png,image/jpeg,image/webp" });
    e.onchange = async () => {
      const f = e.files[0];
      if (!f) { return; }
      try {
        const image = await createImageBitmap(f), c = make("canvas", { width: 960, height: 544 }), k = Math.max(960 / image.width, 544 / image.height), w = 960 / k, h = 544 / k;
        Object.assign(c.getContext("2d"), { imageSmoothingQuality: "high" }).drawImage(image, (image.width - w) / 2, (image.height - h) / 2, w, h, 0, 0, 960, 544);
        const bytes = new Uint8Array(await (await new Promise((done) => c.toBlob(done, "image/jpeg", 0.92))).arrayBuffer()), base = (TFWriter.slug(f.name.replace(/\.[^.]*$/, "")) || "picture").slice(0, 36);
        let name = base + ".jpg";
        for (let n = 2; songs.has(name); n++) { name = base + "-" + n + ".jpg"; }
        songs.set(name, bytes);
        delete s.to; s.file = name;
        $("v-error").textContent = "";
        changed();
      } catch (x) { $("v-error").textContent = "This picture cannot be read. Save it as a PNG or JPG."; }
      draw();
    };
    e.click();
  }
  const pictures = new Map();                              // name of the file -> a promise of it, drawn; of this event
  function pictureOf(name) {
    const bytes = songs.get(name);
    if (!pictures.has(name)) { pictures.set(name, bytes ? createImageBitmap(new Blob([bytes])).catch(() => null) : Promise.resolve(null)); }
    return pictures.get(name);
  }
  /* what: the name of a file of this event, the number of a track of the game, or null for silence. */
  const plays = () => (heard ? heard.tfName : TFTune.number() || null);
  function listen(what) {
    if (heard) { heard.pause(); URL.revokeObjectURL(heard.src); heard = null; }
    TFTune.stop();
    if (typeof what === "number") { if ($("event").hidden) { return; } TFTune.play(what).catch((e) => { $("v-error").textContent = e.message; if (!$("event").hidden) { draw(); } }); return; }
    const name = what;
    if (!name || !songs.has(name) || $("event").hidden) { return; }
    heard = new Audio(URL.createObjectURL(new Blob([songs.get(name)])));
    Object.assign(heard, { loop: true, volume: 0.6, tfName: name });
    heard.play().catch(() => {});
  }
  const PLAYS = { 1: "red dormitory and its rooms", 2: "main gate, classroom, shop", 3: "laboratory", 4: "forest, volcano", 5: "abandoned dormitory", 6: "blue dormitory", 7: "yellow dormitory, harbour, beach", 8: "special arena" };
  const TRACKS = Array.from({ length: 23 }, (_, i) => [i + 1, `Track ${i + 1} of the game` + (PLAYS[i + 1] ? ": " + PLAYS[i + 1] : "")]);
  const ownOf = (who) => host.people.find((p) => p.id === who || p.like === who);
  /* The expressions he has: [{ face, frame }] of the game, or [{ face, name }] of a figure of the author. */
  const facesOf = (who) => { const own = ownOf(who); return own && own.figure ? [{ face: 1 }, ...TFLooks.FACES.filter(([n]) => own.looks && own.looks.faces[n]).map(([face, , name]) => ({ face, name }))] : poses[who] || []; };

  const SENTENCE = { say: () => ({ kind: "say", say: "", side: "right" }), tell: () => ({ kind: "tell", say: "" }), ask: () => ({ kind: "ask", answers: ["Yes", "No"], inside: [[], []] }), if: () => ({ kind: "if", conditions: [], yes: [], no: [] }), duel: () => ({ kind: "duel", won: [], lost: [], draw: null }), card: () => ({ kind: "card", count: 1 }), take: () => ({ kind: "take", count: 1 }), join: () => ({ kind: "join" }), money: () => ({ kind: "money", amount: 500 }), style: () => ({ kind: "style", style: "", wear: true }), friendship: () => ({ kind: "friendship", points: 500 }), music: () => ({ kind: "music", track: 4 }), picture: () => ({ kind: "picture", to: "none" }), room: () => ({ kind: "room", to: "map" }), leave: () => ({ kind: "leave" }),
    place: () => ({ kind: "place", ...somewhere(), dir: 1 }), walk: () => ({ kind: "walk", ...somewhere() }), turn: () => ({ kind: "turn", dir: 1 }), gone: () => ({ kind: "gone" }), wait: () => ({ kind: "wait", seconds: 1 }), fade: () => ({ kind: "fade", to: "dark", seconds: 1 }), shake: () => ({ kind: "shake", seconds: 1, strength: 2 }) };
  const somewhere = () => { const r = map.opened(); return r ? TFRoom.middle(r) : { x: 10, z: 10 }; };
  /* Who spoke last before the end of this list: the next step begins with him. */
  function speaker(list) { let last; const go = (l) => l.forEach((s) => { if (s.who) { last = s; } inner(s).forEach((x) => { if (x === list) { stop = last; } go(x); }); }); let stop; go(steps); return (list.length ? list.filter((s) => s.who).pop() : null) || stop || last; }
  /* at: the place in the list where the new step goes, without it the end. */
  function adder(list, dead, at = list.length) {
    if (dead) { return make("p", { className: "help", textContent: dead }); }
    const s = make("select", { className: "v-add", ariaLabel: "Add a step" }, make("option", { value: "", textContent: "+ Add a step" }), ...[...new Set(KINDS.map(([, , g]) => g))].map((g) => make("optgroup", { label: g }, ...KINDS.filter((k) => k[2] === g).map(([v, t]) => make("option", { value: v, textContent: t })))));
    s.onchange = () => {
      const made = SENTENCE[s.value](), last = at < list.length ? list.slice(0, at).filter((x) => x.who).pop() || speaker(list) : speaker(list);
      if (["say", "duel", "friendship", "walk", "turn", "gone"].includes(made.kind) && last) { made.who = last.who; if (last.who_name) { made.who_name = last.who_name; } }
      if (made.kind === "say" && last && last.side) { made.side = last.side; }
      list.splice(at, 0, made);
      now = made;
      changed(); draw(made);
    };
    return s;
  }
  /* Between two steps: a plus that becomes the list of steps. */
  function plus(list, at) {
    const b = make("button", { type: "button", className: "v-plus", textContent: "+", ariaLabel: "Add a step here", title: "Add a step here", onclick: () => {
      const here = b.parentNode;
      here.replaceChildren(adder(list, false, at));
      setTimeout(() => { const e = here.querySelector("input.find-in") || here.querySelector("select"); if (e) { e.focus(); e.click(); } here.onfocusout = () => setTimeout(() => { if (!here.contains(document.activeElement)) { here.onfocusout = null; here.replaceChildren(b); } }); });      // select_search.js has made it a list to search in
    } });
    return b;
  }
  /* The face of who speaks, with the expression of this step: a square around the head of his figure. */
  const thumbs = new Map();       // of those with a figure; the others have a letter
  function thumb(s) {
    const c = make("canvas", { width: 144, height: 144 }), key = s.who + "|" + (s.face || 1), paint = (from) => { c.getContext("2d").drawImage(from, 0, 0); };
    if (thumbs.get(key)) { paint(thumbs.get(key)); return c; }
    lookOf(s.who, s.face).then((look) => {
      if (!look) { const g = c.getContext("2d"); g.fillStyle = "#8fa6cc"; g.font = "600 56px sans-serif"; g.textAlign = "center"; g.textBaseline = "middle"; g.fillText(nameOf(s.who).slice(0, 1), 72, 76); return; }
      const made = TFView.face(look.bust || look.figure, 144);
      thumbs.set(key, made);
      paint(made);
    }).catch(() => {});
    return c;
  }
  const TF = TFEventConditions({ make, pick, field, person, card: cardOf, events: () => host.events.map((x) => [x.id, x.name]), styles: () => TFStyles.all().map((s) => [s.id, s.name]), nameOf, cardName: (c) => (c.id !== undefined ? (host.cards.find((x) => x.id === c.id) || { name: c.id }).name : GAME.get(c.number)), changed, draw: () => { draw(); needs(); } });
  function body(s) {
    const check = (words, key) => make("label", { className: "check" }, make("input", { type: "checkbox", checked: s[key] === true, onchange: (e) => { if (e.target.checked) { s[key] = true; } else { delete s[key]; } changed(); } }), words);
    const seconds = (x) => make("label", {}, "Seconds", field({ type: "number", value: x.seconds || 1, min: 0.1, max: 20, step: 0.1 }, (v) => { x.seconds = Math.round(Number(v) * 10) / 10; }));
    const look = (x) => pick(LOOKS, (x.dir ?? 1) | 1, "Where he looks", (v) => { x.dir = Number(v); });
    const cellOf = (x) => make("div", { className: "v-line" }, ...["x", "z"].map((k) => make("label", {}, k === "x" ? "Cell, x" : "z", field({ type: "number", value: x[k], min: 0, max: 255 }, (v) => { x[k] = Math.round(Number(v)); }))), make("p", { className: "help", textContent: "Drag him on the map." }));
    const count = (n, label, set, props) => make("label", {}, label, field({ type: "number", value: n, ...props }, (v) => set(Number(v) || 0)));
    switch (s.kind) {
      case "say": {
        const faces = facesOf(s.who);
        return [quick(s), make("div", { className: "v-line" }, person(s, "Who speaks"), pick([["right", "On the right"], ["left", "On the left"]], s.side || "right", "Side", (v) => { s.side = v; }),
          faces.length > 1 && pick(faces.map((f, i) => [f.face, f.name || (i ? "Expression " + (i + 1) : "Normal face")]), s.face || 1, "Expression", (v) => { s.face = Number(v); if (s.face === 1) { delete s.face; } draw(); })),
        make("div", { className: "v-say" }, make("button", { type: "button", className: "v-face", title: faces.length > 1 ? "The next expression" : nameOf(s.who), ariaLabel: faces.length > 1 ? "The next expression" : nameOf(s.who) || "Nobody yet", disabled: faces.length < 2, onclick: () => { const i = faces.findIndex((f) => f.face === (s.face || 1)), f = faces[(i + 1) % faces.length]; if (f.face === 1) { delete s.face; } else { s.face = f.face; } changed(); draw(); } }, thumb(s)),
          field({ rows: 3, value: s.say, maxLength: 200, placeholder: "What is said. {player} is the name of the player.", ariaLabel: "What is said" }, (v) => { s.say = v; }))];
      }
      case "tell": return [field({ rows: 2, value: s.say, maxLength: 200, placeholder: "A text without a speaker", ariaLabel: "Text of the narrator" }, (v) => { s.say = v; })];
      case "ask": return [...s.answers.map((a, i) => make("div", { className: "v-in" }, make("div", { className: "v-line" }, field({ type: "text", value: a, maxLength: 40, ariaLabel: `Answer ${i + 1}` }, (v) => { s.answers[i] = v; }),
        s.answers.length > 2 && make("button", { type: "button", className: "ghost", textContent: "Remove", ariaLabel: `Remove answer ${i + 1}`, onclick: () => { s.answers.splice(i, 1); s.inside.splice(i, 1); changed(); draw(); } })), listOf(s.inside[i]))),
      s.answers.length < 5 && make("button", { type: "button", className: "ghost", textContent: "Another answer", onclick: () => { s.answers.push(""); s.inside.push([]); changed(); draw(); } }),
      make("p", { className: "help", textContent: "The question stands in the step before. After an answer the scene goes on below." })];
      case "if": return [TF.form(s, true), ...[["When it is so", "yes"], ["Otherwise", "no"]].map(([title, key]) => make("div", { className: "v-in" }, make("b", { textContent: title }), listOf(s[key]))), make("p", { className: "help", textContent: "Afterwards the scene goes on below." })];
      case "duel": {
        const other = (key) => everybody(s[key], key === "second" ? "And" : "Together with", (who) => { if (who === undefined) { delete s[key]; } else { s[key] = who; } s.tag = true; delete s[key + "_deck"]; });
        const deckOf = (who, key, label) => { const decks = host.decks.filter((d) => d.character === who), real = typeof who === "number" ? ofGame[who] || [] : [], all = [...decks.map((d) => d.id), ...real.map((d) => d.number)];
          return pick([["", "The deck of that day"], ...decks.map((d) => [d.id, d.name]), ...real.map((d) => [d.number, d.name + ", of the game"]), ...(s[key] !== undefined && !all.includes(s[key]) ? [[s[key], "Deck " + s[key]]] : [])], s[key], label, (v) => { s[key] = idOf(v); if (s[key] === undefined) { delete s[key]; } }); };
        const tick = (words, on, set) => make("label", { className: "check" }, make("input", { type: "checkbox", checked: on, onchange: (e) => { set(e.target.checked); changed(); draw(); } }), words), tag = s.second !== undefined || s.tag === true, mate = tag && other("partner");
        if (mate) { mate.querySelector("option").textContent = "The partner he has in the story"; }
        const inside = (title, key) => make("div", { className: "v-in" }, make("b", { textContent: title }), listOf(s[key]));
        return [make("div", { className: "v-line v-duel" }, tick("Tag Duel, two against two", tag, (on) => { if (on) { s.tag = true; } else { ["tag", "second", "second_deck", "partner", "partner_deck"].forEach((k) => delete s[k]); } }), tick("It has to be won: after a lost one it begins again", s.again === true, (on) => { if (on) { s.again = true; s.draw = null; } else { delete s.again; } })),
          make("div", { className: "v-line" }, make("label", {}, "Against", person(s, "Against")), make("label", {}, "His deck", deckOf(s.who, "deck", "Deck"))),
          tag && make("div", { className: "v-line" }, make("label", {}, "And", other("second")), make("label", {}, "His deck", deckOf(s.second, "second_deck", "Deck of the second opponent"))),
          tag && make("div", { className: "v-line" }, make("label", {}, "The player fights together with", mate), s.partner !== undefined && make("label", {}, "His deck", deckOf(s.partner, "partner_deck", "Deck of the partner"))),
          tag && s.partner === undefined && make("p", { className: "help", textContent: "When he has no partner at that time, as in part 1 of the story, he duels alone against the first one. Choose somebody to be sure." }),
          inside("If the player wins", "won"), inside(s.again ? "If he loses: this, then the same duel again" : "If he loses", "lost"),
          !s.again && make("label", { className: "check" }, make("input", { type: "checkbox", checked: s.draw !== null, onchange: (e) => { s.draw = e.target.checked ? [] : null; changed(); draw(); } }), "Something else when nobody wins"), s.draw !== null && inside("When nobody wins", "draw")];
      }
      case "place": return [make("div", { className: "v-line" }, person(s, "Who", true), look(s)), cellOf(s)];
      case "walk": return [make("div", { className: "v-line" }, person(s, "Who", true)), cellOf(s), make("div", { className: "v-line" }, check("He runs", "run"), check("The scene goes on meanwhile", "meanwhile"))];
      case "turn": return [make("div", { className: "v-line" }, person(s, "Who", true), pick([["to", "Towards somebody"], ...LOOKS], s.to !== undefined || s.dir === undefined ? "to" : s.dir, "Where he looks", (v) => { if (v === "to") { delete s.dir; s.to = used(true).find((w) => w !== s.who) ?? 0; } else { delete s.to; s.dir = Number(v); } draw(); }),
        s.to !== undefined && everybody(s.to, "Towards whom", (who) => { s.to = who ?? 0; }, true))];
      case "gone": return [make("div", { className: "v-line" }, person(s, "Who"))];
      case "wait": return [make("div", { className: "v-line" }, pick([["", "Some seconds"], ["all", "Until everybody has arrived"]], s.seconds ? "" : "all", "For what", (v) => { if (v) { delete s.seconds; } else { s.seconds = 1; } draw(); }), s.seconds && seconds(s))];
      case "fade": return [make("div", { className: "v-line" }, pick([["dark", "It gets dark"], ["light", "It gets light again"]], s.to, "What", (v) => { s.to = v; }), seconds(s))];
      case "shake": return [make("div", { className: "v-line" }, pick([[1, "A little"], [2, "Some"], [3, "A lot"], [4, "Very much"]], s.strength || 2, "How much", (v) => { s.strength = Number(v); }), seconds(s))];
      case "music": return [pick([["room", "The music of the room again"], ["silence", "No music"], ["new", "A file of yours…"], ...[...songs.keys()].filter((n) => SONG.test(n)).map((n) => [n, n]), ...TRACKS], s.to || s.file || s.track, "Which music", (v) => { if (v === "new") { setTimeout(() => song(s)); return; } delete s.to; delete s.track; delete s.file; if (/^\d+$/.test(v)) { s.track = Number(v); } else if (songs.has(v)) { s.file = v; } else { s.to = v; } if (plays()) { listen(s.file || s.track || null); } draw(); }),
        (s.file || s.track) && make("div", { className: "v-line" }, make("button", { type: "button", className: "v-listen", textContent: plays() === (s.file || s.track) ? "◼ Stop" : "▶ Listen", onclick: () => { $("v-error").textContent = ""; listen(plays() === (s.file || s.track) ? null : s.file || s.track); draw(); } })), make("p", { className: "help", textContent: "It plays until the next step like this, also after a duel. At the end of the scene the room has its own again." })];
      case "picture": {
        const shown_ = s.file && make("canvas", { className: "v-picture", width: 240, height: 136 });
        if (shown_) { pictureOf(s.file).then((p) => { if (p) { shown_.getContext("2d").drawImage(p, 0, 0, 240, 136); } }); }
        return [pick([["none", "Away with the picture"], ["new", "A picture of yours…"], ...[...songs.keys()].filter((n) => /\.(png|jpg)$/.test(n)).map((n) => [n, n])], s.to || s.file, "Which picture", (v) => { if (v === "new") { setTimeout(() => choosePicture(s)); return; } delete s.to; delete s.file; if (v === "none") { s.to = v; } else { s.file = v; } draw(); }),
          s.to && make("button", { type: "button", textContent: "Choose a picture…", onclick: () => choosePicture(s) }), shown_, make("p", { className: "help", textContent: "480 × 272 pixels, 960 × 544 is best: it fills the screen, and what is too wide or too high is cut off. Those who speak stand in front of it. It stays until the next step like this, a duel, another room or the end." })];
      }
      case "room": return [pick([["map", "The scene ends, and the player is on the map of the island"], ...TFRoom.ROOMS.map(([n, t]) => [n, t]), ...(s.room && !TFRoom.ROOMS.some(([n]) => n === s.room) ? [[s.room, s.room_name || "Room " + s.room]] : [])], s.to || s.room, "Where to", (v) => { delete s.to; delete s.room; delete s.room_name; if (v === "map") { s.to = v; } else { s.room = Number(v); s.room_name = (TFRoom.ROOMS.find(([n]) => n === s.room) || ["", "Room " + v])[1].slice(0, 64); } draw(); }),
        make("p", { className: "help", textContent: s.to ? "Nothing can come after it." : "The scene goes on there. The steps right after it that put people on the map happen before the room is seen; put the player too, or he stands at its entrance." })];
      case "card": return [make("div", { className: "v-line" }, cardOf(s), pick([[1, "1 copy"], [2, "2 copies"], [3, "3 copies"]], s.count || 1, "Copies", (v) => { s.count = Number(v); }))];
      case "style": return [pick([["", "Choose…"], ...TFStyles.all().map((x) => [x.id, x.name])], s.style, "Something to wear", (v) => { s.style = v; }), make("label", { className: "check" }, make("input", { type: "checkbox", checked: Boolean(s.wear), onchange: (e) => { if (e.target.checked) { s.wear = true; } else { delete s.wear; } changed(); } }), "He puts it on at once"),
        make("p", { className: "help", textContent: "It is his from then on, whatever it needs or costs elsewhere." })];
      case "take": return [make("div", { className: "v-line" }, sandwichOf(s, [["", "A card:"]]), s.sandwich === undefined && cardOf(s), count(s.count || 1, "How many", (v) => { s.count = Math.max(1, Math.min(99, Math.round(v))); }, { min: 1, max: 99 })), make("p", { className: "help", textContent: "He loses what he has of it. Before this, ask with Only if… whether he has it." })];
      case "join": return [make("div", { className: "v-line" }, person(s, "Who")), make("p", { className: "help", textContent: "From now on he goes around with the player, until the day is over. Nothing happens when the player has a partner already." })];
      case "money": return [make("div", { className: "v-line" }, count(s.amount, "DP", (v) => { s.amount = Math.round(v); }, { min: -60000, max: 60000, step: 100 })), make("p", { className: "help", textContent: "Less than 0 takes them away." })];
      case "friendship": return [make("div", { className: "v-line" }, person(s, "Of whom"), count(s.points, "Points", (v) => { s.points = Math.round(v); }, { min: -8000, max: 8000, step: 50 })), make("p", { className: "help", textContent: "1000 points are a level. Less than 0 takes them away." })];
    }
    return [];
  }
  function listOf(list) {
    const ul = make("ul", { className: "v-steps" });
    list.forEach((s, i) => {
      const move = (d) => { list.splice(i, 1); list.splice(i + d, 0, s); changed(); draw(); }, tool = (textContent, label, off, onclick) => make("button", { type: "button", className: "ghost", textContent, ariaLabel: label, title: label, disabled: off, onclick });
      const grip = make("span", { className: "v-grip", textContent: "⠿", title: "Drag to another place", draggable: true, ondragstart: (e) => { held = { list, s }; e.dataTransfer.effectAllowed = "move"; e.dataTransfer.setData("text/plain", s.kind); e.stopPropagation(); }, ondragend: () => { held = null; document.querySelectorAll(".v-step.over").forEach((x) => x.classList.remove("over")); } });
      const copy = () => { const c = JSON.parse(JSON.stringify(s)); list.splice(i + 1, 0, c); now = c; changed(); draw(); };
      const li = make("li", { className: "v-step" + (s === now ? " now" : "") }, make("div", { className: "v-head" }, grip, make("b", { textContent: KINDS.find(([k]) => k === s.kind)[1], title: "Show this moment on the map", onclick: () => select(s) }), tool("↑", "Move up", i === 0, () => move(-1)), tool("↓", "Move down", i === list.length - 1, () => move(1)),
        tool("Play from here", "Play from here", false, () => play(list, i)), s.kind !== "duel" && tool("Copy", "The same step once more", false, copy), tool("Remove", "Remove this step", false, () => { list.splice(i, 1); changed(); draw(); })), ...body(s));
      li.tfStep = s;
      if (i > 0) { ul.append(make("li", { className: "v-between" }, plus(list, i))); } else { ul.append(make("li", { className: "v-between first" }, plus(list, 0))); }
      li.onfocusin = (e) => { if (e.target.closest(".v-step") === li && now !== s) { select(s); } };
      li.ondragover = (e) => { if (!held || within(held.s, s)) { return; } e.preventDefault(); e.stopPropagation(); document.querySelectorAll(".v-step.over").forEach((x) => x.classList.remove("over")); li.classList.add("over"); };
      li.ondrop = (e) => { if (!held || within(held.s, s)) { return; } e.preventDefault(); e.stopPropagation(); const h = held; held = null; h.list.splice(h.list.indexOf(h.s), 1); list.splice(list.indexOf(s), 0, h.s); now = h.s; changed(); draw(); };
      ul.append(li);
    });
    return make("div", {}, ul, adder(list, list.some((s) => s.kind === "duel") ? "The duel begins here. What comes next is in its boxes." : list.some((s) => s.kind === "room" && s.to) ? "The scene ends here, on the map of the island." : ""));
  }
  // ---- the scene in short, at the left: a row for each step, to go to it or to drag it somewhere else
  const short = (s) => {
    const words = (t) => (t || "").replace(/\s+/g, " ").trim() || "…", who = () => nameOf(s.who) || "Somebody", name = KINDS.find(([k]) => k === s.kind)[1];
    switch (s.kind) {
      case "say": return [who(), words(s.say)];
      case "tell": return ["Narrator", words(s.say)];
      case "ask": return ["Question", s.answers.map(words).join(" / ")];
      case "if": return ["Only if", s.conditions.map(TF.words).join(s.any ? " or " : " and ") || "…"];
      case "duel": return [s.second !== undefined || s.tag ? "Tag Duel" : "Duel", who() + (s.second !== undefined ? " and " + nameOf(s.second) : "") + (s.again ? ", until he wins" : "")];
      case "place": case "walk": case "turn": case "gone": return [who(), { place: "stands on the map", walk: s.run ? "runs" : "walks", turn: "turns", gone: "goes away" }[s.kind]];
      case "card": return ["Card", s.id !== undefined ? (host.cards.find((c) => c.id === s.id) || { name: s.id }).name : GAME.get(s.number) || "…"];
      case "take": return ["Take away", `${s.count || 1} × ${s.sandwich ? TFPersonEditor.SANDWICHES[s.sandwich - 1] : s.id !== undefined ? (host.cards.find((c) => c.id === s.id) || { name: s.id }).name : GAME.get(s.number) || "…"}`];
      case "join": return ["Partner", who()];
      case "money": return ["DP", String(s.amount)];
      case "style": return ["To wear", (TFStyles.all().find((x) => x.id === s.style) || { name: "…" }).name];
      case "picture": return ["Picture", s.file || "away"];
      case "room": return s.to ? ["The end", "the map of the island"] : ["Room", s.room_name || String(s.room)];
      case "music": return ["Music", s.file ? s.file : s.track ? "track " + s.track : s.to === "silence" ? "none" : "of the room"];
      case "friendship": return ["Friendship", who()];
      default: return [name, s.seconds ? s.seconds + " s" : ""];
    }
  };
  /* The music of the game by its number in the scripts (st_remap_8124b0), with the rooms where it plays by day (st_remap_81259c). */
  const sign = { say: "“", tell: "¶", ask: "?", if: "⑂", duel: "⚔", card: "▮", money: "$", style: "♟", music: "♫", friendship: "♥", leave: "↩" };
  const clearOver = () => document.querySelectorAll("#v-short .over, #v-short .after, .v-step.over").forEach((x) => x.classList.remove("over", "after"));
  /* Takes what is held out of its list and puts it before the step `before` of `list`, or at its end. */
  function drop(list, before) {
    const h = held;
    held = null;
    clearOver();
    if (!h || h.s === before) { return; }
    h.list.splice(h.list.indexOf(h.s), 1);
    list.splice(before ? list.indexOf(before) : list.length, 0, h.s);
    now = h.s;
    changed(); draw();
  }
  const canDrop = (step) => held && !(step && within(held.s, step));
  function outline() {
    const branches = (s) => (s.kind === "ask" ? s.inside.map((l, i) => [`“${s.answers[i] || "…"}”`, l]) : s.kind === "if" ? [["When it is so", s.yes], ["Otherwise", s.no]] : s.kind === "duel" ? [["He wins", s.won], [s.again ? "He loses, and again" : "He loses", s.lost], ...(s.draw ? [["Nobody wins", s.draw]] : [])] : []);
    const rows = (list, owner) => {
      const ul = make("ul", {}, ...list.map((s, i) => {
        const [a, b] = short(s), late = (e) => { const r = row.getBoundingClientRect(); return e.clientY > r.top + r.height / 2 && s.kind !== "duel"; };
        const row = make("button", { type: "button", className: "v-row" + (s === now ? " now" : ""), draggable: true, title: a + (b ? ": " + b : ""), onclick: () => { select(s); const li = [...document.querySelectorAll("#v-scene .v-step")].find((x) => x.tfStep === s); if (li) { li.scrollIntoView({ block: "center", behavior: matchMedia("(prefers-reduced-motion: reduce)").matches ? "auto" : "smooth" }); } },
          ondragstart: (e) => { held = { list, s }; e.dataTransfer.effectAllowed = "move"; e.dataTransfer.setData("text/plain", s.kind); e.stopPropagation(); }, ondragend: () => { held = null; clearOver(); },
          ondragover: (e) => { if (!canDrop(s)) { return; } e.preventDefault(); e.stopPropagation(); clearOver(); row.classList.add(late(e) ? "after" : "over"); },
          ondrop: (e) => { if (!canDrop(s)) { return; } e.preventDefault(); e.stopPropagation(); const next = late(e) ? list.slice(i + 1).find((x) => x !== held.s) : s; drop(list, next); } },
        make("i", { textContent: sign[s.kind] || "◦", ariaHidden: "true" }), make("b", { textContent: a }), b ? make("span", { textContent: b }) : null);
        row.tfStep = s;
        return make("li", {}, row, ...branches(s).map(([title, l]) => {
          const head = make("p", { className: "v-branch", textContent: title, ondragover: (e) => { if (!canDrop(s)) { return; } e.preventDefault(); e.stopPropagation(); clearOver(); head.classList.add("after"); }, ondrop: (e) => { if (!canDrop(s)) { return; } e.preventDefault(); e.stopPropagation(); drop(l, l.find((x) => x !== held.s)); } });
          return make("div", { className: "v-sub" }, head, rows(l, s));
        }));
      }));
      if (!list.length) { const empty = make("li", { className: "v-empty", textContent: owner ? "Nothing: drop a step here" : "No steps yet", ondragover: (e) => { if (!canDrop(owner)) { return; } e.preventDefault(); e.stopPropagation(); clearOver(); empty.classList.add("over"); }, ondrop: (e) => { if (!canDrop(owner)) { return; } e.preventDefault(); e.stopPropagation(); drop(list); } }); ul.append(empty); }
      return ul;
    };
    const box = $("v-short"), at = box.scrollTop;
    box.replaceChildren(rows(steps, null));
    box.scrollTop = at;
  }
  /* Whether x is s or lies inside it. */
  const within = (s, x) => s === x || inner(s).some((l) => l.some((k) => within(k, x)));
  function select(s) {
    now = s;
    document.querySelectorAll("#v-scene .v-step").forEach((li) => li.classList.toggle("now", li.tfStep === now));
    document.querySelectorAll("#v-short .v-row").forEach((row) => row.classList.toggle("now", row.tfStep === now));
    onMap();
  }

  // ---- the map: the people as they stand after the chosen step
  /* Goes through the scene up to the chosen step. -> { at, way: what the last step moves } */
  function situation(until = now) {
    let way = null;
    const copy = (from) => Object.assign(new Map(from), { tfRoom: from.tfRoom }), become = (at, other) => { at.clear(); other.forEach((v, w) => at.set(w, v)); at.tfRoom = other.tfRoom; };
    function go(list, at) {                                // true: the step was found in it
      for (const s of list) {
        const here = at.get(s.who);
        way = null;
        if (s.kind === "place" && s.who !== undefined) { at.set(s.who, { x: s.x, z: s.z, dir: (s.dir ?? 1) | 1, by: s }); }
        if (s.kind === "walk" && s.who !== undefined) { const from = here || { x: s.x, z: s.z }, dx = s.x - from.x, dz = s.z - from.z; at.set(s.who, { x: s.x, z: s.z, dir: !dx && !dz ? from.dir ?? 1 : Math.abs(dx) > Math.abs(dz) ? (dx > 0 ? 7 : 3) : dz < 0 ? 5 : 1, by: s }); if (here) { way = { who: s.who, from: here, to: { x: s.x, z: s.z } }; } }
        if (s.kind === "turn" && here) { const t = s.to !== undefined && at.get(s.to); if (s.dir !== undefined) { at.set(s.who, { ...here, dir: s.dir | 1 }); } else if (t) { const dx = t.x - here.x, dz = t.z - here.z; at.set(s.who, { ...here, dir: Math.abs(dx) > Math.abs(dz) ? (dx > 0 ? 7 : 3) : dz < 0 ? 5 : 1 }); } }
        if (s.kind === "gone") { at.delete(s.who); }
        if (s.kind === "room" && s.room) { at.clear(); at.tfRoom = s.room; }
        if (s === until) { return true; }
        for (const [k, l] of inner(s).entries()) {
          const inside = copy(at);
          if (go(l, inside)) { become(at, inside); return true; }
          if ((s.inside || s.yes) && k === 0) { at.tfNext = inside; }
        }
        if (at.tfNext) { const next = at.tfNext; at.tfNext = null; become(at, next); }
      }
      return false;
    }
    const at = Object.assign(new Map(), { tfRoom: Number($("v-room").value) }), found = go(steps, at);
    return { at, way: found ? way : null, room: at.tfRoom };
  }
  /* The step an event opens at: the last of those that put the people into their places at the beginning. Without them the last one that still has somebody on the map, when they are all gone at the end. */
  function firstSight() {
    let n = 0;
    while (n < steps.length && steps[n].kind === "place") { n++; }
    if (n) { return steps[n - 1]; }
    if (situation().at.size) { return null; }
    let last = null;
    const go = (l) => l.forEach((s) => { if (situation(s).at.size) { last = s; } inner(s).forEach(go); });
    go(steps);
    return last;
  }
  /* The list that has the chosen step, and its place; without one the end of the scene. */
  function placeOf(s) { const go = (l) => { const i = l.indexOf(s); if (i >= 0) { return [l, i]; } for (const x of l) { for (const k of inner(x)) { const r = go(k); if (r) { return r; } } } return null; }; return s ? go(steps) : null; }
  /* A new step after the chosen one; those that set the scene up come before everything else when none is chosen. */
  function insert(s) {
    const at = placeOf(now);
    if (typeof s.who === "number" && s.who) { s.who_name = nameOf(s.who); }
    if (at && now.kind !== "duel" && !(now.kind === "room" && now.to)) { at[0].splice(at[1] + 1, 0, s); } else if (at) { at[0].splice(at[1], 0, s); } else { let i = 0; while (i < steps.length && steps[i].kind === "place") { i++; } steps.splice(s.kind === "place" ? i : steps.length, 0, s); }
    now = s;
    changed(); draw();
  }
  const stageHooks = {
    people: () => { const mine = used(); return [[0, "The player"], ...mine.map((w) => [w, nameOf(w)]), ...folk.filter(([id]) => !mine.includes(id))]; }, used: () => used().length + 1, name: (who) => (who === 0 ? "Player" : nameOf(who)), look: (who) => lookOf(who), model: (who) => { const own = host.people.find((p) => p.id === who); return own ? own.model : who; }, sheet: (who) => { const own = ownOf(who); return (own && own.looks && own.looks.sheet) || null; }, drawn: () => { if (stage.at.size) { shown(); } }, state: () => situation(),
    stand(who, cell) {                                      // the step that is chosen, or the one that put him there when nothing has moved him since
      const at = situation().at.get(who), same = at && at.by;
      if (same) { Object.assign(same, cell); changed(); draw(); return; }
      insert({ kind: "place", who, x: cell.x, z: cell.z, dir: at ? at.dir : 1 });
    },
    walk(who, cell) { insert({ kind: "walk", who, x: cell.x, z: cell.z }); },
    turn(who) {
      if (now && now.who === who && (now.kind === "place" || (now.kind === "turn" && now.dir !== undefined))) { now.dir = (((now.dir ?? 1) | 1) + 2) % 8; changed(); draw(); return; }
      const at = situation().at.get(who);
      insert({ kind: "turn", who, dir: (((at ? at.dir : 1) | 1) + 2) % 8 });
    },
    leave(who) { insert({ kind: "gone", who }); }, speak(who) { const s = { kind: "say", who, say: "", side: sideOf(null, who) || "right" }; insert(s); const li = [...document.querySelectorAll("#v-scene .v-step")].find((x) => x.tfStep === s), t = li && li.querySelector("textarea"); if (t) { t.focus(); } },
    area: () => area, setArea(a) { area = a; $("v-start").value = "area"; $("v-start").dispatchEvent(new Event("change", { bubbles: true })); changed(); onMap(); },
  };
  /* The map shows this room: true after it has been another one. */
  let coming = null;
  async function inRoom(n) {
    if (map.number() === n) { await coming; return false; }
    coming = map.room(n);
    await coming;
    return true;
  }
  function onMap() {
    const s = now && placeOf(now) ? now : (now = null), all = [...document.querySelectorAll("#v-scene .v-step")], n = all.findIndex((x) => x.tfStep === s);
    $("v-map-at").textContent = s ? `After step ${n + 1}: ${KINDS.find(([k]) => k === s.kind)[1].toLowerCase()}` : steps.length ? "At the end of the scene" : "At the beginning";
    $("v-map-all").hidden = !area;
    inRoom(situation().room).then((other) => { if (other) { onMap(); } });
    map.draw(); map.people();
  }
  function draw(fresh) {
    const at = scrollY;
    $("v-scene").replaceChildren(listOf(steps));
    outline();
    onMap();
    if (fresh) { const li = [...document.querySelectorAll("#v-scene .v-step")].find((x) => x.tfStep === fresh), first = li && li.querySelector("textarea, input, .v-line select"); if (first) { first.focus(); return; } }
    scrollTo(0, at);
  }

  // ---- the scene, played
  const SAID = ["card", "money", "style", "friendship"];
  const stage = { queue: [], cast: [], page: 0, step: null, at: new Map(), dark: 0, run: 0, pictures: new Map(), ask: 0 };
  /* What a character looks like with this expression: { image } or { bust }, null for one without a big figure. */
  async function lookOf(who, face) {
    const key = who + "|" + (face || 1);
    if (!stage.pictures.has(key)) {
      stage.pictures.set(key, (async () => {
        const own = ownOf(who), art = own && own.figure && ((own.looks && own.looks.faces[face]) || own.figure);
        if (art) { return { figure: await TFLooks.open(art) }; }
        const file = (await TFDisc.busts()).find(([n]) => n === who), files = file && await TFDisc.bust(file[1]), pose = facesOf(who).find((f) => f.face === (face || 1));
        return files ? { bust: TFView.bust(files, pose ? pose.frame : 0) } : null;
      })().catch(() => null));
    }
    return stage.pictures.get(key);
  }
  /* The place behind the scene, from the author's disc. */
  let ofRoom = { room: 0, picture: null };
  const floor = make("canvas", { width: 960, height: 544 });
  async function ground() {
    if (stage.picture) { const p = await pictureOf(stage.picture); if (p) { return p; } }
    if (stage.at.size && map.opened()) { map.picture(floor, stage.at, stage.step && stage.step.who); return floor; }
    const n = stage.room ?? Number($("v-room").value);
    if (ofRoom.room !== n) {
      const mine = ofRoom = { room: n, picture: null }, room = n ? await TFRoom.open(n).catch(() => null) : null;
      if (room) { mine.picture = make("canvas", { width: 960, height: 544 }); room.draw(mine.picture, { ...TFRoom.middle(room), zoom: 1 }); }
    }
    return ofRoom.picture;
  }
  /* mute: shown without having been asked for, when the form opens or the room changes. */
  async function play(list, i = 0, mute = false) {
    const before = i ? situation(list[i - 1]) : { at: new Map(), room: Number($("v-room").value) }, run = stage.run + 1;
    Object.assign(stage, { mute, queue: list.slice(i), cast: [], page: 0, step: null, dark: 0, at: before.at, room: before.room, picture: null, run });
    listen(null);
    if (!mute) { $("v-stage").scrollIntoView({ block: "nearest" }); }
    await inRoom(stage.room);
    if (run === stage.run) { next(); }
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
    if (s && (ON_MAP.includes(s.kind) || ["wait", "fade", "shake", "music", "picture", "room"].includes(s.kind))) { act(s); return; }
    if (s && s.kind === "say") { enter(s); }
    if (!s) { onMap(); }                                     // the map shows the chosen step again
    shown();
  }
  /* What happens on the map: shown as it goes on, then the next step follows by itself. */
  async function act(s) {
    const run = stage.run, room = map.opened(), pause = (ms) => new Promise((r) => setTimeout(r, ms)), here = stage.at.get(s.who), quiet = matchMedia("(prefers-reduced-motion: reduce)").matches;
    if (ON_MAP.includes(s.kind) && !room) { next(); return; }
    if (s.kind === "place") { stage.at.set(s.who, { x: s.x, z: s.z, dir: (s.dir ?? 1) | 1 }); }
    if (s.kind === "gone") { stage.at.delete(s.who); }
    if (s.kind === "turn" && here) { const t = s.to !== undefined && stage.at.get(s.to), dx = t ? t.x - here.x : 0, dz = t ? t.z - here.z : 0; stage.at.set(s.who, { ...here, dir: s.dir !== undefined ? s.dir | 1 : Math.abs(dx) > Math.abs(dz) ? (dx > 0 ? 7 : 3) : dz < 0 ? 5 : 1 }); }
    if (s.kind === "walk") {
      const way = TFRoom.path(room, here || { x: s.x, z: s.z }, { x: s.x, z: s.z }, [...stage.at].filter(([w]) => w !== s.who).map(([, p]) => p)), cells = quiet ? [way[way.length - 1]] : way.slice(1);
      let last = way[0], foot = 0;
      for (const c of cells) {
        const dx = c.x - last.x, dz = c.z - last.z, dir = Math.abs(dx) >= Math.abs(dz) && dx ? (dx > 0 ? 7 : 3) : dz < 0 ? 5 : 1;
        for (let k = 1; k <= 3; k++) { stage.at.set(s.who, { x: last.x + dx * k / 3, z: last.z + dz * k / 3, dir, step: foot++ }); await shown(); await pause(s.run ? 28 : 55); if (run !== stage.run) { return; } }
        last = c;
      }
      stage.at.set(s.who, { x: s.x, z: s.z, dir: (stage.at.get(s.who) || { dir: 1 }).dir });
    }
    if (s.kind === "picture") { stage.picture = s.file || null; }
    if (s.kind === "room") {
      stage.cast = []; stage.picture = null;
      if (s.to) { stage.queue = []; next(); return; }
      stage.at = new Map(); stage.room = s.room;
      await inRoom(s.room);
      if (run !== stage.run) { return; }
    }
    if (s.kind === "music") { if (!stage.mute) { listen(s.file || s.track || null); } next(); return; }
    if (s.kind === "fade") { for (let k = 1; k <= 6; k++) { stage.dark = s.to === "dark" ? k / 6 : 1 - k / 6; await shown(); await pause((s.seconds || 1) * 1000 / 6); if (run !== stage.run) { return; } } }
    await shown();
    if (s.kind === "shake" && !quiet) { const e = $("v-screen"); for (let k = 0; k < s.seconds * 20; k++) { const n = (s.strength || 2) * 1.5; e.style.transform = `translate(${(Math.random() - 0.5) * 2 * n}px, ${(Math.random() - 0.5) * 2 * n}px)`; await pause(50); if (run !== stage.run) { break; } } e.style.transform = ""; }
    if (s.kind === "wait" && s.seconds) { await pause(s.seconds * 1000); } else if (s.kind !== "walk") { await pause(250); }
    if (run === stage.run) { next(); }
  }
  async function shown() {
    const s = stage.step, ask = ++stage.ask, says = s && (s.kind === "say" || s.kind === "tell"), cast = [];
    for (const c of stage.cast) { const look = await lookOf(c.who, c.face); if (look) { cast.push({ ...look, who: c.who, x: [-110, 0, 110][stage.cast.length === 1 ? 1 : c.at] }); } }
    const behind = await ground();
    if (ask !== stage.ask) { return; }
    cast.sort((a, b) => (s && a.who === s.who) - (s && b.who === s.who));          // the one who speaks is in front
    const pages = TFView.talk($("v-screen"), { name: s && s.kind === "say" ? nameOf(s.who) : "", text: says ? s.say || "…" : "", page: stage.page, cast, quiet: !says, behind });
    if (stage.dark) { const g = $("v-screen").getContext("2d"); g.save(); g.setTransform(1, 0, 0, 1, 0, 0); g.fillStyle = `rgba(0, 0, 0, ${stage.dark})`; g.fillRect(0, 0, g.canvas.width, g.canvas.height); g.restore(); }
    const button = (textContent, onclick, props) => make("button", { type: "button", textContent, onclick, ...props }), into = (l) => { stage.queue = [...l, ...stage.queue]; next(); }, buttons = [];
    let said = "";
    if (!s) { listen(null); said = steps.length ? "The scene is over." : "Add a step: the scene is played here."; } else if (says) { said = pages > 1 ? `Page ${stage.page + 1} of ${pages}` : ""; buttons.push(button("Next", () => { if (stage.page < pages - 1) { stage.page++; shown(); } else { next(); } })); } else if (s.kind === "ask") { said = "The player answers:"; s.answers.forEach((a, i) => buttons.push(button(a || "…", () => into(s.inside[i])))); } else if (s.kind === "if") {
      said = `${s.any ? "One of these" : "Only if"}: ${s.conditions.map(TF.words).join(s.any ? "; or " : "; and ") || "no condition yet"}. Is it so?`;
      buttons.push(button("Yes, it is so", () => into(s.yes)), button("No", () => into(s.no)));
    } else if (s.kind === "duel") {
      said = `${s.second !== undefined ? "Tag Duel" : "Duel"} against ${nameOf(s.who) || "somebody"}${s.second !== undefined ? ` and ${nameOf(s.second)}, with ${nameOf(s.partner) || "the partner"}` : ""}. How does it end?`;
      const after = (l) => { stage.queue = [...l]; stage.cast = []; next(); };
      buttons.push(button("Won", () => after(s.won)), button(s.again ? "Lost: once more" : "Lost", () => after(s.again ? [...s.lost, s] : s.lost)), !s.again && button("Nobody won", () => after(s.draw || s.lost)));
    } else if (!SAID.includes(s.kind)) { said = KINDS.find(([k]) => k === s.kind)[1] + (s.who !== undefined ? ": " + nameOf(s.who) : ""); } else {
      said = s.kind === "take" ? "The player gives it to him." : s.kind === "join" ? `${nameOf(s.who)} is the partner of the player now.` : s.kind === "card" ? `The player gets ${s.count || 1} × ${s.id !== undefined ? (host.cards.find((c) => c.id === s.id) || { name: s.id }).name : GAME.get(s.number) || "a card"}.` : s.kind === "money" ? `${s.amount} DP.` : s.kind === "style" ? `The player gets ${(TFStyles.all().find((x) => x.id === s.style) || { name: "something to wear" }).name}${s.wear ? " and puts it on" : ""}.` : `${s.points} points of friendship with ${nameOf(s.who) || "somebody"}.`;
      buttons.push(button("Next", next));
    }
    $("v-said").textContent = said;
    $("v-buttons").replaceChildren(...buttons.filter(Boolean), button("From the beginning", () => play(steps), { className: "ghost" }));
  }

  // ---- when it begins
  function draft() {
    const asked = [], list = flat(steps, asked), get = (id) => $(id).value, date = (w) => get(`v-${w}-month`) + "-" + get(`v-${w}-day`).padStart(2, "0"), who = idOf(get("v-who")), room = Number(get("v-room")), name = get("v-name").trim(), how = get("v-start"), talk = how === "talk" || how === "partner", parts = [1, 2, 3].filter((n) => $("v-part-" + n).checked);
    return { schema: 1, id: start.event ? start.event.id : "custom." + TFWriter.slug(name || "event"), name, start: talk ? how : "auto", ...(talk && who ? { who, ...(typeof who === "number" ? { who_name: nameOf(who) } : {}) } : {}), ...(parts.length < 3 ? { parts } : {}), from: date("from"), to: date("to"),
      ...(get("v-at") !== TIMES[0] ? { at: get("v-at") } : {}), ...(get("v-until") ? { until: get("v-until") } : {}), ...(get("v-days") !== "all" ? { days: get("v-days") } : {}), ...(room ? { room, room_name: $("v-room").selectedOptions[0].textContent.slice(0, 64), ...(area && get("v-start") === "area" ? { area: area.slice() } : {}) } : {}),
      ...($("v-calendar").checked ? {} : { calendar: false }), ...(talk || $("v-mark").checked ? {} : { mark: false }), ...(get("v-happens") === "once" ? {} : { happens: get("v-happens") }), ...(begins.any ? { any: true } : {}), ...(begins.conditions.length || asked.length ? { condition: [...begins.conditions.map((c) => ({ ...c })), ...asked] } : {}), step: list };
  }
  function wrong(e) {
    if (!e.name) { return "Give the event a name."; }
    if (["room", "area"].includes($("v-start").value) && !e.room) { return "Choose the room, above the map."; }
    if ($("v-start").value === "area" && !area) { return "Choose the starting area, above the map."; }
    if (e.start === "talk" && !e.who) { return "Choose whom the player talks to."; }
    if (e.start === "partner" && typeof e.who !== "string") { return "Choose one of your own characters: those of the game keep their ways."; }
    if (e.start === "partner" && e.happens === "must") { return "Mandatory is not for this beginning: choose One shot or Continuous."; }
    if (!$("v-part-1").checked && !$("v-part-2").checked && !$("v-part-3").checked) { return "Choose a part of the story."; }
    if (e.from > e.to) { return "The last day is before the first one."; }
    if (e.until && e.until <= (e.at || TIMES[0])) { return "The last hour is not after the first one."; }
    const lacks = (e.condition || []).map(TF.why).find(Boolean);
    if (lacks) { return lacks; }
    if (!e.step.length) { return "The scene has no steps."; }
    const at = (s) => `Step "${KINDS.find(([k]) => k === s.kind)[1]}"`;
    let why = null;
    const go = (l) => l.forEach((s, i) => {
      if (s.kind === "room" && s.to && i < l.length - 1) { why = why || `${at(s)}: nothing can come after the map of the island.`; }
      if (s.kind === "duel" && i < l.length - 1) { why = why || `${at(s)}: what stands after it never happens. Put it into its boxes, or before the duel.`; }
      if (s.kind === "duel" && s.tag && s.second === undefined) { why = why || `${at(s)}: choose the second opponent.`; }
      inner(s).forEach(go);
    });
    go(steps);
    if (why) { return why; }
    for (const s of e.step) {
      if (ON_MAP.includes(s.kind) && !e.room && !e.step.some((x) => x.kind === "room" && x.room)) { return `${at(s)}: choose the room of the event, above the map.`; }
      if ((["say", "duel", "friendship", "gone", "join"].includes(s.kind) && !s.who) || (["place", "walk", "turn"].includes(s.kind) && s.who === undefined)) { return `${at(s)}: choose who.`; }
      if (["say", "tell"].includes(s.kind) && !s.say.trim()) { return `${at(s)}: the text is empty.`; }
      if (s.kind === "ask" && s.answers.some((a) => !a.trim())) { return `${at(s)}: an answer is empty.`; }
      if (s.kind === "if" && !e.condition?.some((c) => c.step === s.when)) { return `${at(s)}: add a condition.`; }
      if (["card", "take"].includes(s.kind) && s.id === undefined && !s.number && !s.sandwich) { return `${at(s)}: choose the card.`; }
    }
    why = TFPatch.eventProblems(e)[0];
    return why ? why[0].toUpperCase() + why.slice(1) + "." : null;
  }
  function show() {
    const how = $("v-start").value, talk = how === "talk" || how === "partner";
    $("v-who-row").hidden = !talk;
    $("v-mark-row").hidden = talk;
    $("v-start-help").textContent = { partner: "In the first part, when the player is alone, talks to one of your characters and chooses to ask him. It takes the place of his answer; He becomes the partner is a step of the scene.", talk: "On these days and hours he has an exclamation mark over his head. It takes the place of what he would say.", room: "As soon as the player comes into the room, on these days and hours. " + ($("v-room").value ? "" : "Choose the room above the map."), area: "When he steps into the cells that you choose on the map.", auto: "While he walks around, in whatever room he is, on these days and hours." }[how];
    $("v-happens-help").textContent = { once: "After it the day goes on as if it had never been there. After the last day it is lost.", again: "As long as its days last: each time the player " + (how === "partner" ? "asks him." : talk ? "talks to him." : how === "area" ? "steps there again." : "comes into " + (how === "room" ? "the room." : "a room.")), must: "Until it has happened the clock stands still and the next day does not come. It waits for its first hour, and holds nothing when its conditions do not hold or nobody can get there." }[$("v-happens").value];
    const why = wrong(draft());
    $("v-state").className = "badge " + (why ? "bad" : "good");
    $("v-state").textContent = why ? "Not ready" : "Ready";
    $("v-why").textContent = why || "";
  }
  const needs = () => $("v-needs").replaceChildren(TF.form(begins, false));
  function days(which) {
    const d = $(`v-${which}-day`), last = LAST[Number($(`v-${which}-month`).value) - 5], at = Math.min(Number(d.value) || 1, last);
    d.replaceChildren(...Array.from({ length: last }, (_, i) => make("option", { value: i + 1, textContent: i + 1 })));
    d.value = String(at);
  }
  function close() { dirty = false; stage.run++; stage.queue = []; $("event").hidden = true; listen(null); host.close(); }
  function dress() {
    if (dressed) { return; }
    dressed = true;
    for (const w of ["from", "to"]) {
      $(`v-${w}-month`).replaceChildren(...MONTHS.map((m, i) => make("option", { value: String(i + 5).padStart(2, "0"), textContent: m })));
      $(`v-${w}-month`).onchange = () => { days(w); changed(); };
    }
    $("v-at").replaceChildren(...TIMES.map((t) => make("option", { value: t, textContent: t })));
    $("v-until").replaceChildren(make("option", { value: "", textContent: "the end of the day" }), ...TIMES.slice(1).map((t) => make("option", { value: t, textContent: t })));
    ["v-name", "v-start", "v-who", "v-from-day", "v-to-day", "v-at", "v-until", "v-days", "v-happens", "v-room", "v-calendar", "v-mark", "v-part-1", "v-part-2", "v-part-3"].forEach((id) => { $(id)[/name$/.test(id) ? "oninput" : "onchange"] = changed; });
    $("v-play").onclick = () => play(steps);
    map = TFEventStage(stageHooks);
    document.addEventListener("tf-disc", () => { if (!$("event").hidden) { map.room(map.number()); fromDisc(); } });
    $("v-map-all").onclick = () => { area = null; $("v-start").value = "room"; changed(); onMap(); };
    $("v-start").addEventListener("change", () => {        // wherever he is: then no room
      if ($("v-start").value === "auto" && $("v-room").value) { $("v-room").value = ""; $("v-room").dispatchEvent(new Event("change", { bubbles: true })); }
      if ($("v-start").value !== "area" && area) { area = null; onMap(); }
      changed();
    });
    $("v-room").addEventListener("change", () => {
      const how = $("v-start").value;
      if (how === "auto" && $("v-room").value) { $("v-start").value = "room"; } else if (["room", "area"].includes(how) && !$("v-room").value) { $("v-start").value = "auto"; }
      changed();
      area = null; now = null; listen(null); (coming = map.room(Number($("v-room").value))).then(() => { onMap(); play(steps, 0, true); }); });
    $("v-cancel").onclick = () => { if (!dirty || $("v-cancel").dataset.sure) { close(); } else { $("v-error").textContent = "Your changes are not saved. Press Close again to drop them."; $("v-cancel").dataset.sure = "1"; } };
    $("v-delete").onclick = async () => {
      if (!$("v-delete").dataset.sure) { $("v-error").textContent = "Press Delete event again to delete it."; $("v-delete").dataset.sure = "1"; return; }
      try { await host.remove(); close(); } catch (e) { $("v-error").textContent = e.message || String(e); }
    };
    $("v-form").onsubmit = async (e) => {
      e.preventDefault();
      const now = draft(), why = wrong(now);
      if (why) { $("v-error").textContent = "Not saved. " + why; return; }
      const used = new Set(now.step.map((s) => s.file).filter(Boolean));
      try { await host.save(now, new Map([...songs].filter(([n]) => used.has(n)))); close(); } catch (error) { $("v-error").textContent = error.message || String(error); }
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
    songs = new Map(Object.entries(e.songs || {}));
    now = null; held = null; area = e.area ? e.area.slice() : null;
    $("v-name").value = e.name || "";
    $("v-start").value = e.start === "talk" || e.start === "partner" ? e.start : e.area ? "area" : e.room ? "room" : "auto";
    $("v-mark").checked = e.mark !== false;
    $("v-who").replaceChildren(make("option", { value: "", textContent: "Choose…" }), ...folk.map(([v, t]) => make("option", { value: v, textContent: t })));
    $("v-who").value = String(e.who || "");
    $("v-calendar").checked = e.calendar !== false;
    $("v-happens").value = e.happens || "once";
    pictures.clear(); stage.picture = null; coming = null;
    begins = { conditions: ofStep(e, ""), ...(e.any ? { any: true } : {}) };
    // older events have two conditions in fields of their own
    const was = (who) => ({ who, ...(typeof who === "number" ? { who_name: nameOf(who) } : {}) });
    if (e.after) { begins.conditions.unshift({ is: "event", event: e.after, result: "seen" }); if (e.not || (e.result && e.result !== "seen")) { begins.conditions.splice(e.not ? 1 : 0, e.not ? 0 : 1, { is: "event", event: e.after, result: e.result || "seen", ...(e.not ? { not: true } : {}) }); } }
    if (e.friendship) { begins.conditions.unshift({ is: "friendship", ...was(e.friend || e.who), least: e.friendship[0], most: e.friendship[1] }); }
    needs();
    [1, 2, 3].forEach((n) => { $("v-part-" + n).checked = (e.parts || [1, 2, 3]).includes(n); });
    for (const [w, v] of [["from", e.from || "05-10"], ["to", e.to || "05-10"]]) { $(`v-${w}-month`).value = v.slice(0, 2); days(w); $(`v-${w}-day`).value = String(Number(v.slice(3))); }
    $("v-at").value = e.at || TIMES[0]; $("v-until").value = e.until || ""; $("v-days").value = e.days || "all";
    const spots = TFRoom.ROOMS, at = e.room && !spots.some(([r]) => r === e.room) ? [[e.room, e.room_name || "Room " + e.room]] : [];
    ofRoom = { room: 0, picture: null };
    $("v-room").replaceChildren(...[["", "Everywhere"], ...at, ...spots].map(([v, t]) => make("option", { value: v, textContent: t })));
    $("v-room").value = String(e.room || "");
    map.forget();
    now = firstSight();
    (coming = map.room(e.room || 0)).then(() => { if (start !== what) { return; } onMap(); if (!dirty) { play(steps, 0, true); } });
    $("v-cards").replaceChildren(...host.cards.map((c) => make("option", { value: c.name })), ...[...GAME].map(([n, name]) => make("option", { value: `${name} (${n})` })));
    $("v-delete").hidden = start.isNew;
    $("v-error").textContent = "";
    delete $("v-cancel").dataset.sure; delete $("v-delete").dataset.sure;
    $("event").hidden = false;
    stage.pictures.clear(); thumbs.clear();
    draw();
    show();
    play(steps, 0, true);
    dirty = false;
    scrollTo(0, 0);
    await fromDisc();
  }
  /* From the disc: the expressions of each figure and the decks of the game. */
  async function fromDisc() {
    const [all, decks] = await Promise.all([TFDisc.poses().catch(() => ({})), TFDisc.allDecks().catch(() => ({}))]);
    poses = all;
    ofGame = decks;
    $("v-stage-help").textContent = Object.keys(all).length ? "" : "With your disc (below, Add your disc) the figures of the game and their expressions are seen here.";
    map.forget();
    map.people(); map.draw();
    if (steps.length && !dirty) { stage.pictures.clear(); thumbs.clear(); draw(); play(steps, 0, true); scrollTo(0, 0); }
  }
  return { open, toToml, tree, flat, when };
})();
if (typeof module !== "undefined" && module.exports) { module.exports = TFEventEditor; }
