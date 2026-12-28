// Characters made by the player: from what a patch has (character.toml, a picture) to characters.bin, which platform/pc/characters.c reads (its first
// comment is the format). lib/game_cards.js keeps the numbers and calls this.
const TFCharacters = (() => {
  // the numbers the game keeps for characters and never uses; the save has a place for each
  const NUMBERS = [47, 48, 49, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 108, 116, 122, 124, 128, 130, 132, 133, 134, 135];
  const RANKS = ['', 'red', 'yellow', 'blue', 'teacher'], DAYS = { week: 1, sunday: 2, all: 3 }, PLACES = 64, NAME = 20, SAYS_AT = 80 + 8 * PLACES, RECORD = SAYS_AT + 8, W = 64, H = 128;
  const MOMENTS = ['talk', 'first', 'partner', 'joined', 'gift', 'challenge', 'accept', 'refuse', 'beaten', 'won', 'draw'];      // HOST_SAYS_* of include/host_characters.h
  const slotOf = (time) => { const [h, m] = time.split(':').map(Number); return (h * 60 + m - 345) / 15 + 1; };      // "05:45" is 1, "23:45" is 73

  const dayOf = (s) => [Number(s.slice(0, 2)) - 4, Number(s.slice(3))];                                              // month 1 of the story is May

  /* Gives a number to every id without one. A number stays with its id, because the save remembers how well the two of you know each other; when all are taken, those of
     characters that are gone are given again. Returns the ids without room. */
  function giveNumbers(people, ids) {
    const left = [];
    for (const id of ids) {
      if (id in people) continue;
      let n = NUMBERS.find((x) => !Object.values(people).includes(x));
      if (!n) {
        const gone = Object.keys(people).find((x) => !ids.includes(x));
        if (!gone) { left.push(id); continue; }
        n = people[gone]; delete people[gone];
      }
      people[id] = n;
    }
    return left;
  }

  /* Where the picture goes in the 51x84 of the game: whole and as large as it can be, standing on the lower edge. */
  function fit(w, h) { const k = Math.min(51 / w, 84 / h); return [(51 - w * k) / 2, 84 - h * k, w * k, h * k]; }
  async function picture(art) {
    let image;
    try { image = await createImageBitmap(new Blob([art.bytes], { type: art.type })); } catch (e) { return null; }
    const c = Object.assign(document.createElement('canvas'), { width: W, height: H }), g = c.getContext('2d');
    g.imageSmoothingQuality = 'high';
    g.drawImage(image, ...fit(image.width, image.height));
    return g.getImageData(0, 0, W, H).data;
  }

  /* {player} is the name of the player: the game has a tag for it. */
  const words = (text) => text.trim().replace(/\{player\}/gi, '\u300aPLAYER\u300b').replace(/[\u0000-\u0009\u000b-\u001f]/g, ' ').slice(0, 240);

  /* list: [{ number, character, pixels }], pixels: RGBA of 64x128 or null. gim: that of GC. */
  function build(list, gim) {
    if (!list.length) return new Uint8Array(0);
    const head = 12 + RECORD * list.length, chunks = [], places = list.map(({ character: c }) => (c.place || []).map((p) => ({ ...p, slot: slotOf(p.from) })).sort((a, b) => a.slot - b.slot).slice(0, PLACES));
    let at = head + 15 & ~15;
    const put = (bytes) => { const o = at; chunks.push([o, bytes]); at = at + bytes.length + 15 & ~15; return o; };
    const pictures = list.map((x) => (x.pixels ? put(gim(3, 32, W, H, new Uint8Array(x.pixels.buffer, x.pixels.byteOffset, x.pixels.length))) : 0));
    const says = list.map(({ character: c }, i) => {
      const all = [...places[i].flatMap((p, k) => (p.say || []).map((t) => [0, k, words(t)])), ...MOMENTS.flatMap((m, k) => (c[m] || []).map((t) => [k, 255, words(t)]))].filter(([, , t]) => t).slice(0, 1000);
      if (!all.length) return [0, 0];
      const size = all.reduce((n, [, , t]) => n + 2 * (t.length + 1), 8 * all.length), bytes = new Uint8Array(size), v = new DataView(bytes.buffer), o = put(bytes);
      let pos = 8 * all.length;
      all.forEach(([moment, line, t], k) => {
        bytes[8 * k] = moment; bytes[8 * k + 1] = line; v.setUint32(8 * k + 4, o + pos, true);
        for (let j = 0; j < t.length; j++) v.setUint16(pos + 2 * j, t.charCodeAt(j), true);
        pos += 2 * (t.length + 1);
      });
      return [all.length, o];
    });
    const out = new Uint8Array(at), v = new DataView(out.buffer);
    out.set([84, 70, 67, 72]);                             // TFCH
    v.setUint32(4, 2, true); v.setUint32(8, list.length, true);
    chunks.forEach(([o, bytes]) => out.set(bytes, o));
    list.forEach(({ number, character: c }, i) => {
      const o = 12 + RECORD * i, name = c.name.trim().replace(/[\u0000-\u001f]/g, ' ').slice(0, NAME);
      out.set([number, c.page, RANKS.indexOf(c.rank), c.like, c.open === false ? 0 : 1, places[i].length, (c.parts || [1, 2, 3]).reduce((n, p) => n | 1 << (p - 1), 0)], o);
      out.set([...dayOf(c.from || '05-01'), ...dayOf(c.to || '12-31')], o + 76);
      for (let k = 0; k < name.length; k++) v.setUint16(o + 8 + 2 * k, name.charCodeAt(k), true);
      v.setUint32(o + 72, pictures[i], true);
      places[i].forEach((p, k) => out.set([p.slot, DAYS[p.days || 'all'], p.room || 0, (p.dir || 0) | (p.walk || 0) << 4, p.x || 0, p.z || 0], o + 80 + 8 * k));
      v.setUint16(o + SAYS_AT, says[i][0], true); v.setUint32(o + SAYS_AT + 4, says[i][1], true);
    });
    return out;
  }
  return { NUMBERS, RANKS, MOMENTS, words, PLACES, slotOf, giveNumbers, fit, picture, build };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = TFCharacters;
