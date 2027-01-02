// The page's core: feature registry, menus, status line, windows and the game's lifecycle (disc, I/O worker,
// Module, pad). Features are the files of ui/features/ (listed in ui/manifest.json, which tools/wasm_build.py writes from
// the directory), each calling TF.add({...}); the menus and controls are drawn from that list, so adding a file is all it
// takes to add a feature: { menu: one of MENUS, order, section: a heading above it, sep: a line above it, kind, label, hint, keys, needs, run ... }.
// kind: button, link, file, toggle, select (its options are all in the menu), panel (drawn in the menu, or with `window: true` in a window of its own). Everything is local: the disc and the packs never leave this device.
'use strict';
const $ = (id) => document.getElementById(id);

const TF = window.TF = {
  state: { phase: 'idle', iso: null },   // phase: idle -> starting -> running | aborted
  features: [],
  _on: {},
  on(ev, fn) { (this._on[ev] = this._on[ev] || []).push(fn); },
  emit(ev, d) { (this._on[ev] || []).forEach((fn) => { try { fn(d); } catch (e) { console.error(e); } }); },
  add(f) { if (f.order === undefined) f.order = 100; f.kind = f.kind || 'button'; this.features.push(f); this._dirty(); },
  get(k, def) { const v = localStorage.getItem('tf.' + k); return v === null ? def : v; },
  set(k, v) { localStorage.setItem('tf.' + k, v); },
  status(text, st) { const s = $('status'); s.textContent = text; s.dataset.state = st || (this.state.phase === 'running' ? 'running' : 'idle'); },
  log(t, cls) {
    const s = document.createElement('span');
    if (cls) s.className = cls;
    s.textContent = t + '\n';
    const box = $('log'), stick = box.scrollTop + box.clientHeight >= box.scrollHeight - 8;
    box.append(s);
    if (stick) box.scrollTop = box.scrollHeight;
    if (cls === 'err') { this.errors = (this.errors || 0) + 1; TF.facts(); }
  },
  download(name, blob) {
    const a = document.createElement('a');
    a.href = URL.createObjectURL(blob); a.download = name; a.click();
    setTimeout(() => URL.revokeObjectURL(a.href), 60000);
  },
  enabled(f) { return f.needs === 'running' ? this.state.phase === 'running' : f.needs === 'disc' ? !!this.state.iso : true; },
  _dirty() { if (this._raf) return; this._raf = requestAnimationFrame(() => { this._raf = 0; this.render(); }); },
};

// ---- rendering ----
function el(tag, props, ...kids) {
  const e = Object.assign(document.createElement(tag), props || {});
  kids.forEach((k) => e.append(k));
  return e;
}


// One icon family (24px grid, 1.6 stroke, round caps): features give an icon by name, never a glyph or an emoji.
const ICONS = {
  fullscreen: 'M4 9V5h4M20 9V5h-4M4 15v4h4M20 15v4h-4',
  edit: 'M4 20h4L19 9l-4-4L4 16zM13 7l4 4',
  import: 'M12 4v11m0 0-4-4m4 4 4-4M5 19h14',
  export: 'M12 15V4m0 0L8 8m4-4 4 4M5 19h14',
  images: 'M4 6a2 2 0 0 1 2-2h12a2 2 0 0 1 2 2v12a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2zM4 16l4.5-4.5L13 16l3-3 4 4M15.5 8.5h.01',
  console: 'M4 5h16v14H4zM8 10l3 2.5L8 15M13 15h4',
  report: 'M7 3h7l4 4v14H7zM14 3v4h4M10 12h5M10 16h5',
  memory: 'M7 7h10v10H7zM10 3v4m4-4v4m-4 10v4m4-4v4M3 10h4m-4 4h4m10-4h4m-4 4h4',
};
TF.icon = (n) => { const s = document.createElement('span'); s.className = 'ic'; s.setAttribute('aria-hidden', 'true');
  if (ICONS[n]) s.innerHTML = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"><path d="' + ICONS[n] + '"/></svg>';
  return s; };

