// The Graphics menu, first part: the size the game is drawn at (docs/features/F433). The game reads it when it starts, so a change during
// the game needs a reload, and that is asked first. The second part of the menu is 40-textures.js.
(() => {
  const SIZES = [1, 2, 3, 4], DEFAULT = 2, NAME = 'TAGFORCE_RENDER_SCALE';
  const size = (s) => `${480 * s}×${272 * s}`;
  const chosen = () => { const v = +TF.get('resolution', DEFAULT); return SIZES.includes(v) ? v : DEFAULT; };
  const el = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  let started = 0, own = true, note = '', box = null;      // started: the size this game was started with; own: it was not given in the address

  function draw() {
    if (!box) return;
    const rows = SIZES.map((s) => {
      const radio = el('input', { type: 'radio', name: 'resolution', value: s, checked: s === chosen() });
      radio.onchange = () => { TF.set('resolution', s); note = ''; draw(); };
      return el('label', { className: 'row' }, radio, el('span', {}, size(s) + (s === DEFAULT ? ' (default)' : '')));
    });
    const kids = [...rows];
    if (note) kids.push(el('p', { className: 'muted', textContent: note }));
    if (started && own && chosen() !== started) {
      const reload = el('button', { id: 'resolution-reload', textContent: 'Reload now', onclick: () => location.reload() });
      const stay = el('button', { textContent: 'Keep playing', onclick: () => { note = `${size(chosen())} is used the next time you open the disc.`; draw(); box.querySelector('#resolution-ask').remove(); } });
      kids.push(el('div', { id: 'resolution-ask' }, el('p', { textContent: 'The new size needs a reload of the page. What you have not saved in the game is lost.' }), el('div', { className: 'row' }, reload, stay)));
    }
    box.replaceChildren(...kids);
  }

  TF.add({ id: 'resolution', group: 'Graphics', section: 'Resolution', kind: 'panel', order: 9, render(b) { box = b; draw(); } });

  TF.on('start', (env) => {
    own = !(NAME in env);                                   // a size in the address (?env=) wins
    if (own && TF.get('resolution', '')) env[NAME] = String(chosen());      // without a choice the game takes its own default
    started = +(env[NAME] || DEFAULT);
    draw();
  });

  // The device may not hold the size, or the browser may take the graphics card away: the page says so and keeps a size that works.
  TF.on('running', () => {
    if (!Module._web_render_scale) return;
    const timer = setInterval(() => {
      const now = Module._web_render_scale();
      if (now < 0 || now === started) return;
      const next = now || Math.max(1, started - 1);
      if (own) TF.set('resolution', next);
      if (now) {
        note = `This device cannot hold ${size(started)}: the game uses ${size(now)}.`;
        TF.status(note, 'running');
        TF.log(note);
        started = now;
      } else {
        clearInterval(timer);
        note = `The browser took the graphics card away from the game. Reload the page and open the disc again${started > 1 ? `: ${size(next)} is used then` : ''}.`;
        TF.status(note, 'error');
        TF.log(note, 'err');
        started = 0;
      }
      draw();
    }, 1000);
  });
})();
