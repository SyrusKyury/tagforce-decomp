// make.js FOLDER: made.h with files of events and of a character as the page makes them, for game/test_events.c
"use strict";
const fs = require("fs"), path = require("path"), lib = path.join(__dirname, "../../platform/web/ui/lib/");
const E = require(lib + "events.js"), people = require("../game-characters/make.js").out;
{ /* Ami, of page 1, gets the small picture of Kai, of page 3 */
  const v = new DataView(people.buffer, people.byteOffset), n = v.getUint32(8, true), size = [...Array(2000).keys()].slice(80).find((k) => people[12 + k] === 135 && people[12 + 2 * k] === 49), at = (number) => [...Array(n).keys()].map((i) => 12 + i * size).find((o) => people[o] === number);
  v.setUint32(at(49) + 72, v.getUint32(at(47) + 72, true), true); }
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
/* 4: on 22 June, where the player steps in the cells 3, 4 to 5, 6 of room 9. Kai comes, walks, and the player turns to him */
const fifth = { id: "me.fifth", name: "Fifth", start: "auto", from: "06-22", to: "06-22", room: 9, area: [3, 4, 5, 6], step: [{ kind: "place", who: "me.kai", x: 10, z: 11, dir: 2 }, { kind: "walk", who: "me.kai", x: 12, z: 11, run: true, meanwhile: true }, { kind: "walk", who: 0, x: 20, z: 21 }, { kind: "wait" }, { kind: "turn", who: 0, to: "me.kai" }, { kind: "turn", who: "me.kai", dir: 5 },
  { kind: "shake", seconds: 1, strength: 3 }, { kind: "wait", seconds: 0.1 }, { kind: "tell", say: "Here" }] };
/* 5: conditions of a step, one in another. 6: what the event itself needs, one of two; it lasts a month, so the calendar has only its first day */
const sixth = { id: "me.sixth", name: "Sixth", start: "auto", from: "07-01", to: "07-02", condition: [{ step: "a", is: "friendship", who: "me.kai", least: 3, most: 5 }, { step: "a", is: "money", least: 1000 }, { step: "b", is: "event", event: "me.first", result: "won" }, { step: "c", is: "partner", who: 2, not: true }, { step: "c", is: "card", number: 4100, most: 3 }, { step: "d", is: "chance", percent: 40 }],
  step: [{ kind: "if", when: "a", yes: "yes", no: "no" }, { block: "yes", kind: "tell", say: "Rich" }, { block: "yes", kind: "if", when: "b", yes: "won" }, { block: "won", kind: "tell", say: "Winner" }, { block: "no", kind: "if", when: "c", any: true, yes: "c-yes", no: "c-no" }, { block: "c-yes", kind: "tell", say: "Alone" }, { block: "c-no", kind: "tell", say: "Two" }, { kind: "if", when: "d", no: "d-no" }, { block: "d-no", kind: "tell", say: "Luck" }, { kind: "tell", say: "End" }] };