const MENUS = ['Game', 'Duel', 'Online', 'Cards', 'View', 'Options', 'Help'];
const home = () => document.fullscreenElement || document.body;
/* A window over the page: a title, what fill(box, close) puts in it, and Close when it has no buttons of its own. Returns { box, close }. */
TF.window = (title, fill, more) => {
  const box = el('dialog', { className: 'window ' + ((more || {}).className || '') }), body = el('div', { className: 'body' }), name = 'win-' + (++popId);
  const close = () => { if (box.isConnected) { box.close(); box.remove(); TF.focusGame(); } };
  box.setAttribute('aria-labelledby', name);
  box.append(el('h2', { id: name, textContent: title }), body);
  ['keydown', 'keyup'].forEach((t) => box.addEventListener(t, (e) => { if (!TF.input.capture) e.stopPropagation(); }));       // the keys are for the window, not for the game
  box.addEventListener('close', () => { box.remove(); TF.input.cancel(); });
  if ((more || {}).locked) box.addEventListener('cancel', (e) => e.preventDefault());
  home().append(box);
  Promise.resolve(fill(body, close)).catch((e) => TF.log(String(e.message || e), 'err'));
  if (!(more || {}).buttons && !(more || {}).locked) box.append(el('div', { className: 'foot' }, el('button', { type: 'button', textContent: 'Close', onclick: close })));
  box.showModal();
  return { box, close };
};
/* Asks before something that cannot be taken back. buttons: [[label, run or null, 'danger' or '']]; the first has the focus. */
TF.ask = (title, text, buttons) => TF.window(title, (box, close) => {
  text.forEach((t) => box.append(el('p', { textContent: t })));
  box.append(el('div', { className: 'foot' }, ...buttons.map(([label, run, kind]) => el('button', { type: 'button', textContent: label, className: kind || '', onclick: () => { if (!run || run() !== false) close(); } }))));
}, { buttons: true });
/* How far a long work is: a window with a bar, until close(). set(done, total, text); without a total the bar only moves. */
TF.progress = (title) => {
  const bar = el('progress', { max: 1 }), said = el('p', { className: 'muted', textContent: 'Reading the file…' }), part = el('output', { className: 'part' });
  bar.setAttribute('aria-label', title);
  said.setAttribute('aria-live', 'polite');
  const w = TF.window(title, (box) => { box.append(el('div', { className: 'progress' }, bar, part), said); }, { locked: true, className: 'busy' });
  return { close: w.close,
    set(done, total, text) {
      if (total > 0) { bar.value = Math.min(1, done / total); part.textContent = Math.round(bar.value * 100) + '%'; } else { bar.removeAttribute('value'); part.textContent = ''; }
      if (text && said.textContent !== text) said.textContent = text;
    } };
};
TF.focusGame = () => { if (TF.state.phase === 'running') $('view').focus({ preventScroll: true }); };

function shut() { document.querySelectorAll('#menus [popover]').forEach((p) => { if (p.matches(':popover-open')) p.hidePopover(); }); }
function item(f, role, label, on, run) {                   // one line of a menu: a mark, the words, the key
  const b = el('button', { type: 'button', className: 'item', disabled: !TF.enabled(f), title: f.hint || '', onclick: () => { shut(); TF.focusGame(); run(); } },
    el('span', { className: 'mark', textContent: on ? (role === 'menuitemradio' ? '●' : '✓') : '' }), el('span', { className: 'words', textContent: label }), el('kbd', { textContent: f.keys || '' }));
  b.setAttribute('role', role);
  if (role !== 'menuitem') b.setAttribute('aria-checked', String(!!on));
  return b;
}
function menuItem(f) {
  if (f.kind === 'panel' && !f.window) { const box = el('div', { className: 'rows' }); f.render && f.render(box); return [box]; }
  if (f.kind === 'panel') return [item(f, 'menuitem', f.label, false, () => {
    let box = null;
    const again = () => { if (box && box.isConnected && !TF.input.capture) { box.replaceChildren(); f.render(box); } };
    TF.window(f.title || f.label.replace(/…$/, ''), (b) => { box = el('div', { className: 'rows' }); b.append(box); return f.render(box); });
    TF.on('change', again);
  })];
  if (f.kind === 'toggle') return [item(f, 'menuitemcheckbox', f.label, f.value, () => { const on = !f.value; f.value = on; f.set && f.set(on); TF.emit('change'); })];
  if (f.kind === 'select') return f.options.map(([v, t]) => item(f, 'menuitemradio', t, String(v) === String(f.value), () => { f.value = v; f.set && f.set(v); TF.emit('change'); }));
  if (f.kind === 'file') {
    const inp = el('input', { type: 'file', accept: f.accept || '', multiple: !!f.multiple, hidden: true });
    inp.onchange = () => { const files = [...inp.files]; inp.value = ''; f.onFiles && f.onFiles(files); };
    return [item(f, 'menuitem', f.label, false, () => inp.click()), inp];
  }
  if (f.kind === 'link') { const a = el('a', { className: 'item', href: f.href, target: '_blank', rel: 'noopener', title: f.hint || '', onclick: shut }, el('span', { className: 'mark' }), el('span', { className: 'words', textContent: f.label }), el('kbd')); a.setAttribute('role', 'menuitem'); return [a]; }
  return [item(f, 'menuitem', f.label, false, () => f.run && f.run())];
}

