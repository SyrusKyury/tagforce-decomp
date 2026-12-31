// Options > Pointer: the image of the mouse pointer, its size, and an image of the player with the point that clicks (ui/lib/cursor.js).
(() => {
let redraw = () => {};                 // of the panel on the page
TF.on('cursor', () => redraw());
TF.add({ id: 'pointer', menu: 'Options', kind: 'panel', window: true, order: 41, label: 'Pointer…',
  render(box) {
    const C = TF.cursor, note = el('small', { className: 'note' });
    const say = (text) => { note.textContent = text; };
    const run = (promise, done) => promise.then(() => say(done || ''), (e) => say(e.message));
    const sets = el('div', { className: 'pointers', role: 'radiogroup', ariaLabel: 'Pointer image' });
    const sizes = el('div', { className: 'row' });
    const own = el('div', { className: 'own-pointer' });
    const file = el('input', { type: 'file', accept: '.png,.webp,image/png,image/webp', hidden: true });
    file.onchange = () => { const f = file.files[0]; file.value = ''; if (f) run(C.install(f), 'Click the picture where the pointer should click.'); };
    const choice = (id, name, src) => {
      const b = el('button', { className: 'pointer', title: name, ariaLabel: name, onclick: () => run(C.use(id)) }, el('img', { src, alt: '', width: 32, height: 32 }));
      b.setAttribute('role', 'radio');
      b.setAttribute('aria-checked', String(C.now.set === id));
      return b;
    };
    const draw = () => {
      const now = C.now, png = C.own;
      sets.replaceChildren(...C.sets().map((s) => choice(s.id, s.name, s.preview)), ...(png ? [choice('own', 'Your image', png)] : []));
      const size = el('select', { onchange: () => run(C.use(C.now.set, size.value)) });
      C.SIZES.forEach((v) => size.append(el('option', { value: v, textContent: v[0].toUpperCase() + v.slice(1), selected: v === now.size })));
      sizes.replaceChildren(el('span', { textContent: 'Size' }), size);
      own.replaceChildren();
      if (now.set === 'own' && png) {
        const spot = el('i'), picture = el('button', { className: 'spot', title: 'Click where the pointer should click', ariaLabel: 'Set the point that clicks' }, el('img', { src: png, alt: '' }), spot);
        spot.style.left = now.hot[0] * 100 + '%'; spot.style.top = now.hot[1] * 100 + '%';
        picture.onclick = (e) => {
          const r = picture.getBoundingClientRect();
          if (e.detail) run(C.point((e.clientX - r.left) / r.width, (e.clientY - r.top) / r.height));      // detail 0: the keyboard, without a place
        };
        own.append(picture, el('button', { className: 'chip', textContent: 'Remove your image', onclick: () => run(C.remove()) }));
      }
    };
    redraw = draw;
    box.append(sets, sizes, own, el('button', { className: 'item', onclick: () => file.click() }, TF.icon('images'),
      el('span', {}, 'Use your own image', el('small', { textContent: 'PNG or WebP, up to 1 MB and 512 x 512 pixels. It stays on this device' }))), file, note);
    draw();
  } });
})();
