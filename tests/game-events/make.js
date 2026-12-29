// make.js FOLDER: made.h with files of events and of a character as the page makes them, for game/test_events.c
"use strict";
const fs = require("fs"), path = require("path"), lib = path.join(__dirname, "../../platform/web/ui/lib/");
const E = require(lib + "events.js"), people = require("../game-characters/make.js").out;
const say = (say, more = {}) => ({ kind: "say", who: "me.kai", say, ...more });
/* 0: Kai (47) comes by himself on 15 to 20 June and asks for a duel */
const first = { id: "me.first", name: "First", start: "auto", parts: [1], from: "06-15", to: "06-20", until: "12:00", days: "week", step: [
  say("Hi {player}"), { kind: "say", who: 2, say: "Kai?", side: "left", face: 3 }, { kind: "ask", answers: ["Duel", "No", "Later"], goes: ["yes", "no", "later"] }, { kind: "tell", say: "After" },
  { block: "yes", ...say("Go") }, { block: "yes", kind: "duel", who: "me.kai", deck: "me.deck", won: "won", lost: "lost" },
  { block: "no", ...say("Shame") }, { block: "no", kind: "ask", answers: ["Sorry", "Good"], goes: ["sorry", "good"] }, { block: "sorry", ...say("Fine") }, { block: "good", kind: "friendship", who: "me.kai", points: -500 },
  { block: "won", kind: "card", number: 4100, count: 2 }, { block: "won", kind: "card", id: "me.card" }, { block: "won", kind: "money", amount: 300 }, { block: "won", kind: "friendship", who: "me.kai", points: 2000 }, { block: "won", kind: "duel", who: 10, won: "again" }, { block: "again", kind: "tell", say: "Twice" },
  { block: "lost", ...say("Ha") }] };
/* 1: only after a won one, when Jaden (2) is spoken to, in room 9 and from friendship 3 on */
const second = { id: "me.second", name: "Second", start: "talk", who: 2, from: "06-15", to: "06-30", after: "me.first", result: "won", room: 9, friendship: [3, 9], step: [{ kind: "say", who: 2, say: "You won" }, { kind: "leave" }] };
/* 2: after the answer 2, on another day; 3: when it was not that answer */
const third = { id: "me.third", name: "Third", start: "auto", from: "06-21", to: "06-21", after: "me.first", result: "answer 2", step: [{ kind: "tell", say: "Two" }] }, fourth = { ...third, id: "me.fourth", not: true, step: [{ kind: "tell", say: "Not two" }] };
const numbers = {}, list = [first, second, third, fourth], on = { person: (w) => (w === "me.kai" ? 47 : typeof w === "number" ? w : 0), card: (c) => c.number || 0x8000 + 3, deck: (d) => (d === "me.deck" ? 0x164 : 0), event: (id) => numbers[id] };
E.giveNumbers(numbers, list.map((e) => e.id));
const made = E.build(list.map((event) => ({ number: numbers[event.id], event })), on);
if (require.main === module) { fs.writeFileSync(process.argv[2] + "/made.h", `static const unsigned char made[] = {${[...made.bytes].join(",")}};\nstatic const unsigned char people[] = {${[...people].join(",")}};\n`); }
module.exports = { E, made, first, second, third, on, numbers };