let popId = 0, openMenu = '';
TF.render = function () {
  const byOrder = (a, b) => a.order - b.order || String(a.id).localeCompare(String(b.id));
  const fs = this.features.slice().sort(byOrder), menus = $('menus');
  const had = document.activeElement && menus.contains(document.activeElement) ? openMenu : '';
  $('quick').replaceChildren(...fs.filter((f) => f.quick).map((f) => el('button', { type: 'button', title: f.hint || '', disabled: !TF.enabled(f), textContent: f.label, onclick: () => { f.run(); TF.focusGame(); } })));
  const names = [...MENUS.filter((g) => fs.some((f) => f.menu === g)), ...new Set(fs.map((f) => f.menu).filter((g) => g && !MENUS.includes(g)))];
  menus.replaceChildren(...names.flatMap((g) => {
    const id = 'menu-' + g.toLowerCase(), pop = el('div', { id, popover: 'auto' });
    pop.setAttribute('role', 'menu'); pop.setAttribute('aria-label', g);
    fs.filter((f) => f.menu === g).forEach((f, i) => { if (i && (f.sep || f.section)) pop.append(el('div', { className: 'sep' })); if (f.section) pop.append(el('div', { className: 'sect', textContent: f.section })); pop.append(...menuItem(f)); });
    const b = el('button', { type: 'button', textContent: g });
    b.setAttribute('role', 'menuitem'); b.setAttribute('aria-haspopup', 'menu'); b.setAttribute('aria-expanded', 'false');
    b.setAttribute('popovertarget', id);
    const show = () => { if (!pop.matches(':popover-open')) pop.showPopover(); };
    b.onpointerenter = (e) => { if (e.pointerType === 'mouse' && openMenu && openMenu !== g) show(); };       // with one open the others follow the pointer
    pop.addEventListener('beforetoggle', (e) => {
      b.setAttribute('aria-expanded', String(e.newState === 'open'));
      if (e.newState === 'open') { const r = b.getBoundingClientRect(); openMenu = g; pop.style.top = r.bottom + 'px'; pop.style.left = Math.max(0, Math.min(r.left, innerWidth - 270)) + 'px'; } else if (openMenu === g) { openMenu = ''; }
    });
    const lines = () => [...pop.querySelectorAll('.item, input, select, .rows button')].filter((x) => !x.disabled && !x.hidden);
    const side = (d) => { const all = [...menus.querySelectorAll('[aria-haspopup]')], next = all[(all.indexOf(b) + d + all.length) % all.length], was = openMenu; next.focus(); if (was) document.getElementById(next.getAttribute('popovertarget')).showPopover(); };
    const keys = (e) => {
      const list = lines(), at = list.indexOf(document.activeElement);
      if (e.key === 'ArrowDown' || e.key === 'ArrowUp') { show(); const l = lines(), k = at < 0 ? (e.key === 'ArrowDown' ? 0 : l.length - 1) : (at + (e.key === 'ArrowDown' ? 1 : -1) + l.length) % l.length; if (l[k]) l[k].focus(); }
      else if (e.key === 'ArrowRight') side(1);
      else if (e.key === 'ArrowLeft') side(-1);
      else return;
      e.preventDefault();
    };
    b.onkeydown = keys;
    pop.addEventListener('keydown', (e) => { if (!/^(text|search)$/.test(e.target.type || '')) keys(e); });
    return [b, pop];
  }));
  if (had && $('menu-' + had.toLowerCase())) $('menu-' + had.toLowerCase()).showPopover();
  TF.facts();
};
/* The right words of the status line: features add theirs with TF.fact(order, () => text or ''). */
const facts = [];
TF.fact = (order, text) => { facts.push({ order, text }); facts.sort((a, b) => a.order - b.order); };
/* The button of the console is always the same one: a new one between pressing and releasing the mouse would lose the click, and with messages coming in there is a new text at every moment. It comes first, so that the words beside it, which change too, do not move it. */
const logButton = el('button', { type: 'button', title: 'The log of the game: open or close it', textContent: 'Console', onclick: () => TF.console() });
TF.facts = () => {
  const box = $('facts'), words = facts.map((f) => f.text()).filter(Boolean), errors = TF.errors ? `${TF.errors} message${TF.errors === 1 ? '' : 's'} in the console` : '';
  if (box.dataset.now === words.join('|') + errors) return;
  box.dataset.now = words.join('|') + errors;
  box.querySelectorAll('span').forEach((e) => e.remove());
  if (!logButton.isConnected) box.append(logButton);
  logButton.after(...words.map((t) => el('span', { textContent: t })));
  logButton.className = errors ? 'errors' : '';
  logButton.firstChild.data = errors || 'Console';
};
/* A key that the page itself answers: F11 or Ctrl+O. One that is given to a button of the game is the game's. */
addEventListener('keydown', (e) => {
  if (e.repeat || TF.input.capture || document.querySelector('dialog[open]')) return;
  const word = (e.ctrlKey || e.metaKey ? 'Ctrl+' : '') + (e.key.length === 1 ? e.key.toUpperCase() : e.key), f = TF.features.find((x) => x.keys === word);
  if (!f || (!e.ctrlKey && Object.values(TF.input.bind).some((b) => b.key === e.code))) return;
  e.preventDefault(); e.stopPropagation();
  if (!TF.enabled(f)) return;
  if (f.kind === 'panel') TF.window(f.title || f.label.replace(/…$/, ''), (b) => { const box = el('div', { className: 'rows' }); b.append(box); return f.render(box); }); else f.run();
}, true);
// the disabled state follows the game's phase; a panel redraws on 'change'
['phase', 'change'].forEach((ev) => TF.on(ev, () => TF._dirty()));
setInterval(() => TF.facts(), 1000);

