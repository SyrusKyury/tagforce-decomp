/* The map in the form of an event (event_editor.js): the people of the scene stand in the room as they do at the chosen step. They are dragged from the list onto the map, and on the map from cell to cell.
 * Each of these makes or changes a step of the scene; this file only draws and says what was done.
 *
 *   const stage = TFEventStage(hooks, id)     the elements are those of #v-map in cards.html, or of #w-map for the timetable of a character (person_editor.js): a map without a list, where hooks.only is the one
 *                                         who stands on it. A click on the floor puts him there, a click on him turns him, the arrow keys move him
 *     hooks: { people() -> [[id, name]] those of the scene first, used() -> how many of them are in the scene, name(id), look(id) -> a promise of { figure } or { bust } or null, model(id) -> the number of the character whose picture he has on the map (TFDisc.sprite), sheet(id) -> a picture of the author in its place, or null, state() -> { at: Map(id -> { x, z, dir }), way: null or { who, from, to } },
 *              stand(who, cell), walk(who, cell), turn(who), leave(who), speak(who), area() -> [x, z, x, z] or null, setArea(area) }
 *     stage.room(number)     opens a room, 0: none;  stage.draw();  stage.people()  after the scene has changed
 *     stage.picture(canvas, at, focus)      the room with these people, for the scene that is played;  stage.opened() -> the room or null
 *   The player is the character 0. */
