// The page's core: feature registry, menus, quick controls, key legend, status and the game's lifecycle (disc, I/O worker,
// Module, pad). Features are the files of ui/features/ (listed in ui/manifest.json, which tools/wasm_build.py writes from
// the directory), each calling TF.add({...}); the menus and controls are drawn from that list, so adding a file is all it
// takes to add a feature. Everything is local: the disc and the packs never leave this device.
'use strict';
const $ = (id) => document.getElementById(id);

const TF = window.TF = {
  state: { phase: 'idle', iso: null },   // phase: idle -> starting -> running | aborted
  features: [],
  _on: {},
  on(ev, fn) { (this._on[ev] = this._on[ev] || []).push(fn); },
  emit(ev, d) { (this._on[ev] || []).forEach((fn) => { try { fn(d); } catch (e) { console.error(e); } }); },
  add(f) { this.features.push(Object.assign({ order: 100, kind: 'button' }, f)); this._dirty(); },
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
    if (cls === 'err') $('console').hidden = false;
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

function control(f) {   // a quick control: toggle, select or button
  const off = !TF.enabled(f);
  if (f.kind === 'toggle') {
    const cb = el('input', { type: 'checkbox', className: 'switch', checked: !!f.value, disabled: off, title: f.hint || '' });
    cb.onchange = () => { f.value = cb.checked; f.set && f.set(cb.checked); };
    return el('label', { className: 'ctl', title: f.hint || '' }, cb, f.label);
  }
  if (f.kind === 'select') {
    const sel = el('select', { disabled: off, title: f.hint || '' });
    f.options.forEach(([v, t]) => sel.append(el('option', { value: v, textContent: t, selected: String(v) === String(f.value) })));
    sel.onchange = () => { f.value = sel.value; f.set && f.set(sel.value); };
    return el('label', { className: 'ctl', title: f.hint || '' }, f.label, sel);
  }
  return el('button', { disabled: off, title: f.hint || '', onclick: () => f.run && f.run() }, f.icon ? TF.icon(f.icon) : '', f.label);
}

function menuItem(f) {
  if (f.kind === 'panel') { const box = el('div', { className: 'rows' }); f.render && f.render(box); return box; }
  if (f.kind === 'file') {
    const inp = el('input', { type: 'file', accept: f.accept || '', multiple: !!f.multiple, hidden: true });
    inp.onchange = () => { const files = [...inp.files]; inp.value = ''; f.onFiles && f.onFiles(files); };
    const b = el('button', { className: 'item', disabled: !TF.enabled(f), title: f.hint || '', onclick: () => inp.click() },
      TF.icon(f.icon), el('span', {}, f.label, f.hint ? el('small', { textContent: f.hint }) : ''));
    return el('div', {}, b, inp);
  }
  if (f.kind === 'link') return el('a', { className: 'item', href: f.href, target: '_blank', rel: 'noopener', title: f.hint || '' }, TF.icon(f.icon), el('span', {}, f.label, f.hint ? el('small', { textContent: f.hint }) : ''));
  return el('button', { className: 'item', disabled: !TF.enabled(f), title: f.hint || '', onclick: () => f.run && f.run() },
    TF.icon(f.icon), el('span', {}, f.label, f.hint ? el('small', { textContent: f.hint }) : ''));
}

let popId = 0;
TF.render = function () {
  const byOrder = (a, b) => a.order - b.order || String(a.id).localeCompare(String(b.id));
  const fs = this.features.slice().sort(byOrder);
  const quick = $('quick'), menus = $('menus');
  quick.replaceChildren(...fs.filter((f) => f.quick).map(control));
  const groups = [...new Set(fs.filter((f) => f.group).map((f) => f.group))];
  menus.replaceChildren(...groups.flatMap((g) => {
    const id = 'menu-' + (++popId), pop = el('div', { id, popover: 'auto' });
    fs.filter((f) => f.group === g).forEach((f) => { if (f.sep) pop.append(el('div', { className: 'sep' })); if (f.section) pop.append(el('div', { className: 'sect', textContent: f.section })); pop.append(menuItem(f)); });
    const b = el('button', { textContent: g, ariaExpanded: 'false' });
    b.setAttribute('popovertarget', id);
    pop.addEventListener('beforetoggle', (e) => {
      b.setAttribute('aria-expanded', e.newState === 'open');
      if (e.newState === 'open') { const r = b.getBoundingClientRect(); pop.style.position = 'fixed'; pop.style.top = r.bottom + 6 + 'px'; pop.style.left = Math.min(r.left, innerWidth - 300) + 'px'; }
    });
    return [b, pop];
  }));
};
// the disabled state follows the game's phase; a panel redraws on 'change'
['phase', 'change'].forEach((ev) => TF.on(ev, () => TF._dirty()));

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
let kb = 0, gp = 0, sent = -1;
function send() {
  const v = kb | gp;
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
  if (e.target instanceof HTMLInputElement && e.target.type === 'text') return;
  const c = input.capture;
  if (c && c.kind === 'key') {
    e.preventDefault(); e.stopPropagation();
    if (e.code !== 'Escape') input.assign(c.id, 'key', e.code);
    input.capture = null; c.done(e.code !== 'Escape'); return;
  }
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

function setPhase(p) { TF.state.phase = p; document.body.dataset.phase = p; if (p === 'running') delete document.body.dataset.reveal; if (p === 'running' && document.activeElement && document.activeElement !== document.body) document.activeElement.blur(); TF.emit('phase', p); }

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

// Refracting glass needs backdrop-filter: url(#…), which only Chromium honours; elsewhere the CSS falls back to blur.
if (navigator.userAgentData) document.documentElement.classList.add('lg');

// While the game runs the bars hide; the pointer in the top or bottom band of the screen (or a key press on a control) shows them.
// When the game has the mouse (TF.mouse) that band is part of the game: only resting at the very edge shows a bar, never a press or a
// drag, and it goes as soon as the pointer is off it.
{
  const stage = $('stage'), EDGE = 72, REST_EDGE = 3, REST_MS = 350;
  let t = 0, resting = 0, restAt = '';
  const show = (v) => { clearTimeout(t); t = 0; if (v) document.body.dataset.reveal = v; else delete document.body.dataset.reveal; };
  const forget = () => { clearTimeout(resting); resting = 0; restAt = ''; };
  function game(e) {
    const r = stage.getBoundingClientRect(), y = e.clientY - r.top, shown = document.body.dataset.reveal || '';
    const box = shown && (shown === 'top' ? $('menus').closest('.bar') : $('quick')).getBoundingClientRect();
    if (shown && !(shown === 'top' ? e.clientY < box.bottom + 8 : e.clientY > box.top - 8)) show('');
    const edge = y < REST_EDGE ? 'top' : r.height - y <= REST_EDGE ? 'bottom' : '';
    if (!edge || e.buttons) return forget();
    if (edge === restAt) return;
    forget(); restAt = edge;
    resting = setTimeout(() => { show(edge); forget(); }, REST_MS);
  }
  const reveal = (v) => { clearTimeout(t); if (v) { document.body.dataset.reveal = v; } else t = setTimeout(() => { delete document.body.dataset.reveal; }, 900); };
  stage.addEventListener('pointerdown', forget);
  stage.addEventListener('pointermove', (e) => {
    if (TF.mouse && TF.mouse.on) return game(e);
    const r = stage.getBoundingClientRect(), y = e.clientY - r.top;
    const bar = $('menus').closest('.bar').getBoundingClientRect(), dock = $('quick').getBoundingClientRect();
    const shown = document.body.dataset.reveal || '';
    const top = y < EDGE || (shown.includes('top') && e.clientY < bar.bottom + 24);
    const bottom = r.height - y < EDGE + 20 || (shown.includes('bottom') && e.clientY > dock.top - 24);
    reveal([top && 'top', bottom && 'bottom'].filter(Boolean).join(' '));
  });
  stage.addEventListener('pointerleave', () => { forget(); reveal(''); });
}

// Console window: toggled from the Tools menu, dragged by its title bar, kept inside the stage.
{
  const win = $('console'), head = $('console-head'), stage = $('stage');
  TF.console = (open) => { win.hidden = open === undefined ? !win.hidden : !open; TF.emit('change'); if (!win.hidden) { const b = $('log'); b.scrollTop = b.scrollHeight; } };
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
    const s = stage.getBoundingClientRect(), w = win.getBoundingClientRect(), dx = e.clientX - w.left, dy = e.clientY - w.top;
    head.setPointerCapture(e.pointerId);
    const move = (m) => {
      win.style.left = Math.max(0, Math.min(s.width - 80, m.clientX - s.left - dx)) + 'px';
      win.style.top = Math.max(0, Math.min(s.height - 40, m.clientY - s.top - dy)) + 'px';
      win.style.right = win.style.bottom = 'auto';
    };
    const up = () => { head.removeEventListener('pointermove', move); head.removeEventListener('pointerup', up); };
    head.addEventListener('pointermove', move); head.addEventListener('pointerup', up);
  });
}
