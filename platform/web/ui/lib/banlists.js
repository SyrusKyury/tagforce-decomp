// Banlists: which cards are forbidden, limited and semi-limited. Those of the patches (banlist.toml, docs/banlists.md) and the two of the game; from them
// banlists.bin is made, which platform/pc/banlists.c reads (its first comment is the format). The card editor uses this file too.
const TFBanlists = (() => {
  const VERSION = 1, HEADER = 16, RECORD = 80, MOST = 62, LIMITS = [[0, 'Forbidden'], [1, 'Limited'], [2, 'Semi-Limited']];
  /* The two lists of the game. The cards of the first one are only on the disc: the game puts them in by itself. The other one is ll_default_limits in
     src/liblimitlist/ll_util.c: the cards by their number, for each limit. */
  const SECOND = [[5860, 5835, 4481, 4580, 4913, 5285, 5660, 5371, 5868, 5657, 5375, 5433, 4901, 4911, 4907, 4844, 4860, 4343, 4842, 5724, 4678, 4342, 4960, 5360, 5945, 4984, 5005, 5406], [4024, 4026, 4023, 4025, 5719, 5031, 4054, 5880, 4758, 6027, 6654, 5030, 6042, 5323, 6236, 4027, 6000, 5655, 4597, 4108, 6603, 4740, 5780, 4900, 4891, 5189, 5181, 4898, 4909, 4818, 5212, 5432, 4821, 4812, 6511, 5180, 4966, 4354, 5213, 5688, 5539, 4885, 5217, 5129, 6054, 5114, 4667, 4887, 4956, 5404, 5124, 5448, 4989], [5881, 4434, 4762, 5650, 5162, 5328, 4895, 5350, 4963, 5134, 6280, 6284]];
  const GAME = [{ id: 'game:1', key: 1, replaces: 'first', name: 'Default Settings', about: 'The list a new game begins with' }, { id: 'game:2', key: 2, replaces: 'second', name: 'Second list of the game', about: 'The other one in the menu of the game', rows: SECOND.flatMap((l, limit) => l.map((c) => [c, limit])) }];

  /* The number the save knows a list by: made from its id, so it is the same in every browser. */
  function keyOf(id) {
    let h = 0x811c9dc5;
    for (let i = 0; i < id.length; i++) h = Math.imul(h ^ id.charCodeAt(i), 0x01000193) >>> 0;
    return h > 2 ? h : h + 3;
  }
  /* A list of a patch with the numbers the game has. slots: { card id: place } of the installed cards; lost: the cards that are not installed. */
  function ofPatch(list, slots) {
    const rows = [], lost = [];
    for (const c of list.card || []) {
      const n = c.number !== undefined ? c.number : c.id in slots ? 0x8000 + slots[c.id] : 0;
      if (n) rows.push([n, c.limit]); else lost.push(c.id);
    }
    const old = GAME.find((g) => g.replaces === list.replaces);
    return { list: { id: old ? old.id : list.id, key: old ? old.key : keyOf(list.id), name: list.name.trim(), rows, ...(list.cover !== undefined ? { cover: list.cover } : {}), ...(old ? { changed: true } : {}) }, lost };
  }
  /* All there are, those of the game first. mine: what ofPatch gave; of two in the place of the same list of the game the last one holds. */
  function all(mine) {
    const theirs = mine.filter((x) => x.changed), own = [...new Map(mine.filter((x) => !x.changed).map((x) => [x.key, x])).values()];
    return [...GAME.map((g) => theirs.filter((x) => x.key === g.key).pop() || g), ...own.slice(0, MOST)];
  }
  /* chosen: the id of the default, '' for none. With no list of the player and no choice there is no file, and the game does all as always. */
  function build(lists, chosen) {
    const first = lists.find((l) => l.id === chosen), used = lists.filter((l) => l.rows);
    if (!first && lists.every((l) => GAME.includes(l))) return new Uint8Array(0);
    const size = HEADER + RECORD * used.length + 4 * used.reduce((n, l) => n + l.rows.length, 0), out = new Uint8Array(size), v = new DataView(out.buffer);
    out.set([84, 70, 66, 76]);                             // TFBL
    v.setUint32(4, VERSION, true); v.setUint32(8, used.length, true); v.setUint32(12, first ? first.key : 0, true);
    let at = HEADER + RECORD * used.length;
    used.forEach((l, i) => {
      const o = HEADER + RECORD * i, name = l.name.replace(/[\u0000-\u001f]/g, ' ');
      [l.key, at, l.rows.length, GAME.includes(l) ? 1 : 0].forEach((n, k) => v.setUint32(o + 4 * k, n, true));
      for (let k = 0; k < Math.min(name.length, 31); k++) v.setUint16(o + 16 + 2 * k, name.charCodeAt(k), true);
      for (const [card, limit] of l.rows) { v.setUint16(at, card, true); v.setUint16(at + 2, limit, true); at += 4; }
    });
    return out;
  }
  const counts = (rows) => LIMITS.map(([n, word]) => [rows.filter(([, l]) => l === n).length, word]).filter(([n]) => n).map(([n, word]) => `${n} ${word}`).join(', ') || 'no card';
  return { GAME, LIMITS, MOST, keyOf, ofPatch, all, build, counts };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = TFBanlists;
