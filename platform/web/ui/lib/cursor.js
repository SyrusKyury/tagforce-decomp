// The image of the mouse pointer over the game. Bundled sets are in ui/cursors/ (sets.json lists them, one PNG for each state); the player
// can also use an image of their own, which stays on this device. The system draws the pointer, so it never lags behind the hand.
// When anything goes wrong the normal system arrow is shown.
'use strict';
TF.cursor = (() => {
  const view = $('view'), DIR = 'ui/cursors/';
  const STATES = ['normal', 'busy', 'clickable', 'refused', 'dragging'];   // HOST_HINT_* of include/host_pointer.h, by number
  const SIZES = { small: 24, medium: 32, large: 48 };                      // CSS pixels
  const MAX_BYTES = 1 << 20, MAX_SIDE = 512, KEPT = 128;                   // the player's image: limits, and the side of the copy that is kept
  let list = [], now = { set: 'classic', size: 'medium', hot: [0, 0] }, css = null, shown = '', turn = 0;

  const read = (k) => { try { return JSON.parse(TF.get(k, 'null')); } catch (e) { return null; } };
  const kept = () => { const v = read('cursor-image'); return v && /^data:image\/png;base64,/.test(v.png) ? v : null; };
  const save = () => TF.set('cursor', JSON.stringify(now));

  // ---- pictures ----
  function canvas(side) { const c = document.createElement('canvas'); c.width = c.height = side; return c; }
  // the picture in the middle of a square, its proportions kept
  function fit(image, side) {
    const c = canvas(side), k = Math.min(side / image.width, side / image.height), w = image.width * k, h = image.height * k, g = c.getContext('2d');
    g.imageSmoothingQuality = 'high';
    g.drawImage(image, (side - w) / 2, (side - h) / 2, w, h);
    return c;
  }
  // the mark that tells the states apart on the player's own image; the bundled sets have it in their pictures
  function mark(c, state) {
    if (state === 'normal') return c;
    const g = c.getContext('2d'), s = c.width, r = s * .2, x = s - r - s * .02, y = x;
    const dot = (radius, color) => { g.fillStyle = color; g.beginPath(); g.arc(x, y, radius, 0, 7); g.fill(); };
    dot(r, '#fff'); dot(r * .84, { clickable: '#16a34a', refused: '#d63031', dragging: '#2b7de9', busy: '#464c5c' }[state]);
    g.strokeStyle = g.fillStyle = '#fff'; g.lineWidth = r * .26; g.lineCap = 'round'; g.lineJoin = 'round'; g.beginPath();
    const at = (...points) => points.forEach(([px, py], i) => g[i ? 'lineTo' : 'moveTo'](x + px * r, y + py * r));
    if (state === 'clickable') at([-.4, .02], [-.1, .32], [.42, -.3]);
    if (state === 'refused') { at([-.34, -.34], [.34, .34]); at([-.34, .34], [.34, -.34]); }
    if (state === 'dragging') { at([-.5, 0], [.5, 0]); at([0, -.5], [0, .5]); }
    if (state === 'busy') [-.42, 0, .42].forEach((px) => { g.moveTo(x + px * r, y); g.arc(x + px * r, y, r * .06, 0, 7); });
    g.stroke();
    return c;
  }
  async function decode(blob) {
    try { return await createImageBitmap(blob); } catch (e) { throw new Error('This image is damaged.'); }
  }
  async function bundled(id, state) {
    const r = await fetch(DIR + id + '/' + state + '.png');
    if (!r.ok) throw new Error('missing pointer image ' + id + '/' + state);
    return decode(await r.blob());
  }

  // ---- the player's file ----
  // Width and height from the first bytes: the name of a file proves nothing, and a huge picture must not be decoded.
  function header(b) {
    const v = new DataView(b.buffer, b.byteOffset, b.length), tag = (i) => String.fromCharCode(...b.subarray(i, i + 4));
    if (b.length >= 33 && v.getUint32(0) === 0x89504E47 && v.getUint32(4) === 0x0D0A1A0A && tag(12) === 'IHDR') return ['image/png', v.getUint32(16), v.getUint32(20)];
    if (b.length >= 30 && tag(0) === 'RIFF' && tag(8) === 'WEBP') {
      if (tag(12) === 'VP8X') return ['image/webp', 1 + (v.getUint32(24, true) & 0xFFFFFF), 1 + (v.getUint32(26, true) >>> 8)];
      if (tag(12) === 'VP8L') { const n = v.getUint32(21, true); return ['image/webp', 1 + (n & 0x3FFF), 1 + (n >>> 14 & 0x3FFF)]; }
      if (tag(12) === 'VP8 ') return ['image/webp', v.getUint16(26, true) & 0x3FFF, v.getUint16(28, true) & 0x3FFF];
    }
    return null;
  }
  // Uses an image of the player. hot: the pixel of the image that points, [x, y]. Rejects with the reason; the pointer then stays as it was.
  async function install(file, hot = [0, 0]) {
    if (file.size > MAX_BYTES) throw new Error('This image is larger than 1 MB.');
    const h = header(new Uint8Array(await file.arrayBuffer()));
    if (!h) throw new Error('Only PNG and WebP images can be used.');
    if (!h[1] || !h[2] || h[1] > MAX_SIDE || h[2] > MAX_SIDE) throw new Error('This image is ' + h[1] + ' x ' + h[2] + ' pixels. The limit is ' + MAX_SIDE + ' x ' + MAX_SIDE + '.');
    const image = await decode(new Blob([file], { type: h[0] })), side = Math.max(image.width, image.height);
    // drawn again: only the pixels are kept. The hot spot moves with the picture into the square
    const spot = [0, 1].map((i) => (Math.min(Math.max(hot[i], 0), [image.width, image.height][i] - 1) + (side - [image.width, image.height][i]) / 2) / side);
    const png = fit(image, KEPT).toDataURL('image/png');
    try { TF.set('cursor-image', JSON.stringify({ png })); } catch (e) { throw new Error('There is no room left on this device for the image.'); }
    now = { ...now, set: 'own', hot: spot };
    save();
    await build();
  }

  // ---- the pointer ----
  async function build() {
    const mine = ++turn, side = SIZES[now.size], own = now.set === 'own' && kept(), set = list.find((s) => s.id === now.set);
    let made = null;
    try {
      if (!own && !set) throw new Error('no pointer image');
      const base = own ? await decode(await (await fetch(own.png)).blob()) : null;
      const hot = (own ? now.hot : set.hot.map((v) => v / 64)).map((v) => Math.min(Math.floor(v * side), side - 1));
      made = [];
      for (const state of STATES) {
        const image = base || await bundled(set.id, state);
        const url = (k) => { const c = fit(image, side * k); return 'url("' + (base ? mark(c, state) : c).toDataURL('image/png') + '")'; };
        const sharp = 'image-set(' + url(1) + ' 1x, ' + url(2) + ' 2x) ' + hot.join(' ') + ', auto', plain = url(1) + ' ' + hot.join(' ') + ', auto';
        made.push(CSS.supports('cursor', sharp) ? sharp : plain);
      }
    } catch (e) {
      made = null;
      TF.log('POINTER_IMAGE: ' + e.message + ' The system arrow is used.');
    }
    if (mine !== turn) return;            // another choice was made in the meantime
    css = made; shown = '';
    follow();
    TF.emit('cursor', now);
  }
  function follow() {
    let want = '';
    if (TF.mouse && TF.mouse.on) {       // this file is loaded before mouse.js
      const hint = Module._web_pointer_hint ? Module._web_pointer_hint() : 0;
      want = hint < 0 ? 'none' : css ? css[hint] || css[0] : 'auto';
    }
    if (want !== shown) { view.style.cursor = want; shown = want; }
  }
  (function each() { follow(); requestAnimationFrame(each); })();

  const ready = (async () => {
    try {
      const all = await (await fetch(DIR + 'sets.json', { cache: 'no-cache' })).json();
      list = all.filter((s) => /^[\w-]+$/.test(s.id) && Array.isArray(s.hot) && s.hot.every((v) => v >= 0 && v < 64));
    } catch (e) { /* build() says it */ }
    const v = read('cursor') || {};
    if (Object.hasOwn(SIZES, v.size)) now.size = v.size;
    if (v.set === 'own' && kept() && Array.isArray(v.hot) && v.hot.length === 2 && v.hot.every((n) => n >= 0 && n < 1)) now = { ...now, set: 'own', hot: v.hot };
    else if (list.some((s) => s.id === v.set)) now.set = v.set;
    else if (list.length) now.set = list[0].id;
    await build();
  })();

  return {
    ready, SIZES: Object.keys(SIZES), MAX_BYTES, MAX_SIDE, install,
    get now() { return { ...now }; },
    get own() { const v = kept(); return v ? v.png : null; },
    sets: () => list.map((s) => ({ ...s, preview: DIR + s.id + '/normal.png' })),
    use(set, size = now.size) {
      if (!Object.hasOwn(SIZES, size) || !(set === 'own' ? kept() : list.some((s) => s.id === set))) return Promise.reject(new Error('There is no such pointer.'));
      now = { ...now, set, size };
      save();
      return build();
    },
    // the point of the own image that clicks, as fractions of the square picture
    point(x, y) {
      now = { ...now, hot: [x, y].map((v) => Math.min(Math.max(v, 0), .999)) };
      save();
      return build();
    },
    remove() {
      localStorage.removeItem('tf.cursor-image');
      if (now.set !== 'own') { TF.emit('cursor', now); return Promise.resolve(); }
      now = { ...now, set: list.length ? list[0].id : 'classic', hot: [0, 0] };
      save();
      return build();
    },
  };
})();
