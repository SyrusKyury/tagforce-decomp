/* TFTry: the player's cards in duels of the original game's own engine (lab.js), and what happened there in words.
 *
 *   TFTry.open(module, cards)      cards: decoded cards ({ id, name, head, atk, def, archetypes, scripts, token, copies ... }) and, as `like`, the number of
 *                                  the card of the game whose effect one uses -> { refused: [[name, why]], play, lines, console, uses }
 *     play(n, { fill, focus })     duel n: 1, 2, ... The same number is the same duel. focus: the id of a card that is always in both decks
 *                                  -> { events, result, why, played: Set of ids, used: Set of ids }
 *     lines(duel)                  -> [{ kind: "turn" | "phase" | "line" | "end", text, ids: the cards it names, use: one of them does its effect }]; the text has card names between U+0001 and U+0002
 *     uses(id)                     whether the card has an effect that is activated, and not only ones that hold by themselves
 *
 * Both players are a robot that does something the rules allow, by chance: it shows whether a card works, not whether it is good. */
"use strict";
const TFTry = (() => {
  const SLOTS = GC.SLOTS, DECK = 40, blank = (w, h) => new Uint8ClampedArray(w * h * 4);
  const word = (s) => String(s).replace(/(^|-)[a-z]/g, (x) => x.toUpperCase());

  /* Cards to complete a deck: they attack, defend, draw, discard, destroy and answer, so that the moments of the player's cards come. */
  const MONSTER = { type: "monster" }, SPELL = { type: "spell", subtype: "normal" }, TRAP = { type: "trap", subtype: "normal" };
  const plain = (name, race, attribute, level, atk, def) => ({ name, head: [1, 0, race, attribute, level, 1, 0, 0], atk, def, list: [] });
  const does = (name, kind, timing, steps, more = {}) => ({ name, head: [kind === SPELL ? 2 : 3, 0, 0, 0, 0, 0, 0, 0], atk: 0, def: 0, list: [TFWriter.normalizeProgram(kind, { program: 1, timing, do: steps, ...more })] });
  const training = () => [
    plain("Training Dragon", 1, 1, 4, 1700, 1000), plain("Training Warrior", 15, 5, 4, 1500, 1200), plain("Training Fiend", 3, 2, 3, 1200, 900), plain("Training Beast", 11, 6, 2, 800, 1600),
    plain("Training Aqua", 14, 3, 4, 1300, 1900), plain("Training Pyro", 4, 4, 1, 400, 300), plain("Training Machine", 7, 1, 6, 2200, 1500), plain("Training Rock", 6, 5, 4, 600, 2000),
    does("Training Draw", SPELL, "activate", [{ verb: "draw", side: "self", n: 1 }], { cost: { kind: "discard", n: 1 } }),
    does("Training Blast", SPELL, "activate", [{ verb: "destroy", side: "both", from: ["monster", "spell_trap"], pick: "choose", count: 1 }]),
    does("Training Mill", SPELL, "activate", [{ verb: "mill", side: "both", n: 2 }]),
    does("Training Return", SPELL, "activate", [{ verb: "summon", side: "self", from: ["graveyard"], pick: "choose", count: 1 }]),
    does("Training Ambush", TRAP, "on_attack", [{ verb: "destroy", pick: "culprit" }]),
    does("Training Echo", TRAP, "activate", [{ verb: "damage", side: "opponent", n: 300 }]),
  ].map((c, i) => ({ id: "training." + (i + 1), name: c.name, description: "", archetypes: [], head: c.head, atk: c.atk, def: c.def,
    scripts: c.list.map((r) => ["effect-a.lua", new TextEncoder().encode(TFWriter.build(r))]) }));

  function open(module, cards) {
    const helpers = training(), refused = [], monsters = new Set(cards.filter((c) => c.head[0] === 1).map((c) => c.id)), mine = [];
    for (const c of cards) {
      const why = c.like ? "it uses the effect of a card of the game, which is only in the game itself" : GC.refusal(c, monsters) || GC.effects(c).problems[0];
      if (why) refused.push([c.name, why]);
      if (!GC.refusal(c, monsters)) mine.push(c);
    }
    if (mine.length > SLOTS - helpers.length) mine.splice(SLOTS - helpers.length).forEach((c) => refused.push([c.name, `a file of the game has room for ${SLOTS} cards, with the training cards`]));
    const all = [...mine, ...helpers], picture = { picture: blank(78, 78), strip: blank(96, 12), medium: blank(64, 64), small: blank(22, 30) };
    const lab = TFLab.open(module, GC.build(all.map((card, slot) => ({ slot, card, like: 0, ...picture }))));
    lab.console();                                                               // "n of n cards added"
    const numbers = new Map(all.map((c, slot) => [c.id, lab.number(slot)])), byNumber = new Map(all.map((c) => [numbers.get(c.id), c]));
    all.forEach((c) => { if (!numbers.get(c.id)) refused.push([c.name, "the game does not read it"]); });
    const usable = mine.filter((c) => numbers.get(c.id) && !c.token), isExtra = (c) => c.head[0] === 1 && (c.head[5] & 2) !== 0;
    const main = usable.filter((c) => !isExtra(c)), extra = usable.filter(isExtra);

    function deck(n, player, fill, focus) {
      const out = [], put = (c) => { const most = Math.max(1, c.copies ?? 3); for (let i = 0; i < most && out.length < DECK; i++) out.push(numbers.get(c.id)); };
      const first = main.find((c) => c.id === focus), rest = main.filter((c) => c !== first), room = fill ? 9 : 14, start = rest.length > room ? (n * 2 + player) * room % rest.length : 0;
      if (first) put(first);
      for (let i = 0; i < Math.min(room, rest.length); i++) put(rest[(start + i) % rest.length]);
      for (let i = 0; out.length < DECK; i++) out.push(numbers.get(fill || !main.length ? helpers[i % helpers.length].id : main[i % main.length].id));
      const turned = extra.length ? n % extra.length : 0;
      const side = [...extra.slice(turned), ...extra.slice(0, turned)].sort((a, b) => (b.id === focus) - (a.id === focus)).flatMap((c) => Array(Math.min(3, c.copies || 1)).fill(numbers.get(c.id)));
      return { main: out, extra: side.slice(0, 15) };
    }
    function play(n, { fill = true, focus = null } = {}) {
      const duel = lab.duel({ decks: [deck(n, 0, fill, focus), deck(n, 1, fill, focus)], seed: n, first: n & 1 }), played = new Set(), used = new Set();
      for (const [kind, a, , c] of duel.events) {
        const card = byNumber.get(kind === 5 || kind === 2 ? a : -1);
        if (card && kind === 5) used.add(card.id);
        if (card && kind === 2 && c < 32 && (c & 15) < 11) played.add(card.id);
      }
      return { ...duel, played, used };
    }

    // ---- in words
    const PHASES = ["Draw Phase", "Standby Phase", "Main Phase", "Battle Phase", "Main Phase 2", "End Phase"], PLACES = { 11: "hand", 12: "Extra Deck", 13: "Deck", 14: "Graveyard", 15: "banished cards" };
    const tokenName = (n) => { const t = TFWriter.GAME_TOKENS.find((x) => x.number === n); return (t ? t.label + " " : "") + "Token"; };
    const nameOf = (n) => "\u0001" + (byNumber.has(n) ? byNumber.get(n).name : tokenName(n)) + "\u0002", who = (p) => "Player " + (p + 1);
    const looks = (look, monster) => (monster ? (look & 1 ? (look & 2 ? "in Defense Position" : "in Attack Position") : "face-down") : look & 1 ? "face-up" : "face-down");
    function moved(number, from, to, look) {
      const card = nameOf(number), p = to >> 4, z = to & 15, q = from >> 4, y = from & 15, theirs = p !== q ? `${who(p)}'s ` : "", source = from >= 32 ? "" : y < 11 ? "field" : PLACES[y];
      if (to >= 32) return `${card} is gone`;
      if (from >= 32) return `${who(p)} gets ${card} ${looks(look, true)}`;
      if (z < 11) {
        if (y < 11) return p === q ? `${card} moves to another zone` : `${who(p)} takes control of ${card}`;
        return z < 5 ? `${who(p)} ${look & 1 ? "Summons" : "Sets"} ${card} from the ${source}${look & 1 ? " " + looks(look, true) : ""}` : `${who(p)} ${look & 1 ? "plays" : "Sets"} ${card}${y === 11 ? "" : " from the " + source}`;
      }
      if (y === 13 && z === 11) return `${who(p)} draws ${card}`;
      if (z === 11) return `${card} goes from the ${source} to ${theirs || who(p) + "'s "}hand`;
      if (z === 15) return `${card} is banished from the ${source}`;
      return `${card} goes from the ${source} to the ${theirs ? theirs : ""}${PLACES[z]}`;
    }
    function lines(duel) {
      const out = [];
      const put = (kind, text, ...numbersOf) => out.push({ kind, text, use: false, ids: numbersOf.map((n) => (byNumber.get(n) || {}).id).filter(Boolean) });
      const stats = new Map();
      let started = false, phase = null;
      for (const [kind, a, b, c, d] of duel.events) {
        if (kind === 0) { if (phase) phase = null; put("turn", `Turn ${b + 1}: ${who(a)}`); started = true; continue; }
        if (!started && kind === 1) { put("turn", `Turn 1: ${who(a)}`); started = true; }
        if (kind === 1) { phase = PHASES[b]; continue; }
        if (kind === 7) {                                                        // only when it is not what the card says, or was not
          const card = byNumber.get(a), key = a + "@" + b, printed = Boolean(card) && card.atk === c && card.def === d;
          if (printed && !stats.get(key)) continue;
          stats.set(key, !printed);
        }
        const text = kind === 2 ? moved(a, b, c, d) : kind === 3 ? `${nameOf(a)} is now ${looks(d, (b & 15) < 5)}` : kind === 4 ? `${who(a)}: ${b} \u2192 ${c} LP`
          : kind === 5 ? `${who(b)} uses ${nameOf(a)}${(c & 15) === 14 ? " in the Graveyard" : (c & 15) === 11 && byNumber.has(a) && byNumber.get(a).head[0] === 1 ? " from the hand" : ""}`
          : kind === 6 ? (b ? `${nameOf(a)} attacks ${nameOf(b)}` : `${nameOf(a)} attacks directly`) : kind === 7 ? `${nameOf(a)} has ${c} ATK, ${d} DEF`
          : kind === 8 ? `${nameOf(a)} has ${c} counter${c === 1 ? "" : "s"}` : a === 3 ? "Nobody wins" : `${who(a - 1)} wins`;
        if (phase && kind !== 9) { put("phase", phase); phase = null; }
        put(kind === 9 ? "end" : "line", text, ...(kind === 9 || kind === 4 ? [] : kind === 6 ? [a, b] : [a]));
        out[out.length - 1].use = kind === 5;
      }
      if (duel.result === "endless") put("end", "Stopped here: " + duel.why);
      return out;
    }
    const decoder = new TextDecoder(), HOLDS = ["always", "equipped"];
    const uses = (id) => {
      const c = byNumber.get(numbers.get(id));
      return Boolean(c) && (c.head[0] !== 1 || c.scripts.some(([name, bytes]) => { const r = name.startsWith("effect-") ? TFWriter.parse(decoder.decode(bytes)) : undefined;
        return r === undefined ? false : r === null ? !/Effect\.continuous/.test(decoder.decode(bytes)) : !TFWriter.rulesOf(r).length && !HOLDS.includes(r.timing); }));
    };
    return { refused, play, lines, uses, cards: usable, console: () => lab.console() };
  }
  return { open, word };
})();
if (typeof module !== "undefined") { module.exports = TFTry; }
