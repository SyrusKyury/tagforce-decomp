/* The form of a character of the author (docs/characters.md). cards.js opens it and keeps what it makes. The places of the map are saved in the game's page, which is
 * on the same site (platform/web/ui/features/46-places.js), or come from the file that page exports.
 *
 *   TFPersonEditor.open(start, host)
 *   start: { person: a table of character.toml or null, face: { bytes, type } or null, scenes: { scene: video }, isNew };  host: { save(person, face, [{ path, bytes }] videos), remove(), close() }
 *   TFPersonEditor.toToml(person) -> the text of character.toml;  RANKS: { rank: words } */
"use strict";
const TFPersonEditor = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const RANKS = { red: "Slifer Red", yellow: "Ra Yellow", blue: "Obelisk Blue", teacher: "Teacher" }, PLACES = "tf.places";
  const TIMES = Array.from({ length: 73 }, (_, i) => { const m = 345 + 15 * i; return `${String(Math.floor(m / 60)).padStart(2, "0")}:${String(m % 60).padStart(2, "0")}`; });
  let host, start, rows = [], face = null, dirty = false, dressed = false;          // rows: [[place]] tables

  function toToml(person) {
    const value = (v) => (typeof v === "string" ? JSON.stringify(v).replace(/\u007f/g, "\\u007f") : Array.isArray(v) ? `[${v.map(value).join(", ")}]` : String(v)), lines = [];
    ["schema", "id", "name", "page", "rank", "like", "like_name", "open", "parts", "from", "to", ...TFPatch.PEOPLE_SAY].forEach((k) => { if (person[k] !== undefined) { lines.push(k + " = " + value(person[k])); } });
    (person.place || []).forEach((p) => { lines.push("", "[[place]]", ...["from", "days", "name", "room", "x", "z", "dir", "walk", "say"].filter((k) => p[k] !== undefined).map((k) => k + " = " + value(p[k]))); });
    return lines.join("\n") + "\n";
  }
  /* Those with an errand in the story, which their talks would bring along: not offered, but kept where one is chosen already. */
  const BUSY = [45, 46, 58, 59, 60, 85];
  /* Those who can lend their model, by name. */
  const lenders = () => (typeof TF_GAME_LISTS === "undefined" ? "" : TF_GAME_LISTS).split(/\r?\n/).map((l) => /^character (\d+) (.+)$/.exec(l)).filter((m) => m && TFPatch.canLend(Number(m[1]))).map((m) => [Number(m[1]), m[2].trim()]).sort((a, b) => a[1].localeCompare(b[1]) || a[0] - b[0]);

  // ---- places
  const good = (p) => p && typeof p.name === "string" && p.name.trim() && p.name.length <= 40 && [p.room, p.x, p.z, p.dir].every((n) => Number.isInteger(n) && n >= 0 && n < 256) && p.room > 0 && p.dir < 8;
  function saved() { try { return JSON.parse(localStorage.getItem(PLACES) || "[]").filter(good); } catch (e) { return []; } }
  const spot = (p) => (p.room ? [p.room, p.x, p.z, p.dir].join() : "");
  /* Those of the game's page, and those that only this character has. */
  function places() {
    const all = new Map(saved().map((p) => [spot(p), p.name]));
    rows.filter((r) => r.room && !all.has(spot(r))).forEach((r) => all.set(spot(r), r.name || `Room ${r.room}, ${r.x}, ${r.z}`));
    return [...all].sort((a, b) => a[1].localeCompare(b[1]));
  }
  async function importPlaces(file) {
    let list;
    try { list = JSON.parse(await file.text()); } catch (e) { list = null; }
    list = Array.isArray(list) ? list.filter(good) : [];
    if (!list.length) { $("w-help").textContent = "No places in " + file.name + "."; return; }
    const old = saved(), names = new Set(old.map((p) => p.name)), spots = new Set(old.map(spot)), more = list.filter((p) => !names.has(p.name) && !spots.has(spot(p))).map(({ name, room, x, z, dir }) => ({ name, room, x, z, dir }));
    try { localStorage.setItem(PLACES, JSON.stringify([...old, ...more])); } catch (e) { $("w-help").textContent = "This browser did not store them."; return; }
    draw();
    $("w-help").textContent = `${more.length} ${more.length === 1 ? "place" : "places"} added` + (more.length < list.length ? `, ${list.length - more.length} were there already.` : ".");
  }

  // ---- what he says: a line is a phrase
  const SAYS = [["first", "The first time you meet, before anything else"], ["talk", "When you talk to him, where the timetable has nothing"], ["partner", "When you ask him to be your partner"], ["joined", "If he duels you for that first: when you beat him"], ["gift", "When you offer him something: he does not take it"], ["challenge", "When you challenge him"], ["accept", "Part 2: you accept his number of medals"], ["refuse", "Part 2: you say no"], ["beaten", "After you beat him"], ["won", "After he beats you"], ["draw", "After a draw"]];
  /* Phrases for everybody, by the dormitory where it makes a difference: for the moments and the hours that the author leaves empty. */
  const READY = {
    first: ["Oh, a new face! I'm {name}. Nice to meet you!", "We haven't met, have we? I'm {name}.", "You're {player}, right? I've heard of you. I'm {name}."],
    talk: ["Hey, {player}. How's your Deck coming along?", "I changed a few cards in my Deck last night. I think it's better now.", "Have you opened any good packs lately?", "One good draw can turn a whole duel around.", "Do you ever dream about your cards? I do."],
    partner: ["You and me, as a team? Sounds good!", "Partners? Let's see what we can do together."],
    joined: ["You're really strong. All right, from today we're partners!", "I couldn't ask for a better partner. Let's do our best!"],
    gift: ["That's kind of you, but keep it.", "Thanks, but you need it more than I do."],
    challenge: ["A duel? I was hoping you'd ask!", "All right, {player}. Show me what your Deck can do!", "You're on! I won't hold back."],
    accept: ["It's a deal. Let's go!", "Good. No backing out now!"],
    refuse: ["Another time, then.", "All right. Come back when you're ready."],
    beaten: ["I lost... You played that really well.", "So close! Next time I'll win for sure.", "Wow. I have to go over my Deck again."],
    won: ["I won! That was a great duel.", "Yes! My Deck didn't let me down.", "Don't worry about it. Let's duel again soon!"],
    draw: ["A draw? I didn't see that coming!", "Nobody won... We have to settle this one day."],
  };
  const READY_RANK = {
    red: { talk: ["People look down on Slifer Red, but a duel is decided by the cards.", "The food in our dorm isn't much, but the company is great!"] },
    yellow: { talk: ["In Ra Yellow we study a lot. It pays off in the end.", "I keep notes on every duel I lose."] },
    blue: { talk: ["Obelisk Blue expects results. I don't mind the pressure.", "Rank isn't everything. But it's something."], challenge: ["You want to duel an Obelisk Blue? You've got nerve."] },
    teacher: { talk: ["Remember to look over your notes before the next test.", "A good duelist never stops learning."], challenge: ["Very well. Think of it as a lesson."], beaten: ["Excellent! You've learned your lessons well."], won: ["Go over your mistakes, and then try again."] },
  };
  const READY_HOUR = [["05:45", ["Good morning, {player}. You're up early!", "I'm still half asleep..."]], ["09:00", ["Class is about to start. Are you ready?", "I hope there's no test today."]], ["12:00", ["I'm so hungry. Is it lunch time yet?", "Have you eaten? The sandwiches are gone in no time."]],
    ["14:00", ["Afternoons are perfect for a duel.", "What a nice day. Want to walk for a while?"]], ["18:00", ["What a long day. How was yours?", "I like it here in the evening. It's quiet."]], ["21:00", ["It's late. Shouldn't you be in your dorm?", "One last look at my Deck, and then to bed."]]];
  /* Into what is empty only. Returns how many moments and hours got some. */
  function fillReady() {
    const name = $("w-name").value.trim() || "me", rank = $("w-rank").value, put = (list) => list.map((t) => t.replace("{name}", name));
    let n = 0;
    SAYS.forEach(([k]) => { if (!(says[k] || []).length) { says[k] = put([...((READY_RANK[rank] || {})[k] || []), ...READY[k]]); n += 1; } });
    rows.filter((r) => r.room && !(r.say || []).length).forEach((r) => { r.say = put(READY_HOUR.filter(([from]) => from <= r.from).pop()[1]); n += 1; });
    return n;
  }
  const phrases = (text) => text.split("\n").map((t) => t.trim()).filter(Boolean), LONG = 200;
  function area(words, list, onchange) {
    const box = make("textarea", { rows: 2, value: (list || []).join("\n"), ariaLabel: words, placeholder: "One phrase in each line", oninput: () => { onchange(phrases(box.value)); changed(); } });
    return box;
  }
  let says = {};                                                                      // moment -> phrases
  function drawSays() { $("w-says").replaceChildren(...SAYS.map(([key, words]) => make("label", {}, words, area(words, says[key], (list) => { says[key] = list; })))); }

  // ---- the timetable
  const order = (a, b) => (a.from < b.from ? -1 : a.from > b.from ? 1 : (a.days || "all") < (b.days || "all") ? -1 : 1);
  function draw() {
    const known = places(), select = (list, value, label, onchange) => { const s = make("select", { ariaLabel: label, onchange: () => { onchange(s.value); changed(); draw(); } }, ...list.map(([v, t]) => make("option", { value: v, textContent: t }))); s.value = value; return s; };
    rows.sort(order);
    $("w-rows").replaceChildren(...rows.map((r) => {
      const walk = make("input", { type: "checkbox", checked: r.walk > 0, disabled: !r.room, onchange: () => { if (walk.checked) { r.walk = 2; } else { delete r.walk; } changed(); } });
      return make("li", {}, select(TIMES.map((t) => [t, t]), r.from, "From", (v) => { r.from = v; }),
        select([["all", "Every day"], ["week", "Monday to Saturday"], ["sunday", "Sunday"]], r.days || "all", "Days", (v) => { r.days = v; }),
        select([["", "Nowhere"], ...known], spot(r), "Place", (v) => {
          ["room", "x", "z", "dir", "name"].forEach((k) => delete r[k]);
          if (v) { const [room, x, z, dir] = v.split(",").map(Number); Object.assign(r, { name: known.find(([k]) => k === v)[1], room, x, z, dir }); } else { delete r.walk; delete r.say; }
        }),
        make("label", { className: "check" }, walk, "Walks around"),
        make("button", { type: "button", className: "ghost", textContent: "Remove", ariaLabel: `Remove ${r.from}`, onclick: () => { rows = rows.filter((x) => x !== r); changed(); draw(); } }),
        ...(r.room ? [make("label", { className: "w-say" }, "What he says here", area("What he says here", r.say, (list) => { if (list.length) { r.say = list; } else { delete r.say; } }))] : []));
    }));
    $("w-none").hidden = rows.length > 0;
    $("w-help").textContent = saved().length ? "" : "No places saved yet. In the game walk to one, then Tools, Save this place: it appears here by itself.";
  }

  // ---- the portrait, drawn as platform/web/ui/lib/characters.js does
  async function drawFace() {
    const c = $("w-face"), g = c.getContext("2d");
    g.clearRect(0, 0, c.width, c.height);
    $("w-no-face").hidden = !face;
    if (!face) { return true; }
    try {
      const image = await createImageBitmap(new Blob([face.bytes], { type: face.type })), k = Math.min(102 / image.width, 168 / image.height), w = image.width * k, h = image.height * k;
      g.imageSmoothingQuality = "high";
      g.drawImage(image, (102 - w) / 2, 168 - h, w, h);
      return true;
    } catch (e) { return false; }
  }
  async function takeFace(file) {
    const bytes = new Uint8Array(await file.arrayBuffer()), old = face;
    try { face = { bytes, type: TFPatch.probeImage(bytes).type }; } catch (e) { $("w-error").textContent = file.name + ": " + e.message; return; }
    if (!/^image\/(png|jpeg)$/.test(face.type) || !await drawFace()) { face = old; await drawFace(); $("w-error").textContent = file.name + " cannot be used: a PNG or a JPEG."; return; }
    changed();
  }

  // ---- the videos of his scenes (clip_editor.js)
  const SCENES = [["start", "The duel begins"], ["draw", "His turn: he draws"], ["summon", "He Summons a monster"], ["activate", "He plays a Spell, a Trap or an effect"], ["attack", "He attacks"], ["damage", "He takes damage"], ["win", "He wins"], ["lose", "He loses"], ["other", "Every other scene"]];
  let videos = null;

  function changed() { dirty = true; delete $("w-cancel").dataset.sure; delete $("w-delete").dataset.sure; $("w-error").textContent = ""; }
  function draft() {
    const name = $("w-name").value.trim(), like = Number($("w-like").value) || 0, lender = lenders().find(([n]) => n === like);
    return { schema: 1, id: start.person ? start.person.id : "custom." + TFWriter.slug(name || "character"), name, page: 3, rank: $("w-rank").value, like, ...(lender ? { like_name: lender[1] } : {}), open: $("w-open").checked, parts: [1, 2, 3].filter((n) => $("w-part-" + n).checked), from: date("from"), to: date("to"), ...Object.fromEntries(SAYS.filter(([k]) => (says[k] || []).length).map(([k]) => [k, says[k]])), place: rows.map((r) => ({ ...r })) };
  }
  const date = (which) => $(`w-${which}-month`).value + "-" + $(`w-${which}-day`).value.padStart(2, "0");
  /* The days of the month that is chosen. */
  function days(which) {
    const day = $(`w-${which}-day`), last = [31, 30, 31, 31, 30, 31, 30, 31][Number($(`w-${which}-month`).value) - 5], at = Math.min(Number(day.value) || 1, last);
    day.replaceChildren(...Array.from({ length: last }, (_, i) => make("option", { value: i + 1, textContent: i + 1 })));
    day.value = String(at);
  }
  function wrong(person) {
    if (!person.name) { return "Give the character a name."; }
    if (!person.like) { return "Choose who he is like in duels and on the map."; }
    if (!person.parts.length) { return "Choose a part of the story."; }
    if (person.from > person.to) { return "His last day is before the first one."; }
    const long = [...Object.values(says), ...rows.map((r) => r.say || [])].flat().find((t) => t.length > LONG);
    if (long) { return `A phrase has ${long.length} characters, ${LONG} at most: "${long.slice(0, 40)}…"`; }
    const why = TFPatch.characterProblems(person)[0], twice = why && /place\[(\d+)\]\.from: (\S+) is there twice/.exec(why);
    return twice ? `Two lines begin at ${twice[2]} on the same day.` : why ? why[0].toUpperCase() + why.slice(1) + "." : null;
  }
  function close() { dirty = false; videos.close(); $("person").hidden = true; host.close(); }
  function dress() {
    if (dressed) { return; }
    dressed = true;
    $("w-rank").replaceChildren(...Object.entries(RANKS).map(([value, textContent]) => make("option", { value, textContent })));
    const all = lenders(), same = (name) => all.filter(([, n]) => n === name).length > 1;
    $("w-like").replaceChildren(make("option", { value: "", textContent: "Choose…" }), ...all.map(([id, name]) => make("option", { value: id, textContent: same(name) ? `${name} (${id})` : name })));
    for (const which of ["from", "to"]) {
      $(`w-${which}-month`).replaceChildren(...["May", "June", "July", "August", "September", "October", "November", "December"].map((m, i) => make("option", { value: String(i + 5).padStart(2, "0"), textContent: m })));
      $(`w-${which}-month`).onchange = () => { days(which); changed(); };
      $(`w-${which}-day`).onchange = changed;
    }
    ["w-name", "w-rank", "w-like", "w-open", "w-part-1", "w-part-2", "w-part-3"].forEach((id) => { $(id).oninput = $(id).onchange = changed; });
    $("w-file").onchange = async (e) => { const [f] = e.target.files; e.target.value = ""; if (f) { await takeFace(f); } };
    $("w-no-face").onclick = () => { face = null; changed(); drawFace(); };
    $("w-places").onchange = async (e) => { const [f] = e.target.files; e.target.value = ""; if (f) { await importPlaces(f); } };
    $("w-add").onclick = () => {
      const last = rows[rows.length - 1], at = last ? Math.min(TIMES.length - 1, TIMES.indexOf(last.from) + 8) : TIMES.indexOf("08:00");
      rows.push({ from: TIMES[at], days: "all" });
      changed();
      draw();
    };
    videos = TFClip.panel($("w-scenes"), changed);
    $("w-ready").onclick = () => {
      const n = fillReady();
      if (n) { changed(); drawSays(); draw(); }
      $("w-ready-said").textContent = n ? "Done. Change them as you like: they are his now." : "Nothing is empty.";
    };
    addEventListener("storage", (e) => { if (e.key === PLACES && !$("person").hidden) { draw(); } });       // a place saved in the game's tab meanwhile
    $("w-cancel").onclick = () => { if (!dirty || $("w-cancel").dataset.sure) { close(); } else { $("w-error").textContent = "Your changes are not saved. Press Close again to drop them."; $("w-cancel").dataset.sure = "1"; } };
    $("w-delete").onclick = async () => {
      if (!$("w-delete").dataset.sure) { $("w-error").textContent = "Press Delete character again to delete him."; $("w-delete").dataset.sure = "1"; return; }
      try { await host.remove(); close(); } catch (e) { $("w-error").textContent = e.message || String(e); }
    };
    $("w-form").onsubmit = async (e) => {
      e.preventDefault();
      const person = draft(), why = wrong(person) || (videos.busy() ? "A video is still being converted. Wait for it, or cancel it." : null);
      if (why) { $("w-error").textContent = "Not saved. " + why; return; }
      try { await host.save(person, face, videos.files()); close(); } catch (error) { $("w-error").textContent = error.message || String(error); }
    };
    addEventListener("beforeunload", (e) => { if (dirty) { e.preventDefault(); } });
  }
  function open(what, newHost) {
    host = newHost;
    start = what;
    dress();
    const p = start.person || {};
    rows = (p.place || []).map((r) => ({ ...r }));
    says = Object.fromEntries(SAYS.map(([k]) => [k, p[k] || []]));
    drawSays();
    $("w-ready-said").textContent = "";
    face = start.face;
    videos.open(start.scenes || {});
    videos.show(SCENES);
    $("w-name").value = p.name || "";
    $("w-rank").value = p.rank || "red";
    $("w-like").querySelectorAll("option").forEach((o) => { o.hidden = o.disabled = BUSY.includes(Number(o.value)) && Number(o.value) !== p.like; });
    $("w-like").value = String(p.like || "");
    $("w-open").checked = p.open !== false;
    [1, 2, 3].forEach((n) => { $("w-part-" + n).checked = (p.parts || [1, 2, 3]).includes(n); });
    for (const [which, value] of [["from", p.from || "05-01"], ["to", p.to || "12-31"]]) {
      $(`w-${which}-month`).value = value.slice(0, 2);
      days(which);
      $(`w-${which}-day`).value = String(Number(value.slice(3)));
    }
    $("w-delete").hidden = start.isNew;
    $("w-error").textContent = "";
    delete $("w-cancel").dataset.sure;
    delete $("w-delete").dataset.sure;
    $("person").hidden = false;
    draw();
    drawFace();
    dirty = false;
    scrollTo(0, 0);
    $("w-name").focus();
  }
  return { open, toToml, RANKS };
})();
