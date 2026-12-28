// Places of the map for characters made by the player: walk to one, save it under a name, and choose it in the card editor. Both pages are on the same site, so the
// editor finds the list (tf.places) by itself; the file is for another browser, for others, and as a copy.
(() => {
  const KEY = 'places';
  const el = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const all = () => { try { const l = JSON.parse(TF.get(KEY, '[]')); return Array.isArray(l) ? l.filter((p) => p && typeof p.name === 'string' && p.room > 0) : []; } catch (e) { return []; } };
  function keep(list) {
    try { TF.set(KEY, JSON.stringify(list)); } catch (e) { TF.log('places: this browser did not store it: ' + (e.message || e), 'err'); return false; }
    TF.emit('change');
    return true;
  }
  /* Where the player stands: { room, x, z, dir, hour, minute }, null when he is not on the map. */
  function here() {
    if (!TF.runtimeUp || !window.Module || !Module._web_here) return null;
    const v = new DataView(Module.HEAPU8.buffer, Module._web_here(), 24), [room, x, z, dir, hour, minute] = [0, 4, 8, 12, 16, 20].map((at) => v.getInt32(at, true));
    return room > 0 && room < 256 && x >= 0 && x < 256 && z >= 0 && z < 256 ? { room, x, z, dir: dir & 7, hour, minute } : null;
  }
  function said(text) {                                    // seen over the game also in full screen
    const box = el('div', { className: 'place-said', textContent: text });
    box.setAttribute('role', 'status');
    (document.fullscreenElement || document.body).append(box);
    setTimeout(() => box.remove(), 3000);
  }
  function ask(p) {
    const time = `${String(p.hour).padStart(2, '0')}:${String(p.minute).padStart(2, '0')}`, name = el('input', { type: 'text', maxLength: 40, placeholder: 'Canteen, near the window' });
    const box = el('dialog', { className: 'place-ask' }), error = el('p', { className: 'muted' }), done = () => { box.close(); box.remove(); };
    const form = el('form', { method: 'dialog' }, el('b', { textContent: 'Save this place' }),
      el('p', { className: 'muted', textContent: `Room ${p.room}, cell ${p.x}, ${p.z}. Direction ${p.dir}. It is ${time} in the game.` }), el('label', {}, 'Name of the place', name), error,
      el('div', { className: 'row' }, el('button', { type: 'button', textContent: 'Cancel', onclick: () => done() }), el('button', { type: 'submit', textContent: 'Save' })));
    form.onsubmit = (e) => {
      e.preventDefault();
      const word = name.value.trim(), list = all();
      if (!word) { error.textContent = 'Give the place a name.'; return; }
      if (list.some((x) => x.name === word)) { error.textContent = 'There is a place with this name.'; return; }
      if (keep([...list, { name: word, room: p.room, x: p.x, z: p.z, dir: p.dir }])) { said(`"${word}" saved`); TF.log(`places: ${word} saved. The card editor has it in the timetable of a character`, 'ok'); }
      done();
    };
    ['keydown', 'keyup'].forEach((t) => box.addEventListener(t, (e) => e.stopPropagation()));       // the letters are for the name, not for the game
    box.addEventListener('close', () => box.remove());
    box.append(form);
    (document.fullscreenElement || document.body).append(box);
    box.showModal();
    name.focus();
  }
  TF.add({ id: 'place-save', group: 'Tools', section: 'Places for characters', kind: 'button', order: 20, needs: 'running', icon: 'export', label: 'Save this place',
    hint: 'Walk to where a character of yours should stand, and look where he should look. The card editor then has this place in his timetable',
    run() { const p = here(); if (p) ask(p); else { said('Walk on the map first'); TF.log('places: the player is not on the map', 'err'); } } });
  TF.add({ id: 'places', group: 'Tools', kind: 'panel', order: 21, render(box) {
    const list = all();
    box.append(el('div', { className: 'muted', textContent: list.length ? 'My places' : 'No places saved' }));
    list.forEach((p, i) => {
      const name = el('input', { type: 'text', value: p.name, maxLength: 40, title: `Room ${p.room}, cell ${p.x}, ${p.z}` });
      name.setAttribute('aria-label', 'Name of the place');
      ['keydown', 'keyup'].forEach((t) => name.addEventListener(t, (e) => e.stopPropagation()));
      name.onchange = () => { const word = name.value.trim(); if (!word || list.some((x, k) => k !== i && x.name === word)) { name.value = p.name; return; } keep(all().map((x) => (x.name === p.name ? { ...x, name: word } : x))); };
      box.append(el('div', { className: 'row' }, name, el('button', { type: 'button', textContent: 'Remove', onclick: () => keep(all().filter((x) => x.name !== p.name)) })));
    });
  } });
  TF.add({ id: 'places-export', group: 'Tools', kind: 'button', order: 22, icon: 'export', label: 'Export places', hint: 'As a file, for another browser or for a friend. In the card editor: Import places',
    run() { const list = all(); if (list.length) TF.download('tagforce-places.json', new Blob([JSON.stringify(list, null, 1)], { type: 'application/json' })); else TF.log('places: none saved yet', 'err'); } });
  TF.places = { all, here };
})();
