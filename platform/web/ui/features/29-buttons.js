// The buttons of the PSP on the screen, for a finger or the mouse: beside the game where the window has room, else over it and half transparent.
// On a device without a mouse they are there by themselves.
(() => {
  const mask = (id) => TF.input.buttons.find((b) => b.id === id).mask, KEY = 'buttons';
  const coarse = matchMedia('(pointer: coarse)').matches && !matchMedia('(any-pointer: fine)').matches;
  const SIGNS = { triangle: 'M12 5 20 19H4z', circle: 'M12 4a8 8 0 1 0 0 16 8 8 0 0 0 0-16z', cross: 'M5 5l14 14M19 5 5 19', square: 'M5 5h14v14H5z', up: 'M12 6l7 11H5z', down: 'M12 18 5 7h14z', left: 'M6 12l11-7v14z', right: 'M18 12 7 19V5z' };
  const sides = [['left', ['l', 'up', 'left', 'right', 'down', 'select']], ['right', ['r', 'triangle', 'square', 'circle', 'cross', 'start']]].map(([side, ids]) => {
    const pad = el('div', { className: 'pad ' + side });
    ids.forEach((id) => {
      const b = el('div', { className: 'psp ' + id, title: TF.input.buttons.find((x) => x.id === id).label });
      b.dataset.id = id;
      if (SIGNS[id]) b.innerHTML = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linejoin="round" stroke-linecap="round" aria-hidden="true"><path d="' + SIGNS[id] + '"/></svg>'; else b.textContent = id === 'l' || id === 'r' ? id.toUpperCase() : id[0].toUpperCase() + id.slice(1);
      pad.append(b);
    });
    pad.setAttribute('aria-hidden', 'true');               // a keyboard has the keys of the game for these
    return pad;
  });
  /* Each finger holds the button it is on; one that slides goes to the next one. */
  const fingers = new Map();
  function press() {
    let all = 0;
    const down = new Set(fingers.values());
    sides.forEach((p) => p.querySelectorAll('.psp').forEach((b) => { const on = down.has(b.dataset.id); b.classList.toggle('on', on); if (on) all |= mask(b.dataset.id); }));
    TF.input.press(all);
  }
  const under = (e) => { const b = document.elementFromPoint(e.clientX, e.clientY); return (b && b.closest && b.closest('.psp') || { dataset: {} }).dataset.id || ''; };
  sides.forEach((pad) => {
    pad.addEventListener('pointerdown', (e) => { const id = under(e); if (!id) return; e.preventDefault(); pad.setPointerCapture(e.pointerId); fingers.set(e.pointerId, id); press(); });
    pad.addEventListener('pointermove', (e) => { if (!fingers.has(e.pointerId)) return; const id = under(e); if (id !== fingers.get(e.pointerId)) { fingers.set(e.pointerId, id); press(); } });
    ['pointerup', 'pointercancel', 'lostpointercapture'].forEach((t) => pad.addEventListener(t, (e) => { if (fingers.delete(e.pointerId)) press(); }));
    pad.addEventListener('contextmenu', (e) => e.preventDefault());
  });
  function place() {
    const stage = $('stage'), on = f.value && TF.state.phase !== 'idle';
    sides.forEach((p) => { if (on) { if (!p.isConnected) stage.append(p); } else { p.remove(); } });
    if (!on && fingers.size) { fingers.clear(); press(); }
    if (!on) { delete stage.dataset.pads; return; }
    const w = stage.clientWidth, h = stage.clientHeight, beside = 2 * 176;
    stage.dataset.pads = w - Math.min(w, h * 480 / 272) >= beside || w >= beside + 480 ? 'beside' : 'over';      // the picture gives up a little before the buttons cover it
  }
  const f = { id: 'buttons', menu: 'Options', kind: 'toggle', order: 24, label: 'On-screen buttons', value: TF.get(KEY, coarse ? '1' : '') === '1',
    hint: 'The buttons of the PSP beside the game, or over it on a small screen', set(on) { TF.set(KEY, on ? '1' : '0'); place(); } };
  TF.add(f);
  TF.on('phase', place);
  new ResizeObserver(place).observe($('stage'));
})();
