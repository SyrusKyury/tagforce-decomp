/* The rooms of the game's map in 3D, from the author's disc: to choose the place of a character or an event, and behind a scene. Read as the game does (src/BOOT/tms.c, src/libfield/f_bg.c, f_map.c), drawn with
 * WebGL in the view of its own camera. Nothing of the disc leaves the browser.
 *
 *   TFRoom.ROOMS                      -> [[number, name, file]]: the rooms as the story counts them (st_room_to_bg)
 *   TFRoom.open(number)               -> a promise of a room, or null without a disc or for a room it does not have
 *     room.w, room.h                     cells;  room.walkable(x, z)
 *     room.draw(canvas, { x, z, dir, zoom, marks: [{ x, z, dir }] })   the cell in the middle; marks are arrows. zoom 1 is the size of the game
 *     room.cellAt(canvas, view, px, py)  the cell under a point of the canvas, null outside
 *     room.at(canvas, view, x, z)        the point of the canvas of a place of the room
 *   TFRoom.blank()                    -> a room of 48 by 48 cells without a picture;  TFRoom.path(room, from, to, others) -> the cells of a walk around walls and others [{ x, z }], the first and the last one too; its `blocked` is true when there is no way
 *   TFRoom.read(files)                -> the same from the files of its archive, for tests: { parts, map } */