// ---- the game ----
// Input: every PSP button has a keyboard key and a gamepad button, both rebindable (ui/features/25-controls.js draws the
// panel). The bindings are kept in localStorage; the left stick always works as the D-pad.
const BUTTONS = [   // id, label, PSP mask, default key, default gamepad button (standard mapping)
  ['up', 'D-pad up', 0x10, 'ArrowUp', 12], ['down', 'D-pad down', 0x40, 'ArrowDown', 13],
  ['left', 'D-pad left', 0x80, 'ArrowLeft', 14], ['right', 'D-pad right', 0x20, 'ArrowRight', 15],
  ['cross', 'Cross (confirm)', 0x4000, 'KeyZ', 0], ['circle', 'Circle (cancel)', 0x2000, 'KeyX', 1],
  ['square', 'Square', 0x8000, 'KeyA', 2], ['triangle', 'Triangle (menu)', 0x1000, 'KeyS', 3],
  ['l', 'L', 0x100, 'KeyQ', 4], ['r', 'R', 0x200, 'KeyW', 5],
  ['start', 'Start', 0x8, 'Enter', 9], ['select', 'Select', 0x1, 'Backspace', 8],
];
const PAD_NAMES = ['A', 'B', 'X', 'Y', 'LB', 'RB', 'LT', 'RT', 'Back', 'Start', 'L3', 'R3', 'Up', 'Down', 'Left', 'Right', 'Home'];
const input = TF.input = {
  buttons: BUTTONS.map(([id, label, mask]) => ({ id, label, mask })),
  bind: {}, capture: null,
  load() {
    let saved = {}; try { saved = JSON.parse(TF.get('bind', '{}')) || {}; } catch (e) { /* defaults */ }
    BUTTONS.forEach(([id, , , k, g]) => { this.bind[id] = { key: k, pad: g, ...(saved[id] || {}) }; });
  },
  save() { TF.set('bind', JSON.stringify(this.bind)); },
  reset() { TF.set('bind', '{}'); this.load(); },
  keyName(c) { return c ? c.replace(/^Key|^Digit/, '').replace(/^Arrow/, '') : '—'; },
  padName(i) { return i == null ? '—' : (PAD_NAMES[i] || 'Button ' + i); },
  // assign (kind 'key'|'pad'): the previous owner of the same key/button loses it, so no two buttons share one
  assign(id, kind, v) { Object.values(this.bind).forEach((b) => { if (b[kind] === v) b[kind] = null; }); this.bind[id][kind] = v; this.save(); },
  listen(id, kind, done) { this.capture = { id, kind, done }; },
  cancel() { const c = this.capture; this.capture = null; c && c.done(false); },
};
input.load();
let kb = 0, gp = 0, screen = 0, sent = -1;
input.press = (mask) => { screen = mask; send(); };           // the buttons on the screen (ui/features/29-buttons.js)
function send() {
  const v = kb | gp | screen;
  if (v === sent) return; sent = v;
  if (TF.runtimeUp && window.Module && Module._web_set_pad) Module._web_set_pad(v);   // before the runtime is up the call aborts the whole game
}
// The PSP buttons a key pressed, until it is released: whatever has the focus by then, and even if the key was given to another button.
const held = new Map();
function key(e, down) {
  if (!down) {
    if (e.key === 'Meta') held.clear();              // macOS reports no release while Command is down
    else if (!held.delete(e.code)) return;
    kb = [...held.values()].reduce((a, m) => a | m, 0);
    send(); e.preventDefault(); return;
  }
  const c = input.capture;
  if (c && c.kind === 'key') {
    e.preventDefault(); e.stopPropagation();
    if (e.code !== 'Escape') input.assign(c.id, 'key', e.code);
    input.capture = null; c.done(e.code !== 'Escape'); return;
  }
  if (e.target instanceof Element && e.target.closest('dialog, #menubar, #statusbar, #console, input, textarea')) return;       // the menus and the windows have the keys then
  const b = input.buttons.find((x) => input.bind[x.id].key === e.code);
  if (!b) return;
  held.set(e.code, b.mask);
  kb |= b.mask;
  send(); e.preventDefault();
}
addEventListener('keydown', (e) => key(e, true), true);
addEventListener('keyup', (e) => key(e, false), true);
addEventListener('blur', () => { held.clear(); kb = 0; send(); });

