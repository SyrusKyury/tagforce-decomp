// Music of the author for the scenes of events (docs/events.md): a sound file of a patch to music.bin, which platform/pc/music.c plays (its first comment is the format). lib/game_cards.js calls this.
const TFMusic = (() => {
  const RATE = 44100, BLOCK = 1024, MOST = 200, SECONDS = 360, BYTES = 120 << 20;
  const INDEX = [-1, -1, -1, -1, 2, 4, 6, 8], STEPS = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552,
    1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767];

  /* IMA ADPCM, a quarter of the size. Each block of 1024 samples begins with where both channels are, so that the music can begin again. left, right: -1 to 1. */
  function encode(left, right) {
    const n = Math.min(left.length, SECONDS * RATE), blocks = Math.ceil(n / BLOCK), out = new Uint8Array(blocks * (8 + BLOCK)), v = new DataView(out.buffer), state = [[0, 0], [0, 0]];
    for (let b = 0; b < blocks; b++) {
      const o = b * (8 + BLOCK);
      [left, right].forEach((wave, c) => {
        const s = state[c];
        v.setInt16(o + 4 * c, s[0], true); out[o + 4 * c + 2] = s[1];
        for (let i = 0; i < BLOCK; i++) {
          const x = Math.round((wave[b * BLOCK + i] || 0) * 32767), step = STEPS[s[1]];
          let d = x - s[0], code = 0, diff = step >> 3, k = step;
          if (d < 0) { code = 8; d = -d; }
          for (const bit of [4, 2, 1]) { if (d >= k) { code |= bit; d -= k; diff += k; } k >>= 1; }
          s[0] = Math.max(-32768, Math.min(32767, s[0] + (code & 8 ? -diff : diff)));
          s[1] = Math.max(0, Math.min(88, s[1] + INDEX[code & 7]));
          out[o + 8 + i] |= c ? code << 4 : code;
        }
      });
    }
    return { bytes: out, samples: n };
  }
  /* A sound file as the browser reads it, at 44100 samples a second. */
  async function read(file) {
    const sound = await new OfflineAudioContext(2, 1, RATE).decodeAudioData(file.slice().buffer);
    return encode(sound.getChannelData(0), sound.getChannelData(sound.numberOfChannels > 1 ? 1 : 0));
  }
  /* list: of read. */
  function build(list) {
    if (!list.length) return new Uint8Array(0);
    const head = 16 + 16 * list.length, out = new Uint8Array(list.reduce((n, x) => n + x.bytes.length, head)), v = new DataView(out.buffer);
    let at = head;
    out.set([84, 70, 77, 85]);                             // TFMU
    v.setUint32(4, 1, true); v.setUint32(8, list.length, true);
    list.forEach((x, i) => { v.setUint32(16 + 16 * i, at, true); v.setUint32(20 + 16 * i, x.bytes.length, true); v.setUint32(24 + 16 * i, x.samples, true); out.set(x.bytes, at); at += x.bytes.length; });
    return out;
  }
  /* events: Map(id -> event with songs: { name: bytes }) -> { bytes, number(id, name) -> its place or undefined, out: [[name, why]] }; the same file in two events is there once. */
  async function collect(events, reader = read) {
    const list = [], places = new Map(), made = new Map(), out = [];
    let size = 0;
    for (const [id, e] of events) {
      for (const name of new Set((e.step || []).filter((s) => s.kind === 'music' && s.file).map((s) => s.file))) {
        const bytes = (e.songs || {})[name], same = bytes && [...made].find(([b]) => b.length === bytes.length && b.every((x, i) => x === bytes[i]));
        if (!bytes) { out.push([e.name, `the music ${name} is missing`]); continue; }
        if (same) { places.set(id + '/' + name, same[1]); continue; }
        try {
          const song = await reader(bytes);
          if (list.length >= MOST || size + song.bytes.length > BYTES) { out.push([e.name, `no room for the music ${name}`]); continue; }
          size += song.bytes.length;
          made.set(bytes, list.length); places.set(id + '/' + name, list.length);
          list.push(song);
        } catch (x) { out.push([e.name, `this browser cannot read the music ${name}`]); }
      }
    }
    return { bytes: build(list), number: (id, name) => places.get(id + '/' + name), out };
  }
  return { encode, build, collect, read, BLOCK };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = TFMusic;
