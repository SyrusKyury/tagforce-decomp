// Walking figures and expressions of the author (docs/characters.md, docs/styles.md): pictures of a patch to looks.bin, which platform/pc/looks.c reads (its first comment is the format). lib/game_cards.js calls this, and the editor draws with the same code.
const TFLooks = (() => {
  const W = 51, H = 84, COLUMNS = 7, ROWS = 4, KINDS = ['map', 'face', 'style', 'portrait', 'figure'], FACE = 256, BYTES = 200 << 20;
  /* The expressions: number as a scene counts them, the word in the name of the file (figure-happy.png), and what the author reads. 1 is figure.png itself. */
  const FACES = [[2, 'happy', 'Happy'], [3, 'angry', 'Angry'], [4, 'sad', 'Sad'], [5, 'surprised', 'Surprised'], [6, 'worried', 'Worried'], [7, 'determined', 'Determined'], [8, 'laughing', 'Laughing'], [9, 'hurt', 'Hurt']];
  /* A phrase of a character can begin with his expression: "{happy} Hello!" -> [2, "Hello!"]; 0: none. */
  function mood(text) { const m = /^\s*\{([a-z]+)\}\s*/.exec(text), one = m && FACES.find(([, word]) => word === m[1]); return one ? [one[0], text.slice(m[0].length)] : [0, text]; }
  const withMood = (face, text) => (face ? `{${FACES.find(([n]) => n === face)[1]}} ${text}` : text);
  const PAGE = 30;                                         // kept among the faces: the figure of his page in the list of duelists (figure-page.png), HOST_LOOK_PAGE
  const board = (w, h) => Object.assign(document.createElement('canvas'), { width: w, height: h });

  /* A picture of the author as the sheet of the game: 7 cells in a row, he stands and six steps, and a row for each direction: down left, up left, up right, down right.
     Two rows are enough: the other two are seen in a mirror. One figure alone is enough too: he bobs while he walks. */
  function sheet(image, k = 1) {
    const wide = image.width / image.height, rows = wide > 1.6 ? 2 : wide > 0.85 ? 4 : 0, out = board(W * COLUMNS * k, H * ROWS * k), g = out.getContext('2d', { willReadFrequently: true });
    g.imageSmoothingEnabled = image.width !== out.width; g.imageSmoothingQuality = 'high';
    g.scale(k, k);
    for (let row = 0; row < ROWS; row++) {
      for (let column = 0; column < COLUMNS; column++) {
        const mirror = rows !== 4 && row > 1, from = mirror ? 3 - row : row;
        g.save();
        g.beginPath(); g.rect(column * W, row * H, W, H); g.clip();
        g.translate(column * W + (mirror ? W : 0), row * H); g.scale(mirror ? -1 : 1, 1);
        if (rows) { const w = image.width / COLUMNS, h = image.height / rows; g.drawImage(image, column * w, from * h, w, h, 0, 0, W, H); } else {
          const s = Math.min(W / image.width, (H - 4) / image.height), w = image.width * s, h = image.height * s;
          g.drawImage(image, (W - w) / 2, H - 2 - h - (column && column % 3 !== 0 ? 2 : 0), w, h);
        }
        g.restore();
      }
    }
    return out;
  }
  /* A head, hair or clothes of the author (kind): the same sheet with this piece alone. Heads and hair need no steps: four cells in a row, one for each direction, or the first two of them,
     and the game moves them as its own. Which one it is, is told from the shape of the picture. -> { canvas, still } */
  function piece(image, kind, k = 1) {
    const wide = image.width / image.height, cells = kind === 'full' ? 0 : wide > 2.27 ? 4 : wide > 1.14 && wide < 1.6 ? 2 : wide < 0.85 && kind !== 'clothes' ? 1 : 0;
    if (!cells) return { canvas: sheet(image, k), still: false };
    const out = board(W * COLUMNS * k, H * ROWS * k), g = out.getContext('2d', { willReadFrequently: true });
    g.imageSmoothingEnabled = image.width !== W * cells * k; g.imageSmoothingQuality = 'high';
    g.scale(k, k);
    for (let row = 0; row < ROWS; row++) {
      const mirror = cells === 2 && row > 1, from = cells === 1 ? 0 : mirror ? 3 - row : row, w = image.width / cells;
      g.save();
      g.translate(mirror ? W : 0, row * H); g.scale(mirror ? -1 : 1, 1);
      g.drawImage(image, from * w, 0, w, image.height, 0, 0, W, H);
      g.restore();
    }
    return { canvas: out, still: true };
  }
  /* How many times as large as in the game (1 to most) a picture is worth keeping: `dots` of its own stand for `small` of the game. */
  const times = (dots, small, most) => Math.max(1, Math.min(most, Math.ceil(dots / small - 0.15)));
  /* How high one cell of a walking figure is in the picture. */
  function cellOf(image, kind) { const wide = image.width / image.height, still = kind !== 'full' && kind !== 'map' && (wide > 2.27 || (wide > 1.14 && wide < 1.6)); return still || wide <= 0.85 ? image.height : image.height / (wide > 1.6 ? 2 : 4); }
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
     duels show a square of 40 x 40, which the game keeps at (5, 13) of a picture of 51 x 84 (HOST_PORTRAIT, cl_draw_card, dd_face_draw). */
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
  /* His face is a square. A higher picture is a portrait as older patches have it, 51 x 84: the square SEEN of it counts. */
  const isPortrait = (image) => image.width / image.height < 0.8;
  function drawFace(g, image, x, y, w, h) {
    if (isPortrait(image)) {
      const k = Math.min(W / image.width, H / image.height), c = board(W * 8, H * 8), b = c.getContext('2d');
      b.imageSmoothingQuality = 'high';
      b.drawImage(image, 8 * (W - image.width * k) / 2, 8 * (H - image.height * k), 8 * image.width * k, 8 * image.height * k);
      g.drawImage(c, ...SEEN.map((v) => 8 * v), x, y, w, h);
      return;
    }
    const side = Math.min(image.width, image.height);
    g.drawImage(image, (image.width - side) / 2, (image.height - side) / 2, side, side, x, y, w, h);
  }
  /* 320 x 320: the face is stored as 40 x 40. */
  function portraitTemplate() {
    const S = 8, N = 40, c = board(N * S, N * S), g = c.getContext('2d');
    g.scale(S, S);
    g.fillStyle = 'rgba(96, 128, 190, .55)'; g.strokeStyle = '#2b3245'; g.lineWidth = 0.35;
    g.beginPath(); g.moveTo(16, 32); g.lineTo(16, 36); g.quadraticCurveTo(7, 37, 4, N); g.lineTo(36, N); g.quadraticCurveTo(33, 37, 24, 36); g.lineTo(24, 32); g.closePath(); g.fill(); g.stroke();
    g.beginPath(); g.ellipse(20, 18.5, 14, 16, 0, 0, 7); g.fill(); g.stroke();
    smiley(g, 0, 20, 20, 9);
    note(g, 'Face: 320 x 320', 1, 39, 2.6, '#fff');
    g.strokeStyle = '#e5e7eb'; g.lineWidth = 0.25; g.strokeRect(0.125, 0.125, N - 0.25, N - 0.25);
    return c;
  }
  /* The eyes and the mouth of an expression, to say without words which one is meant: face as in FACES, 0 a calm one; r: half its width. */
  function smiley(g, face, x, y, r) {
    const line = (...p) => { g.beginPath(); g.moveTo(x + p[0] * r, y + p[1] * r); if (p.length > 4) { g.quadraticCurveTo(x + p[2] * r, y + p[3] * r, x + p[4] * r, y + p[5] * r); } else { g.lineTo(x + p[2] * r, y + p[3] * r); } g.stroke(); };
    const open = (h, w = 0.13) => { for (const e of [-1, 1]) { g.beginPath(); g.ellipse(x + e * 0.5 * r, y - 0.15 * r, w * r, h * r, 0, 0, 7); g.fill(); } }, brows = (inner, outer) => { for (const e of [-1, 1]) { line(e * 0.25, inner, e * 0.78, outer); } };
    g.save();
    g.strokeStyle = g.fillStyle = '#141a26'; g.lineWidth = 0.1 * r; g.lineCap = 'round';
    ({
      2: () => { open(0.24); line(-0.5, 0.45, 0, 1.0, 0.5, 0.45); },
      3: () => { open(0.18); brows(-0.42, -0.72); line(-0.42, 0.78, 0, 0.45, 0.42, 0.78); },
      4: () => { open(0.2); brows(-0.78, -0.5); line(-0.42, 0.82, 0, 0.4, 0.42, 0.82); g.fillStyle = '#5bb8f5'; g.beginPath(); g.ellipse(x + 0.6 * r, y + 0.35 * r, 0.1 * r, 0.18 * r, 0, 0, 7); g.fill(); },
      5: () => { open(0.32, 0.17); brows(-0.85, -0.8); g.beginPath(); g.ellipse(x, y + 0.68 * r, 0.17 * r, 0.24 * r, 0, 0, 7); g.fill(); },
      6: () => { open(0.2); brows(-0.75, -0.55); line(-0.4, 0.7, -0.15, 0.5, 0.05, 0.68); line(0.05, 0.68, 0.2, 0.82, 0.4, 0.62); },
      7: () => { open(0.2); brows(-0.5, -0.68); line(-0.38, 0.66, 0.38, 0.56); },
      8: () => { for (const e of [-1, 1]) { line(e * 0.5 - 0.22, -0.05, e * 0.5, -0.45, e * 0.5 + 0.22, -0.05); } g.beginPath(); g.moveTo(x - 0.5 * r, y + 0.4 * r); g.lineTo(x + 0.5 * r, y + 0.4 * r); g.quadraticCurveTo(x, y + 1.25 * r, x - 0.5 * r, y + 0.4 * r); g.fill(); },
      9: () => { for (const e of [-1, 1]) { line(e * 0.7, -0.35, e * 0.3, -0.15); line(e * 0.3, -0.15, e * 0.7, 0.05); } line(-0.4, 0.7, 0, 0.5, 0.4, 0.7); },
    }[face] || (() => { open(0.22); line(-0.32, 0.62, 0.32, 0.62); }))();
    g.restore();
  }
  /* Gives the author a picture as a PNG to keep. */
  function download(c, name) { c.toBlob((blob) => { const a = Object.assign(document.createElement('a'), { href: URL.createObjectURL(blob), download: name }); a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 1000); }, 'image/png'); }

  /* people: [{ number, name, sheet, faces }] the characters, styles: [{ number, name, sheet, kind }]; a picture is { bytes, type }, faces { number of the expression: picture }. -> { bytes, out: [[name, why]] } */
  async function build(people, styles) {
    const rows = [], out = [];
    let size = 0;
    /* draw(image, k): the picture of the game, k times as large. The small one is what the game counts with, the large one (a PNG) is what is seen (include/host_sharp.h). */
    const add = async (name, what, kind, number, face, scale, draw) => {
      try {
        const image = await open(what), only = kind === 'portrait' || kind === 'figure', k = scale(image), made = only ? null : draw(image, 1), c = made && (made.canvas || made);
        if (only && k < 2) return;
        const dots = c ? c.getContext('2d').getImageData(0, 0, c.width, c.height).data : null;
        let large = null;
        if (k > 1) { const l = draw(image, k), blob = await new Promise((r) => (l.canvas || l).toBlob(r, 'image/png')); if (blob) large = new Uint8Array(await blob.arrayBuffer()); }
        const more = (dots ? dots.length : 0) + (large ? large.length : 0);
        if (size + more > BYTES || rows.length >= 1000) { out.push([name, 'no room for all pictures']); return; }
        size += more;
        rows.push({ kind: KINDS.indexOf(kind), number, face, dots, still: Boolean(made && made.still), times: large ? k : 0, large });
      } catch (e) { out.push([name, 'this browser cannot read one of the pictures']); }
    };
    const figure = (image, k) => { const c = board(FACE * k, FACE * k), g = c.getContext('2d', { willReadFrequently: true }); g.scale(k, k); g.imageSmoothingQuality = 'high'; g.drawImage(image, ...TFCharacters.fitLarge(image.width, image.height)); return c; };
    const wide = (image) => times(Math.max(image.width, image.height), FACE, 4);
    for (const p of people) {
      if (p.sheet) await add(p.name, p.sheet, 'map', p.number, 0, (image) => times(cellOf(image, 'map'), H, 3), sheet);
      for (const [face, art] of Object.entries(p.faces || {})) await add(p.name, art, 'face', p.number, Number(face), wide, figure);
      if (p.portrait) await add(p.name, p.portrait, 'portrait', p.number, 0, (image) => (isPortrait(image) ? times(image.height, H, 4) : times(Math.min(image.width, image.height), 40, 4)), (image, k) => TFCharacters.small(image, k));
      if (p.figure) await add(p.name, p.figure, 'figure', p.number, 0, wide, figure);
    }
    for (const s of styles) if (s.sheet) await add(s.name, s.sheet, 'style', s.number, 0, (image) => times(cellOf(image, s.kind || 'full'), H, 3), (image, k) => piece(image, s.kind || 'full', k));
    return { bytes: pack(rows), out };
  }
  function pack(rows) {
    if (!rows.length) return new Uint8Array(0);
    let at = 16 + 16 * rows.length;
    const bytes = new Uint8Array(rows.reduce((n, r) => n + (r.dots ? r.dots.length : 0) + (r.large ? 4 + r.large.length : 0), at)), v = new DataView(bytes.buffer);
    bytes.set([84, 70, 76, 75]);                           // TFLK
    v.setUint32(4, 2, true); v.setUint32(8, rows.length, true);
    rows.forEach((r, i) => {
      const o = 16 + 16 * i;
      bytes.set([r.kind, r.face], o); v.setUint16(o + 2, r.number, true); bytes[o + 8] = r.still ? 1 : 0;
      if (r.dots) { v.setUint32(o + 4, at, true); bytes.set(r.dots, at); at += r.dots.length; }
      if (r.large) { bytes[o + 9] = r.times; v.setUint32(o + 12, at, true); v.setUint32(at, r.large.length, true); bytes.set(r.large, at + 4); at += 4 + r.large.length; }
    });
    return bytes;
  }
  return { W, H, COLUMNS, ROWS, FACES, SEEN, sheet, piece, walker, open, template, example, measure, figureTemplate, faceTemplate, figureExample, portraitTemplate, isPortrait, drawFace, smiley, mood, withMood, PAGE, download, build, pack };
})();
if (typeof module !== 'undefined' && module.exports) module.exports = TFLooks;