"use strict";
const TFRoom = (() => {
  const ROOMS = [[1, "Main gate", "bg_07_01"], [2, "Classroom", "bg_08_01"], [3, "Shop", "bg_09_01"], [4, "Duel field", "bg_10_01"], [5, "Chancellor's office", "bg_11_01"], [6, "Red dormitory", "bg_01_01"], [7, "Red room 101", "bg_02_01"], [8, "Red room 102", "bg_02_02"],
    [9, "Red room 103", "bg_02_03"], [10, "Red room 104", "bg_02_04"], [11, "Red room 201", "bg_02_05"], [12, "Red room 202", "bg_02_06"], [13, "Red room 203", "bg_02_07"], [14, "Red room 204", "bg_02_08"], [15, "Red dining room", "bg_03_01"], [16, "Yellow dormitory", "bg_04_01"],
    [17, "Blue dormitory, boys", "bg_05_01"], [18, "Blue dormitory, girls", "bg_06_01"], [19, "Harbour", "bg_15_01"], [20, "Cliff", "bg_14_01"], [21, "Abandoned dormitory", "bg_16_01"], [22, "Forest", "bg_18_01"], [23, "Volcano", "bg_19_01"], [24, "Beach", "bg_20_01"], [25, "Laboratory", "bg_21_01"],
    [26, "Special arena", "bg_22_01"], [27, "Special arena 2", "bg_22_02"]];
  const CELL = 0.5, UNIT = 64;                             // a cell is half a unit, and a unit 64 pixels of the game's screen (fcam_setup)
  const u16 = (d, o) => d[o] | d[o + 1] << 8, s16 = (d, o) => u16(d, o) << 16 >> 16, u32 = (d, o) => (u16(d, o) | u16(d, o + 2) << 16) >>> 0, f32 = (d, o) => new DataView(d.buffer, d.byteOffset).getFloat32(o, true);

  /* A TGMS model -> [{ texture, tint, blend, add, test, two, uv: [scale u, v, offset u, v], data: x y z u v r g b a for each corner of its triangles }]; the meshes of the day only. */
  function model(d) {
    if (u32(d, 0) !== 0x534D4754) { throw new Error("not a model"); }
    const [draws, verts, mats, texs, prims] = [4, 8, 12, 16, 20].map((o) => u32(d, o)), names = u32(d, 36), at = u32(d, 32), out = [], bones = u32(d, 60);
    const still = at ? Array.from({ length: 16 }, (_, i) => f32(d, at + 4 * i)) : [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1], matrix = () => still;
    const text = (o) => { let s = ""; while (d[o]) { s += String.fromCharCode(d[o++]); } return s; };
    for (let i = 0; i < u32(d, 40); i++) {
      const o = mats + 164 * i, flags = u32(d, o), bit = d[o + 160], data = [];
      let coloured = false;
      if (flags & 8 && bit > 4) { continue; }
      for (let p = 0; p < u16(d, o + 156); p++) {
        const q = prims + 24 * (u16(d, o + 158) + p), type = u32(d, q + 16), m = matrix(u16(d, q)), at_ = (bits, size) => (bits + size - 1) & ~(size - 1);
        // the parts of a vertex, in their order: weight, texture, colour, normal, position; each at a multiple of its own size
        const tex = type & 3, col = type >> 2 & 7, nor = type >> 5 & 3, pos = type >> 7 & 3, size = [0, 1, 2, 4], heavy = size[type >> 9 & 3], ot = heavy ? at_(heavy, size[tex] || 1) : 0;
        if (type & 0x1C1800 || !pos || (col && col < 4)) { continue; }                      // bones and indices: none of the rooms has them
        coloured = coloured || col > 0;
        const oc = col ? at_(ot + (tex ? 2 * size[tex] : 0), col === 7 ? 4 : 2) : 0, afterC = col ? oc + (col === 7 ? 4 : 2) : ot + (tex ? 2 * size[tex] : 0), on = nor ? at_(afterC, size[nor]) : afterC, op = at_(nor ? on + 3 * size[nor] : afterC, size[pos]);
        const stride = at_(op + 3 * size[pos], Math.max(heavy, size[tex], col === 7 ? 4 : col ? 2 : 1, size[nor], size[pos]));
        const read = (o_, kind, unit) => (kind === 3 ? f32(d, o_) : kind === 2 ? s16(d, o_) / 32768 * unit : (d[o_] << 24 >> 24) / 128 * unit);
        const corner = (v) => {
          const x = read(v + op, pos, 1), y = read(v + op + size[pos], pos, 1), z = read(v + op + 2 * size[pos], pos, 1), c = col === 7 ? [d[v + oc], d[v + oc + 1], d[v + oc + 2], d[v + oc + 3]].map((k) => k / 255) : [1, 1, 1, 1];
          return [m[0] * x + m[4] * y + m[8] * z + m[12], m[1] * x + m[5] * y + m[9] * z + m[13], m[2] * x + m[6] * y + m[10] * z + m[14], tex ? read(v + ot, tex, tex === 2 ? 1 : 2) : 0, tex ? read(v + ot + size[tex], tex, tex === 2 ? 1 : 2) : 0, ...c];
        };
        for (let k = 0; k < u16(d, q + 20); k++) {
          const r = draws + 12 * (u16(d, q + 22) + k), kind = u32(d, r), n = u32(d, r + 4), from = verts + u32(d, r + 8), list = Array.from({ length: n }, (_, c) => corner(from + stride * c));
          if (kind === 3) { list.forEach((c) => data.push(...c)); }
          if (kind === 4) { for (let c = 0; c + 2 < n; c++) { data.push(...list[c + (c & 1)], ...list[c + 1 - (c & 1)], ...list[c + 2]); } }
        }
      }
      if (!data.length) { continue; }
      const made = new Float32Array(data);
      for (let k = 0; k < 4; k++) {
        const l = o + 24 + 32 * k, on = u32(d, l), t = u32(d, l + 4) | 0;
        if (!(on & 1)) { break; }
        if (t < 0 && !coloured) { continue; }                                            // a cover that the game shows at its own times
        const x = texs + 40 * t, c = u32(d, l + 12);
        out.push({ texture: t >= 0 ? text(names + u32(d, x)).replace(/\.\w+$/, "") : "", uv: t >= 0 ? [f32(d, x + 28), -f32(d, x + 32), f32(d, x + 20), 1 - f32(d, x + 24)] : [1, 1, 0, 0], tint: [c & 255, c >> 8 & 255, c >> 16 & 255, c >>> 24].map((v) => v / 255), late: flags & 1, two: flags & 2, blend: on & 8,
          add: d[l + 22] === 10, test: on & 4 ? d[l + 17] / 255 : 0, coloured, data: made });
      }
    }
    return out;
  }
  /* The height map: cells of the room, 1 to walk on, and the corners of its grid. The first corner is where the game has its zero. */
  function ground(d) {
    const vw = u16(d, 2), w = u16(d, 8), h = u16(d, 10), at = u32(d, 12), cells = u32(d, 16), v = (i) => [f32(d, at + 12 * i), f32(d, at + 12 * i + 4), f32(d, at + 12 * i + 8)], zero = v(0);
    const height = (x, z) => { const i = x + z * vw; return i >= 0 && i < u16(d, 0) ? v(i)[1] - zero[1] : 0; };
    return { w, h, zero, walkable: (x, z) => x >= 0 && z >= 0 && x < w && z < h && d[cells + x + z * w] !== 0, height };
  }
  function read(files) {
    const names = Object.keys(files), map = names.find((n) => /\.hmp$/.test(n));
    if (!map) { throw new Error("no map in it"); }
    const parts = names.filter((n) => /^bg_\d\d_\d\d(_[ab])?\.tms$/.test(n)).flatMap((n) => model(files[n]));
    return { parts: [...parts.filter((p) => !p.late), ...parts.filter((p) => p.late)], map: ground(files[map]) };
  }

  // ---- drawing: one WebGL canvas for all, copied to the one that is seen
  let gl = null, program, where;
  const VERTEX = "attribute vec3 p; attribute vec2 t; attribute vec4 c; uniform vec4 uv; uniform vec3 zero, middle; uniform vec2 size; varying vec2 vt; varying vec4 vc; void main() { vec3 q = p - zero - middle; "
    + "vt = t * uv.xy + uv.zw; vc = c; gl_Position = vec4((q.x - q.z) * 0.70710678 * size.x, (2.0 * q.y - q.x - q.z) * 0.40824829 * size.y, -(q.x + q.y + q.z) * 0.57735027 / 90.0, 1.0); }";
  const PIXEL = "precision mediump float; varying vec2 vt; varying vec4 vc; uniform sampler2D image; uniform vec4 tint; uniform float test; uniform float has; void main() { vec4 k = vc * tint * mix(vec4(1.0), texture2D(image, vt), has); if (k.a <= test) discard; gl_FragColor = k; }";
  function begin() {
    if (gl) { return true; }
    gl = document.createElement("canvas").getContext("webgl", { alpha: false, preserveDrawingBuffer: true });
    if (!gl) { return false; }
    program = gl.createProgram();
    for (const [kind, source] of [[gl.VERTEX_SHADER, VERTEX], [gl.FRAGMENT_SHADER, PIXEL]]) { const s = gl.createShader(kind); gl.shaderSource(s, source); gl.compileShader(s); gl.attachShader(program, s); }
    ["p", "t", "c"].forEach((n, i) => gl.bindAttribLocation(program, i, n));
    gl.linkProgram(program);
    if (!gl.getProgramParameter(program, gl.LINK_STATUS)) { gl = null; return false; }
    where = Object.fromEntries(["uv", "zero", "middle", "size", "tint", "test", "has"].map((n) => [n, gl.getUniformLocation(program, n)]));
    return true;
  }
  /* The point of the screen, in pixels of the game from its middle, of a place of the room. */
  const flat = (x, y, z) => [(x - z) * 0.70710678 * UNIT, -(2 * y - x - z) * 0.40824829 * UNIT];
  const middleOf = (map, x, z) => [CELL * (x + 0.5), map.height(x, z), CELL * (z + 0.5)];
  /* What the middle of the picture shows. With a height of its own (view.y) x and z can lie between two cells, and the picture does not jump where the floor does. */
  const eye = (map, view) => (view.y === undefined ? middleOf(map, view.x, view.z) : [CELL * (view.x + 0.5), view.y, CELL * (view.z + 0.5)]);
  /* The points of all cells for one view, kept until it changes: the pointer asks for them in every move. */
  function nearest(map) {
    let key = "", points = null;
    return (canvas, view, px, py) => {
      const k = (view.zoom || 1) * canvas.width / 480, now = [canvas.width, canvas.height, view.x, view.y, view.z, view.zoom].join();
      if (now !== key) {
        const middle = eye(map, view);
        key = now; points = new Float32Array(2 * map.w * map.h);
        for (let z = 0, i = 0; z < map.h; z++) { for (let x = 0; x < map.w; x++) { const [u, v] = flat(CELL * (x + 0.5) - middle[0], map.height(x, z) - middle[1], CELL * (z + 0.5) - middle[2]); points[i++] = canvas.width / 2 + u * k; points[i++] = canvas.height / 2 + v * k; } }
      }
      let best = null, near = Infinity;
      for (let z = 0, i = 0; z < map.h; z++) { for (let x = 0; x < map.w; x++, i += 2) { const du = (points[i] - px) / k, dv = (points[i + 1] - py) / k * 1.7, far = Math.sqrt(du * du + dv * dv) - (map.walkable(x, z) ? 6 : 0); if (far < near) { near = far; best = [x, z]; } } }
      return best && near < 40 ? { x: best[0], z: best[1] } : null;
    };
  }
  /* The eight directions on the map, from down on the screen, then clockwise (field_dirs, turned by 45 degrees as fld_dir_vec does). People of the map have pictures for the odd ones only. */
  const DIRS = [[1, 1], [0, 1], [-1, 1], [-1, 0], [-1, -1], [0, -1], [1, -1], [1, 0]];
  function build(files) {
    const { parts, map } = read(files), textures = new Map();
    const texture = (name) => {
      if (!textures.has(name)) {
        const p = files[name + ".gim"] ? TFView.gim(files[name + ".gim"]) : null, t = p && gl.createTexture(), two = p && !(p.width & p.width - 1) && !(p.height & p.height - 1);
        if (t) {
          gl.bindTexture(gl.TEXTURE_2D, t);
          gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, p.width, p.height, 0, gl.RGBA, gl.UNSIGNED_BYTE, new Uint8Array(p.data.buffer));
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR);
          if (!two) { gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE); }
        }
        textures.set(name, t);
      }
      return textures.get(name);
    };
    const buffers = new Map();
    const buffer = (data) => { if (!buffers.has(data)) { const b = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, b); gl.bufferData(gl.ARRAY_BUFFER, data, gl.STATIC_DRAW); buffers.set(data, b); } return buffers.get(data); };
    function draw(canvas, view) {
      const { width: W, height: H } = canvas, k = (view.zoom || 1) * W / 480, middle = eye(map, view), c = gl.canvas;
      if (c.width !== W || c.height !== H) { c.width = W; c.height = H; }
      gl.viewport(0, 0, W, H);
      gl.clearColor(0.09, 0.12, 0.16, 1); gl.depthMask(true); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
      gl.useProgram(program); gl.enable(gl.DEPTH_TEST); gl.depthFunc(gl.LEQUAL);
      gl.uniform3fv(where.zero, map.zero); gl.uniform3fv(where.middle, middle); gl.uniform2f(where.size, 2 * UNIT * k / W, 2 * UNIT * k / H);
      [0, 1, 2].forEach((i) => gl.enableVertexAttribArray(i));
      for (const p of parts) {
        const t = p.texture && texture(p.texture);
        gl.bindBuffer(gl.ARRAY_BUFFER, buffer(p.data));
        gl.vertexAttribPointer(0, 3, gl.FLOAT, false, 36, 0); gl.vertexAttribPointer(1, 2, gl.FLOAT, false, 36, 12); gl.vertexAttribPointer(2, 4, gl.FLOAT, false, 36, 20);
        gl.bindTexture(gl.TEXTURE_2D, t || null);
        gl.uniform4fv(where.uv, p.uv); gl.uniform4fv(where.tint, p.coloured ? [1, 1, 1, p.blend ? p.tint[3] : 1] : p.tint); gl.uniform1f(where.test, p.test); gl.uniform1f(where.has, t ? 1 : 0);
        gl.enable(gl.BLEND); gl.blendFunc(gl.SRC_ALPHA, p.add ? gl.ONE : gl.ONE_MINUS_SRC_ALPHA);
        gl.depthMask(!p.late);
        gl.drawArrays(gl.TRIANGLES, 0, p.data.length / 9);
      }
      const g = canvas.getContext("2d");
      g.setTransform(1, 0, 0, 1, 0, 0);
      g.drawImage(c, 0, 0);
      const point = (x, y, z) => { const [a, b] = flat(x - middle[0], y - middle[1], z - middle[2]); return [W / 2 + a * k, H / 2 + b * k]; };
      for (const m of view.marks || []) {                  // the cell, and an arrow where he looks
        const [x, y, z] = middleOf(map, m.x, m.z), path = (list) => { g.beginPath(); list.forEach((p, i) => g[i ? "lineTo" : "moveTo"](...p)); g.closePath(); g.fill(); g.stroke(); }, r = CELL / 2;
        g.lineWidth = Math.max(1, 1.5 * k); g.strokeStyle = "#fff"; g.fillStyle = m.colour || "rgba(37, 99, 235, .55)";
        path([[-r, -r], [r, -r], [r, r], [-r, r]].map(([a, b]) => point(x + a, y, z + b)));
        if (m.dir !== undefined) { const [a, b] = DIRS[m.dir], n = Math.hypot(a, b), u = [a / n, b / n]; g.fillStyle = "#facc15"; path([[0.75, 0], [0.28, 0.24], [0.28, -0.24]].map(([f, s]) => point(x + u[0] * f - u[1] * s, y, z + u[1] * f + u[0] * s))); }
      }
    }
    return { w: map.w, h: map.h, walkable: map.walkable, height: map.height, draw, cellAt: nearest(map), at: placer(map) };
  }
  /* -> the point of the canvas of a place of the room; x and z can lie between two cells. */
  const placer = (map) => (canvas, view, x, z) => {
    const k = (view.zoom || 1) * canvas.width / 480, m = eye(map, view), [a, b] = flat(CELL * (x + 0.5) - m[0], map.height(Math.round(x), Math.round(z)) - m[1], CELL * (z + 0.5) - m[2]);
    return [canvas.width / 2 + a * k, canvas.height / 2 + b * k];
  };
  /* A floor of cells, for a room whose picture is not there: the same, without walls. */
  function blank() {
    const map = { w: 48, h: 48, walkable: (x, z) => x >= 0 && z >= 0 && x < 48 && z < 48, height: () => 0 }, at = placer(map);
    function draw(canvas, view) {
      const g = canvas.getContext("2d"), line = (a, b) => { g.beginPath(); g.moveTo(...at(canvas, view, ...a)); g.lineTo(...at(canvas, view, ...b)); g.stroke(); };
      g.setTransform(1, 0, 0, 1, 0, 0);
      g.fillStyle = "#17202c"; g.fillRect(0, 0, canvas.width, canvas.height);
      g.lineWidth = 1;
      for (let i = 0; i <= 48; i++) { g.strokeStyle = i % 8 ? "#26364a" : "#3b5673"; line([i - 0.5, -0.5], [i - 0.5, 47.5]); line([-0.5, i - 0.5], [47.5, i - 0.5]); }
    }
    function cellAt(canvas, view, px, py) {
      const k = (view.zoom || 1) * canvas.width / 480, u = (px - canvas.width / 2) / k / UNIT / 0.70710678, v = (py - canvas.height / 2) / k / UNIT / 0.40824829, x = Math.round(view.x + (u + v) / 2 / CELL), z = Math.round(view.z + (v - u) / 2 / CELL);
      return map.walkable(x, z) ? { x, z } : null;
    }
    return { w: map.w, h: map.h, walkable: map.walkable, draw, cellAt, at, blank: true };
  }
  /* The cells from one to another, as the game finds them (host_stage_field.h): eight ways, a corner only between two free cells; without a way straight there. */
  function path(room, from, to, others = []) {
    const taken = new Set(others.map((o) => o.x + o.z * room.w)), key = (x, z) => x + z * room.w, before = new Map([[key(from.x, from.z), null]]), far = new Map([[key(from.x, from.z), 0]]), open = [[0, from.x, from.z]], free = (x, z) => (room.walkable(x, z) && !taken.has(x + z * room.w)) || (x === to.x && z === to.z);
    while (open.length) {
      const [d, x, z] = open[0], end = open.pop();         // a heap: the nearest one is the first
      if (open.length) { for (let i = 0; ;) { let c = 2 * i + 1; if (c + 1 < open.length && open[c + 1][0] < open[c][0]) { c++; } if (c >= open.length || open[c][0] >= end[0]) { open[i] = end; break; } open[i] = open[c]; i = c; } }
      if (d > far.get(key(x, z))) { continue; }
      if (x === to.x && z === to.z) { break; }
      for (const [a, b] of DIRS) {
        if (!free(x + a, z + b) || (a && b && !(free(x + a, z) && free(x, z + b)))) { continue; }
        const n = key(x + a, z + b), e = d + (a && b ? 1.4142 : 1);
        if (!far.has(n) || e < far.get(n) - 1e-6) { far.set(n, e); before.set(n, [x, z]); let i = open.length; for (; i && open[(i - 1) >> 1][0] > e; i = (i - 1) >> 1) { open[i] = open[(i - 1) >> 1]; } open[i] = [e, x + a, z + b]; }
      }
    }
    const out = [];
    for (let at = before.has(key(to.x, to.z)) ? [to.x, to.z] : null; at; at = before.get(key(...at))) { out.unshift({ x: at[0], z: at[1] }); }
    return out.length ? out : Object.assign([{ ...from }, { ...to }], { blocked: true });
  }
  const opened = new Map();
  function open(number) {
    const row = ROOMS.find(([n]) => n === number);
    if (!row) { return Promise.resolve(null); }
    if (!opened.has(number)) { opened.set(number, (async () => { const files = await TFDisc.room(row[2]); return files && begin() ? build(files) : null; })().catch(() => null)); }
    return opened.get(number);
  }
  const nameOf = (number) => (ROOMS.find(([n]) => n === number) || [0, "Room " + number])[1];
  /* A cell to stand on, near the middle of the room. */
  function middle(room) {
    let best = { x: room.w >> 1, z: room.h >> 1 }, near = Infinity;
    for (let z = 0; z < room.h; z++) { for (let x = 0; x < room.w; x++) { const far = Math.hypot(x - room.w / 2, z - room.h / 2); if (room.walkable(x, z) && far < near) { near = far; best = { x, z }; } } }
    return best;
  }

  /* ---- a window to choose a place: pick({ room, x, z, dir }) -> a promise of the same, or null when it is closed. Drag to move, wheel or buttons to come nearer, click for the cell, click it again to turn. */
  function pick(start) {
    const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; }, W = 960, H = 544;
    return new Promise((done) => {
      const canvas = make("canvas", { width: W, height: H, className: "r-view", tabIndex: 0 }), said = make("p", { className: "help" }), list = make("select", { ariaLabel: "Room" }, ...ROOMS.map(([n, name]) => make("option", { value: n, textContent: name })));
      const button = (textContent, onclick, props) => make("button", { type: "button", textContent, onclick, ...props }), ok = button("Use this place", () => end({ room: number, x: at.x, z: at.z, dir: at.dir }), { className: "main", disabled: true });
      canvas.setAttribute("role", "img"); canvas.setAttribute("aria-label", "The room. The arrow keys move the place, R turns it"); said.setAttribute("role", "status");
      const box = make("dialog", { className: "r-pick" }, make("div", { className: "r-head" }, list, button("−", () => zoom(1 / 1.4), { className: "ghost", ariaLabel: "Farther" }), button("+", () => zoom(1.4), { className: "ghost", ariaLabel: "Nearer" }), button("Turn", () => turn(), { className: "ghost" }), make("span", { className: "d-gap" }), button("Close", () => end(null), { className: "ghost" }), ok), canvas, said);
      let room = null, number = 0, at = { ...start }, view = { x: 0, z: 0, zoom: 1 }, held = null, ended = false;
      const end = (value) => { if (!ended) { ended = true; box.close(); box.remove(); done(value); } };
      function show() {
        const good = room && room.walkable(at.x, at.z);
        if (room) { room.draw(canvas, { ...view, marks: [{ ...at, ...(good ? {} : { colour: "rgba(220, 38, 38, .6)" }) }] }); }
        ok.disabled = !good;
        said.textContent = !room ? "" : good ? "Click where he stands. Click there again, or Turn, to change where he looks. Drag to move." : "Nobody can stand there: choose another cell.";
      }
      const zoom = (k) => { view.zoom = Math.min(4, Math.max(0.2, view.zoom * k)); show(); }, turn = () => { at.dir = ((at.dir | 1) + 2) % 8; show(); };        // those who stand on the map have four directions
      async function go(n) {
        number = n; list.value = String(n); room = null; ok.disabled = true;
        said.textContent = "Opening the room…";
        const r = await open(n);
        if (number !== n || ended) { return; }
        if (!r) { said.textContent = "Your disc has no picture of this room, or this browser cannot draw it."; const g = canvas.getContext("2d"); g.setTransform(1, 0, 0, 1, 0, 0); g.clearRect(0, 0, W, H); return; }
        room = r;
        if (n !== start.room || at.x === undefined) { at = { ...middle(r), dir: 1 }; }
        view = { x: at.x, z: at.z, zoom: view.zoom };
        show();
      }
      const point = (e) => { const b = canvas.getBoundingClientRect(); return [(e.clientX - b.left) * W / b.width, (e.clientY - b.top) * H / b.height]; };
      canvas.onpointerdown = (e) => { held = { from: point(e), view: { ...view }, moved: false }; canvas.setPointerCapture(e.pointerId); };
      canvas.onpointermove = (e) => {
        if (!held || !room) { return; }
        const [x, y] = point(e), dx = (x - held.from[0]) / (view.zoom * W / 480), dy = (y - held.from[1]) / (view.zoom * W / 480);
        if (Math.hypot(x - held.from[0], y - held.from[1]) > 8) { held.moved = true; }
        if (held.moved) { const u = dx / UNIT / 0.70710678, v = dy / UNIT / 0.40824829; view.x = Math.round(Math.min(room.w - 1, Math.max(0, held.view.x - (u + v) / 2 / CELL))); view.z = Math.round(Math.min(room.h - 1, Math.max(0, held.view.z - (v - u) / 2 / CELL))); show(); }
      };
      canvas.onpointerup = (e) => {
        const click = held && !held.moved;
        held = null;
        const cell = click && room && room.cellAt(canvas, view, ...point(e));
        if (!cell) { return; }
        if (cell.x === at.x && cell.z === at.z) { turn(); } else { at = { ...at, ...cell }; show(); }
      };
      canvas.onwheel = (e) => { e.preventDefault(); zoom(e.deltaY < 0 ? 1.15 : 1 / 1.15); };
      canvas.onkeydown = (e) => {
        const to = { ArrowUp: [0, -1], ArrowDown: [0, 1], ArrowLeft: [-1, 0], ArrowRight: [1, 0] }[e.key];
        if (to && room) { e.preventDefault(); at = { ...at, x: Math.min(room.w - 1, Math.max(0, at.x + to[0])), z: Math.min(room.h - 1, Math.max(0, at.z + to[1])) }; view = { ...view, x: at.x, z: at.z }; show(); } else if (e.key.toLowerCase() === "r") { turn(); }
      };
      list.onchange = () => go(Number(list.value));
      box.addEventListener("close", () => end(null));
      document.body.append(box);
      box.showModal();
      go(ROOMS.some(([n]) => n === start.room) ? start.room : 6);
    });
  }
  return { ROOMS, DIRS, pick, middle, open, blank, path, read, nameOf, build: (files) => (begin() ? build(files) : null), forget: () => opened.clear() };
})();
if (typeof module !== "undefined" && module.exports) { module.exports = TFRoom; }
