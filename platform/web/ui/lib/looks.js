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
  /* A head, hair or clothes of the author (kind): the same sheet with this piece alone. Heads and hair need no steps: four cells in a row, one for each direction, or the first two of them,
     and the game moves them as its own. Which one it is, is told from the shape of the picture. -> { canvas, still } */
  function piece(image, kind) {
    const wide = image.width / image.height, cells = kind === 'full' ? 0 : wide > 2.27 ? 4 : wide > 1.14 && wide < 1.6 ? 2 : wide < 0.85 && kind !== 'clothes' ? 1 : 0;
    if (!cells) return { canvas: sheet(image), still: false };
    const out = board(W * COLUMNS, H * ROWS), g = out.getContext('2d', { willReadFrequently: true });
    g.imageSmoothingEnabled = image.width !== W * cells; g.imageSmoothingQuality = 'high';
    for (let row = 0; row < ROWS; row++) {
      const mirror = cells === 2 && row > 1, from = cells === 1 ? 0 : mirror ? 3 - row : row, w = image.width / cells;
      g.save();
      g.translate(mirror ? W : 0, row * H); g.scale(mirror ? -1 : 1, 1);
      g.drawImage(image, from * w, 0, w, image.height, 0, 0, W, H);
      g.restore();
    }
    return { canvas: out, still: true };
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

  /* A sheet to paint over, four times as large: in each cell a small figure that looks and walks as he should. For a piece (head, hair, clothes) the rest of him is pale; heads and hair have
     only four cells. */
  function template(kind = 'full') {
    const S = 4, still = kind === 'head' || kind === 'hair', c = still ? board(W * ROWS * S, H * S) : board(W * COLUMNS * S, H * ROWS * S), g = c.getContext('2d'), rest = 0.28;
    g.scale(S, S);
    for (let row = 0; row < ROWS; row++) {
      for (let column = 0; column < (still ? 1 : COLUMNS); column++) {
        const front = row === 0 || row === 3, side = row < 2 ? -1 : 1, swing = column ? Math.sin((column - 1) / 6 * 2 * Math.PI) * 5 : 0, lift = column && column % 3 !== 1 ? 1 : 0;
        const round = (x, y, a, b) => { g.beginPath(); g.ellipse(x, y, a, b, 0, 0, 7); g.fill(); g.stroke(); };
        g.save();
        if (still) g.translate(row * W, 0); else g.translate(column * W, row * H);
        g.strokeStyle = 'rgba(120, 130, 150, .55)'; g.lineWidth = 0.25; g.strokeRect(0.125, 0.125, W - 0.25, H - 0.25);
        g.translate(W / 2, 79); g.strokeStyle = '#2b3245'; g.lineWidth = 0.7;
        g.globalAlpha = still ? rest : 1;
        g.fillStyle = '#55607a'; round(-5 + swing * side * 0.5, -1.5 - Math.max(0, swing) * 0.5, 5, 3); round(5 - swing * side * 0.5, -1.5 - Math.max(0, -swing) * 0.5, 5, 3);
        g.fillStyle = '#9fb4d8'; g.beginPath(); g.roundRect(-10, -29 - lift, 20, 26, 7); g.fill(); g.stroke();
        g.globalAlpha = kind === 'clothes' ? rest : 1;
        g.fillStyle = front || kind === 'hair' ? '#f3d3b4' : '#8a705a'; round(0, -47 - lift, 17, 19);
        if (front) { g.fillStyle = '#2b3245'; for (const e of [-1, 1]) { g.beginPath(); g.ellipse(side * 6 + e * 5, -44 - lift, 1.8, 3.2, 0, 0, 7); g.fill(); } } else { g.fillStyle = '#f3d3b4'; round(side * 15, -45 - lift, 2.5, 4.5); }
        if (kind === 'hair') { g.fillStyle = 'rgba(224, 102, 28, .6)'; g.beginPath(); g.ellipse(0, -50 - lift, 19, front ? 18 : 22, 0, front ? Math.PI * 0.94 : 0, front ? Math.PI * 2.06 : 7); g.fill(); g.stroke(); }
        g.restore();
      }
    }
    return c;
  }

  /* Somebody of the game, from the author's disc, as such a sheet: picture is what TFDisc.sprite gives. */
  function example(picture, still) {
    const S = 4, c = still ? board(W * ROWS * S, H * S) : board(W * COLUMNS * S, H * ROWS * S), g = c.getContext('2d');
    g.imageSmoothingEnabled = false;
    if (still) { for (let row = 0; row < ROWS; row++) g.drawImage(picture(2 * row + 1), 0, 9, W, H, row * W * S, 0, W * S, H * S); return c; }
    for (let row = 0; row < ROWS; row++) for (let column = 0; column < COLUMNS; column++) g.drawImage(picture(2 * row + 1, column ? column - 1 : undefined), 0, 9, W, H, column * W * S, row * H * S, W * S, H * S);
    return c;
  }
  /* The big figure and the portrait to paint over. A talk covers the figure from line 194 of 256 on with its window (the screen has 272 lines, the window begins at 210); lists and
     duels show only the square of 40 x 40 at (5, 13) of the portrait, other screens all of it (HOST_PORTRAIT, cl_draw_card, dd_face_draw). */
  const WINDOW = 194, SEEN = [5, 13, 40, 40];
  /* Where the head of a figure is, in lines of 256: the top of the hair, the mouth and its middle, how wide the figure is. Without the disc a figure that fills the room as a bust does. */
  const USUAL = { top: 14, mouth: 92, x: 128, left: 34, right: 222, count: 0, shade: null };
  /* The middle values of the figures of the game: bust-ups as TFView.bust draws them, 480 x 272, of which a figure of the author fills the 256 x 256 at (112, 16). */
  function measure(busts) {
    const middle = (l) => l.sort((a, b) => a - b)[l.length >> 1], found = [], sum = new Uint16Array(FACE * FACE);
    for (const b of busts) {
      if (!b.mouth || b.mouth.w > 90) continue;
      const c = board(FACE, FACE), g = c.getContext('2d', { willReadFrequently: true });
      g.drawImage(b, -112, -16);
      const d = g.getImageData(0, 0, FACE, FACE).data, one = { top: FACE, left: FACE, right: 0, mouth: b.mouth.y - 16, x: b.mouth.x - 112 };
      for (let y = 0; y < FACE; y++) for (let x = 0; x < FACE; x++) if (d[4 * (y * FACE + x) + 3] > 60) { sum[y * FACE + x]++; one.top = Math.min(one.top, y); if (y > 120) { one.left = Math.min(one.left, x); one.right = Math.max(one.right, x); } }
      if (one.top < one.mouth - 10) found.push(one);
    }
    if (!found.length) return USUAL;
    const shade = board(FACE, FACE), g = shade.getContext('2d'), image = g.createImageData(FACE, FACE);
    sum.forEach((n, i) => { image.data.set([96, 128, 190, 190 * n / found.length], 4 * i); });
    g.putImageData(image, 0, 0);
    return { ...Object.fromEntries(['top', 'mouth', 'x', 'left', 'right'].map((k) => [k, middle(found.map((f) => f[k]))])), count: found.length, shade };
  }
  const person = (g, m) => {                               // a head and shoulders where they usually are
    const high = m.mouth - m.top, chin = m.mouth + 0.22 * high, wide = high * 0.62, half = (m.right - m.left) / 2, mid = (m.left + m.right) / 2;
    g.beginPath(); g.moveTo(m.x - wide * 0.42, chin - 4); g.lineTo(m.x - wide * 0.42, chin + high * 0.28);
    g.quadraticCurveTo(mid - half, chin + high * 0.34, mid - half, chin + high * 0.9); g.lineTo(mid - half * 0.9, FACE); g.lineTo(mid + half * 0.9, FACE); g.lineTo(mid + half, chin + high * 0.9);
    g.quadraticCurveTo(mid + half, chin + high * 0.34, m.x + wide * 0.42, chin + high * 0.28); g.lineTo(m.x + wide * 0.42, chin - 4); g.closePath(); g.fill(); g.stroke();
    g.beginPath(); g.ellipse(m.x, (m.top + chin) / 2, wide * 0.84, (chin - m.top) / 2, 0, 0, 7); g.fill(); g.stroke();
    return chin;
  };
  const note = (g, text, x, y, size, colour) => { g.font = `600 ${size}px sans-serif`; g.textBaseline = 'alphabetic'; g.lineWidth = size / 3.5; g.strokeStyle = 'rgba(10, 14, 24, .85)'; g.lineJoin = 'round'; g.strokeText(text, x, y); g.fillStyle = colour; g.fillText(text, x, y); };
  /* 1024 x 1024: the figure is stored as 256 x 256. m: what measure gives. */
  function figureTemplate(m = USUAL) {
    const S = 4, c = board(FACE * S, FACE * S), g = c.getContext('2d'), line = (y, text, colour) => { g.strokeStyle = colour; g.lineWidth = 0.6; g.setLineDash([4, 2]); g.beginPath(); g.moveTo(0, y); g.lineTo(FACE, y); g.stroke(); g.setLineDash([]); note(g, text, 3, y - 2, 6, colour); };
    g.scale(S, S);
    if (m.shade) g.drawImage(m.shade, 0, 0);
    g.fillStyle = m.shade ? 'rgba(0, 0, 0, 0)' : 'rgba(96, 128, 190, .45)'; g.strokeStyle = '#2b3245'; g.lineWidth = 0.8;
    const chin = person(g, m), eyes = m.mouth - 0.36 * (m.mouth - m.top);
    g.fillStyle = 'rgba(220, 60, 60, .22)'; g.fillRect(0, WINDOW, FACE, FACE - WINDOW);
    line(m.top, 'Top of the hair', '#7dd3fc'); line(eyes, 'Eyes', '#7dd3fc'); line(m.mouth, 'Mouth', '#7dd3fc'); line(chin, 'Chin', '#7dd3fc');
    line(WINDOW, 'From here down the window with the words covers him', '#fca5a5');
    g.strokeStyle = 'rgba(125, 211, 252, .7)'; g.lineWidth = 0.5; g.beginPath(); g.moveTo(m.x, 0); g.lineTo(m.x, FACE); g.stroke();
    g.strokeStyle = '#e5e7eb'; g.lineWidth = 1; g.strokeRect(0.5, 0.5, FACE - 1, FACE - 1);
    note(g, 'Big figure: 1024 x 1024, no background. Hide this layer when you are done.', 4, FACE - 5, 6, '#fff');
    return c;
  }
  /* For an expression: his own figure where the game has it, to change the face alone. figure: an image of the author. */
  function faceTemplate(figure) {
    const k = Math.max(4, Math.min(8, Math.ceil(Math.max(figure.width, figure.height) / FACE))), c = board(FACE * k, FACE * k), g = c.getContext('2d'), s = Math.min(c.width / figure.width, c.height / figure.height);
    g.imageSmoothingQuality = 'high';
    g.drawImage(figure, (c.width - figure.width * s) / 2, c.height - figure.height * s, figure.width * s, figure.height * s);
    return c;
  }
  /* Somebody of the game at the size a figure of the author has to have. */
  function figureExample(bust) { const c = board(4 * FACE, 4 * FACE), g = c.getContext('2d'); g.imageSmoothingQuality = 'high'; g.drawImage(bust, 112, 16, FACE, FACE, 0, 0, c.width, c.height); return c; }
  /* 408 x 672: the portrait is stored as 51 x 84. */
  function portraitTemplate() {
    const S = 8, c = board(W * S, H * S), g = c.getContext('2d'), [x, y, w, h] = SEEN;
    g.scale(S, S);
    g.fillStyle = 'rgba(96, 128, 190, .55)'; g.strokeStyle = '#2b3245'; g.lineWidth = 0.35;
    g.beginPath(); g.moveTo(21, 48); g.lineTo(21, 54); g.quadraticCurveTo(6, 56, 5, 70); g.lineTo(5, H); g.lineTo(46, H); g.lineTo(46, 70); g.quadraticCurveTo(45, 56, 30, 54); g.lineTo(30, 48); g.closePath(); g.fill(); g.stroke();
    g.beginPath(); g.ellipse(25.5, 32, 15, 18, 0, 0, 7); g.fill(); g.stroke();
    g.fillStyle = '#2b3245'; for (const e of [-1, 1]) { g.beginPath(); g.ellipse(25.5 + e * 6, 34, 1.5, 2.6, 0, 0, 7); g.fill(); }
    g.beginPath(); g.moveTo(22.5, 43); g.quadraticCurveTo(25.5, 44.6, 28.5, 43); g.stroke();
    g.fillStyle = 'rgba(10, 14, 24, .35)'; g.fillRect(0, 0, W, y); g.fillRect(0, y + h, W, H - y - h); g.fillRect(0, y, x, h); g.fillRect(x + w, y, W - x - w, h);
    g.strokeStyle = '#facc15'; g.lineWidth = 0.6; g.strokeRect(x, y, w, h);
    note(g, 'Lists and duels', 5, 8, 3, '#facc15'); note(g, 'show this square', 5, 11.6, 3, '#facc15');
    note(g, 'The rest is seen on', 5, 74, 3, '#fff'); note(g, 'some screens only', 5, 78, 3, '#fff'); note(g, 'Portrait: 408 x 672', 5, 82, 3, '#fff');
    g.strokeStyle = '#e5e7eb'; g.lineWidth = 0.25; g.strokeRect(0.125, 0.125, W - 0.25, H - 0.25);
    return c;
  }
  /* Gives the author a picture as a PNG to keep. */
  function download(c, name) { c.toBlob((blob) => { const a = Object.assign(document.createElement('a'), { href: URL.createObjectURL(blob), download: name }); a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 1000); }, 'image/png'); }

  /* people: [{ number, name, sheet, faces }] the characters, styles: [{ number, name, sheet, kind }]; a picture is { bytes, type }, faces { number of the expression: picture }. -> { bytes, out: [[name, why]] } */
  async function build(people, styles) {
    const rows = [], out = [];
    let size = 0;
    const add = async (name, what, kind, number, face, draw) => {
      try {
        const made = draw(await open(what)), c = made.canvas || made, dots = c.getContext('2d').getImageData(0, 0, c.width, c.height).data;
        if (size + dots.length > BYTES || rows.length >= 1000) { out.push([name, 'no room for all pictures']); return; }
        size += dots.length;
        rows.push({ kind: KINDS.indexOf(kind), number, face, dots, still: Boolean(made.still) });
      } catch (e) { out.push([name, 'this browser cannot read one of the pictures']); }
    };
    for (const p of people) {
      if (p.sheet) await add(p.name, p.sheet, 'map', p.number, 0, sheet);
      for (const [face, art] of Object.entries(p.faces || {})) await add(p.name, art, 'face', p.number, Number(face), (image) => { const c = board(FACE, FACE), g = c.getContext('2d', { willReadFrequently: true }); g.imageSmoothingQuality = 'high'; g.drawImage(image, ...TFCharacters.fitLarge(image.width, image.height)); return c; });
    }
    for (const s of styles) if (s.sheet) await add(s.name, s.sheet, 'style', s.number, 0, (image) => piece(image, s.kind || 'full'));
    return { bytes: pack(rows), out };
  }
  function pack(rows) {
    if (!rows.length) return new Uint8Array(0);
    let at = 16 + 16 * rows.length;
    const bytes = new Uint8Array(rows.reduce((n, r) => n + r.dots.length, at)), v = new DataView(bytes.buffer);
    bytes.set([84, 70, 76, 75]);                           // TFLK
    v.setUint32(4, 1, true); v.setUint32(8, rows.length, true);
    rows.forEach((r, i) => { const o = 16 + 16 * i; bytes.set([r.kind, r.face], o); v.setUint16(o + 2, r.number, true); v.setUint32(o + 4, at, true); bytes[o + 8] = r.still ? 1 : 0; bytes.set(r.dots, at); at += r.dots.length; });
    return bytes;
  }
  return { W, H, COLUMNS, ROWS, FACES, SEEN, sheet, piece, walker, open, template, example, measure, figureTemplate, faceTemplate, figureExample, portraitTemplate, download, build, pack };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = TFLooks;
