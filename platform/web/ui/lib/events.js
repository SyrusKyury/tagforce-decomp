// Events made by the player: from what a patch has (event.toml, docs/events.md) to events.bin, which platform/pc/events.c reads (its first comment is the format).
// The scripts are in the instructions of the game's own ones (src/libstory/s_vm.c). lib/game_cards.js keeps the numbers and calls this.
const TFEvents = (() => {
  const MOST = 150, RECORD = 72, CONDITION = 12, FRAMES = 30, ENTRIES = 32, AFTER = 60000, STEPS = 400, BYTES = 2 << 20;
  const STARTS = ['', 'talk', 'auto', 'partner'], DAYS = { week: 1, sunday: 2, all: 3 }, HAPPENS = { once: 0, again: 1, must: 2 }, LEFT = { seen: 1, won: 2, lost: 4 };
  const OP = { left: 0xC351, right: 0xC352, tell: 0xC358, leave: 0xC357, shut: 0xC35A, ask: 0xC35B, answer: 0xC35C, friend: 0xC3A4, foe: 0xC3A5, pay: 0xC3A6, cost: 0xC3A7, card: 0xC3B1, dark: 0xC3BF, light: 0xC3BE, duel: 0xC3C5, tag: 0xC3C6, second: 0xC3C7, partner: 0xC3C8, join: 0xC3F3, sandwich: 0xC3A1, take: 0xC403, rule: 0xC3CC, after: 0xC3CE, named: 0xC3D7, stop: 0xC3D9, deck: 0xC3F6, shake: 0xC3C2, place: 0xC3F7, walk: 0xC3F8, turn: 0xC3F9, gone: 0xC3FA, wait: 0xC3FB, if: 0xC3FC, else: 0xC3FD, end: 0xC3FE, style: 0xC3FF, music: 0xC400, room: 0xC401, picture: 0xC402 };
  const IS = ['', 'friendship', 'story', 'event', 'date', 'time', 'money', 'card', 'won', 'lost', 'partner', 'known', 'chance', 'medals', 'rank-won', 'style', 'worn', 'sandwich'], RANKS = ['', 'red', 'yellow', 'blue', 'teacher'], MOST_OF = { friendship: 9, story: 100, money: 0xFFFFFFFF, medals: 999, card: 0xFFFFFFFF, sandwich: 0xFFFFFFFF, won: 0xFFFFFFFF, lost: 0xFFFFFFFF };
  const slotOf = (time) => { const [h, m] = time.split(':').map(Number); return (h * 60 + m - 345) / 15 + 1; };      // "05:45" is 1, "23:45" is 73
  const dayOf = (s) => [Number(s.slice(0, 2)) - 4, Number(s.slice(3))];
  const words = (text) => text.trim().replace(/\{player\}/gi, '\u300aPLAYER\u300b').replace(/[\u0000-\u0009\u000b-\u001f]/g, ' ');

  /* Gives a number to every id without one: the save has a byte for each. A number stays with its id; when all are taken, those of events that are gone are given again.
     Returns the ids without room. */
  function giveNumbers(numbers, ids) {
    const left = [], used = new Set(Object.values(numbers));
    let next = 0;
    for (const id of ids) {
      if (id in numbers) continue;
      while (used.has(next)) next++;
      let n = next;
      if (n >= MOST) {
        const gone = Object.keys(numbers).find((x) => !ids.includes(x));
        if (!gone) { left.push(id); continue; }
        n = numbers[gone]; delete numbers[gone];
      }
      numbers[id] = n; used.add(n);
    }
    return left;
  }

  /* What an event has to have left: seen, won, lost, or an answer. */
  const left = (result) => { const a = /^answer (\d)$/.exec(result || ''); return a ? 8 * Number(a[1]) : LEFT[result || 'seen']; };
  const inCalendar = (e) => { const [a, b] = [e.from, e.to].map((s) => Date.UTC(2006, Number(s.slice(0, 2)) - 1, Number(s.slice(3)))); return e.calendar === false ? 0 : (b - a) / 864e5 < 7 ? 2 : 1; };      // a long one is marked on its first day only
  /* A condition: [kind, not, who, least, most], or a text that says what is missing. */
  function condition(c, on) {
    const row = (who, least, most) => [IS.indexOf(c.is), c.not ? 1 : 0, who, least, most];
    if (c.is === 'event') { const n = on.event(c.event); return n === undefined ? `the event ${c.event} is not installed` : row(n, left(c.result), 0); }
    if (c.is === 'date') return row(0, ...[dayOf(c.from), dayOf(c.to)].map(([m, d]) => m * 100 + d));
    if (c.is === 'time') return row(0, c.at ? slotOf(c.at) : 1, c.until ? slotOf(c.until) - 1 : 73);
    if (c.is === 'chance') return row(0, 1, c.percent);
    if (c.is === 'card') { const n = on.card(c); return n ? row(n, c.least ?? 1, c.most ?? MOST_OF.card) : 'a card it asks for is not installed'; }
    if (c.is === 'sandwich') return row(c.sandwich, c.least ?? 1, c.most ?? MOST_OF.sandwich);
    if (c.is === 'money' || c.is === 'medals') return row(0, c.least ?? 0, c.most ?? MOST_OF[c.is]);
    if (c.is === 'rank-won') return row(RANKS.indexOf(c.rank), c.least ?? 1, c.most ?? 0xFFFFFFFF);
    if (c.is === 'style' || c.is === 'worn') { const n = on.style(c.style); return n === undefined ? `the style ${c.style} is not there` : row(n, 1, 1); }
    const who = on.person(c.who);
    if (!who) return `${c.who} is not installed`;
    return c.is === 'partner' || c.is === 'known' ? row(who, 1, 1) : row(who, c.least ?? (c.is === 'won' || c.is === 'lost' ? 1 : 0), c.most ?? MOST_OF[c.is]);
  }

  /* The instructions of one event. on: { person(who) -> number 2 to 151 or 0, card(step) -> number, or 0x8000 + slot, or 0, deck(id or number) -> recipe or 0 }.
     { code: [[op, a, b, c, d]], texts, entries, asked: the conditions, those of the event itself first } or { why }. */
  function compile(event, number, on) {
    const code = [[1, 0, 0, 0, 0]], texts = [], entries = [], known = new Set(), waiting = [], blocks = new Map(), asked = [], conditions = (event.condition || []).map((c) => ({ of: c.step || '', row: condition(c, on) })), lacks = conditions.find((c) => typeof c.row === 'string');
    if (lacks) return { why: lacks.row };
    const askFor = (name) => { const rows = conditions.filter((c) => c.of === name).map((c) => c.row), at = asked.length; asked.push(...rows); return [at, rows.length]; };
    askFor('');
    let why = '';
    const text = (t) => { texts.push(t); return texts.length - 1; }, put = (op, a = 0, b = 0, c = 0, d = 0) => { code.push([op, a, b, c, d]); };
    const person = (who) => { const n = on.person(who); if (!n && !why) why = `${who} is not installed`; return n ? n - 1 : 1; };      // scripts count one less than the lists
    const actor = (who) => (who === 0 ? 0 : person(who));                                                                                          // on the map the player has the 0
    const moves = (event.step || []).some((s) => s.kind === 'place'), plays = (event.step || []).some((s) => s.kind === 'music'), shows = (event.step || []).some((s) => s.kind === 'picture');
    const music = (m) => { if (m.to) put(OP.music, m.to === 'silence' ? 1 : 0); else if (m.file) { const n = on.music ? on.music(event.id, m.file) : undefined; if (n === undefined && !why) why = `the music ${m.file} is not there`; put(OP.music, 3, n || 0); } else put(OP.music, 2, m.track); };
    /* where: who stands where on the map, by what the scene has done so far. After a duel the room is loaded again and they have to come back. */
    const tidy = (where) => { if (where.dark) put(OP.light, FRAMES); if (shows) put(OP.picture, 0); if (moves) put(OP.gone, 0); if (plays) put(OP.music, 0); }, over = (where) => { tidy(where); put(0); };
    for (const s of event.step || []) blocks.set(s.block || '', [...(blocks.get(s.block || '') || []), s]);
    /* The duel of step s, whose three ways on are the entries from at on. */
    function prepare(s, at) {
      const decks = [], deck = (id, whose) => { const n = id ? on.deck(id) : 0; if (id && !n && !why) why = `the deck ${id} is not installed`; if (n) decks.push([n, whose]); };
      put(s.second ? OP.tag : OP.duel, person(s.who));
      deck(s.deck, 0);
      if (s.second) { put(OP.second, person(s.second)); put(OP.partner, s.partner ? person(s.partner) : 0); deck(s.second_deck, 1); if (s.partner) deck(s.partner_deck, 2); }
      for (const d of decks) put(OP.deck, ...d);
      put(OP.rule, 2, 1, 1);
      put(OP.after, ...[0, 1, 2].map((k) => AFTER + number * ENTRIES + at + k), 0);
      put(OP.stop);
    }
    /* A piece is a block and those of its questions; what follows a duel is a piece of its own. deep: inside an answer. */
    function write(name, where) {
      for (const s of blocks.get(name) || []) {
        if (why) return true;
        if (s.kind === 'say') {
          const who = person(s.who);
          if (!known.has(who)) { known.add(who); put(OP.named, who); }
          put(s.side === 'left' ? OP.left : OP.right, who, s.face || 1, 0, text(words(s.say)));
        } else if (s.kind === 'tell') put(OP.tell, 0, 0, 0, text(words(s.say)));
        else if (s.kind === 'leave') { put(OP.leave); put(OP.shut); } else if (s.kind === 'ask') {
          put(OP.ask, 0, 0, 0, text(s.answers.map((a) => words(a).replace(/\n/g, ' ') + '\n').join('')));
          const before = { ...where, at: new Map(where.at) };
          s.answers.forEach((a, i) => { const then = i ? { ...before, at: new Map(before.at) } : where; put(OP.answer, i + 1); write(s.goes[i] || '-', then); });
          put(OP.answer, 11);
        } else if (s.kind === 'if') {
          const no = { ...where, at: new Map(where.at) };
          put(OP.if, ...askFor(s.when), s.any ? 1 : 0);
          write(s.yes || '-', where);
          put(OP.else);
          write(s.no || '-', no);
          put(OP.end);
        } else if (s.kind === 'duel') {
          const at = entries.length;
          if (at + 3 > ENTRIES) { why = why || 'too many duels, 10 at most'; return true; }
          prepare(s, at);
          entries.push(0, 0, 0);
          waiting.push(...[s.won, s.lost, s.draw || s.lost].map((next, k) => [at + k, next, { at: new Map(where.at), music: where.music }, s.again && k ? [s, at] : null]));      // again: until he wins
          return true;                                    // the scene stops here: the duel begins
        } else if (s.kind === 'card') { const n = on.card(s); if (!n && !why) why = 'a card it gives is not installed'; for (let i = 0; i < (s.count || 1); i++) put(OP.card, n || 1, 1); } else if (s.kind === 'money') put(s.amount < 0 ? OP.cost : OP.pay, Math.abs(s.amount));
        else if (s.kind === 'take') { if (s.sandwich) { for (let i = 0; i < (s.count || 1); i++) put(OP.sandwich, s.sandwich, 2); } else { const n = on.card(s); if (!n && !why) why = 'a card it takes is not installed'; put(OP.take, n || 1, s.count || 1); } } else if (s.kind === 'join') put(OP.join, person(s.who));
        else if (s.kind === 'picture') { const n = s.file && on.picture ? on.picture(event.id, s.file) : undefined; if (s.file && n === undefined && !why) why = `the picture ${s.file} is not there`; put(OP.picture, s.file ? (n || 0) + 1 : 0); } else if (s.kind === 'room') {
          put(OP.leave); put(OP.shut);
          if (s.to === 'map') { tidy(where); put(OP.room, 0); put(OP.stop); return true; }      // the scene is over, and the player on the map of the island
          if (shows) put(OP.picture, 0);
          put(OP.room, s.room);
          if (where.music && where.music.to !== 'room') music(where.music);      // src/libstory/s_mode.c takes it in place of that of the room
          where.at.clear(); where.dark = false;            // it is light there
        } else if (s.kind === 'music') { music(s); where.music = s; } else if (s.kind === 'style') { const n = on.style(s.style); if (n === undefined && !why) why = `the style ${s.style} is not there`; put(OP.style, n || 0, s.wear ? 1 : 0); } else if (s.kind === 'friendship') put(s.points < 0 ? OP.foe : OP.friend, person(s.who), Math.abs(s.points));
        else if (s.kind === 'place') { put(OP.place, actor(s.who), s.x, s.z, s.dir ?? 1); where.at.set(s.who, [s.x, s.z, s.dir ?? 1]); } else if (s.kind === 'walk') {
          const from = where.at.get(s.who), dx = from ? s.x - from[0] : 0, dz = from ? s.z - from[1] : 0;
          put(OP.walk, actor(s.who), s.x, s.z, (s.run ? 1 : 0) | (s.meanwhile ? 2 : 0));
          where.at.set(s.who, [s.x, s.z, Math.abs(dx) > Math.abs(dz) ? (dx > 0 ? 7 : 3) : dz < 0 ? 5 : 1]);
        } else if (s.kind === 'turn') {
          const at = where.at.get(s.who);
          put(OP.turn, actor(s.who), s.to !== undefined ? 8 : s.dir, s.to !== undefined ? actor(s.to) : 0);
          if (at && s.dir !== undefined) where.at.set(s.who, [at[0], at[1], s.dir]);
        } else if (s.kind === 'gone') { put(OP.gone, actor(s.who)); where.at.delete(s.who); } else if (s.kind === 'wait') put(OP.wait, s.seconds ? Math.max(1, Math.round(s.seconds * FRAMES)) : 0);
        else if (s.kind === 'shake') put(OP.shake, Math.max(1, Math.round(s.seconds * FRAMES)), s.strength || 2);
        else if (s.kind === 'fade') { where.dark = s.to === 'dark'; put(where.dark ? OP.dark : OP.light, Math.max(1, Math.round((s.seconds || 1) * FRAMES))); }
      }
      return false;
    }
    const first = { at: new Map(), dark: false };
    if (!write('', first)) over(first); else put(0);
    while (waiting.length && !why) {
      const [entry, name, before, again] = waiting.shift(), where = { at: new Map(before.at), dark: false, music: before.music };
      entries[entry] = code.length;
      code.push([1, again ? 1 : 0, 0, 0, 0]);
      if (where.music && where.music.to !== 'room') music(where.music);      // the room has begun with its own again
      if (blocks.has(name || '-')) where.at.forEach(([x, z, dir], who) => put(OP.place, actor(who), x, z, dir));
      const ended = write(name || '-', where);
      if (again && !ended) { prepare(...again); put(0); } else if (!ended) over(where); else put(0);
    }
    return why ? { why } : { code, texts, entries, asked };
  }

  /* list: [{ number, event }], sorted as they are tried. Returns { bytes, out: [[name, why]], in: [name] }. */
  function build(list, on) {
    const made = [], out = [];
    let size = 12;
    for (const { number, event } of list) {
      const talk = event.start === 'talk' || event.start === 'partner' ? on.person(event.who) : 0, friend = event.friendship ? on.person(event.friend || event.who) : 0, before = event.after ? on.event(event.after) : 255, c = compile(event, number, on);
      let why = c.why || '', name = 0;
      if (!why && event.start !== 'auto' && !talk) why = `${event.who} is not installed`;
      if (!why && event.friendship && !friend) why = 'the character of the friendship is not installed';
      if (!why && before === undefined) why = `the event ${event.after} is not installed`;
      if (why) { out.push([event.name, why]); continue; }
      name = c.texts.push(event.name.replace(/[\u0000-\u001f]/g, ' ')) - 1;
      const room = RECORD + CONDITION * c.asked.length + 10 * c.code.length + 4 * c.texts.length + 2 * c.texts.reduce((n, t) => n + t.length + 1, 0) + 4 * c.entries.length + 16;
      if (size + room > BYTES) { out.push([event.name, 'no room: all events can have 2 MB together']); continue; }
      size += room;
      made.push({ number, event, talk, friend, before, name, ...c });
    }
    if (!made.length) return { bytes: new Uint8Array(0), out, in: [] };
    const bytes = new Uint8Array(size), v = new DataView(bytes.buffer);
    let at = 12 + RECORD * made.length;
    const room = (n) => { at = at + 3 & ~3; const o = at; at += n; return o; };
    bytes.set([84, 70, 69, 86]);                           // TFEV
    v.setUint32(4, 3, true); v.setUint32(8, made.length, true);
    made.forEach(({ number, event: e, talk, friend, before, name, code, texts, entries, asked }, i) => {
      const o = 12 + RECORD * i, need = left(e.result), own = (e.condition || []).filter((x) => !x.step).length;
      const until = e.until ? slotOf(e.until) - 1 : 73;    // "until 12:00" ends with the quarter before
      bytes.set([number, STARTS.indexOf(e.start), talk, (e.parts || [1, 2, 3]).reduce((n, p) => n | 1 << (p - 1), 0), ...dayOf(e.from), ...dayOf(e.to), e.at ? slotOf(e.at) : 1, until, e.room || 0, DAYS[e.days || 'all'],
        friend, ...(e.friendship || [0, 0]), before, before === 255 ? 0 : need, e.not ? 1 : 0, e.area ? 1 : 0, e.mark === false ? 1 : 0], o);
      bytes.set(e.area || [0, 0, 0, 0], o + 52);
      const code_at = room(10 * code.length), offsets = room(4 * texts.length), letters = texts.reduce((n, t) => n + t.length + 1, 0) || 1, text_at = room(2 * letters), entries_at = room(4 * entries.length), asked_at = room(CONDITION * asked.length);
      code.forEach((c, k) => c.forEach((x, j) => v.setUint16(code_at + 10 * k + 2 * j, x, true)));
      let pos = 0;
      texts.forEach((t, k) => { v.setUint32(offsets + 4 * k, pos, true); for (let j = 0; j < t.length; j++) v.setUint16(text_at + 2 * (pos + j), t.charCodeAt(j), true); pos += t.length + 1; });
      entries.forEach((x, k) => v.setUint32(entries_at + 4 * k, x, true));
      [code_at, code.length, offsets, texts.length, text_at, 2 * letters, entries_at, entries.length].forEach((x, k) => v.setUint32(o + 20 + 4 * k, x, true));
      v.setUint32(o + 56, asked_at, true); v.setUint32(o + 60, asked.length, true); bytes.set([own, e.any ? 1 : 0, inCalendar(e), HAPPENS[e.happens || 'once']], o + 64); v.setUint32(o + 68, name, true);
      asked.forEach(([kind, not, who, least, most], k) => { const p = asked_at + CONDITION * k; bytes.set([kind, not], p); v.setUint16(p + 2, who, true); v.setUint32(p + 4, least, true); v.setUint32(p + 8, most, true); });
    });
    return { bytes: bytes.slice(0, at), out, in: made.map((m) => m.event.name) };
  }

  /* How a character becomes the partner of the player ([team] and [[way]] of character.toml) as an event, or null when the one he borrows from says it. What he takes is taken last, when all has gone well. */
  const WAYS = { card: (w) => ({ is: 'card', ...(w.number !== undefined ? { number: w.number } : { id: w.id }), least: w.count || 1 }), sandwich: (w) => ({ is: 'sandwich', sandwich: w.sandwich, least: w.count || 1 }), money: (w) => ({ is: 'money', least: w.amount }),
    friendship: (w, who) => ({ is: 'friendship', who, least: w.least, most: 9 }), won: (w, who) => ({ is: 'won', who, least: w.least }), event: (w) => ({ is: 'event', event: w.event, ...(w.result ? { result: w.result } : {}) }) };
  const gives = (w) => (w.kind === 'card' && !w.keep) || w.kind === 'sandwich' || w.kind === 'money';
  function ofCharacter(c) {
    const ways = c.way || [], team = c.team || {}, who = c.id, step = [], condition = [];
    if (c.changes || !ways.length) return null;
    let blocks = 0;
    const say = (block, text) => { if (text) { const [face, words] = TFLooks.mood(text); step.push({ block, kind: 'say', who, ...(face ? { face } : {}), say: words }); } }, fresh = () => `b${++blocks}`;
    /* The ways of this list, one after the other, from block on; then he is the partner. */
    function write(block, list, asks) {
      const needs = list.filter((w) => WAYS[w.kind]), due = list.filter(gives);
      if (needs.length) {
        const when = fresh(), yes = fresh(), no = fresh();
        condition.push(...needs.map((w) => ({ step: when, ...WAYS[w.kind](w, who) })));
        step.push({ block, kind: 'if', when, yes, no });
        say(no, team.missing || asks || 'Come back when you are ready.');
        block = yes;
      }
      if (due.length && asks) {
        const yes = fresh(), no = fresh();
        say(block, asks);
        step.push({ block, kind: 'ask', answers: ['Here you are.', 'Not now.'], goes: [yes, no] });
        block = yes;
      }
      for (const w of list.filter((x) => x.kind === 'question')) {
        const goes = w.answers.map(() => fresh());
        say(block, w.ask);
        step.push({ block, kind: 'ask', answers: w.answers, goes });
        goes.forEach((g, i) => { if (i !== w.right - 1) say(g, w.wrong || team.missing || 'No... that is not it.'); });
        block = goes[w.right - 1];
      }
      if (list.some((w) => w.kind === 'duel')) {
        const won = fresh(), lost = fresh();
        say(block, team.duel || "Show me what you can do. Let's duel!");
        step.push({ block, kind: 'duel', who, won, lost });
        say(lost, team.lost || 'Not yet. Try again another day!');
        block = won;
      }
      for (const w of due) step.push(w.kind === 'money' ? { block, kind: 'money', amount: -w.amount } : w.kind === 'sandwich' ? { block, kind: 'take', sandwich: w.sandwich, count: w.count || 1 } : { block, kind: 'take', ...(w.number !== undefined ? { number: w.number } : { id: w.id }), count: w.count || 1 });
      say(block, team.yes || (c.partner || [])[0] || "All right. From today we're partners!");
      step.push({ block, kind: 'join', who });
    }
    const first = fresh();
    if (team.join === 'one' && ways.length > 1) {          // the player chooses
      const words = (w) => (w.words || { card: `${w.keep ? 'Show' : 'Give'} ${w.name || 'a card'}`, sandwich: `Give ${w.name || 'a sandwich'}`, money: `Pay ${w.amount} DP`, duel: 'Let\'s duel for it!', question: 'Ask me something!', friendship: 'We are friends!', won: 'You know how I duel!', event: 'After all that happened!' }[w.kind]).slice(0, 40);
      const list = ways.slice(0, 4), goes = [...list.map(() => fresh()), fresh()];
      say(first, team.asks || 'What do I get for it?');
      step.push({ block: first, kind: 'ask', answers: [...list.map(words), 'Never mind.'], goes });
      list.forEach((w, i) => write(goes[i], [w], ''));
    } else write(first, ways, team.asks || '');
    step.forEach((s) => { if (s.block === first) delete s.block; });
    return { id: c.id + '.partner', name: `${c.name}, partner`, start: 'partner', who, parts: [1, 2, 3], from: '05-01', to: '12-31', happens: 'again', calendar: false, mark: false, step, ...(condition.length ? { condition } : {}) };
  }
  return { ofCharacter, MOST, STEPS, IS, left, condition, giveNumbers, compile, build, slotOf, words };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = TFEvents;
