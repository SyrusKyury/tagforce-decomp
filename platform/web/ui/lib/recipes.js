// Recipes: decks of the player that a character plays in a part of the story. The list is kept as recipes.json beside the cards (GC); from it
// recipes.bin is made, which platform/pc/recipes.c reads (its first comment is the format).
const TFRecipes = (() => {
  const FIRST = 0x163, END = 0x180, RECORD = 330, VERSION = 1, SIZES = { main: [40, 80], extra: [0, 15], side: [0, 30] };
  const MONTHS = ['May', 'June', 'July', 'August', 'September', 'October', 'November', 'December'], DAYS = [31, 30, 31, 31, 30, 31, 30, 31];
  // the first day of each part, as the game starts it (scal_start)
  const STARTS = { 1: [1, 1], 2: [4, 1], 3: [4, 3] }, LAST = [8, 31];
  const date = ([m, d]) => m * 100 + d, text = ([m, d]) => `${d} ${MONTHS[m - 1]}`;

  /* Why a recipe cannot be used, '' when it can. */
  function refusal(r) {
    if (!r.name || !r.name.trim()) return 'it has no name';
    if (!(r.character >= 2 && r.character < 0x98)) return 'choose a character';
    if (!r.parts || !r.parts.length || r.parts.some((p) => !STARTS[p])) return 'choose a part of the story';
    for (const x of [r.from, r.to]) if (!x || !(x[0] >= 1 && x[0] <= 8 && x[1] >= 1 && x[1] <= DAYS[x[0] - 1])) return 'a date does not exist';
    if (date(r.from) > date(r.to)) return 'the last day is before the first one';
    for (const [k, [least, most]] of Object.entries(SIZES)) {
      const n = ((r.deck || {})[k] || []).length;
      if (n < least || n > most) return k === 'main' ? `the deck has ${n} cards: it needs 40 to 80` : `too many cards in the ${k} deck`;
    }
    return '';
  }
  /* The other recipes of the character on some of the same days. The one that was added last is played there. */
  const overlaps = (r, list) => list.filter((o) => o.id !== r.id && !o.off && o.character === r.character && o.parts.some((p) => r.parts.includes(p)) && date(o.from) <= date(r.to) && date(o.to) >= date(r.from));
  /* Parts of r in which none of its days comes: a part begins later than they are over. */
  const never = (r) => r.parts.filter((p) => date(r.to) < date(STARTS[p]));

  /* A number no recipe has had yet, because the save remembers which numbers are unlocked. When all were used, the one that was given back first; 0 when all are in use. */
  function freeId(s) {
    for (let id = FIRST; id < END; id++) if (!s.list.some((r) => r.id === id) && !s.gone.includes(id)) return id;
    return s.gone.length ? s.gone[0] : 0;
  }
  function add(s, r) {
    const id = freeId(s);
    if (!id) throw new Error(`there is room for ${END - FIRST} recipes: remove one first`);
    const recipe = { ...r, id }, why = refusal(recipe);
    if (why) throw new Error(why);
    s.gone = s.gone.filter((x) => x !== id);
    s.list.push(recipe);
    return recipe;
  }
  function remove(s, id) {
    if (!s.list.some((r) => r.id === id)) return;
    s.list = s.list.filter((r) => r.id !== id);
    s.gone.push(id);
  }

  function build(list) {
    const on = list.filter((r) => !r.off && !refusal(r)), out = new Uint8Array(12 + RECORD * on.length), v = new DataView(out.buffer);
    out.set([84, 70, 82, 67]);                             // TFRC
    v.setUint32(4, VERSION, true); v.setUint32(8, on.length, true);
    on.forEach((r, i) => {
      const o = 12 + RECORD * i, name = r.name.trim().replace(/[\u0000-\u001f]/g, ' ');
      v.setUint16(o, r.id, true);
      out.set([r.character, r.parts.reduce((n, p) => n | 1 << (p - 1), 0), ...r.from, ...r.to, r.unlocked ? 1 : 0, 0, r.deck.main.length, r.deck.extra.length, r.deck.side.length], o + 2);
      for (let k = 0; k < Math.min(name.length, 31); k++) v.setUint16(o + 14 + 2 * k, name.charCodeAt(k), true);
      [['main', 78], ['extra', 238], ['side', 268]].forEach(([k, at]) => r.deck[k].forEach((c, n) => v.setUint16(o + at + 2 * n, c, true)));
    });
    return out;
  }

  async function dir() { return (await navigator.storage.getDirectory()).getDirectoryHandle('tagforce-cards', { create: true }); }
  async function state() {
    let raw;
    try { raw = await (await (await (await dir()).getFileHandle('recipes.json')).getFile()).text(); } catch (e) { return { list: [], gone: [] }; }
    return JSON.parse(raw);
  }
  async function save(s) {
    const bytes = build(s.list);
    for (const [name, data] of [['recipes.json', JSON.stringify(s)], ['recipes.bin', bytes]]) {
      const w = await (await (await dir()).getFileHandle(name, { create: true })).createWritable();
      await w.write(data); await w.close();
    }
    return bytes;
  }
  const describe = (r) => `Part ${r.parts.join(', ')}, ${text(r.from)} to ${text(r.to)}`;
  return { FIRST, END, MONTHS, DAYS, STARTS, LAST, refusal, overlaps, never, freeId, add, remove, build, state, save, describe };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = TFRecipes;