// A stick counts only after it was seen at rest: some devices that are not a gamepad report an axis that is always at one end.
const rested = new Set();
function axis(g, i) {
  const v = g.axes[i] || 0, id = g.index + '/' + g.id + '/' + i;
  if (Math.abs(v) < .3) rested.add(id);
  return rested.has(id) ? v : 0;
}
let lastPad = [];
(function poll() {
  const pads = (navigator.getGamepads ? [...navigator.getGamepads()] : []).filter(Boolean);
  let m = 0; const down = [];
  for (const g of pads) {
    g.buttons.forEach((b, i) => { if (b.pressed) down[i] = true; });
    const x = axis(g, 0), y = axis(g, 1);
    if (x < -.5) down[14] = true; if (x > .5) down[15] = true; if (y < -.5) down[12] = true; if (y > .5) down[13] = true;
  }
  const c = input.capture;
  if (c && c.kind === 'pad') {
    const i = down.findIndex((d, n) => d && !lastPad[n]);
    if (i >= 0) { input.assign(c.id, 'pad', i); input.capture = null; c.done(true); }
  } else {
    input.buttons.forEach((b) => { const n = input.bind[b.id].pad; if (n != null && down[n]) m |= b.mask; });
    gp = m; send();
  }
  lastPad = down;
  requestAnimationFrame(poll);
})();

const viewCtx = $('view').getContext('bitmaprenderer');
new BroadcastChannel('tf-frame').onmessage = (e) => viewCtx.transferFromImageBitmap(e.data);