/* 7: clothes as a present; the second one he puts on */
const eighth = { id: "me.eighth", name: "Eighth", calendar: false, start: "auto", from: "08-02", to: "08-02", step: [{ kind: "style", style: "game.ra-yellow" }, { kind: "style", style: "game.head-3", wear: true }, { kind: "tell", say: "Nice" }] };
/* 8: a Tag Duel that has to be won, with a partner of its own; 9: with the one he goes around with */
const ninth = { id: "me.ninth", name: "Ninth", start: "auto", calendar: false, from: "08-03", to: "08-03", step: [{ kind: "duel", who: "me.kai", deck: "me.deck", second: 10, second_deck: 9, partner: 2, partner_deck: "me.deck", again: true, won: "won", lost: "lost" }, { block: "won", kind: "tell", say: "Yes" }, { block: "lost", kind: "tell", say: "Again" }] };
const tenth = { id: "me.tenth", name: "Tenth", start: "auto", calendar: false, from: "08-04", to: "08-04", step: [{ kind: "duel", who: "me.kai", second: 10, second_deck: 9 }] };
/* 10: in room 12, when he comes in: Kai waits there and Jaden only speaks; the music changes, and after the duel it goes on */
const eleventh = { id: "me.eleventh", name: "Eleventh", start: "auto", calendar: false, mark: false, from: "08-05", to: "08-05", room: 12, step: [{ kind: "place", who: "me.kai", x: 7, z: 8, dir: 3 }, { kind: "music", track: 4 }, { kind: "say", who: 2, say: "Hm" }, { kind: "duel", who: "me.kai", won: "won" }, { block: "won", kind: "tell", say: "Yes" }, { block: "won", kind: "music", to: "silence" }] };
/* 11: as long as its days last, each time he comes into the room; 12: each time he steps there; 13: it has to happen on 9 August from noon on, in room 12; 14: when he talks to Jaden; 15: a picture, another room, and the map of the island */
const more = (name, day, rest) => ({ id: "me." + name.toLowerCase(), name, start: "auto", calendar: false, mark: false, from: day, to: day, step: [{ kind: "tell", say: name }], ...rest });
const again = more("Again", "08-06", { to: "08-07", room: 12, happens: "again" }), cells = more("Cells", "08-08", { room: 9, area: [3, 4, 5, 6], happens: "again" }), must = more("Must", "08-09", { mark: true, room: 12, at: "12:00", until: "14:00", happens: "must" }), word = more("Word", "08-11", { start: "talk", who: 2, happens: "must" });
const tour = more("Tour", "08-10", { step: [{ kind: "music", track: 4 }, { kind: "picture", file: "sea.jpg" }, { kind: "tell", say: "Look" }, { kind: "picture", to: "none" }, { kind: "fade", to: "dark" }, { kind: "room", room: 3 }, { kind: "place", who: "me.kai", x: 7, z: 8, dir: 3 }, { kind: "tell", say: "There" }, { kind: "room", to: "map" }] });
const seventh = { id: "me.seventh", name: "Seventh", start: "auto", from: "08-01", to: "08-31", any: true, condition: [{ is: "won", who: 5, least: 3 }, { is: "medals", least: 50 }, { is: "story", who: 5, least: 4, most: 6 }], step: [{ kind: "tell", say: "Seven" }] };
/* 16: how Kai becomes the partner: a card and a sandwich he gets, the right answer, and a duel */
const way = { ...E.ofCharacter({ id: "me.kai", name: "Kai", team: { asks: "Gifts?", yes: "Team!", lost: "No" }, way: [{ kind: "card", number: 4100 }, { kind: "sandwich", sandwich: 10 }, { kind: "question", ask: "2+2", answers: ["4", "3"], right: 1, wrong: "Wrong" }, { kind: "duel" }] }) };
const numbers = {}, list = [first, second, third, fourth, fifth, sixth, seventh, eighth, ninth, tenth, eleventh, again, cells, must, word, tour, way], on = { picture: (id, file) => (file === "sea.jpg" ? 4 : undefined), style: require(lib + "styles.js").number, person: (w) => (w === "me.kai" ? 47 : typeof w === "number" ? w : 0), card: (c) => c.number || 0x8000 + 3, deck: (d) => (d === "me.deck" ? 0x164 : typeof d === "number" ? d : 0), event: (id) => numbers[id] };
E.giveNumbers(numbers, list.map((e) => e.id));
const made = E.build(list.map((event) => ({ number: numbers[event.id], event })), on);
if (require.main === module) { fs.writeFileSync(process.argv[2] + "/made.h", `static const unsigned char made[] = {${[...made.bytes].join(",")}};\nstatic const unsigned char people[] = {${[...people].join(",")}};\n`); }
module.exports = { E, made, first, second, third, sixth, seventh, must, tour, way, on, numbers };
