// Characters made by the player: from what a patch has (character.toml, a picture) to characters.bin, which platform/pc/characters.c reads (its first
// comment is the format). lib/game_cards.js keeps the numbers and calls this.
const TFCharacters = (() => {
  // the numbers the game keeps for characters and never uses; the save has a place for each
  const NUMBERS = [47, 48, 49, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 108, 116, 122, 124, 128, 130, 132, 133, 134, 135];
  const RANKS = ['', 'red', 'yellow', 'blue', 'teacher', '', 'other'], DAYS = { week: 1, sunday: 2, all: 3 }, PLACES = 64, NAME = 20, SAYS_AT = 80 + 8 * PLACES, PHRASE = 20, MORE_AT = SAYS_AT + 8, SANDWICHES = 50, RECORD = MORE_AT + 8 + SANDWICHES + 2, W = 64, H = 128;
  const MOMENTS = ['talk', 'first', 'partner', 'joined', 'gift', 'challenge', 'accept', 'refuse', 'beaten', 'won', 'draw', 'favourite', 'loves', 'enjoys', 'likes', 'soso', 'dislikes', 'hates'];      // HOST_SAYS_* of include/host_characters.h
  const TASTES = MOMENTS.slice(11);                                                                                // how he likes a sandwich, 0 to 6
  /* The one he is like refuses every sandwich: a friend always has an answer of his own. */
  const THANKS = { favourite: 'My favourite! How did you know? Thank you, {player}!', loves: 'I love this one! Thank you so much!', enjoys: 'Oh, this is really good. Thanks!', likes: 'Thanks! I like it.', soso: "It's not bad. Thanks.", dislikes: "Hmm... this isn't really for me.", hates: "Ugh! I can't stand this one!" };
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
  /* The big figure: 256x256, on the lower edge. */
  function fitLarge(w, h) { const k = Math.min(256 / w, 256 / h); return [(256 - w * k) / 2, 256 - h * k, w * k, h * k]; }
  /* large: the big figure. Else his face: the square where the lists and duels of the game look for it, and once more below for the screens that show it larger (HOST_PORTRAIT_64). */
  async function picture(art, large) {
    let image;
    try { image = await createImageBitmap(new Blob([art.bytes], { type: art.type })); } catch (e) { return null; }
    if (!large) return small(image, 1).getContext('2d').getImageData(0, 0, W, H).data;
    const c = Object.assign(document.createElement('canvas'), { width: 256, height: 256 }), g = c.getContext('2d', { willReadFrequently: true });
    g.imageSmoothingQuality = 'high';
    g.drawImage(image, ...fitLarge(image.width, image.height));
    return g.getImageData(0, 0, 256, 256).data;
  }
  /* The small picture, k times as large as the game has it. */
  function small(image, k) {
    const c = Object.assign(document.createElement('canvas'), { width: W * k, height: H * k }), g = c.getContext('2d', { willReadFrequently: true });
    g.scale(k, k);
    g.imageSmoothingQuality = 'high';
    if (TFLooks.isPortrait(image)) g.drawImage(image, ...fit(image.width, image.height));
    else TFLooks.drawFace(g, image, ...TFLooks.SEEN);
    g.clearRect(0, 84, W, H - 84);
    TFLooks.drawFace(g, image, 0, 88, 40, 40);
    return c;
  }

  /* {player} is the name of the player: the game has a tag for it. */
  const words = (text) => text.trim().replace(/\{player\}/gi, '\u300aPLAYER\u300b').replace(/[\u0000-\u0009\u000b-\u001f]/g, ' ').slice(0, 240);

  const phrase = (moment, rule, text, looks = 0) => { const [face, said] = TFLooks.mood(text); return [moment, rule, words(said), looks, face]; };

  const bytesOf = (text) => { const b = new Uint8Array(2 * text.length + 2), v = new DataView(b.buffer); for (let k = 0; k < text.length; k++) v.setUint16(2 * k, text.charCodeAt(k), true); return b; };
  /* When a phrase can be said, 11 bytes from the second one on: its line of the timetable (255 any), friendship, room, parts, days, and the event that has to be over. */
  const when = (l) => [255, ...(l.friendship || [0, 0]), l.room || 0, (l.parts || []).reduce((n, p) => n | 1 << (p - 1), 0), ...(l.from || l.to ? [...dayOf(l.from || '05-01'), ...dayOf(l.to || '12-31')] : [0, 0, 0, 0]), ...(l.after ? [l.number + 1, TFEvents.left(l.result) | (l.not ? 128 : 0)] : [])];

  const big = (c) => (c.changes ? c.like < 41 : c.page < 3);                                                       // he has a figure and a page of text

  /* event(id): the number of an event, undefined for one that is not installed; what is said only after that is left out.
     list: [{ number, character, pixels, large }], pixels: RGBA of 64x128 or null, large: of 256x256, for pages 1 and 2. gim: that of GC. */
  function build(list, gim, event = () => undefined) {
    if (!list.length) return new Uint8Array(0);
    const head = 12 + RECORD * list.length, chunks = [], places = list.map(({ character: c }) => (c.place || []).map((p) => ({ ...p, slot: slotOf(p.from) })).sort((a, b) => a.slot - b.slot).slice(0, PLACES));
    let at = head + 15 & ~15;
    const put = (bytes) => { const o = at; chunks.push([o, bytes]); at = at + bytes.length + 15 & ~15; return o; };
    const pictures = list.map((x) => (x.pixels ? put(gim(3, 32, W, H, new Uint8Array(x.pixels.buffer, x.pixels.byteOffset, x.pixels.length))) : 0));
    const figures = list.map((x) => (x.large ? put(gim(3, 32, 256, 256, new Uint8Array(x.large.buffer, x.large.byteOffset, x.large.length))) : 0));
    const profiles = list.map(({ character: c }) => (big(c) && c.profile ? put(bytesOf(c.profile.trim().replace(/[\u0000-\u0009\u000b-\u001f]/g, ' '))) : 0));
    const says = list.map(({ character: c }, i) => {
      const lines = (c.line || []).map((l) => (l.after ? { ...l, number: event(l.after) } : l)).filter((l) => (!l.after || l.number !== undefined) && (!l.worn || (typeof TFStyles !== 'undefined' && TFStyles.number(l.worn) !== undefined))), has = (m) => (c[m] || []).length || lines.some((l) => l.moment === m && !l.friendship && !l.room && !l.parts && !l.from && !l.to && !l.after && !l.worn), thanks = c.page === 1 ? TASTES.filter((m) => !has(m)) : [];
      const all = [...thanks.map((m) => [MOMENTS.indexOf(m), when({}), words(THANKS[m])]), ...places[i].flatMap((p, k) => (p.say || []).map((t) => phrase(0, [k], t))), ...MOMENTS.flatMap((m, k) => (c[m] || []).map((t) => phrase(k, when({}), t))), ...lines.map((l) => phrase(MOMENTS.indexOf(l.moment || 'talk'), when(l), l.say, l.worn ? 1 + TFStyles.number(l.worn) : 0))].filter(([, , t]) => t).slice(0, 1000);
      if (!all.length) return [0, 0];
      const size = all.reduce((n, [, , t]) => n + 2 * (t.length + 1), PHRASE * all.length), bytes = new Uint8Array(size), v = new DataView(bytes.buffer), o = put(bytes);
      let pos = PHRASE * all.length;
      all.forEach(([moment, rule, t, looks = 0, face = 0], k) => {
        bytes.set([moment, ...rule], PHRASE * k); v.setUint32(PHRASE * k + 12, o + pos, true); bytes[PHRASE * k + 16] = looks; bytes[PHRASE * k + 17] = face;
        for (let j = 0; j < t.length; j++) v.setUint16(pos + 2 * j, t.charCodeAt(j), true);
        pos += 2 * (t.length + 1);
      });
      return [all.length, o];
    });
    const out = new Uint8Array(at), v = new DataView(out.buffer);
    out.set([84, 70, 67, 72]);                             // TFCH
    v.setUint32(4, 4, true); v.setUint32(8, list.length, true);
    chunks.forEach(([o, bytes]) => out.set(bytes, o));
    list.forEach(({ number, character: c }, i) => {
      const o = 12 + RECORD * i, name = (c.changes && c.name.trim() === c.like_name ? '' : c.name).trim().replace(/[\u0000-\u001f]/g, ' ').slice(0, NAME);
      out.set([number, c.page || 0, c.changes ? 0 : RANKS.indexOf(c.rank), c.like, c.changes ? 2 : c.open === false ? 0 : 1, places[i].length, (c.parts || [1, 2, 3]).reduce((n, p) => n | 1 << (p - 1), 0)], o);
      out.set([...dayOf(c.from || '05-01'), ...dayOf(c.to || '12-31')], o + 76);
      for (let k = 0; k < name.length; k++) v.setUint16(o + 8 + 2 * k, name.charCodeAt(k), true);
      v.setUint32(o + 72, pictures[i], true);
      places[i].forEach((p, k) => out.set([p.slot, DAYS[p.days || 'all'], p.room || 0, (p.dir || 0) | (p.walk || 0) << 4, p.x || 0, p.z || 0], o + 80 + 8 * k));
      v.setUint16(o + SAYS_AT, says[i][0], true); v.setUint32(o + SAYS_AT + 4, says[i][1], true);
      v.setUint32(o + MORE_AT, figures[i], true); v.setUint32(o + MORE_AT + 4, profiles[i], true);
      for (let k = 1; k <= SANDWICHES; k++) out[o + MORE_AT + 7 + k] = TASTES.indexOf((c.sandwiches || {})[k] || 'likes');
    });
    return out;
  }
  return { big, small, NUMBERS, RANKS, MOMENTS, TASTES, fitLarge, words, PLACES, slotOf, giveNumbers, fit, picture, build };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = TFCharacters;
