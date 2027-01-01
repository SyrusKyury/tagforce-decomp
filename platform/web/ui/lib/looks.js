// Walking figures and expressions of the author (docs/characters.md, docs/styles.md): pictures of a patch to looks.bin, which platform/pc/looks.c reads (its first comment is the format). lib/game_cards.js calls this, and the editor draws with the same code.
const TFLooks = (() => {
  const W = 51, H = 84, COLUMNS = 7, ROWS = 4, KINDS = ['map', 'face', 'style'], FACE = 256, BYTES = 200 << 20;
  /* The expressions: number as a scene counts them, the word in the name of the file (figure-happy.png), and what the author reads. 1 is figure.png itself. */
  const FACES = [[2, 'happy', 'Happy'], [3, 'angry', 'Angry'], [4, 'sad', 'Sad'], [5, 'surprised', 'Surprised'], [6, 'worried', 'Worried'], [7, 'determined', 'Determined'], [8, 'laughing', 'Laughing'], [9, 'hurt', 'Hurt']];
  const board = (w, h) => Object.assign(document.createElement('canvas'), { width: w, height: h });

  /* A picture of the author as the sheet of the game: 7 cells in a row, he stands and six steps, and a row for each direction: down left, up left, up right, down right.
     Two rows are enough: the other two are seen in a mirror. One figure alone is enough too: he bobs while he walks. */
  function sheet(image) {
    const wide = image.width / image.height, rows = wide > 1.6 ? 2 : wide > 0.85 ? 4 : 0, out = board(W * COLUMNS, H * ROWS), g = out.getContext('2d', { willReadFrequently: true });
    g.imageSmoothingEnabled = image.width !== out.width; g.imageSmoothingQuality = 'high';
    for (let row = 0; row < ROWS; row++) {
      for (let column = 0; column < COLUMNS; column++) {
        const mirror = rows !== 4 && row > 1, from = mirror ? 3 - row : row;
        g.save();
        g.beginPath(); g.rect(column * W, row * H, W, H); g.clip();
        g.translate(column * W + (mirror ? W : 0), row * H); g.scale(mirror ? -1 : 1, 1);
        if (rows) { const w = image.width / COLUMNS, h = image.height / rows; g.drawImage(image, column * w, from * h, w, h, 0, 0, W, H); } else {
          const k = Math.min(W / image.width, (H - 4) / image.height), w = image.width * k, h = image.height * k;
          g.drawImage(image, (W - w) / 2, H - 2 - h - (column && column % 3 !== 0 ? 2 : 0), w, h);
        }
        g.restore();
      }
    }
    return out;
  }
  /* As TFDisc.sprite gives somebody: a function (direction 1, 3, 5 or 7, step or nothing) -> a canvas of 51 x 96 with his feet where those of the game are. */
  function walker(image) {
    const all = sheet(image), made = new Map();
    return (dir, step) => {
      const key = ((dir | 1) >> 1) % 4 * COLUMNS + (step === undefined ? 0 : 1 + step % 6);
      if (!made.has(key)) { const c = board(W, 96); c.getContext('2d').drawImage(all, key % COLUMNS * W, Math.floor(key / COLUMNS) * H, W, H, 0, 9, W, H); made.set(key, c); }
      return made.get(key);
    };
  }
  const open = (art) => createImageBitmap(new Blob([art.bytes], { type: art.type }));

  /* A sheet to paint over, four times as large: in each cell a small figure that looks and walks as he should. */
  function template() {
    const S = 4, c = board(W * COLUMNS * S, H * ROWS * S), g = c.getContext('2d');
    g.scale(S, S);
    for (let row = 0; row < ROWS; row++) {
      for (let column = 0; column < COLUMNS; column++) {
        const front = row === 0 || row === 3, side = row < 2 ? -1 : 1, swing = column ? Math.sin((column - 1) / 6 * 2 * Math.PI) * 5 : 0, lift = column && column % 3 !== 1 ? 1 : 0;
        const round = (x, y, a, b) => { g.beginPath(); g.ellipse(x, y, a, b, 0, 0, 7); g.fill(); g.stroke(); };
        g.save();
        g.translate(column * W, row * H);
        g.strokeStyle = 'rgba(120, 130, 150, .55)'; g.lineWidth = 0.25; g.strokeRect(0.125, 0.125, W - 0.25, H - 0.25);
        g.translate(W / 2, 79); g.strokeStyle = '#2b3245'; g.lineWidth = 0.7;
        g.fillStyle = '#55607a'; round(-5 + swing * side * 0.5, -1.5 - Math.max(0, swing) * 0.5, 5, 3); round(5 - swing * side * 0.5, -1.5 - Math.max(0, -swing) * 0.5, 5, 3);
        g.fillStyle = '#9fb4d8'; g.beginPath(); g.roundRect(-10, -29 - lift, 20, 26, 7); g.fill(); g.stroke();
        g.fillStyle = front ? '#f3d3b4' : '#8a705a'; round(0, -47 - lift, 17, 19);
        if (front) { g.fillStyle = '#2b3245'; for (const e of [-1, 1]) { g.beginPath(); g.ellipse(side * 6 + e * 5, -44 - lift, 1.8, 3.2, 0, 0, 7); g.fill(); } } else { g.fillStyle = '#f3d3b4'; round(side * 15, -45 - lift, 2.5, 4.5); }
        g.restore();
      }
    }
    return c;
  }

  /* Somebody of the game, from the author's disc, as such a sheet: picture is what TFDisc.sprite gives. */
  function example(picture) {
    const S = 4, c = board(W * COLUMNS * S, H * ROWS * S), g = c.getContext('2d');
    g.imageSmoothingEnabled = false;
    for (let row = 0; row < ROWS; row++) for (let column = 0; column < COLUMNS; column++) g.drawImage(picture(2 * row + 1, column ? column - 1 : undefined), 0, 9, W, H, column * W * S, row * H * S, W * S, H * S);
    return c;
  }
  /* Gives the author a picture as a PNG to keep. */
  function download(c, name) { c.toBlob((blob) => { const a = Object.assign(document.createElement('a'), { href: URL.createObjectURL(blob), download: name }); a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 1000); }, 'image/png'); }

  /* people: [{ number, name, sheet, faces }] the characters, styles: [{ number, name, sheet }]; a picture is { bytes, type }, faces { number of the expression: picture }. -> { bytes, out: [[name, why]] } */
  async function build(people, styles) {
    const rows = [], out = [];
    let size = 0;
    const add = async (name, what, kind, number, face, draw) => {
      try {
        const c = draw(await open(what)), dots = c.getContext('2d').getImageData(0, 0, c.width, c.height).data;
        if (size + dots.length > BYTES || rows.length >= 1000) { out.push([name, 'no room for all pictures']); return; }
        size += dots.length;
        rows.push({ kind: KINDS.indexOf(kind), number, face, dots });
      } catch (e) { out.push([name, 'this browser cannot read one of the pictures']); }
    };
    for (const p of people) {
      if (p.sheet) await add(p.name, p.sheet, 'map', p.number, 0, sheet);
      for (const [face, art] of Object.entries(p.faces || {})) await add(p.name, art, 'face', p.number, Number(face), (image) => { const c = board(FACE, FACE), g = c.getContext('2d', { willReadFrequently: true }); g.imageSmoothingQuality = 'high'; g.drawImage(image, ...TFCharacters.fitLarge(image.width, image.height)); return c; });
    }
    for (const s of styles) if (s.sheet) await add(s.name, s.sheet, 'style', s.number, 0, sheet);
    return { bytes: pack(rows), out };
  }
  function pack(rows) {
    if (!rows.length) return new Uint8Array(0);
    let at = 16 + 16 * rows.length;
    const bytes = new Uint8Array(rows.reduce((n, r) => n + r.dots.length, at)), v = new DataView(bytes.buffer);
    bytes.set([84, 70, 76, 75]);                           // TFLK
    v.setUint32(4, 1, true); v.setUint32(8, rows.length, true);
    rows.forEach((r, i) => { const o = 16 + 16 * i; bytes.set([r.kind, r.face], o); v.setUint16(o + 2, r.number, true); v.setUint32(o + 4, at, true); bytes.set(r.dots, at); at += r.dots.length; });
    return bytes;
  }
  return { W, H, COLUMNS, ROWS, FACES, sheet, walker, open, template, example, download, build, pack };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = TFLooks;
