// Full-screen pictures of the author for the scenes of events (docs/events.md): the PNG or JPG of a patch to pictures.bin, which platform/pc/pictures.c reads (its first comment is the format). lib/game_cards.js calls this.
const TFPictures = (() => {
  const W = 480, H = 272, MOST = 60, BYTES = 3 * W * H;
  /* A picture at the size of the screen: what is too wide or too high is cut off at both sides. */
  async function read(file) {
    const image = await createImageBitmap(new Blob([file])), c = Object.assign(document.createElement('canvas'), { width: W, height: H }), g = c.getContext('2d', { willReadFrequently: true });
    const k = Math.max(W / image.width, H / image.height), w = W / k, h = H / k;
    g.imageSmoothingQuality = 'high';
    g.drawImage(image, (image.width - w) / 2, (image.height - h) / 2, w, h, 0, 0, W, H);
    return g.getImageData(0, 0, W, H).data;
  }
  /* list: of read, dots of four bytes. */
  function build(list) {
    if (!list.length) return new Uint8Array(0);
    const out = new Uint8Array(16 + BYTES * list.length), v = new DataView(out.buffer);
    out.set([84, 70, 80, 73]);                             // TFPI
    v.setUint32(4, 1, true); v.setUint32(8, list.length, true);
    list.forEach((dots, i) => { for (let k = 0, o = 16 + BYTES * i; k < W * H; k++, o += 3) { out[o] = dots[4 * k]; out[o + 1] = dots[4 * k + 1]; out[o + 2] = dots[4 * k + 2]; } });
    return out;
  }
  /* events: Map(id -> event with songs: { name: bytes }) -> { bytes, number(id, name) -> its place or undefined, out: [[name, why]] }; the same file in two events is there once. */
  async function collect(events, reader = read) {
    const list = [], places = new Map(), made = new Map(), out = [];
    for (const [id, e] of events) {
      for (const name of new Set((e.step || []).filter((s) => s.kind === 'picture' && s.file).map((s) => s.file))) {
        const bytes = (e.songs || {})[name], same = bytes && [...made].find(([b]) => b.length === bytes.length && b.every((x, i) => x === bytes[i]));
        if (!bytes) { out.push([e.name, `the picture ${name} is missing`]); continue; }
        if (same) { places.set(id + '/' + name, same[1]); continue; }
        if (list.length >= MOST) { out.push([e.name, `no room for the picture ${name}: ${MOST} at most`]); continue; }
        try {
          const dots = await reader(bytes);
          made.set(bytes, list.length); places.set(id + '/' + name, list.length);
          list.push(dots);
        } catch (x) { out.push([e.name, `this browser cannot read the picture ${name}`]); }
      }
    }
    return { bytes: build(list), number: (id, name) => places.get(id + '/' + name), out };
  }
  return { W, H, MOST, build, collect, read };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = TFPictures;
