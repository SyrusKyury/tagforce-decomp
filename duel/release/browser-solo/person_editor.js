/* The form of a character of the author (docs/characters.md). cards.js opens it and keeps what it makes. Where he stands is chosen in the room itself (event_stage.js).
 *
 *   TFPersonEditor.open(start, host)
 *   start: { person: a table of character.toml or null, changes: true for one of the game (person.changes says it later), like: his number, face, figure: { bytes, type } or null, scenes: { scene: video }, isNew };  host: { cards() -> his own cards [{ id, name }], save(person, face, [{ path, bytes }] videos, figure, looks: { sheet: his walking figure, faces: { number of the expression: picture } }), remove(), close() }
 *   TFPersonEditor.draft() -> the table of the form as it stands;  toToml(person) -> the text of character.toml;  RANKS: { rank: words } */
"use strict";
const TFPersonEditor = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const RANKS = { red: "Slifer Red", yellow: "Ra Yellow", blue: "Obelisk Blue", teacher: "Teacher", other: "Other" };
  const NOBODY = 50;                                                                  // who lends what is missing until the author chooses
  const TIMES = Array.from({ length: 73 }, (_, i) => { const m = 345 + 15 * i; return `${String(Math.floor(m / 60)).padStart(2, "0")}:${String(m % 60).padStart(2, "0")}`; });
  let change = false;                                                                    // a character of the game, not one of his own
  let host, start, rows = [], face = null, figure = null, looks = { faces: {} }, walks = null, timer = 0, dirty = false, dressed = false;          // rows: [[place]] tables

  function toToml(person) {
    const value = (v) => (typeof v === "string" ? JSON.stringify(v).replace(/\u007f/g, "\\u007f") : Array.isArray(v) ? `[${v.map(value).join(", ")}]` : String(v)), lines = [];
    ["schema", "id", "name", "changes", "page", "rank", "like", "like_name", "open", "parts", "from", "to", "profile", ...TFPatch.PEOPLE_SAY].forEach((k) => { if (person[k] !== undefined) { lines.push(k + " = " + value(person[k])); } });
    if (Object.keys(person.team || {}).length) { lines.push("", "[team]", ...Object.entries(person.team).map(([k, v]) => k + " = " + value(v))); }
    (person.way || []).forEach((w) => { lines.push("", "[[way]]", ...["kind", "number", "id", "sandwich", "name", "count", "keep", "amount", "least", "event", "result", "ask", "answers", "right", "wrong", "words"].filter((k) => w[k] !== undefined).map((k) => k + " = " + value(w[k]))); });
    if (Object.keys(person.sandwiches || {}).length) { lines.push("", "[sandwiches]", ...Object.entries(person.sandwiches).map(([k, v]) => k + " = " + value(v))); }
    (person.line || []).forEach((l) => { lines.push("", "[[line]]", ...["say", "moment", "friendship", "name", "room", "parts", "from", "to", "after", "result", "not", "worn"].filter((k) => l[k] !== undefined).map((k) => k + " = " + value(l[k]))); });
    (person.place || []).forEach((p) => { lines.push("", "[[place]]", ...["from", "days", "name", "room", "x", "z", "dir", "walk", "say"].filter((k) => p[k] !== undefined).map((k) => k + " = " + value(p[k]))); });
    return lines.join("\n") + "\n";
  }
  /* Those with an errand in the story, which their talks would bring along: not offered, but kept where one is chosen already. */
  const BUSY = [45, 46, 58, 59, 60, 85];
  /* Those who can lend their model, or those that can be changed, by name. */
  const lenders = (test = change ? TFPatch.ofGame : TFPatch.canLend) => (typeof TF_GAME_LISTS === "undefined" ? "" : TF_GAME_LISTS).split(/\r?\n/).map((l) => /^character (\d+) (.+)$/.exec(l)).filter((m) => m && test(Number(m[1]))).map((m) => [Number(m[1]), m[2].trim()]).sort((a, b) => a[1].localeCompare(b[1]) || a[0] - b[0]);

  // ---- what he says: a line is a phrase
  const SAYS = [["first", "The first time you meet, before anything else"], ["talk", "When you talk to him, where the timetable has nothing"], ["partner", "When you ask him to be your partner"], ["joined", "If he duels you for that first: when you beat him"], ["gift", "When you offer him a card, or a sandwich he does not take"], ["challenge", "When you challenge him"], ["accept", "Part 2: you accept his number of medals"], ["refuse", "Part 2: you say no"], ["beaten", "After you beat him"], ["won", "After he beats you"], ["draw", "After a draw"]];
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
  /* For page 1, by friendship: the table of dialogues when it has no line yet. */
  const READY_FRIEND = [[[1, 3], ["Hi. You're {player}, aren't you?", "Do you need something?", "I don't really know you yet, but you look like a good duelist."]], [[4, 6], ["Hey, {player}! I was just thinking about our last duel.", "It's always fun to talk to you.", "Let's look at each other's Decks one of these days!"]],
    [[7, 9], ["{player}! You always cheer me up.", "I'm really glad that we're friends.", "Whatever happens, you can count on me, {player}."]]];
  const READY_TASTE = { favourite: ["My favourite! How did you know? Thank you, {player}!"], loves: ["I love this one! Thank you so much!"], enjoys: ["Oh, this is really good. Thanks!"], likes: ["Thanks! I like it."], soso: ["It's not bad. Thanks."], dislikes: ["Hmm... this isn't really for me."], hates: ["Ugh! I can't stand this one!"] };
  /* Into what is empty only. Returns how many moments and hours got some. */
  function fillReady() {
    const name = $("w-name").value.trim() || "me", rank = $("w-rank").value, put = (list) => list.map((t) => t.replace("{name}", name));
    let n = 0;
    SAYS.forEach(([k]) => { if (!(says[k] || []).length) { says[k] = put([...((READY_RANK[rank] || {})[k] || []), ...READY[k]]); n += 1; } });
    if (page() === 1) {
      TFPatch.TASTES.forEach((k) => { if (!(says[k] || []).length) { says[k] = [...READY_TASTE[k]]; n += 1; } });
      if (!lines.length) { READY_FRIEND.forEach(([friendship, list]) => put(list).forEach((say) => lines.push({ say, friendship: [...friendship] }))); n += 1; }
    }
    rows.filter((r) => r.room && !(r.say || []).length).forEach((r) => { r.say = put(READY_HOUR.filter(([from]) => from <= r.from).pop()[1]); n += 1; });
    return n;
  }
  const LONG = 200;
  /* His expression for one phrase: 0 is his normal face. Those without a picture say so. */
  const moodWords = ([n, , label]) => label + (looks.faces[n] ? "" : " (no picture)");
  function moodSelect(face, set) {
    const s = make("select", { className: "w-mood", ariaLabel: "Expression", onchange: () => { set(Number(s.value)); changed(); } }, make("option", { value: "0", textContent: "Normal face" }), ...TFLooks.FACES.map((f) => make("option", { value: f[0], textContent: moodWords(f) })));
    s.value = String(face);
    return s;
  }
  const drawMoods = () => $("person").querySelectorAll(".w-mood option").forEach((o) => { const f = TFLooks.FACES.find(([n]) => n === Number(o.value)); if (f) { o.textContent = moodWords(f); } });
  /* A list of phrases, each with its expression. Enter begins the next one, and some lines that are pasted are as many phrases. */
  function area(words, list, onchange) {
    const box = make("div", { className: "w-phrases", role: "group", ariaLabel: words });
    let all = (list || []).map((t) => TFLooks.mood(t));
    const tell = () => { onchange(all.filter(([, t]) => t.trim()).map(([face, t]) => TFLooks.withMood(face, t.trim()))); changed(); };
    function show(at) {
      if (!all.length) { all.push([0, ""]); }
      box.replaceChildren(...all.map((one, i) => {
        const text = make("textarea", { rows: 1, value: one[1], ariaLabel: `${words}: phrase ${i + 1}`, placeholder: "What he says" });
        text.oninput = () => {
          const parts = text.value.split("\n");
          one[1] = parts[0];
          if (parts.length > 1) { const more = parts.slice(1).filter((t, k, l) => t.trim() || (k === l.length - 1 && l.length === 1)); all.splice(i + 1, 0, ...more.map((t) => [0, t])); show(i + more.length); }
          tell();
        };
        return make("div", { className: "w-one" }, moodSelect(one[0], (n) => { one[0] = n; tell(); }), text, make("button", { type: "button", className: "ghost", textContent: "Remove", ariaLabel: `Remove phrase ${i + 1}`, disabled: all.length === 1 && !one[1], onclick: () => { all.splice(i, 1); tell(); show(Math.max(0, i - 1)); } }));
      }), make("button", { type: "button", className: "ghost", textContent: "+ Another phrase", onclick: () => { all.push([0, ""]); show(all.length - 1); } }));
      if (at !== undefined) { const next = box.querySelectorAll("textarea")[at]; next.focus(); watch({ type: "focusin", target: next }); }
    }
    show();
    return box;
  }
  let says = {};                                                                      // moment -> phrases
  function drawSays() { $("w-says").replaceChildren(...SAYS.map(([key, words]) => make("div", { className: "w-phrases" }, make("span", { className: "w-words", textContent: words }), area(words, says[key], (list) => { says[key] = list; drawLent(); })))); }

  // ---- page 1: what he likes, and the table of dialogues
  /* One of the game: with a figure and a page of text up to number 40, else as those of page 3. */
  const page = () => (change ? (Number($("w-like").value) < 41 ? 2 : 3) : Number($("w-page").value));
  const SANDWICHES = ["Curry", "Fried noodles", "Croquette", "Cheese", "Egg", "Ham", "Hamburger", "Sausage", "Chicken", "Steak", "Chestnut", "Bean paste", "Jam", "Cream", "Chocolate", "Spicy curry", "Spicy fish eggs", "Hot pepper", "Kimchi", "Hottest pepper", "Lettuce", "Carrot", "Tomato", "Goya", "Best salad", "Grape", "Pineapple", "Tangerine", "Melon", "Durian", "Sardine", "Mackerel", "Salmon", "Fried shrimp", "Lobster", "Strong cheese", "Garlic", "Fermented beans", "Gyoza", "Rice ball", "Ramen", "Soba", "Tofu", "The cook's", "Foie gras", "Truffle", "Caviar", "", "Nothing inside", "Golden egg"];
  const TASTE = { favourite: ["His favourite", "+1000"], loves: ["Loves", "+500"], enjoys: ["Likes a lot", "+250"], likes: ["Likes", "+100"], soso: ["So-so", "+50"], dislikes: ["Does not like", "-50"], hates: ["Hates", "-500"] };
  let taste = {}, held = 0, lines = [];                                               // number of a sandwich -> group (else likes); the one taken; the table
  function put(n, group) { if (group === "likes") { delete taste[n]; } else { taste[n] = group; } held = 0; changed(); drawTaste(); }
  function drawTaste() {
    $("w-taste").replaceChildren(...TFPatch.TASTES.map((g) => {
      const here = SANDWICHES.map((name, i) => [i + 1, name]).filter(([n, name]) => name && (taste[n] || "likes") === g);
      const box = make("div", { className: "w-group", ondragover: (e) => { e.preventDefault(); }, ondrop: (e) => { e.preventDefault(); const n = Number(e.dataTransfer.getData("text/plain")); if (SANDWICHES[n - 1]) { put(n, g); } } },
        make("header", {}, make("b", { textContent: TASTE[g][0] }), make("span", { className: "muted", textContent: TASTE[g][1] }), ...(held && (taste[held] || "likes") !== g ? [make("button", { type: "button", textContent: "Put here", ariaLabel: `Put ${SANDWICHES[held - 1]} in: ${TASTE[g][0]}`, onclick: () => put(held, g) })] : [])),
        make("div", { className: "w-chips" }, ...here.map(([n, name]) => make("button", { type: "button", draggable: true, className: "w-chip", textContent: name, ariaPressed: String(held === n), onclick: () => { held = held === n ? 0 : n; drawTaste(); }, ondragstart: (e) => { e.dataTransfer.setData("text/plain", String(n)); } }))),
        make("div", { className: "w-phrases" }, make("span", { className: "w-words", textContent: "What he answers" }), area("What he answers: " + TASTE[g][0], says[g], (list) => { says[g] = list; })));
      box.dataset.group = g;
      return box;
    }));
  }

  // ---- how he becomes the partner of the player: TFEvents.ofCharacter makes a scene of it
  const WAYS = [["card", "Give him a card", { count: 1 }], ["show", "Show him a card", { count: 1, keep: true }], ["sandwich", "Give him a sandwich", { sandwich: 1, count: 1 }], ["money", "Pay him", { amount: 1000 }], ["duel", "Beat him in a duel", {}], ["question", "Answer his question", { ask: "", answers: ["", ""], right: 1 }], ["friendship", "Be his friend", { least: 4 }], ["won", "Have won duels against him", { least: 3 }], ["event", "After an event of yours", {}]];
  const TEAM = [["asks", "What he says first: what he wants"], ["missing", "When something is missing"], ["duel", "Before the duel"], ["lost", "When the player loses it"], ["yes", "When he becomes the partner"]];
  const wayOf = (w) => (w.kind === "card" && w.keep ? "show" : w.kind), cardsOf = () => (host.cards ? host.cards() : []), GAME = typeof TF_GAME_CARDS === "undefined" ? new Map() : (TF_GAME_CARDS.live = TF_GAME_CARDS.live || new Map(TF_GAME_CARDS));
  let ways = [], team = {};
  function drawTeam() {
    const field = (props, set) => { const e = make("input", props); e.oninput = () => { set(e.value); changed(); }; return e; }, many = (w, label = "How many") => make("label", {}, label, field({ type: "number", min: 1, max: 99, value: w.count || 1 }, (v) => { w.count = Math.max(1, Math.min(99, Math.round(Number(v)) || 1)); }));
    const parts = {
      card: (w) => {
        const e = make("input", { type: "text", ariaLabel: "Card", placeholder: "Name of the card", value: w.id !== undefined ? (cardsOf().find((c) => c.id === w.id) || { name: w.id }).name : w.number ? `${GAME.get(w.number) || "Card"} (${w.number})` : "" });
        e.setAttribute("list", "w-cards");
        e.onchange = () => {
          const t = e.value.trim(), own = cardsOf().find((c) => c.name === t), m = /\((\d{4})\)$/.exec(t), n = m ? Number(m[1]) : ([...GAME].find(([, name]) => name.toLowerCase() === t.toLowerCase()) || [])[0];
          ["id", "number", "name"].forEach((k) => delete w[k]);
          if (own) { w.id = own.id; w.name = own.name; } else if (n) { w.number = n; w.name = GAME.get(n).slice(0, 64); }
          changed(); drawTeam();
        };
        return [make("label", {}, "Card", e), many(w, w.keep ? "Copies he has to have" : "Copies")];
      },
      sandwich: (w) => { const s = make("select", { ariaLabel: "Sandwich", onchange: () => { w.sandwich = Number(s.value); w.name = SANDWICHES[w.sandwich - 1]; changed(); } }, ...SANDWICHES.map((n, i) => [i + 1, n]).filter(([, n]) => n).map(([v, textContent]) => make("option", { value: v, textContent }))); s.value = String(w.sandwich); return [make("label", {}, "Sandwich", s), many(w)]; },
      money: (w) => [make("label", {}, "DP", field({ type: "number", min: 1, max: 60000, step: 100, value: w.amount }, (v) => { w.amount = Math.round(Number(v)); }))],
      duel: () => [make("p", { className: "help", textContent: "With the deck he has that day. What he gets is given after it." })],
      friendship: (w) => [make("label", {}, "From level", field({ type: "number", min: 1, max: 9, value: w.least }, (v) => { w.least = Math.round(Number(v)); })), ...(page() !== 1 ? [make("p", { className: "help", textContent: "Only those of page 1 become friends by sandwiches and duels; for the others an event can give the points." })] : [])],
      won: (w) => [make("label", {}, "Duels", field({ type: "number", min: 1, max: 9999, value: w.least }, (v) => { w.least = Math.round(Number(v)); }))],
      event: (w) => { const s = make("select", { ariaLabel: "Event", onchange: () => { if (s.value) { w.event = s.value; } else { delete w.event; } changed(); } }, ...[["", "Choose…"], ...events.map((e) => [e.id, e.name]), ...(w.event && !events.some((e) => e.id === w.event) ? [[w.event, w.event]] : [])].map(([value, textContent]) => make("option", { value, textContent }))); s.value = w.event || ""; return [make("label", {}, "Event", s)]; },
      question: (w) => [make("label", { className: "w-wide" }, "What he asks", field({ type: "text", maxLength: 200, value: w.ask }, (v) => { w.ask = v; })),
        ...w.answers.map((a, i) => make("div", { className: "w-answer" }, make("label", { className: "check" }, make("input", { type: "radio", name: "right-" + ways.indexOf(w), checked: w.right === i + 1, onchange: () => { w.right = i + 1; changed(); } }), "Right"), field({ type: "text", maxLength: 40, value: a, ariaLabel: `Answer ${i + 1}`, placeholder: `Answer ${i + 1}` }, (v) => { w.answers[i] = v; }),
          w.answers.length > 2 ? make("button", { type: "button", className: "ghost", textContent: "Remove", ariaLabel: `Remove answer ${i + 1}`, onclick: () => { w.answers.splice(i, 1); if (w.right > w.answers.length || w.right > i + 1) { w.right = Math.max(1, w.right - 1); } changed(); drawTeam(); } }) : "")),
        ...(w.answers.length < 5 ? [make("button", { type: "button", className: "ghost", textContent: "Another answer", onclick: () => { w.answers.push(""); changed(); drawTeam(); } })] : []),
        make("label", { className: "w-wide" }, "When the answer is wrong", field({ type: "text", maxLength: 200, value: w.wrong || "", placeholder: "No... that is not it." }, (v) => { if (v.trim()) { w.wrong = v; } else { delete w.wrong; } }))],
    };
    $("w-ways").replaceChildren(...ways.map((w, i) => make("li", { className: "w-way" }, make("header", {}, make("b", { textContent: WAYS.find(([k]) => k === wayOf(w))[1] }), make("button", { type: "button", className: "ghost", textContent: "Remove", ariaLabel: "Remove: " + WAYS.find(([k]) => k === wayOf(w))[1], onclick: () => { ways.splice(i, 1); changed(); drawTeam(); } })), make("div", { className: "w-way-parts" }, ...parts[w.kind](w)))));
    $("w-way-add").replaceChildren(make("option", { value: "", textContent: "+ Add a way" }), ...WAYS.filter(([k]) => k !== "duel" || !ways.some((w) => w.kind === "duel")).map(([value, textContent]) => make("option", { value, textContent })));
    $("w-way-add").disabled = ways.length >= (team.join === "one" ? 4 : 8);
    $("w-join-row").hidden = ways.length < 2;
    $("w-join").value = team.join || "all";
    const due = ways.some((w) => wayOf(w) === "card" || w.kind === "sandwich" || w.kind === "money") || (team.join === "one" && ways.length > 1), asked = ways.some((w) => !["duel", "question"].includes(w.kind)), duel = ways.some((w) => w.kind === "duel");
    const usual = { asks: due ? "Bring me a card I like, and we have a deal." : "", missing: "Come back when you are ready.", duel: "Show me what you can do. Let's duel!", lost: "Not yet. Try again another day!", yes: "All right. From today we're partners!" };
    $("w-team").replaceChildren(...(ways.length ? TEAM.filter(([k]) => (k === "asks" ? due : k === "missing" ? asked : k === "duel" || k === "lost" ? duel : true)).map(([k, words]) => {
      let [face, said] = TFLooks.mood(team[k] || "");
      const keep = () => { if (said.trim()) { team[k] = TFLooks.withMood(face, said); } else { delete team[k]; } };
      return make("div", { className: "w-phrases" }, make("span", { className: "w-words", textContent: words }), make("div", { className: "w-one" }, moodSelect(face, (n) => { face = n; keep(); }), field({ type: "text", maxLength: 200, value: said, placeholder: usual[k], ariaLabel: words }, (v) => { said = v; keep(); })));
    }) : []));
    $("w-cards").replaceChildren(...[...cardsOf().map((c) => c.name), ...[...GAME].map(([n, name]) => `${name} (${n})`)].map((value) => make("option", { value })));
  }
  /* What is missing in a way, or "". */
  function wrongWay() {
    for (const w of ways) {
      const at = `Partner, "${WAYS.find(([k]) => k === wayOf(w))[1]}": `;
      if (w.kind === "card" && w.id === undefined && !w.number) { return at + "choose the card."; }
      if (w.kind === "event" && !w.event) { return at + "choose the event."; }
      if (w.kind === "question" && (!w.ask.trim() || w.answers.some((a) => !a.trim()))) { return at + "write what he asks and every answer."; }
    }
    return "";
  }

  const MONTHS = ["May", "June", "July", "August", "September", "October", "November", "December"], LAST = [31, 30, 31, 31, 30, 31, 30, 31];
  const PERIODS = [["", "Always"], ...[1, 2, 3].map((n) => ["p" + n, "Part " + n]), ...MONTHS.map((m, i) => ["m" + i, m])];
  const periodOf = (l) => (l.parts && l.parts.length === 1 && !l.from && !l.to ? "p" + l.parts[0] : !l.parts && (l.from || l.to) ? "m" + LAST.findIndex((d, i) => l.from === String(i + 5).padStart(2, "0") + "-01" && l.to === String(i + 5).padStart(2, "0") + "-" + d) : l.parts ? "x" : "");
  function setPeriod(l, v) {
    if (v === "x" || v === "m-1") { return; }                                          // days that only the file can say: they stay
    ["parts", "from", "to"].forEach((k) => delete l[k]);
    if (v[0] === "p") { l.parts = [Number(v[1])]; }
    if (v[0] === "m") { const i = Number(v.slice(1)), m = String(i + 5).padStart(2, "0"); l.from = m + "-01"; l.to = m + "-" + LAST[i]; }
  }
  /* The rooms that have a name: a phrase holds in the whole room, wherever he stands. */
  function rooms() {
    const all = new Map();
    [...rows, ...lines, ...TFRoom.ROOMS.map(([room, name]) => ({ room, name }))].filter((p) => p.room).forEach((p) => { if (!all.has(p.room)) { all.set(p.room, p.name || "Room " + p.room); } });
    return [...all].sort((a, b) => a[1].localeCompare(b[1]));
  }
  const levels = (l) => (l.friendship ? l.friendship.join("-") : ""), WHEN = () => [["talk", "Talk"], ...SAYS.filter(([k]) => k !== "talk").map(([k, words]) => [k, { first: "First meeting", partner: "Be my partner", joined: "Now partners", gift: "A present", challenge: "Challenge", accept: "Medals: yes", refuse: "Medals: no", beaten: "You beat him", won: "He beat you", draw: "Draw" }[k] || words])];
  const SHOWN = 200, OUTCOMES = [["seen", "has happened"], ["not seen", "has not happened"], ["won", "won"], ["not won", "not won"], ["lost", "lost"], ...[1, 2, 3, 4, 5].map((n) => ["answer " + n, "answer " + n])];
  let events = [];                                         // those of the author: { id, name }
  const wornOf = (l) => (TFStyles.all().find((x) => x.id === l.worn) || { name: "" }).name;
  function drawLines() {
    const known = rooms(), option = ([value, textContent]) => make("option", { value, textContent });
    const f = { level: $("w-by-level").value, room: $("w-by-room").value, period: $("w-by-period").value, text: $("w-by-text").value.trim().toLowerCase() };
    $("w-by-room").replaceChildren(...[["", "Every place"], ...known].map(option)); $("w-by-room").value = known.some(([n]) => String(n) === f.room) ? f.room : "";
    const some = lines.filter((l) => (!f.level || (l.friendship && l.friendship[0] <= Number(f.level) && l.friendship[1] >= Number(f.level))) && (!f.room || String(l.room) === f.room) && (!f.period || periodOf(l) === f.period) && (!f.text || l.say.toLowerCase().includes(f.text)));
    const select = (l, label, list, value, set) => { const s = make("select", { ariaLabel: label, onchange: () => { set(s.value); changed(); } }, ...list.map(option)); s.value = value; return s; };
    $("w-lines").replaceChildren(...some.slice(0, SHOWN).map((l) => {
      let [face, words] = TFLooks.mood(l.say);
      const keep = () => { l.say = TFLooks.withMood(face, words); changed(); }, say = make("input", { type: "text", value: words, maxLength: LONG, ariaLabel: "Phrase", placeholder: "What he says", oninput: () => { words = say.value; keep(); } });
      const level = (i) => select(l, i ? "Friendship to" : "Friendship from", [["", "Any"], ...Array.from({ length: 9 }, (_, k) => [k + 1, k + 1])], l.friendship ? String(l.friendship[i]) : "", (v) => {
        if (!v) { delete l.friendship; } else { const n = Number(v), old = l.friendship || [n, n]; l.friendship = i ? [Math.min(old[0], n), n] : [n, Math.max(old[1], n)]; }
        drawLines();
      });
      const at = periodOf(l), odd = at === "x" || at === "m-1";
      return make("tr", {}, make("td", {}, level(0), " to ", level(1)),
        make("td", {}, select(l, "Place", [["", "Everywhere"], ...known], String(l.room || ""), (v) => { if (v) { l.room = Number(v); l.name = known.find(([n]) => String(n) === v)[1]; } else { delete l.room; delete l.name; } })),
        make("td", {}, select(l, "Period", odd ? [...PERIODS, [at, "Other days"]] : PERIODS, at, (v) => setPeriod(l, v))),
        make("td", {}, select(l, "Moment", WHEN(), l.moment || "talk", (v) => { if (v === "talk") { delete l.moment; } else { l.moment = v; } })),
        make("td", {}, select(l, "After the event", [["", "Any time"], ...events.map((x) => [x.id, x.name]), ...(l.after && !events.some((x) => x.id === l.after) ? [[l.after, l.after]] : [])], l.after || "", (v) => { if (v) { l.after = v; } else { delete l.after; delete l.result; delete l.not; } drawLines(); }),
          l.after ? select(l, "What happened in it", OUTCOMES, (l.not ? "not " : "") + (l.result || "seen"), (v) => { if (v.startsWith("not ")) { l.not = true; } else { delete l.not; } l.result = v.replace(/^not /, ""); }) : ""),
        make("td", {}, select(l, "What the player wears", [["", "Anything"], ...TFStyles.all().map((x) => [x.id, x.name]), ...(l.worn && !wornOf(l) ? [[l.worn, l.worn]] : [])], l.worn || "", (v) => { if (v) { l.worn = v; } else { delete l.worn; } })),
        make("td", { className: "w-has-moods" }, moodSelect(face, (n) => { face = n; keep(); })),
        make("td", { className: "w-phrase" }, say),
        make("td", {}, make("button", { type: "button", className: "ghost", textContent: "Remove", ariaLabel: "Remove this phrase", onclick: () => { lines = lines.filter((x) => x !== l); changed(); drawLines(); } })));
    }));
    $("w-count").textContent = !lines.length ? "No phrases yet." : some.length === lines.length && lines.length <= SHOWN ? `${lines.length} ${lines.length === 1 ? "phrase" : "phrases"}.` : `${Math.min(some.length, SHOWN)} of ${lines.length} phrases shown.`;
  }
  /* The table as a spreadsheet has it: a row for each phrase, tabs between the columns. */
  const COLUMNS = ["Friendship", "Place", "Period", "Moment", "Phrase"];
  const afterOf = (l) => (l.after ? `${(events.find((x) => x.id === l.after) || { name: l.after }).name}: ${OUTCOMES.find(([k]) => k === (l.not ? "not " : "") + (l.result || "seen"))[1]}` : "");      // a sixth column, when there is one that follows an event; a seventh for what the player wears
  const copyText = () => [[...COLUMNS, ...(lines.some((l) => l.after || l.worn) ? ["After"] : []), ...(lines.some((l) => l.worn) ? ["Worn"] : [])], ...lines.map((l) => [levels(l), l.room ? l.name || "Room " + l.room : "", (PERIODS.find(([k]) => k && k === periodOf(l)) || ["", ""])[1], l.moment ? WHEN().find(([k]) => k === l.moment)[1] : "Talk", l.say.replace(/\s+/g, " "), ...(l.after || l.worn ? [afterOf(l)] : []), ...(l.worn ? [wornOf(l)] : [])])].map((r) => r.join("\t")).join("\n");
  /* Returns { good: [line], bad: [text] }. A cell in quotes can hold a tab or a new line, as spreadsheets write them. */
  function readTable(text) {
    const cells = [[]], good = [], bad = [], split = text.includes("\t") ? "\t" : text.includes(";") ? ";" : ",", low = (s) => s.trim().toLowerCase();
    for (let i = 0, cell = "", quoted = false; i <= text.length; i++) {
      const c = text[i];
      if (quoted && c !== undefined) { if (c !== '"') { cell += c; } else if (text[i + 1] === '"') { cell += '"'; i++; } else { quoted = false; } continue; }
      if (c === '"' && !cell) { quoted = true; continue; }
      if (c === "\r") { continue; }
      if (c === split || c === "\n" || c === undefined) { cells[cells.length - 1].push(cell.replace(/\s+/g, " ").trim()); cell = ""; if (c === "\n") { cells.push([]); } continue; }
      cell += c;
    }
    const known = rooms(), all = ["", "all", "any", "tutte", "tutti", "sempre", "always", "everywhere", "ovunque"];
    cells.forEach((r, i) => {
      if (!r.some(Boolean) || (i === 0 && /^(friendship|amicizia)$/i.test(r[0]))) { return; }
      const fail = (why) => bad.push(`Row ${i + 1}: ${why}`), [level = "", place = "", period = "", moment = ""] = r, event = split === "\t" && events.flatMap((x) => OUTCOMES.map(([k]) => ({ after: x.id, result: k.replace(/^not /, ""), ...(k.startsWith("not ") ? { not: true } : {}) }))).find((x) => r[5] && low(afterOf(x)) === low(r[5])), wears = split === "\t" && r[6] && TFStyles.all().find((x) => low(x.name) === low(r[6])), say = r.slice(4, event || wears ? 5 : undefined).join(split === "\t" ? " " : split).trim(), l = { say, ...(event || {}), ...(wears ? { worn: wears.id } : {}) };
      if (!say) { fail("no phrase in the fifth column."); return; }
      if (TFLooks.mood(say)[1].length > LONG) { fail(`the phrase has ${say.length} characters, ${LONG} at most.`); return; }
      if (!all.includes(low(level))) {
        const m = /^([1-9])(?:\s*[-\u2013]\s*(10|[1-9]))?$/.exec(level.trim()), top = m && Math.min(9, Number(m[2] || m[1]));
        if (!m || top < Number(m[1])) { fail(`friendship "${level}" is not a level such as 4 or 4-8.`); return; }
        l.friendship = [Number(m[1]), top];
      }
      if (!all.includes(low(place))) {
        const room = known.find(([, name]) => low(name) === low(place));
        if (!room) { fail(`the place "${place}" is not saved. Save it in the game first.`); return; }
        [l.room, l.name] = room;
      }
      if (!all.includes(low(period))) {
        const p = PERIODS.find(([, name]) => low(name) === low(period));
        if (!p) { fail(`the period "${period}" is not Part 1 to 3 or a month.`); return; }
        setPeriod(l, p[0]);
      }
      if (low(moment) && low(moment) !== "talk") {
        const w = WHEN().find(([k, name]) => low(name) === low(moment) || k === low(moment));
        if (!w) { fail(`the moment "${moment}" is not in the list.`); return; }
        l.moment = w[0];
      }
      good.push(l);
    });
    return { good, bad };
  }
  function drawPage() {
    const n = page();
    drawLent();
    $("w-large").hidden = n === 3;
    $("person").classList.toggle("no-figure", n === 3);
    $("w-friend").hidden = n !== 1;
    $("w-dialogues").hidden = n !== 1 && !change && !lines.length;
    $("w-page-help").textContent = ["", "Page 1: he can become your friend. He takes sandwiches, and what he says changes with the friendship.", "Page 2: a big figure and a text about him, and what he says changes with the place.", "Page 3: a student like many others, with a portrait only."][n];
  }

  // ---- the timetable: a line for each hour, and the room of the chosen one (event_stage.js) where he is put with the mouse
  const NO_DISC = "Add your disc first (at the end of this page): the example is taken from it.";
  const order = (a, b) => (a.from < b.from ? -1 : a.from > b.from ? 1 : (a.days || "all") < (b.days || "all") ? -1 : 1);
  let map = null, here = null;                                                        // the chosen line
  const standing = { only: 1, people: () => [], used: () => 0, name: () => $("w-name").value.trim() || "He", look: () => Promise.resolve(null), model: () => Number($("w-like").value) || NOBODY, sheet: () => looks.sheet || null,
    state: () => ({ at: new Map(here && here.room ? [[1, { x: here.x, z: here.z, dir: here.dir }]] : []), way: null }), walk() {}, leave() {}, speak() {}, setArea() {},
    area: () => (here && here.room && here.walk ? [here.x - here.walk, here.z - here.walk, here.x + here.walk, here.z + here.walk] : null),       // the cells he walks on
    stand(who, to) { if (here) { Object.assign(here, { x: to.x, z: to.z }); delete here.fresh; changed(); map.draw(); } },
    turn() { if (here && here.room) { here.dir = ((here.dir | 1) + 2) % 8; changed(); map.draw(); } },                          // those who stand on the map have four directions
    ready(room) { if (here && here.fresh) { Object.assign(here, TFRoom.middle(room)); delete here.fresh; } } };
  /* A room was chosen: he is in the middle of it until he is moved. */
  function enter(r, room) {
    ["room", "x", "z", "dir", "name", "fresh"].forEach((k) => delete r[k]);
    if (room) { Object.assign(r, { name: TFRoom.nameOf(room), room, ...TFRoom.middle(TFRoom.blank()), dir: 1, fresh: true }); } else { delete r.walk; delete r.say; }
  }
  function choose(r) {
    here = r && rows.includes(r) ? r : null;
    $("w-rows").querySelectorAll("li").forEach((li) => li.classList.toggle("on", li.tfRow === here));
    $("w-map").hidden = !rows.length;
    $("w-map-none").textContent = here && !here.room ? "At this hour he is nowhere. Choose a room in the line." : "Choose an hour.";
    $("w-map-at").textContent = here && here.room ? `${here.from}, ${here.name || TFRoom.nameOf(here.room)}` : "";
    map.room(here ? here.room || 0 : 0);
  }
  function draw() {
    const select = (list, value, label, onchange) => { const s = make("select", { ariaLabel: label, onchange: () => { onchange(s.value); changed(); draw(); } }, ...list.map(([v, t]) => make("option", { value: v, textContent: t }))); s.value = value; return s; };
    rows.sort(order);
    $("w-rows").replaceChildren(...rows.map((r) => {
      const walk = make("input", { type: "checkbox", checked: r.walk > 0, disabled: !r.room, onchange: () => { if (walk.checked) { r.walk = 2; } else { delete r.walk; } changed(); map.draw(); } });
      const known = TFRoom.ROOMS.some(([n]) => n === r.room) || !r.room ? [] : [[r.room, r.name || "Room " + r.room]], take = (e) => { if (here !== r && !e.target.closest(".ghost")) { choose(r); } };
      const li = make("li", { onclick: take }, select(TIMES.map((t) => [t, t]), r.from, "From", (v) => { r.from = v; here = r; }),
        select([["all", "Every day"], ["week", "Monday to Saturday"], ["sunday", "Sunday"]], r.days || "all", "Days", (v) => { r.days = v; }),
        select([["", "Nowhere"], ...known, ...TFRoom.ROOMS.map(([n, name]) => [n, r.room === n && r.name ? r.name : name])], String(r.room || ""), "Room", (v) => { enter(r, Number(v)); here = r; }),
        make("label", { className: "check" }, walk, "Walks around"),
        make("button", { type: "button", className: "ghost", textContent: "Remove", ariaLabel: `Remove ${r.from}`, onclick: () => { rows = rows.filter((x) => x !== r); changed(); draw(); } }),
        ...(r.room ? [make("div", { className: "w-say w-phrases" }, make("span", { className: "w-words", textContent: "What he says here" }), area("What he says here", r.say, (list) => { if (list.length) { r.say = list; } else { delete r.say; } }))] : []));
      li.addEventListener("focusin", take);
      li.tfRow = r;
      return li;
    }));
    $("w-none").hidden = rows.length > 0;
    choose(rows.includes(here) ? here : rows[0]);
  }

  // ---- what of him is his, and what is taken from somebody of the game
  function drawLent() {
    if (change) { return; }
    const who = lenders().find(([n]) => n === Number($("w-like").value)), name = who ? who[1] : "", films = videos ? SCENES.filter(([k]) => videos.has(k)).length : 0, every = videos && (videos.has("other") || films === SCENES.length);
    const words = SAYS.filter(([k]) => (says[k] || []).length).length, row = (what, mine, text) => make("tr", {}, make("th", { scope: "row", textContent: what }), make("td", { className: mine ? "mine" : "", textContent: text }));
    $("w-lent").replaceChildren(
      row("Face", face, face ? "Yours" : `The one of ${name}`),
      row("On the map", looks.sheet, looks.sheet ? "Your walking figure" : `The figure of ${name}`),
      ...(page() < 3 ? [row("In the talks", figure, figure ? "Your big figure" : "No figure"), row("On his page", looks.faces[TFLooks.PAGE] || figure, looks.faces[TFLooks.PAGE] ? "Yours" : figure ? "Your big figure of the talks" : "No figure")] : []),
      row("Scenes of a duel", every, every ? "Your videos" : films ? `${films} of your videos, the other scenes with ${name}` : `The model and the voice of ${name}`),
      row("Words", words === SAYS.length, words === SAYS.length ? "Yours" : words ? `Yours, and those of ${name} for ${SAYS.length - words} moments without a phrase` : `Those of ${name}`));
  }

  // ---- the pictures, drawn as platform/web/ui/lib/characters.js does
  async function drawPicture(what, canvas, none) {
    const c = $(canvas), g = c.getContext("2d");
    g.clearRect(0, 0, c.width, c.height);
    $(none).hidden = !what;
    if (!what) { return true; }
    try {
      const image = await createImageBitmap(new Blob([what.bytes], { type: what.type })), k = Math.min(c.width / image.width, c.height / image.height), w = image.width * k, h = image.height * k;
      g.imageSmoothingQuality = "high";
      g.drawImage(image, (c.width - w) / 2, c.height - h, w, h);
      return true;
    } catch (e) { return false; }
  }
  async function drawFace() {
    const c = $("w-face"), g = c.getContext("2d"), mine = face;
    $("w-no-face").hidden = !mine;
    drawLent();
    g.clearRect(0, 0, c.width, c.height);
    if (!mine) { return true; }
    try { const image = await TFLooks.open(mine); if (face === mine) { g.clearRect(0, 0, c.width, c.height); g.imageSmoothingQuality = "high"; TFLooks.drawFace(g, image, 0, 0, c.width, c.height); } return true; } catch (e) { return false; }
  }
  /* The big figure the game has of the one that is changed. */
  const ofDisc = async () => { const one = (await TFDisc.busts()).find(([n]) => n === Number($("w-like").value)), b = one && await TFDisc.bust(one[1]).catch(() => null); return b ? TFView.bust(b) : null; };
  async function drawFigure() {
    drawStage(); drawLent(); drawFaces();
    const good = await drawPicture(figure, "w-figure", "w-no-figure"), his = change && !figure && await ofDisc().catch(() => null);
    if (his && !figure) { $("w-figure").getContext("2d").drawImage(his, 112, 16, 256, 256, 0, 0, 168, 168); }
    return good;
  }
  /* His walking figure goes around in the form; without one of his own, the one that the game takes for him. */
  let steps = 0;
  function drawWalk() {
    const c = $("w-sheet"), g = c.getContext("2d");
    g.clearRect(0, 0, c.width, c.height);
    if (!walks) { return; }
    g.imageSmoothingEnabled = false;
    const still = matchMedia("(prefers-reduced-motion: reduce)").matches;
    g.drawImage(still ? walks(1) : walks([1, 3, 5, 7][Math.floor(steps / 12) % 4], steps % 12 > 5 ? steps % 6 : undefined), 0, 0, 102, 192);
  }
  async function drawSheet() {
    const mine = looks.sheet;
    $("w-no-sheet").hidden = !mine;
    drawLent();
    if (map) { map.forget(); map.draw(); }
    clearInterval(timer);
    walks = null;
    drawWalk();
    if (!mine) {
      const lent = await TFDisc.sprite(Number($("w-like").value) || NOBODY).catch(() => null);
      if (lent && !looks.sheet) { clearInterval(timer); walks = lent; drawWalk(); timer = setInterval(() => { steps++; drawWalk(); }, 130); }
      return true;
    }
    try { const made = TFLooks.walker(await TFLooks.open(mine)); if (looks.sheet !== mine) { return true; } walks = made; } catch (e) { return false; }
    drawWalk();
    timer = setInterval(() => { steps++; drawWalk(); }, 130);
    return true;
  }
  function drawFaces() {
    $("w-faces").replaceChildren(...TFLooks.FACES.map(([n, , label]) => {
      const c = make("canvas", { width: 168, height: 168 }), input = make("input", { type: "file", accept: "image/png,image/jpeg" });
      c.id = "w-face-" + n;
      input.setAttribute("aria-label", "Picture: " + label);
      input.onchange = async () => { const [f] = input.files; if (f) { await takePicture(f, looks.faces[n], (x) => { if (x) { looks.faces[n] = x; } else { delete looks.faces[n]; } }, () => showFace(n)); drawFaces(); } };
      return make("div", { className: looks.faces[n] ? "" : "none" }, c, make("b", { textContent: label }), make("label", { className: "pick" }, looks.faces[n] ? "Change" : "Choose a picture", input), ...(looks.faces[n] ? [make("button", { type: "button", className: "ghost", textContent: "Remove", ariaLabel: "Remove: " + label, onclick: () => { delete looks.faces[n]; changed(); drawFaces(); } })] : []));
    }));
    TFLooks.FACES.forEach(([n]) => showFace(n));
    showFace(TFLooks.PAGE);
    $("w-no-page").hidden = !looks.faces[TFLooks.PAGE];
    $("w-page-said").textContent = looks.faces[TFLooks.PAGE] ? "Shown on his page in the list of duelists only." : "Not needed: without one his page shows the big figure of the talks.";
    drawMoods(); drawStage();
  }
  async function showFace(n) {
    const what = looks.faces[n], c = $("w-face-" + n), g = c && c.getContext("2d");
    if (!c) { return true; }
    if (!what) {                                                                        // his big figure, pale, and the face that is meant
      g.clearRect(0, 0, 168, 168);
      const his = figure && await TFLooks.open(figure).catch(() => null);
      if (looks.faces[n] || $("w-face-" + n) !== c) { return true; }
      if (his) { const k = Math.min(168 / his.width, 168 / his.height); g.clearRect(0, 0, 168, 168); g.globalAlpha = n === TFLooks.PAGE ? 0.6 : 0.25; g.drawImage(his, (168 - his.width * k) / 2, 168 - his.height * k, his.width * k, his.height * k); g.globalAlpha = 1; }
      if (n !== TFLooks.PAGE) { g.fillStyle = "#f6c945"; g.beginPath(); g.arc(84, 84, 46, 0, 7); g.fill(); TFLooks.smiley(g, n, 84, 84, 42); }
      return true;
    }
    try { const image = await TFLooks.open(what), k = Math.min(168 / image.width, 168 / image.height); g.clearRect(0, 0, 168, 168); g.drawImage(image, (168 - image.width * k) / 2, 168 - image.height * k, image.width * k, image.height * k); return true; } catch (e) { return false; }
  }
  async function takePicture(file, old, set, show) {
    const bytes = new Uint8Array(await file.arrayBuffer());
    let made;
    try { made = { bytes, type: TFPatch.probeImage(bytes).type }; } catch (e) { $("w-error").textContent = file.name + ": " + e.message; return; }
    set(made);
    if (!/^image\/(png|jpeg)$/.test(made.type) || !await show()) { set(old); await show(); $("w-error").textContent = file.name + " cannot be used: a PNG or a JPEG."; return; }
    changed();
  }

  // ---- the videos of his scenes (clip_editor.js)
  const SCENES = [["start", "The duel begins"], ["draw", "His turn: he draws"], ["summon", "He Summons a monster"], ["activate", "He plays a Spell, a Trap or an effect"], ["attack", "He attacks"], ["damage", "He takes damage"], ["win", "He wins"], ["lose", "He loses"], ["other", "Every other scene"]];
  let videos = null;

  // ---- a phrase on the screen of the game (game_view.js)
  const stage = { text: "", mood: 0, page: 0, own: null, ownOf: null, ask: 0 };
  /* The phrase under the cursor: a line of a list, or a row of the table. null: this field is no phrase. */
  function phraseOf(e) {
    const one = e.closest("#w-lines tr, .w-one"), said = one && one.querySelector("textarea, .w-phrase input"), mood = one && one.querySelector(".w-mood");
    return said && mood && (e === said || e === mood) ? [Number(mood.value), said.value.split("\n")[0]] : null;
  }
  async function drawStage() {
    const ask = ++stage.ask, stand = $("w-stand-in").value, own = page() < 3 ? looks.faces[stage.mood] || figure : null;
    if (stage.ownOf !== own) { stage.ownOf = own; stage.own = own ? await createImageBitmap(new Blob([own.bytes], { type: own.type })).catch(() => null) : null; }
    const files = stand ? await TFDisc.bust(stand).catch(() => null) : null;
    if (ask !== stage.ask) { return; }
    const text = stage.text || "What he says is shown here.", pages = TFView.talk($("w-screen"), { name: $("w-name").value.trim(), text, page: stage.page, figure: files ? null : stage.own, bust: files && TFView.bust(files) });
    stage.page = Math.min(stage.page, pages - 1);
    $("w-screen-back").disabled = stage.page === 0;
    $("w-screen-next").disabled = stage.page >= pages - 1;
    $("w-screen-said").textContent = (pages > 1 ? `Page ${stage.page + 1} of ${pages}: the player presses a button to read on.` : "The phrase is on one page.") + (page() === 3 ? " On page 3 of the list he has no big figure: only the window is seen." : own || files ? "" : " He has no big figure yet.");
  }
  function watch(e) {
    if (!e.target.isConnected) { return; }                                              // a list that was drawn again
    const text = e.target.matches ? phraseOf(e.target) : null;
    if (text === null) { if (e.type === "input" && e.target.id === "w-name") { drawStage(); } return; }
    if (text[1] !== stage.text || text[0] !== stage.mood) { [stage.mood, stage.text] = text; stage.page = 0; drawStage(); }
  }
  async function fillStage() {
    const known = new Map((typeof TF_GAME_LISTS === "undefined" ? "" : TF_GAME_LISTS).split(/\r?\n/).map((l) => /^character (\d+) (.+)$/.exec(l)).filter(Boolean).map((m) => [Number(m[1]), m[2].trim()]));
    const all = await TFDisc.busts(), many = (n) => all.filter(([k]) => k === n).length > 1;
    $("w-stand-in").replaceChildren(make("option", { value: "", textContent: "Nobody" }), ...all.map(([n, file], i) => make("option", { value: file, textContent: (known.get(n) || "Character " + n) + (many(n) ? ` (${all.slice(0, i + 1).filter(([k]) => k === n).length})` : "") })));
    $("w-stand-in").disabled = !all.length;
    $("w-stand-help").textContent = all.length ? "A character of the game stands in his place, to see how big a figure should be. It is not put into your .zip." : "With your disc (Add your disc, at the end of this page) the characters of the game can be seen here.";
    drawStage();
  }

  function changed() { dirty = true; delete $("w-cancel").dataset.sure; delete $("w-delete").dataset.sure; $("w-error").textContent = ""; }
  function draft() {
    const name = $("w-name").value.trim(), like = Number($("w-like").value) || 0, lender = lenders().find(([n]) => n === like);
    return { schema: 1, id: start.person ? start.person.id : "custom." + TFWriter.slug(name || "character"), name, ...(change ? { changes: true } : { page: page(), rank: $("w-rank").value }), like, ...(lender ? { like_name: lender[1] } : {}), ...(change ? {} : { open: $("w-open").checked }), parts: [1, 2, 3].filter((n) => $("w-part-" + n).checked), from: date("from"), to: date("to"), ...(page() < 3 && $("w-profile").value.trim() ? { profile: $("w-profile").value.trim() } : {}), ...(!change && page() === 1 && Object.keys(taste).length ? { sandwiches: { ...taste } } : {}), ...(lines.length ? { line: lines.filter((l) => l.say.trim()).map((l) => ({ ...l, say: l.say.trim() })) } : {}), ...Object.fromEntries([...SAYS, ...(page() === 1 ? TFPatch.TASTES.map((k) => [k]) : [])].filter(([k]) => (says[k] || []).length).map(([k]) => [k, says[k]])), ...(!change && ways.length ? { team: { join: ways.length > 1 ? team.join || "all" : "all", ...Object.fromEntries(TEAM.filter(([k]) => team[k]).map(([k]) => [k, team[k]])) }, way: ways.map((w) => ({ ...w })) } : {}), place: rows.map(({ fresh, ...r }) => r) };
  }
  const date = (which) => $(`w-${which}-month`).value + "-" + $(`w-${which}-day`).value.padStart(2, "0");
  /* The days of the month that is chosen. */
  function days(which) {
    const day = $(`w-${which}-day`), last = [31, 30, 31, 31, 30, 31, 30, 31][Number($(`w-${which}-month`).value) - 5], at = Math.min(Number(day.value) || 1, last);
    day.replaceChildren(...Array.from({ length: last }, (_, i) => make("option", { value: i + 1, textContent: i + 1 })));
    day.value = String(at);
  }
  function wrong(person) {
    if (!person.name && !(change && !person.like)) { return "Give the character a name."; }
    if (!person.like) { return "Choose the character that changes."; }
    if (!person.parts.length) { return "Choose a part of the story."; }
    if (person.from > person.to) { return "His last day is before the first one."; }
    if (!change && wrongWay()) { return wrongWay(); }
    if (lines.length > 900) { return `The table has ${lines.length} phrases, 900 at most.`; }
    const long = [...Object.values(says), ...rows.map((r) => r.say || [])].flat().map((t) => TFLooks.mood(t)[1]).find((t) => t.length > LONG);
    if (long) { return `A phrase has ${long.length} characters, ${LONG} at most: "${long.slice(0, 40)}…"`; }
    const why = TFPatch.characterProblems(person)[0], twice = why && /place\[(\d+)\]\.from: (\S+) is there twice/.exec(why);
    return twice ? `Two lines begin at ${twice[2]} on the same day.` : why ? why[0].toUpperCase() + why.slice(1) + "." : null;
  }
  /* The form for one of his own, or for changes to one of the game. */
  function shape() {
    const all = lenders(), same = (name) => all.filter(([, n]) => n === name).length > 1;
    $("w-like").replaceChildren(...(change ? [make("option", { value: "", textContent: "Choose…" })] : []), ...all.map(([id, name]) => make("option", { value: id, textContent: same(name) ? `${name} (${id})` : name })));
    $("person").classList.toggle("changes", change);
    $("w-like-label").textContent = change ? "Character of the game" : "Who lends what is missing";
    $(change ? "w-who-first" : "w-lend").append($("w-like-row"));
    $("w-none").textContent = change ? "No hours: he is where the game has him." : "No hours yet: he is not on the map.";
    $("w-where").textContent = change ? "From each hour on, until the next line. Before the first line, and where a line says Nowhere, he is where the game has him. In a scene of the story too." : "From each hour on, until the next line. Before the first line of a day he is nowhere.";
    $("w-delete").textContent = change ? "Undo the changes" : "Delete character";
  }
  /* One of the game: his pictures and videos can be changed, the rest is seen and locked. What an older patch changed of it stays. */
  function lock() {
    $("person").querySelectorAll('[data-folder="times"], [data-folder="says"], [data-folder="dialogues"]').forEach((e) => { e.inert = change; });
    $("w-name").disabled = $("w-profile").disabled = change;
    $("person").querySelector('[data-folder="team"]').hidden = change;
  }
  /* One of the game was chosen: his own name, and his own figure on the screen. */
  let called = "";
  function chosen() {
    if (!change) { return; }
    const one = lenders().find(([n]) => n === Number($("w-like").value));
    if (one && ["", called].includes($("w-name").value.trim())) { $("w-name").value = one[1].slice(0, 20); }
    called = one ? one[1] : "";
    TFDisc.busts().then((all) => { const his = one && all.find(([n]) => n === one[0]); if (his && [...$("w-stand-in").options].some((o) => o.value === his[1])) { $("w-stand-in").value = figure ? "" : his[1]; } drawStage(); }).catch(() => {});
    drawPage();
  }

  function close() { dirty = false; clearInterval(timer); videos.close(); $("person").hidden = true; host.close(); }
  function dress() {
    if (dressed) { return; }
    dressed = true;
    $("w-rank").replaceChildren(...Object.entries(RANKS).map(([value, textContent]) => make("option", { value, textContent })));
    for (const which of ["from", "to"]) {
      $(`w-${which}-month`).replaceChildren(...["May", "June", "July", "August", "September", "October", "November", "December"].map((m, i) => make("option", { value: String(i + 5).padStart(2, "0"), textContent: m })));
      $(`w-${which}-month`).onchange = () => { days(which); changed(); };
      $(`w-${which}-day`).onchange = changed;
    }
    ["w-name", "w-rank", "w-like", "w-open", "w-part-1", "w-part-2", "w-part-3"].forEach((id) => { $(id).oninput = $(id).onchange = changed; });
    $("w-like").addEventListener("change", () => { chosen(); drawSheet(); });
    $("w-file").onchange = async (e) => { const [f] = e.target.files; e.target.value = ""; if (f) { await takePicture(f, face, (x) => { face = x; }, drawFace); } };
    $("w-large-file").onchange = async (e) => { const [f] = e.target.files; e.target.value = ""; if (f) { await takePicture(f, figure, (x) => { figure = x; if (change) { $("w-stand-in").value = ""; } }, drawFigure); } };
    ["focusin", "input", "change", "keyup", "click"].forEach((k) => $("w-form").addEventListener(k, watch));
    $("w-screen-back").onclick = () => { stage.page--; drawStage(); };
    $("w-screen-next").onclick = () => { stage.page++; drawStage(); };
    $("w-stand-in").onchange = drawStage;
    $("w-page-file").onchange = async (e) => { const [f] = e.target.files, n = TFLooks.PAGE; e.target.value = ""; if (f) { await takePicture(f, looks.faces[n], (x) => { if (x) { looks.faces[n] = x; } else { delete looks.faces[n]; } }, () => showFace(n)); drawFaces(); drawLent(); } };
    $("w-no-page").onclick = () => { delete looks.faces[TFLooks.PAGE]; changed(); drawFaces(); drawLent(); };
    $("w-sheet-file").onchange = async (e) => { const [f] = e.target.files; e.target.value = ""; if (f) { await takePicture(f, looks.sheet, (x) => { if (x) { looks.sheet = x; } else { delete looks.sheet; } }, drawSheet); } };
    $("w-no-sheet").onclick = () => { delete looks.sheet; changed(); drawSheet(); };
    $("w-template").onclick = () => TFLooks.download(TFLooks.template(), "walking-figure.png");
    $("w-example").onclick = async () => {
      const who = Number($("w-like").value) || NOBODY, picture = await TFDisc.sprite(who).catch(() => null);
      if (picture) { TFLooks.download(TFLooks.example(picture), "walking-figure-" + who + ".png"); } else { $("w-error").textContent = NO_DISC; }
    };
    const figures = async () => { const all = []; for (const [, file] of await TFDisc.busts()) { const b = await TFDisc.bust(file).catch(() => null); if (b) { all.push(TFView.bust(b)); } } return all; };
    const slow = (id, make) => { $(id).onclick = async () => { $(id).disabled = true; try { await make(); } finally { $(id).disabled = false; } }; };
    $("w-face-template").onclick = () => TFLooks.download(TFLooks.portraitTemplate(), "face.png");
    slow("w-large-template", async () => TFLooks.download(TFLooks.figureTemplate(TFLooks.measure(await figures().catch(() => []))), "big-figure.png"));
    slow("w-large-example", async () => {
      const all = await TFDisc.busts(), like = all.find(([n]) => n === Number($("w-like").value)), file = $("w-stand-in").value || (like || all[0] || [])[1], b = file && await TFDisc.bust(file).catch(() => null);
      if (b) { TFLooks.download(TFLooks.figureExample(TFView.bust(b)), `big-figure-${file}.png`); } else { $("w-error").textContent = NO_DISC; }
    });
    slow("w-faces-template", async () => {
      const his = change && !figure && await ofDisc();
      if (figure) { TFLooks.download(TFLooks.faceTemplate(await TFLooks.open(figure)), "expression.png"); } else if (his) { TFLooks.download(TFLooks.figureExample(his), "expression.png"); } else { $("w-error").textContent = "Give him a big figure first: the expressions are painted over it."; }
    });
    $("w-no-figure").onclick = () => { figure = null; changed(); drawFigure(); };
    $("w-page").onchange = () => { changed(); drawPage(); drawStage(); };
    $("w-profile").oninput = changed;
    $("w-by-level").replaceChildren(make("option", { value: "", textContent: "Every friendship" }), ...Array.from({ length: 9 }, (_, i) => make("option", { value: i + 1, textContent: "Friendship " + (i + 1) })));
    $("w-by-period").replaceChildren(...PERIODS.map(([value, name]) => make("option", { value, textContent: value ? name : "Every period" })));
    ["w-by-level", "w-by-room", "w-by-period"].forEach((id) => { $(id).onchange = drawLines; });
    $("w-by-text").oninput = drawLines;
    $("w-line-add").onclick = () => { const l = { say: "" }, room = rooms().find(([n]) => String(n) === $("w-by-room").value), level = Number($("w-by-level").value); if (level) { l.friendship = [level, level]; } if (room) { [l.room, l.name] = room; } setPeriod(l, $("w-by-period").value); $("w-by-text").value = ""; lines.unshift(l); changed(); drawLines(); $("w-lines").querySelector("input").focus(); };
    $("w-copy").onclick = async () => { try { await navigator.clipboard.writeText(copyText()); $("w-table-said").textContent = "Copied. Paste it in a spreadsheet, and paste it back here when it is ready."; } catch (e) { $("w-paste").value = copyText(); $("w-paste").select(); $("w-table-said").textContent = "Copy the text in the box."; } };
    $("w-take").onclick = () => {
      const { good, bad } = readTable($("w-paste").value), swap = $("w-swap").checked;
      if (good.length) { lines = swap ? good : [...lines, ...good]; changed(); drawLines(); $("w-paste").value = ""; }
      $("w-table-said").textContent = `${good.length} ${good.length === 1 ? "phrase" : "phrases"} added.` + (bad.length ? ` ${bad.length} left out. ` + bad.slice(0, 5).join(" ") : "");
    };
    $("w-no-face").onclick = () => { face = null; changed(); drawFace(); };
    $("w-add").onclick = () => {
      const last = rows[rows.length - 1], at = last ? Math.min(TIMES.length - 1, TIMES.indexOf(last.from) + 8) : TIMES.indexOf("08:00");
      here = { from: TIMES[at], days: "all" };
      rows.push(here);
      changed();
      draw();
    };
    videos = TFClip.panel($("w-scenes"), () => { changed(); drawLent(); });
    $("w-way-add").onchange = (e) => { const way = WAYS.find(([k]) => k === e.target.value); if (way) { ways.push({ kind: way[0] === "show" ? "card" : way[0], ...JSON.parse(JSON.stringify(way[2])) }); changed(); drawTeam(); } };
    $("w-join").onchange = (e) => { team.join = e.target.value; changed(); drawTeam(); };
    map = TFEventStage(standing, "w-map");
    $("w-map-turn").onclick = () => standing.turn();
    $("w-ready").onclick = () => {
      const n = fillReady();
      if (n) { changed(); drawSays(); draw(); drawTaste(); drawLines(); drawLent(); }
      $("w-ready-said").textContent = n ? "Done. Change them as you like: they are his now." : "Nothing is empty.";
    };
    $("w-cancel").onclick = () => { if (!dirty || $("w-cancel").dataset.sure) { close(); } else { $("w-error").textContent = "Your changes are not saved. Press Close again to drop them."; $("w-cancel").dataset.sure = "1"; } };
    $("w-delete").onclick = async () => {
      if (!$("w-delete").dataset.sure) { $("w-error").textContent = change ? "Press Undo the changes again: he will be as the game has him." : "Press Delete character again to delete him."; $("w-delete").dataset.sure = "1"; return; }
      try { await host.remove(); close(); } catch (e) { $("w-error").textContent = e.message || String(e); }
    };
    $("w-form").onsubmit = async (e) => {
      e.preventDefault();
      const person = draft(), why = wrong(person) || (videos.busy() ? "A video is still being converted. Wait for it, or cancel it." : null);
      if (why) { $("w-error").textContent = "Not saved. " + why; return; }
      try { await host.save(person, face, videos.files(), page() < 3 ? figure : null, { ...(looks.sheet ? { sheet: looks.sheet } : {}), faces: page() < 3 ? looks.faces : {} }); close(); } catch (error) { $("w-error").textContent = error.message || String(error); }
    };
    document.addEventListener("tf-disc", () => { if (!$("person").hidden) { map.forget(); fillStage(); drawSheet(); choose(here); } });
    addEventListener("beforeunload", (e) => { if (dirty) { e.preventDefault(); } });
  }
  function open(what, newHost) {
    host = newHost;
    start = what;
    const p = start.person || {};
    change = Boolean(p.changes || start.changes);
    here = null;
    dress();
    shape();
    lock();
    rows = (p.place || []).map((r) => ({ ...r }));
    says = Object.fromEntries(TFPatch.PEOPLE_SAY.map((k) => [k, p[k] || []]));
    events = start.events || [];
    lines = (p.line || []).map((l) => ({ ...l }));
    taste = Object.fromEntries(Object.entries(p.sandwiches || {}).filter(([, v]) => v !== "likes"));
    held = 0;
    $("w-page").value = String(p.page || 3);
    $("w-like").value = String(p.like || start.like || (change ? "" : NOBODY));
    called = p.like_name || "";
    $("w-profile").value = p.profile || "";
    $("w-paste").value = $("w-by-text").value = $("w-by-level").value = $("w-by-period").value = $("w-table-said").textContent = "";
    ways = (p.way || []).map((w) => JSON.parse(JSON.stringify(w)));
    team = { ...(p.team || {}) };
    drawSays();
    drawTeam();
    drawTaste();
    drawLines();
    drawPage();
    $("w-ready-said").textContent = "";
    face = start.face;
    figure = start.figure || null;
    looks = { ...(start.looks || {}), faces: { ...((start.looks || {}).faces || {}) } };
    videos.open(start.scenes || {});
    videos.show(SCENES);
    Object.assign(stage, { text: TFLooks.mood(says.talk[0] || says.first[0] || "")[1], mood: TFLooks.mood(says.talk[0] || says.first[0] || "")[0], page: 0 });
    $("w-name").value = p.name || "";
    $("w-rank").value = p.rank || "red";
    $("w-like").querySelectorAll("option").forEach((o) => { o.hidden = o.disabled = !change && BUSY.includes(Number(o.value)) && Number(o.value) !== p.like; });
    $("w-like").value = String(p.like || start.like || (change ? "" : NOBODY));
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
    TFCreator.folders($("w-tree"), $("w-tree").parentNode, "who");
    draw();
    drawFace();
    drawFigure();
    drawSheet();
    fillStage().then(chosen);
    dirty = false;
    scrollTo(0, 0);
    $("w-name").focus();
  }
  return { open, toToml, draft, RANKS, SANDWICHES, ofGame: () => lenders(TFPatch.ofGame) };
})();