"use strict";
function TFEventStage(hooks, id = "v-map") {
  const $ = (name) => document.getElementById(name), make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids.filter(Boolean)); return e; };
  const canvas = $(id + "-view"), W = canvas.width, H = canvas.height, heads = new Map(), sprites = new Map(), WORD = { down: "Drag somebody from the list onto the map. Drag the floor to look around, turn the wheel to come nearer.", area: "Drag over the floor: the event begins when the player steps into these cells." };
  let room = null, number = 0, view = { x: 0, z: 0, zoom: 1 }, held = null, chosen = null, armed = null, hover = null, marking = false, ask = 0;

  /* The head of a figure, for the map and the list. */
  async function head(who) {
    if (!heads.has(who)) {
      heads.set(who, null);
      const look = who === 0 ? null : await hooks.look(who).catch(() => null), from = look && (look.figure || look.bust);
      if (from) {
        heads.set(who, TFView.face(from, 96));
        draw(); people();
      }
    }
    return heads.get(who);
  }
  const letters = (name) => name.split(/\s+/).slice(0, 2).map((w) => w[0] || "").join("").toUpperCase();
  const hue = (who) => [...String(who)].reduce((n, c) => (n * 31 + c.charCodeAt(0)) % 360, 7);

  /* His picture of the map, from the author's disc; null until it is there, and without one. */
  function sprite(who) {
    if (!sprites.has(who)) { sprites.set(who, null); const own = hooks.sheet && hooks.sheet(who); (own ? TFLooks.open(own).then(TFLooks.walker) : TFDisc.sprite(hooks.model(who))).then((s) => { if (s) { sprites.set(who, s); draw(); if (hooks.drawn) { hooks.drawn(); } } }, () => {}); }
    return sprites.get(who);
  }
  /* Somebody without a picture: a small figure that shows where he looks. x, y: where he stands, s: pixels of the canvas for one of the game. */
  function puppet(g, x, y, s, dir, colour, words) {
    const front = dir === 1 || dir === 7, side = dir === 1 || dir === 3 ? -1 : 1, round = (...r) => { g.beginPath(); g.ellipse(...r, 0, 0, 7); g.fill(); g.stroke(); };
    g.save();
    g.translate(x, y); g.scale(s, s);
    g.lineWidth = 1.5; g.strokeStyle = "#111827";
    g.fillStyle = "#374151"; round(-6, -3, 5, 4); round(6, -3, 5, 4);
    g.fillStyle = colour; g.beginPath(); g.roundRect(-12, -32, 24, 28, 8); g.fill(); g.stroke();
    g.fillStyle = "#111"; g.font = "700 10px sans-serif"; g.textAlign = "center"; if (front) { g.fillText(words, side * 2, -14); }
    g.fillStyle = front ? "#f2c9a0" : "#4b3626"; round(0, -48, 17, 18);
    g.fillStyle = "#4b3626";                               // the hair: all of the head from behind, a fringe from the front
    if (front) {
      g.beginPath(); g.ellipse(0, -52, 17, 14, 0, Math.PI, 0); g.quadraticCurveTo(side * 6, -58, -17, -52); g.fill(); g.stroke();
      g.fillStyle = "#111"; [-1, 1].forEach((e) => { g.beginPath(); g.ellipse(side * 6 + e * 5, -45, 2, 3.4, 0, 0, 7); g.fill(); });
    } else { g.beginPath(); g.ellipse(side * 15, -46, 3, 5, 0, 0, 7); g.fillStyle = "#f2c9a0"; g.fill(); g.stroke(); }
    g.restore();
  }

  /* Somebody on the floor as he is on the map of the game, with his name and an arrow where he looks. */
  function token(c, v, who, at, look = {}) {
    const g = c.getContext("2d"), k = Math.max(0.7, Math.min(1.5, v.zoom || 1)) * c.width / 960, s = (v.zoom || 1) * c.width / 480, [x, y] = look.on || room.at(c, v, at.x, at.z), name = hooks.name(who), colour = who === 0 ? "#facc15" : `hsl(${hue(who)} 65% 55%)`, picture = sprite(who), dir = (at.dir ?? 1) | 1;
    g.save();
    g.globalAlpha = look.ghost ? 0.55 : 1;
    g.fillStyle = "rgba(0, 0, 0, .35)"; g.beginPath(); g.ellipse(x, y, 15 * s, 7 * s, 0, 0, 7); g.fill();
    if (look.chosen) { g.strokeStyle = "#fff"; g.lineWidth = 3 * k; g.stroke(); }
    if (at.dir !== undefined && !look.ghost) {
      const [a, b] = TFRoom.DIRS[at.dir], [ex, ey] = room.at(c, v, at.x + a * 0.9, at.z + b * 0.9), far = Math.hypot(ex - x, ey - y) || 1, ux = (ex - x) / far, uy = (ey - y) / far, n = 15 * s + 30 * k;
      g.fillStyle = "#facc15"; g.strokeStyle = "#1e1b0a"; g.lineWidth = 1.5 * k;
      g.beginPath(); g.moveTo(x + ux * n, y + uy * n); g.lineTo(x + ux * (n - 22 * k) - uy * 7 * k, y + uy * (n - 22 * k) + ux * 7 * k); g.lineTo(x + ux * (n - 22 * k) + uy * 7 * k, y + uy * (n - 22 * k) - ux * 7 * k); g.closePath(); g.fill(); g.stroke();
    }
    if (picture) { const p = picture(dir, at.step); g.imageSmoothingEnabled = s % 1 !== 0; g.drawImage(p, x - TFDisc.FOOT[0] * s, y - TFDisc.FOOT[1] * s, p.width * s, p.height * s); } else { puppet(g, x, y, s, dir, colour, who === 0 ? "You" : letters(name)); }
    if (!look.bare) {
      g.font = `600 ${13 * k}px sans-serif`; g.textAlign = "center";
      const w = g.measureText(name).width + 10 * k;
      g.fillStyle = "rgba(6, 9, 20, .8)"; g.fillRect(x - w / 2, y + 10 * k, w, 18 * k); g.fillStyle = "#fff"; g.fillText(name, x, y + 23 * k);
    }
    g.restore();
  }
  function cells(c, v, [x0, z0, x1, z1], fill, stroke) {
    const g = c.getContext("2d"), p = [[x0 - 0.5, z0 - 0.5], [x1 + 0.5, z0 - 0.5], [x1 + 0.5, z1 + 0.5], [x0 - 0.5, z1 + 0.5]].map(([x, z]) => room.at(c, v, x, z));
    g.beginPath(); p.forEach((q, i) => g[i ? "lineTo" : "moveTo"](...q)); g.closePath();
    g.fillStyle = fill; g.fill(); g.strokeStyle = stroke; g.lineWidth = 2; g.stroke();
  }
  /* The room itself changes only with the view: it is drawn once and copied. */
  const under_ = make("canvas", { width: W, height: H });
  let drawn = "", drawnRoom = null, road_ = { key: "" }, waiting = 0;
  function floor() {
    const key = [view.x, view.y, view.z, view.zoom].join();
    if (key !== drawn || room !== drawnRoom) { room.draw(under_, view); drawn = key; drawnRoom = room; }
    const g = canvas.getContext("2d");
    g.setTransform(1, 0, 0, 1, 0, 0);
    g.drawImage(under_, 0, 0);
  }
  function wayOf(road, at) {
    const others = [...at].filter(([w]) => w !== road.who).map(([, p]) => p), key = [road.from, road.to, ...others].map((p) => p.x + "," + p.z).join(" ");
    if (key !== road_.key || road_.room !== room) { road_ = { key, room, steps: TFRoom.path(room, road.from, road.to, others) }; }
    return road_.steps;
  }
  /* While the pointer moves: once for each picture of the screen, however often it moves. */
  const later = () => { if (!waiting) { waiting = requestAnimationFrame(() => { waiting = 0; draw(); }); } };
  const inOrder = (at) => [...at].sort((a, b) => a[1].x + a[1].z - b[1].x - b[1].z);
  function draw() {
    if ($(id).hidden || !room) { return; }
    const { at, way } = hooks.state(), area = held && held.area ? held.area : hooks.area(), g = canvas.getContext("2d");
    floor();
    if (area) { cells(canvas, view, area, "rgba(34, 211, 238, .28)", "#22d3ee"); }
    const moving = held && held.who !== undefined && hover ? { who: held.who, from: at.get(held.who), to: hover } : null, road = moving && moving.from && walking() ? moving : way;
    if (road) {
      const steps = wayOf(road, at);
      g.setLineDash([9, 7]); g.strokeStyle = steps.blocked ? "#f87171" : "#fff"; g.lineWidth = 3; g.beginPath(); steps.forEach((s, i) => g[i ? "lineTo" : "moveTo"](...room.at(canvas, view, s.x, s.z))); g.stroke(); g.setLineDash([]);
      $(id + "-said").textContent = steps.blocked ? `${hooks.name(road.who)} cannot get there: something is in the way.` : "";
      if (road === way) { token(canvas, view, way.who, way.from, { ghost: true, bare: true }); }
    }
    if (hover) { const good = room.walkable(hover.x, hover.z); cells(canvas, view, [hover.x, hover.z, hover.x, hover.z], good ? "rgba(37, 99, 235, .5)" : "rgba(220, 38, 38, .55)", "#fff"); }
    for (const [who, p] of inOrder(at)) { token(canvas, view, who, p, { chosen: who === chosen, ghost: Boolean(moving) && moving.who === who }); }
    if (moving) { token(canvas, view, moving.who, { ...moving.to, dir: turned(moving) }, { bare: true, on: held.feet }); }
    tools();
  }
  /* Where somebody looks who is dragged there: where he goes, or as before when he is only put down. */
  const turned = ({ from, to }) => { const dx = from ? to.x - from.x : 0, dz = from ? to.z - from.z : 0; return !from || !walking() || (!dx && !dz) ? (from || {}).dir ?? 1 : Math.abs(dx) > Math.abs(dz) ? (dx > 0 ? 7 : 3) : dz < 0 ? 5 : 1; };
  const walking = () => hooks.only === undefined && Boolean(held && held.list) === false && $(id + "-drag").value === "walk";

  // ---- what can be done with the one that is chosen
  function tools() {
    if (hooks.only !== undefined) { return; }
    const { at } = hooks.state(), box = $(id + "-who");
    if (chosen !== null && !at.has(chosen)) { chosen = null; }
    if (box.tfWho === chosen) { return; }
    box.tfWho = chosen;
    const b = (textContent, title, onclick) => make("button", { type: "button", className: "ghost", textContent, title, onclick });
    box.replaceChildren(...(chosen === null ? [make("span", { className: "muted", textContent: marking ? WORD.area : WORD.down })] : [make("b", { textContent: hooks.name(chosen) }), b("↻ Turn", "He looks the other way", () => hooks.turn(chosen)),
      chosen !== 0 && b("Speaks", "A step where he says something", () => hooks.speak(chosen)), chosen !== 0 && b("Goes away", "He leaves the map", () => hooks.leave(chosen))].filter(Boolean)));
  }
  function choose(who) { chosen = who; draw(); }
  function arm(who) { armed = who; $(id + "-people").querySelectorAll("button").forEach((e) => e.setAttribute("aria-pressed", String(e.tfWho === armed))); $(id + "-said").textContent = armed === null ? "" : `Click where ${hooks.name(armed)} stands.`; }
  /* The list beside the map: the player and those of the scene first. */
  function people() {
    if (hooks.only !== undefined) { return; }
    const used = hooks.used(), list = hooks.people(), typed = $(id + "-find").value.trim().toLowerCase(), shown = list.filter(([, name], i) => (typed ? name.toLowerCase().includes(typed) : i < Math.max(used, 1) || i < 14)).slice(0, 40);
    $(id + "-people").replaceChildren(...shown.map(([who, name]) => {
      const face = heads.get(who), e = make("button", { type: "button", className: "v-who", title: "Drag onto the map, or click and then click the map", onclick: () => arm(armed === who ? null : who) },
        face ? make("canvas", { width: 96, height: 96 }) : make("i", { textContent: who === 0 ? "You" : letters(name) }), make("span", { textContent: name }));
      if (face) { e.firstChild.getContext("2d").drawImage(face, 0, 0); } else { e.firstChild.style.background = who === 0 ? "#facc15" : `hsl(${hue(who)} 65% 55%)`; if (who !== 0 && !heads.has(who)) { head(who); } }
      e.tfWho = who;
      e.setAttribute("aria-pressed", String(who === armed));
      e.onpointerdown = (d) => { if (d.button || d.pointerType === "touch") { return; } bring(who, name, d); };       // a finger scrolls the list: it taps him and then the map
      return e;
    }));
  }

  // ---- the mouse, a finger and the keyboard
  const point = (e) => { const b = canvas.getBoundingClientRect(); return [(e.clientX - b.left) * W / b.width, (e.clientY - b.top) * H / b.height]; };
  const cell = (p) => room && room.cellAt(canvas, view, ...p);
  /* Somebody is taken from the list: a label follows the pointer until it is over the map, there he is seen himself, held at his middle. */
  function bring(who, name, first) {
    const label = make("span", { className: "v-carry", textContent: name });
    let moved = false;
    const move = (e) => {
      if (!moved) {
        if (Math.hypot(e.clientX - first.clientX, e.clientY - first.clientY) < 6) { return; }
        moved = true; arm(null); held = { who, list: true }; document.body.append(label);
      }
      const b = canvas.getBoundingClientRect(), over = room && e.clientX >= b.left && e.clientX < b.right && e.clientY >= b.top && e.clientY < b.bottom, p = point(e);
      label.hidden = Boolean(over);
      label.style.transform = `translate(${e.clientX + 12}px, ${e.clientY + 8}px)`;
      held.feet = over ? [p[0], p[1] + 35 * view.zoom * W / 480] : null;
      hover = over ? cell(held.feet) : null;
      later();
    };
    const end = (e) => {
      removeEventListener("pointermove", move); removeEventListener("pointerup", end); removeEventListener("pointercancel", end);
      if (!moved) { return; }
      const to = e.type === "pointerup" ? hover : null;
      label.remove(); held = null; hover = null;
      addEventListener("click", stop, { capture: true, once: true }); setTimeout(() => removeEventListener("click", stop, { capture: true }), 0);       // the end of a drag is no click on the list
      if (to) { put(who, to, true); }
      draw();
    };
    const stop = (e) => { e.stopPropagation(); e.preventDefault(); };
    addEventListener("pointermove", move); addEventListener("pointerup", end); addEventListener("pointercancel", end);
    first.preventDefault();
  }
  function under([x, y]) {
    const s = view.zoom * W / 480;
    return [...inOrder(hooks.state().at)].reverse().find(([, p]) => { const [a, b] = room.at(canvas, view, p.x, p.z); return Math.abs(x - a) < 20 * s && y > b - 70 * s && y < b + 10 * s; });
  }
  function put(who, to, fresh) {
    if (!to) { return; }
    if (!room.walkable(to.x, to.z)) { $(id + "-said").textContent = "Nobody can stand there."; return; }
    $(id + "-said").textContent = "";
    chosen = who;
    if (!fresh && hooks.state().at.has(who) && walking()) { hooks.walk(who, to); } else { hooks.stand(who, to); }
  }
  canvas.onpointerdown = (e) => {
    if (!room || e.button) { return; }
    const p = point(e), on = !marking && armed === null && under(p), from = cell(p);
    try { canvas.setPointerCapture(e.pointerId); } catch (x) { /* the pointer is gone already */ }
    held = on ? { who: on[0], from: p, grip: room.at(canvas, view, on[1].x, on[1].z).map((v, i) => v - p[i]), moved: false } : marking && from ? { area: [from.x, from.z, from.x, from.z], first: from } : { from: p, view: { ...view }, moved: false };
    if (on) { choose(on[0]); }
  };
  canvas.onpointermove = (e) => {
    if (!held || held.list || !room) { return; }
    const p = point(e);
    if (held.area) { const c = cell(p); if (c) { const f = held.first; held.area = [Math.min(f.x, c.x), Math.min(f.z, c.z), Math.max(f.x, c.x), Math.max(f.z, c.z)]; later(); } return; }
    if (Math.hypot(p[0] - held.from[0], p[1] - held.from[1]) > 8) { held.moved = true; }
    if (!held.moved) { return; }
    if (held.who !== undefined) { held.feet = [p[0] + held.grip[0], p[1] + held.grip[1]]; hover = cell(held.feet); later(); return; }
    const k = view.zoom * W / 480, u = (p[0] - held.from[0]) / k / 64 / 0.70710678, v = (p[1] - held.from[1]) / k / 64 / 0.40824829;
    view.x = Math.min(room.w - 1, Math.max(0, held.view.x - (u + v))); view.z = Math.min(room.h - 1, Math.max(0, held.view.z - (v - u)));
    later();
  };
  canvas.onpointerup = (e) => {
    const h = held, p = point(e), to = hover;
    held = null; hover = null;
    if (!h || h.list) { return; }
    if (h.area) { hooks.setArea(h.area); mark(false); return; }
    if (h.who !== undefined) { if (h.moved) { put(h.who, to); } else if (hooks.only !== undefined) { hooks.turn(h.who); } draw(); return; }
    if (h.moved) { return; }
    if (hooks.only !== undefined) { put(hooks.only, cell(p), true); draw(); return; }
    if (armed !== null) { const who = armed; arm(null); put(who, cell(p), true); } else { choose(null); }
  };
  canvas.onpointercancel = () => { held = null; hover = null; draw(); };
  const zoom = (k) => { view.zoom = Math.min(4, Math.max(0.2, view.zoom * k)); draw(); };
  canvas.addEventListener("wheel", (e) => { if (room) { e.preventDefault(); zoom(e.deltaY < 0 ? 1.15 : 1 / 1.15); } }, { passive: false });
  canvas.onkeydown = (e) => {
    const by = { ArrowUp: [-1, -1], ArrowDown: [1, 1], ArrowLeft: [-1, 1], ArrowRight: [1, -1] }[e.key];
    const mine = by && room && hooks.only !== undefined && hooks.state().at.get(hooks.only);
    if (mine) { e.preventDefault(); const to = { x: mine.x + (by[0] - by[1]) / 2, z: mine.z + (by[0] + by[1]) / 2 }; if (room.walkable(to.x, to.z)) { put(hooks.only, to); Object.assign(view, to); draw(); } return; }
    if (by && room) { e.preventDefault(); view.x = Math.min(room.w - 1, Math.max(0, view.x + by[0])); view.z = Math.min(room.h - 1, Math.max(0, view.z + by[1])); draw(); }
  };
  $(id + "-near").onclick = () => zoom(1.4);
  $(id + "-far").onclick = () => zoom(1 / 1.4);
  if (hooks.only === undefined) { $(id + "-find").oninput = people; $(id + "-area").onclick = () => mark(!marking); }
  function mark(on) { marking = on; $(id + "-area").setAttribute("aria-pressed", String(on)); chosen = null; $(id + "-who").tfWho = undefined; draw(); }

  async function open(n) {
    const mine = ++ask;
    number = n; room = null; held = hover = null; chosen = null; armed = null; marking = false;
    if (hooks.only === undefined) { $(id + "-area").setAttribute("aria-pressed", "false"); $(id + "-who").tfWho = undefined; }
    $(id + "-stage").hidden = !n;
    $(id + "-none").hidden = Boolean(n);
    $(id + "-said").textContent = "";
    people();
    if (!n) { return; }
    const r = await TFRoom.open(n).catch(() => null);
    if (mine !== ask) { return; }
    room = r || TFRoom.blank();
    if (hooks.ready) { hooks.ready(room); }
    $(id + "-note").textContent = r ? "" : "With your disc (below, Add your disc) you see the room and the people as in the game. Without it these are its cells, and what is a wall is not known.";
    if (r && !(await TFDisc.people())) { $(id + "-note").textContent = "Add your disc once more (below) to see the people as in the game: it was read before this page knew them."; }
    if (mine !== ask) { return; }
    const first = [...hooks.state().at.values()][0], area = hooks.area(), m = first || (area ? { x: area[0], z: area[1] } : TFRoom.middle(room));
    view = { x: Math.min(room.w - 1, m.x), z: Math.min(room.h - 1, m.z), zoom: 1 };
    view.y = room.height ? room.height(view.x, view.z) : 0;
    draw();
  }
  /* For the scene that is played: the camera of the game follows the player; without him it looks at the one who moves. */
  function picture(c, at, focus) {
    if (!room) { return false; }
    const eye = at.get(0) || (focus !== undefined && at.get(focus)) || [...at.values()][0] || TFRoom.middle(room), v = { x: Math.round(eye.x), z: Math.round(eye.z), zoom: 1 };
    room.draw(c, v);
    c.getContext("2d").setTransform(1, 0, 0, 1, 0, 0);
    inOrder(at).forEach(([who, p]) => token(c, v, who, p, { bare: true }));
    return true;
  }
  return { room: open, draw, people, picture, opened: () => room, number: () => number, choose, forget: () => { heads.clear(); sprites.clear(); } };
}
if (typeof module !== "undefined" && module.exports) { module.exports = TFEventStage; }
