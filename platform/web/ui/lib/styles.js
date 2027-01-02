// What the player can wear: the costumes, heads and clothes of the game, and how a patch changes them (style.toml, docs/styles.md), to styles.bin, which platform/pc/styles.c reads (its first comment is the format).
// Without a patch the game uses the same list: tests/game-styles/make.js writes it to platform/pc/styles_default.h. lib/game_cards.js calls this.
const TFStyles = (() => {
  const STYLE = 204, SAY = 128, HEAD = 16 + 4 * 2 * SAY, CONDITION = 12, MOST = 160, KINDS = ['full', 'head', 'clothes', 'hair'];
  const PEOPLE = { 2: 'Jaden Yuki', 3: 'Syrus Truesdale', 4: 'Chumley Huffington', 5: 'Alexis Rhodes', 6: 'Chazz Princeton', 7: 'Bastion Misawa', 8: 'Zane Truesdale', 9: 'Vellian Crowler', 10: 'Lyman Banner', 11: 'Atticus Rhodes', 12: 'Camula', 13: 'Tania', 14: 'Don Zaloog', 15: 'Abidos the Third', 16: 'Titan',
    17: 'Amnael', 18: 'Kagemaru', 19: 'Damon', 20: 'Belowski', 21: 'Jasmine', 22: 'Mindy', 23: 'Wheeler', 24: 'Blair', 25: 'Para', 26: 'Dox', 27: 'Dark Magician Girl', 28: 'Jinzo', 29: 'Kumazo Huffington', 30: 'Sadie', 31: 'Dorothy', 32: 'Slade Princeton', 33: 'Jagger Princeton', 35: 'Gerard', 36: 'Fonda Fontaine',
    37: 'The Gambler', 38: 'Yasmin', 39: 'Chancellor Sheppard', 40: 'Nightshroud' };
  /* The numbers never change: each is a cell of the save. made: a character (1 the player), a head of the students, or clothes: 0 red, 1 yellow, 2 blue, 3 those of the girls. Page 1 of the duelists are 2 to 8, page 2 the others. */
  const GAME = [
    { id: 'game.original', number: 0, name: 'The original', kind: 'full', made: 1, open: true, condition: [] },
    ...Object.entries(PEOPLE).map(([n, name]) => [Number(n), name]).map(([n, name]) => ({ id: 'game.character-' + n, number: n, name, kind: 'full', made: n, open: false,
      ...(n < 9 ? { condition: [{ is: 'friendship', who: n, least: 9 }], hint: `The highest friendship with ${name}` } : { condition: [{ is: 'won', who: n, least: 10 }], hint: `10 duels won against ${name}` }) })),
    ...Array.from({ length: 10 }, (_, i) => ({ id: 'game.head-' + (i + 1), number: 41 + i, name: (i < 5 ? 'Boy ' : 'Girl ') + (i % 5 + 1), kind: 'head', made: i, open: i % 5 === 0, ...(i % 5 ? { price: 1000 } : {}), condition: [] })),
    { id: 'game.slifer-red', number: 51, name: 'Slifer Red', kind: 'clothes', made: 0, open: true, condition: [] },
    { id: 'game.ra-yellow', number: 52, name: 'Ra Yellow', kind: 'clothes', made: 1, open: false, condition: [{ is: 'rank-won', rank: 'yellow', least: 10 }], hint: '10 duels won against Ra Yellow' },
    { id: 'game.obelisk-blue', number: 53, name: 'Obelisk Blue', kind: 'clothes', made: 2, open: false, condition: [{ is: 'style', style: 'game.ra-yellow' }, { is: 'rank-won', rank: 'blue', least: 20 }], hint: 'Ra Yellow, and 20 duels won against Obelisk Blue' },
    { id: 'game.obelisk-girls', number: 54, name: 'Obelisk Blue, girls', kind: 'clothes', made: 3, open: false, condition: [{ is: 'style', style: 'game.ra-yellow' }, { is: 'rank-won', rank: 'blue', least: 20 }], hint: 'Ra Yellow, and 20 duels won against Obelisk Blue' },
  ];
  /* What the girl of the shop says: when he comes to the styles, when he buys one, when he has too little DP, and when he comes and there is a sale. A patch changes them with the id SHOP. */
  const SHOP = 'game.shop', SAYS = { enter: 'These are the styles I have. Take your time and look around!', bought: 'Thank you! It suits you. You can put it on in your PDA.', poor: 'Oh... You do not have enough DP for this one.', sale: 'Some of these are special today. Look at the prices!' };
  const IS_TIME = 5;                                       // kind of a condition, platform/pc/events.c
  const SELL = ['price', 'sale_price', 'sale_from', 'sale_to', 'sale_only'];
  const byId = new Map(GAME.map((s) => [s.id, s]));
  /* Outfits, heads, clothes and hair of the author: a picture beside style.toml (ui/lib/looks.js). Their numbers, too, are cells of the save: FIRST and up; the page keeps which id has which. */
  const FIRST = 60, drawn = (id, number, name = 'Outfit', kind = 'full') => ({ id, number, name, kind, made: 0x100 + number, drawn: true, open: false, condition: [] });
  let own = [];
  const know = (list) => { own = list.map((x) => drawn(x.id, x.number, x.name, x.kind)); }, all = () => [...GAME, ...own];
  const number = (id) => (byId.get(id) || own.find((x) => x.id === id) || {}).number;
  /* Gives a number to every id without one; those of outfits that are gone are given again when all are taken. Returns the ids without room. */
  function giveNumbers(numbers, ids) {
    const left = [];
    for (const id of ids) {
      if (id in numbers) continue;
      const used = new Set(Object.values(numbers));
      let n = FIRST;
      while (used.has(n)) n++;
      if (n >= MOST) {
        const gone = Object.keys(numbers).find((x) => !ids.includes(x));
        if (!gone) { left.push(id); continue; }
        n = numbers[gone]; delete numbers[gone];
      }
      numbers[id] = n;
    }
    return left;
  }
  /* A style as a patch leaves it: what its style.toml has takes the place of what the game has. */
  const without = (style) => Object.fromEntries(Object.entries(style).filter(([k]) => !SELL.includes(k)));
  const changed = (style, by) => (by ? { ...without(style), ...Object.fromEntries(SELL.filter((k) => by[k] !== undefined).map((k) => [k, by[k]])), ...(by.name ? { name: by.name } : {}), open: by.open === true, any: by.any === true, condition: by.condition || [], hint: by.hint || '' } : style);
  const clean = (text, most) => String(text || '').replace(/[\u0000-\u001f]/g, ' ').trim().slice(0, most);

  const day = (s) => (Number(s.slice(0, 2)) - 4) * 100 + Number(s.slice(3));                      // as a condition has it: May is month 1

  /* changes: Map(id -> style.toml). on: what conditions ask for, as TFEvents.build has it. -> { bytes, out: [[name, why]] }; one whose condition asks for something that is not installed stays locked. */
  function build(changes, on) {
    const out = [], asked = [], list = all().map((s) => changed(s, changes.get(s.id)));
    for (const kind of KINDS.slice(0, 3)) if (!list.some((s) => s.kind === kind && s.open)) list.find((s) => s.kind === kind).open = true;      // there is always something to wear
    const rows = list.map((s) => {
      const got = s.open ? [] : s.condition.map((c) => TFEvents.condition(c, { ...on, style: number })), lacks = got.find((c) => typeof c === 'string');
      if (lacks) { out.push([s.name, lacks]); return { ...s, rows: s.price ? [[IS_TIME, 0, 0, 0, 0]] : [] }; }      // a price alone would sell it: no quarter of an hour has the number 0
      return { ...s, rows: got };
    });
    for (const s of rows) { s.first = asked.length; asked.push(...s.rows); }
    const bytes = new Uint8Array(HEAD + STYLE * rows.length + CONDITION * asked.length), v = new DataView(bytes.buffer), write = (at, text) => { for (let i = 0; i < text.length; i++) v.setUint16(at + 2 * i, text.charCodeAt(i), true); };
    bytes.set([84, 70, 83, 84]);                           // TFST
    v.setUint32(4, 2, true); v.setUint32(8, rows.length, true); v.setUint32(12, asked.length, true);
    Object.keys(SAYS).forEach((k, i) => write(16 + 2 * SAY * i, clean((changes.get(SHOP) || {})[k] || SAYS[k], SAY - 1)));
    rows.forEach((s, i) => {
      const o = HEAD + STYLE * i;
      bytes.set([s.number, KINDS.indexOf(s.kind), s.open ? 1 : 0, s.any ? 1 : 0], o);
      v.setUint16(o + 4, s.made, true); v.setUint16(o + 6, s.rows.length, true); v.setUint16(o + 8, s.first, true);
      write(o + 12, clean(s.name, 23) || 'Style'); write(o + 60, s.open ? '' : clean(s.hint, 63));
      if (s.open || !s.price) return;
      v.setUint32(o + 188, s.price, true); v.setUint32(o + 192, s.sale_price || 0, true); v.setUint16(o + 200, s.sale_only && s.sale_from ? 1 : 0, true);
      if (s.sale_from) { v.setUint16(o + 196, day(s.sale_from), true); v.setUint16(o + 198, day(s.sale_to), true); }
    });
    asked.forEach(([kind, not, who, least, most], k) => { const p = HEAD + STYLE * rows.length + CONDITION * k; bytes.set([kind, not], p); v.setUint16(p + 2, who, true); v.setUint32(p + 4, least, true); v.setUint32(p + 8, most, true); });
    return { bytes, out };
  }
  return { all, know, giveNumbers, drawn, GAME, KINDS, MOST, SHOP, SAYS, number, changed, build };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = TFStyles;