// Layout of the I/O request in the game's shared memory (IoReq in platform/web/web_disc.c), in 32-bit words:
// 0 state (0 idle, 1 request, 2 done) 1 offset low 2 offset high 3 length 4 destination 5 result.
// The worker is the only place a File can be read synchronously (FileReaderSync).
const ioSource = `
let file, i32, u8, base, rd;
onmessage = (e) => {
  const d = e.data;
  if (d.file) { file = d.file; return; }
  if (!d.attach) return;
  i32 = new Int32Array(d.buffer); u8 = new Uint8Array(d.buffer); base = d.addr >> 2; rd = new FileReaderSync();
  for (;;) {
    const v = Atomics.load(i32, base);
    if (v !== 1) { Atomics.wait(i32, base, v); continue; }
    const off = (i32[base + 1] >>> 0) + (i32[base + 2] >>> 0) * 4294967296, len = i32[base + 3] >>> 0, dst = i32[base + 4] >>> 0;
    let n = 0;
    try {
      const ab = rd.readAsArrayBuffer(file.slice(off, off + len));
      u8.set(new Uint8Array(ab), dst);
      n = ab.byteLength;
    } catch (err) { postMessage({ error: String(err) }); }
    i32[base + 5] = n;
    Atomics.store(i32, base, 2);
    Atomics.notify(i32, base);
  }
};`;

function setPhase(p) { TF.state.phase = p; document.body.dataset.phase = p; if (p === 'running' && document.activeElement && document.activeElement !== document.body) document.activeElement.blur(); TF.emit('phase', p); }

TF.start = function (file) {
  if (TF.state.phase !== 'idle') return;
  if (file.size < 600e6 || file.size > 800e6) TF.log(`warning: ${file.name} is ${(file.size / 1e6).toFixed(0)} MB; the supported disc is 701.7 MB`, 'err');
  TF.state.iso = file;
  $('drop').hidden = true;
  setPhase('starting');
  TF.status('starting', 'busy');
  const io = new Worker(URL.createObjectURL(new Blob([ioSource], { type: 'text/javascript' })));
  io.onmessage = (e) => e.data.error && TF.log('disc read: ' + e.data.error, 'err');
  io.postMessage({ file });
  window.Module = {
    canvas: $('canvas'),
    print: (t) => TF.log(t),
    printErr: (t) => TF.log(t, /error|abort|fail|unreachable/i.test(t) ? 'err' : ''),
    onRuntimeInitialized: () => { TF.runtimeUp = true; sent = -1; send(); setPhase('running'); TF.status('running', 'running'); TF.emit('running'); $('view').focus(); },
    onAbort: (w) => { setPhase('aborted'); TF.status('aborted', 'error'); TF.log('abort: ' + w, 'err'); },
    // ?env=NAME=VALUE,NAME=VALUE passes debugging variables (TAGFORCE_*) to the game
    // No TAGFORCE_RTC here: it stops the clock, and the game takes its random numbers from the clock at every duel and every visit to the shop
    webEnv: Object.fromEntries((new URLSearchParams(location.search).get('env') || '').split(',').filter(Boolean).map((kv) => kv.split('='))),
    // called by web_disc.c on the first read, with the address of its request; the memory is shared, so the buffer is the game's
    webIoAttach: (addr) => io.postMessage({ attach: true, addr, buffer: Module.HEAPU8.buffer }),
  };
  TF.emit('start', window.Module.webEnv);   // a feature can add its variables
  const s = document.createElement('script');
  s.src = (new URLSearchParams(location.search).get('build') || 'tagforce') + '.js';
  s.onerror = () => { TF.status('missing', 'error'); TF.log(s.src + ' not found: run tools/wasm_link.py and make wasm-web.', 'err'); setPhase('aborted'); };
  document.body.append(s);
};

// disc intake: the button, or a file dropped anywhere on the page
const isoPick = (files) => { const f = [...files].find((x) => /\.iso$/i.test(x.name)) || files[0]; if (f) TF.start(f); };
$('iso').onchange = () => isoPick($('iso').files);
addEventListener('dragover', (e) => { e.preventDefault(); $('drop').classList.add('over'); });
addEventListener('dragleave', () => $('drop').classList.remove('over'));
addEventListener('drop', (e) => { e.preventDefault(); $('drop').classList.remove('over'); if (e.dataTransfer.files.length && TF.state.phase === 'idle') isoPick(e.dataTransfer.files); });

