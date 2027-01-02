/* The conditions of an event or of one of its steps (docs/events.md), as rows of a form. event_editor.js says what there is to choose.
 *
 *   const conditions = TFEventConditions(kit)     kit: { make, pick(list, value, label, set), field(props, set), person(row, label), card(row), events() -> [[id, name]], styles() -> the same, nameOf(who), cardName(row), changed(), draw() }
 *     form(owner, inStep)   the rows of owner.conditions, and owner.any when one of them is enough
 *     words(row)            one of them in words;  why(row) -> what is missing, or "" */
"use strict";
function TFEventConditions({ make, pick, field, person, card, events, styles, nameOf, cardName, changed, draw }) {
  const KINDS = [["friendship", "Friendship", "Characters"], ["story", "Scenes of his own story", "Characters"], ["known", "The player knows him", "Characters"], ["partner", "He is the partner", "Characters"], ["won", "Duels won against him", "Characters"], ["lost", "Duels lost against him", "Characters"], ["rank-won", "Duels won against a dormitory", "Characters"],
    ["event", "Another event of yours", "What happened"], ["card", "A card the player has", "What he has"], ["sandwich", "A sandwich the player has", "What he has"], ["money", "DP", "What he has"], ["medals", "Medals, in the second part", "What he has"], ["style", "Something he can wear", "What he has"], ["worn", "Something he wears now", "What he has"], ["date", "The day", "When"], ["time", "The hour", "When"], ["chance", "Chance", "Luck"]];
  const FRESH = { friendship: { least: 4, most: 9 }, story: { least: 2 }, known: {}, partner: {}, won: { least: 1 }, lost: { least: 1 }, "rank-won": { rank: "yellow", least: 10 }, style: {}, worn: {}, event: { result: "seen" }, card: { least: 1 }, sandwich: { sandwich: 1, least: 1 }, money: { least: 1000 }, medals: { least: 10 }, date: { from: "05-01", to: "05-31" }, time: { at: "18:00" }, chance: { percent: 50 } };
  const RESULTS = [["seen", "has happened", "has not happened"], ["won", "the player won its duel", "the player did not win its duel"], ["lost", "the player lost its duel", "the player did not lose its duel"], ...["first", "second", "third", "fourth", "fifth"].map((w, i) => ["answer " + (i + 1), `he chose its ${w} answer`, `he did not choose its ${w} answer`])];
  const MONTHS = ["May", "June", "July", "August", "September", "October", "November", "December"], DAYS = [31, 30, 31, 31, 30, 31, 30, 31], TIMES = Array.from({ length: 73 }, (_, i) => `${String(Math.floor((345 + 15 * i) / 60)).padStart(2, "0")}:${String((345 + 15 * i) % 60).padStart(2, "0")}`);
  const RANKS = [["red", "Slifer Red"], ["yellow", "Ra Yellow"], ["blue", "Obelisk Blue"], ["teacher", "the teachers"]], styleOf = (row) => (styles().find(([id]) => id === row.style) || ["", row.style || "something"])[1];
  const not = (row, on) => { if (on) { row.not = true; } else { delete row.not; } }, name = (row) => nameOf(row.who) || "somebody", day = (s) => `${Number(s.slice(3))} ${MONTHS[Number(s.slice(0, 2)) - 5]}`, same = (row) => pick([["", "holds"], ["not", "does not hold"]], row.not ? "not" : "", "Holds or not", (v) => not(row, v));
  const number = (row, key, label, low, high) => make("label", {}, label, field({ type: "number", value: row[key] ?? "", min: low, max: high }, (v) => { if (v === "") { delete row[key]; } else { row[key] = Math.round(Number(v)); } }));
  /* At least or at most, as one choice and one number. */
  const amount = (row, label, high) => { const most = row.least === undefined, key = most ? "most" : "least"; return [pick([["least", "at least"], ["most", "at most"]], key, "At least or at most", (v) => { const n = row[key] ?? 1; delete row.least; delete row.most; row[v] = n; draw(); }), number(row, key, label, 0, high)]; };
  const dayOf = (row, key, label) => { const [m, d] = [row[key].slice(0, 2), Number(row[key].slice(3))], put = (mm, dd) => { row[key] = `${mm}-${String(Math.min(dd, DAYS[Number(mm) - 5])).padStart(2, "0")}`; };
    return make("label", {}, label, make("div", { className: "v-two" }, pick(Array.from({ length: DAYS[Number(m) - 5] }, (_, i) => [i + 1, i + 1]), d, label + ", day", (v) => put(row[key].slice(0, 2), Number(v))), pick(MONTHS.map((w, i) => [String(i + 5).padStart(2, "0"), w]), m, label + ", month", (v) => { put(v, Number(row[key].slice(3))); draw(); }))); };

  function parts(row) {
    switch (row.is) {
      case "friendship": { const levels = Array.from({ length: 9 }, (_, i) => [i + 1, i + 1]); return [person(row, "With whom"), make("label", {}, "From level", pick(levels, row.least ?? 1, "From level", (v) => { row.least = Number(v); })), make("label", {}, "To level", pick(levels, row.most ?? 9, "To level", (v) => { row.most = Number(v); }))]; }
      case "story": return [person(row, "Whose story"), pick([1, 2, 3, 4, 5, 6, 7, 8].map((n) => [n + 1, n === 1 ? "at least one scene is over" : `at least ${n} scenes are over`]), row.least ?? 2, "How many scenes", (v) => { row.least = Number(v); delete row.most; }), make("p", { className: "help", textContent: "The scenes that the game itself has with him, which raise how high the friendship can go." })];
      case "known": return [person(row, "Whom"), pick([["", "the player knows his name"], ["not", "the player does not know him yet"]], row.not ? "not" : "", "Known or not", (v) => not(row, v))];
      case "partner": return [person(row, "Who"), pick([["", "goes around with the player"], ["not", "is not with the player"]], row.not ? "not" : "", "Partner or not", (v) => not(row, v))];
      case "won": case "lost": return [person(row, "Against whom"), ...amount(row, "Duels", 999)];
      case "rank-won": return [pick(RANKS, row.rank, "Which dormitory", (v) => { row.rank = v; }), ...amount(row, "Duels", 9999)];
      case "style": case "worn": return [pick([["", "Choose…"], ...styles()], row.style, "What", (v) => { if (v) { row.style = v; } else { delete row.style; } }), pick(row.is === "style" ? [["", "is unlocked"], ["not", "is still locked"]] : [["", "is worn"], ["not", "is not worn"]], row.not ? "not" : "", "Yes or no", (v) => not(row, v))];
      case "event": return [pick([["", "Choose…"], ...events(), ...(row.event && !events().some(([id]) => id === row.event) ? [[row.event, row.event]] : [])], row.event, "Which event", (v) => { if (v) { row.event = v; } else { delete row.event; } }),
        pick(RESULTS.flatMap(([k, yes, no]) => [[k, yes], ["not " + k, no]]), (row.not ? "not " : "") + (row.result || "seen"), "What happened", (v) => { not(row, v.startsWith("not ")); row.result = v.replace(/^not /, ""); })];
      case "card": return [card(row), ...amount(row, "Copies", 999)];
      case "sandwich": return [pick(TFPersonEditor.SANDWICHES.map((n, i) => [i + 1, n]).filter(([, n]) => n), row.sandwich, "Which sandwich", (v) => { row.sandwich = Number(v); }), ...amount(row, "How many", 99)];
      case "medals": return amount(row, "Medals", 999);
      case "money": return amount(row, "DP", 9999999);
      case "date": return [dayOf(row, "from", "First day"), dayOf(row, "to", "Last day"), same(row)];
      case "time": return [make("label", {}, "From", pick(TIMES.map((t) => [t, t]), row.at || TIMES[0], "From", (v) => { row.at = v; })), make("label", {}, "Until", pick([["", "the end of the day"], ...TIMES.slice(1).map((t) => [t, t])], row.until || "", "Until", (v) => { if (v) { row.until = v; } else { delete row.until; } }))];
      case "chance": return [number(row, "percent", "Out of 100 times", 1, 99)];
    }
    return [];
  }
  function form(owner, inStep) {
    const list = owner.conditions, kinds = KINDS.filter(([k]) => inStep || k !== "chance");
    const add = make("select", { className: "v-add", ariaLabel: "Add a condition" }, make("option", { value: "", textContent: "+ Add a condition" }), ...[...new Set(kinds.map(([, , g]) => g))].map((g) => make("optgroup", { label: g }, ...kinds.filter((k) => k[2] === g).map(([v, t]) => make("option", { value: v, textContent: t })))));
    add.onchange = () => { list.push({ is: add.value, ...JSON.parse(JSON.stringify(FRESH[add.value])) }); changed(); draw(); };
    return make("div", { className: "v-conditions" },
      list.length > 1 && pick([["", "All of these must hold"], ["any", "One of these is enough"]], owner.any ? "any" : "", "All or one", (v) => { if (v) { owner.any = true; } else { delete owner.any; } }),
      ...list.map((row, i) => make("div", { className: "v-condition" }, make("div", { className: "v-head" }, make("b", { textContent: KINDS.find(([k]) => k === row.is)[1] }), make("button", { type: "button", className: "ghost", textContent: "Remove", ariaLabel: "Remove this condition", onclick: () => { list.splice(i, 1); if (list.length < 2) { delete owner.any; } changed(); draw(); } })), make("div", { className: "v-line" }, ...parts(row)))), add);
  }
  const size = (row, word) => (row.least === undefined && row.most !== undefined ? `at most ${row.most}` : `${row.least ?? 1}${row.most === undefined ? "" : " to " + row.most}`) + " " + word;
  function words(row) {
    switch (row.is) {
      case "friendship": return `friendship ${row.least ?? 1} to ${row.most ?? 9} with ${name(row)}`;
      case "story": return `${(row.least ?? 2) - 1} or more scenes of ${name(row)} are over`;
      case "known": return row.not ? `the player does not know ${name(row)}` : `the player knows ${name(row)}`;
      case "partner": return row.not ? `${name(row)} is not the partner` : `${name(row)} is the partner`;
      case "won": case "lost": return `${size(row, "duels")} ${row.is} against ${name(row)}`;
      case "rank-won": return `${size(row, "duels")} won against ${RANKS.find(([k]) => k === row.rank)[1]}`;
      case "style": return `${styleOf(row)} is ${row.not ? "locked" : "unlocked"}`;
      case "worn": return `${styleOf(row)} is ${row.not ? "not " : ""}worn`;
      case "event": { const r = RESULTS.find(([k]) => k === (row.result || "seen")), e = events().find(([id]) => id === row.event); return `${e ? e[1] : row.event || "an event"}: ${row.not ? r[2] : r[1]}`; }
      case "card": return size(row, "× ") + (cardName(row) || "a card");
      case "sandwich": return size(row, "× ") + `${TFPersonEditor.SANDWICHES[row.sandwich - 1]} sandwich`;
      case "money": return size(row, "DP");
      case "medals": return size(row, "medals");
      case "date": return (row.not ? "not " : "") + `${day(row.from)} to ${day(row.to)}`;
      case "time": return `${row.at || TIMES[0]} to ${row.until || "24:00"}`;
      case "chance": return `${row.percent} times out of 100`;
    }
    return "";
  }
  function why(row) {
    const title = KINDS.find(([k]) => k === row.is)[1];
    if (["friendship", "story", "known", "partner", "won", "lost"].includes(row.is) && !row.who) { return `Condition "${title}": choose who.`; }
    if ((row.is === "style" || row.is === "worn") && !row.style) { return `Condition "${title}": choose what.`; }
    if (row.is === "event" && !row.event) { return `Condition "${title}": choose the event.`; }
    if (row.is === "card" && row.id === undefined && !row.number) { return `Condition "${title}": choose the card.`; }
    if (row.is === "friendship" && (row.least ?? 1) > (row.most ?? 9)) { return "The highest friendship is below the lowest one."; }
    if (row.is === "date" && row.from > row.to) { return `Condition "${title}": the last day is before the first one.`; }
    if (row.is === "time" && row.until && row.until <= (row.at || TIMES[0])) { return `Condition "${title}": the last hour is not after the first one.`; }
    return "";
  }
  return { form, words, why };
}
if (typeof module !== "undefined" && module.exports) { module.exports = TFEventConditions; }
