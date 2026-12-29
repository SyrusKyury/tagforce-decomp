// Recipes: decks of the player that a character plays in a part of the story. The list is kept as recipes.json beside the cards (GC); from it
// recipes.bin is made, which platform/pc/recipes.c reads (its first comment is the format).
const TFRecipes = (() => {
  const FIRST = 0x163, END = 0x180, RECORD = 330, VERSION = 1, SIZES = { main: [40, 80], extra: [0, 15], side: [0, 30] };       // as RecipeData of the game names them: side is the Extra Deck, extra the Side Deck
  const MADE = 2;                                          // how a recipe is made of a deck; the older ones are made again
  const MONTHS = ['May', 'June', 'July', 'August', 'September', 'October', 'November', 'December'], DAYS = [31, 30, 31, 31, 30, 31, 30, 31];
  // the first day of each part, as the game starts it (scal_start)
  const STARTS = { 1: [1, 1], 2: [4, 1], 3: [4, 3] }, LAST = [8, 31];
  const date = ([m, d]) => m * 100 + d, text = ([m, d]) => `${d} ${MONTHS[m - 1]}`;

  /* Why a recipe cannot be used, '' when it can. */
  function refusal(r) {
    if (!r.name || !r.name.trim()) return 'it has no name';
    if (!(r.character >= 2 && r.character < 0x98)) return 'its character is not installed';
    if (!r.parts || r.parts.some((p) => !STARTS[p])) return 'choose a part of the story';      // none: only in events
    for (const x of [r.from, r.to]) if (!x || !(x[0] >= 1 && x[0] <= 8 && x[1] >= 1 && x[1] <= DAYS[x[0] - 1])) return 'a date does not exist';
    if (date(r.from) > date(r.to)) return 'the last day is before the first one';
    for (const [k, [least, most]] of Object.entries(SIZES)) {
      const n = ((r.deck || {})[k] || []).length;
      if (n < least || n > most) return k === 'main' ? `the deck has ${n} cards: it needs 40 to 80` : `too many cards in the ${k === 'side' ? 'Extra' : 'Side'} Deck`;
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

  /* ---- decks of patches (deck.toml): deck -> what a recipe of the list has. slots: { card id: slot } of the installed cards. A Fusion Monster can be anywhere:
     the game puts it into the Extra Deck (platform/pc/recipes.c). lost: the cards that are not installed. */
  const dayOf = (s) => [Number(s.slice(0, 2)) - 4, Number(s.slice(3))];
  function ofPatch(deck, slots, extra = () => false, people = {}) {
    const main = [], more = [], lost = [];
    for (const c of deck.card || []) {
      const n = c.number !== undefined ? c.number : c.id in slots ? 0x8000 + slots[c.id] : 0;
      if (!n) { lost.push(c.id); continue; }
      for (let i = 0; i < c.count; i++) (extra(c) && more.length < 30 ? more : main).push(n);
    }
    return { recipe: { key: deck.id, name: deck.name.trim(), character: typeof deck.character === 'string' ? people[deck.character] || 0 : deck.character, characterName: deck.character_name || `Character ${deck.character}`, parts: [...deck.parts].sort(), from: dayOf(deck.from), to: dayOf(deck.to),
      unlocked: deck.unlocked === true, v: MADE, deck: { main, extra: [], side: more } }, lost };
  }
  /* Makes the list hold these recipes of patches and no others: decks once given in a menu of the page go too. A deck keeps its number while it is there, and gets it again
     when it comes back as long as nobody else has it: the save remembers numbers. Returns { in: [name], out: [[name, why]] }. */
  function sync(s, made) {
    const keys = s.keys = s.keys || {}, now = new Map(made.map((m) => [m.recipe.key, m])), out = [], added = [];
    for (const r of s.list.filter((x) => !x.key)) remove(s, r.id);
    for (const r of s.list.filter((x) => !now.has(x.key))) { keys[r.key] = { id: r.id, off: Boolean(r.off) }; remove(s, r.id); }
    for (const { recipe, lost } of now.values()) {
      const why = refusal(recipe), at = s.list.findIndex((x) => x.key === recipe.key), old = keys[recipe.key];
      if (why) {
        if (at >= 0) { keys[recipe.key] = { id: s.list[at].id, off: Boolean(s.list[at].off) }; remove(s, s.list[at].id); }
        out.push([recipe.name, why + (lost.length ? `, ${lost.length} of its cards are not installed` : '')]);
        continue;
      }
      if (at >= 0) { s.list[at] = { ...recipe, id: s.list[at].id, ...(s.list[at].off ? { off: true } : {}) }; added.push(recipe.name); continue; }
      const own = old && s.gone.includes(old.id) ? old.id : freeId(s);
      if (!own) { out.push([recipe.name, `there is room for ${END - FIRST} recipes`]); continue; }
      s.gone = s.gone.filter((x) => x !== own);
      for (const k of Object.keys(keys)) if (keys[k].id === own && k !== recipe.key) delete keys[k];
      s.list.push({ ...recipe, id: own, ...(old && old.off ? { off: true } : {}) });
      added.push(recipe.name);
    }
    return { in: added, out };
  }

  /* ---- which number each deck has, for a copy of the saves; adopt takes over those of another browser: the list is made again from the patches (sync). */
  const numbers = (s) => Object.fromEntries([...Object.entries(s.keys || {}).map(([k, x]) => [k, x.id]).filter(([, id]) => !s.list.some((r) => r.id === id)), ...s.list.filter((r) => r.key).map((r) => [r.key, r.id])]);
  function adopt(s, theirs) {
    const mine = numbers(s), used = new Set(Object.values(theirs)), off = (k) => Boolean((s.list.find((r) => r.key === k) || (s.keys || {})[k] || {}).off);
    const all = { ...Object.fromEntries(Object.entries(mine).filter(([k, id]) => !(k in theirs) && !used.has(id))), ...theirs };
    s.keys = Object.fromEntries(Object.entries(all).map(([k, id]) => [k, { id, off: off(k) }]));
    s.list = [];
    s.gone = [...new Set(Object.values(all))];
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
  return { numbers, adopt, FIRST, END, MADE, refusal, overlaps, never, freeId, add, remove, ofPatch, sync, build, state, save, describe };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = TFRecipes;