if (location.protocol === 'file:') TF.log('Open this page through a server (make wasm-serve): file:// cannot load .wasm or share memory.', 'err');
if (!self.crossOriginIsolated) TF.log('Not cross-origin isolated: threads need the COOP/COEP headers that make wasm-serve sends.', 'err');

// ---- the features: whatever the build listed in ui/manifest.json, in that order ----
(async () => {
  try {
    const list = (await (await fetch('ui/manifest.json', { cache: 'no-cache' })).json()).scripts;
    for (const src of list) await new Promise((ok) => {
      const s = document.createElement('script');
      s.src = src; s.onload = ok; s.onerror = () => { TF.log('feature failed to load: ' + src, 'err'); ok(); };
      document.head.append(s);
    });
  } catch (e) { TF.log('no ui/manifest.json: the page has no features (make wasm-web writes it)', 'err'); }
  TF.render();
  TF.emit('ready');
})();

// In full screen the menus and the status line leave; the pointer that rests at the top or the bottom edge brings one back, and it goes when the pointer
// is off it. In the window they are always there and nothing covers the game.
{
  const REST_EDGE = 3, REST_MS = 350, body = document.body;
  let resting = 0, restAt = '';
  const forget = () => { clearTimeout(resting); resting = 0; restAt = ''; };
  const show = (v) => { if (v) body.dataset.reveal = v; else delete body.dataset.reveal; };
  document.addEventListener('fullscreenchange', () => { if (document.fullscreenElement) body.dataset.full = '1'; else delete body.dataset.full; forget(); show(''); TF.emit('change'); });
  document.addEventListener('pointerdown', forget);
  document.addEventListener('pointermove', (e) => {
    if (!body.dataset.full) return;
    const y = e.clientY, shown = body.dataset.reveal || '', bar = shown === 'top' ? $('menubar') : $('statusbar');
    if (shown && !openMenu) { const r = bar.getBoundingClientRect(); if (shown === 'top' ? y > r.bottom + 8 : y < r.top - 8) show(''); }
    const edge = y < REST_EDGE ? 'top' : innerHeight - y <= REST_EDGE ? 'bottom' : '';
    if (!edge || e.buttons) return forget();
    if (edge === restAt) return;
    forget(); restAt = edge;
    resting = setTimeout(() => { show(edge); forget(); }, REST_MS);
  });
}

// The console: under the game, opened from the View menu; its title bar changes the height.
{
  const win = $('console'), head = $('console-head');
  TF.console = (open) => { win.hidden = open === undefined ? !win.hidden : !open; if (!win.hidden) { TF.errors = 0; const b = $('log'); b.scrollTop = b.scrollHeight; } TF.emit('change'); };
  TF.consoleOpen = () => !win.hidden;
  $('console-close').onclick = () => TF.console(false);
  // everything in the console as plain text, for a bug report; the textarea way is for a page without the clipboard API
  const copyAll = $('console-copy');
  copyAll.onclick = async () => {
    const text = $('log').textContent;
    let ok = false;
    try { await navigator.clipboard.writeText(text); ok = true; } catch (e) {
      const t = Object.assign(document.createElement('textarea'), { value: text });
      t.style.cssText = 'position:fixed;opacity:0;pointer-events:none';
      document.body.append(t); t.select();
      try { ok = document.execCommand('copy'); } catch (e2) { ok = false; }
      t.remove();
    }
    copyAll.textContent = ok ? 'Copied' : 'Copy failed';
    setTimeout(() => { copyAll.textContent = 'Copy all'; }, 1500);
  };
  head.addEventListener('pointerdown', (e) => {
    if (e.target.closest('button')) return;
    const from = e.clientY + win.offsetHeight;
    head.setPointerCapture(e.pointerId);
    const move = (m) => { win.style.height = Math.max(90, Math.min(innerHeight * 0.7, from - m.clientY)) + 'px'; };
    const up = () => { head.removeEventListener('pointermove', move); head.removeEventListener('pointerup', up); };
    head.addEventListener('pointermove', move); head.addEventListener('pointerup', up);
  });
}
