// Options > Keys and gamepad: each PSP button with its keyboard key and its gamepad button. Click a value, then press the new key or
// gamepad button (Esc cancels). Bindings are saved on this device.
TF.add({ id: 'controls', menu: 'Options', sep: true, kind: 'panel', window: true, order: 40, label: 'Keys and gamepad…',
  render(box) {
    const I = TF.input, chips = [];
    const refresh = () => chips.forEach(([c, id, kind]) => {
      const listening = I.capture && I.capture.id === id && I.capture.kind === kind;
      c.textContent = listening ? (kind === 'key' ? 'press a key…' : 'press a button…') : kind === 'key' ? I.keyName(I.bind[id].key) : I.padName(I.bind[id].pad);
      c.dataset.listening = listening ? '1' : '';
    });
    const chip = (id, kind) => {
      const c = document.createElement('button'); c.className = 'chip'; chips.push([c, id, kind]);
      c.onclick = () => { I.cancel(); I.listen(id, kind, refresh); refresh(); };
      return c;
    };
    const head = document.createElement('div'); head.className = 'bind head';
    ['Button', 'Keyboard', 'Gamepad'].forEach((t) => head.append(Object.assign(document.createElement('span'), { textContent: t })));
    box.append(head);
    I.buttons.forEach((b) => {
      const row = document.createElement('div'); row.className = 'bind';
      row.append(Object.assign(document.createElement('span'), { textContent: b.label }), chip(b.id, 'key'), chip(b.id, 'pad'));
      box.append(row);
    });
    const rst = document.createElement('button'); rst.className = 'item'; rst.textContent = 'Restore defaults';
    rst.onclick = () => { I.cancel(); I.reset(); refresh(); };
    const note = document.createElement('small'); note.className = 'note'; note.textContent = 'The left stick always moves the D-pad.';
    box.append(rst, note);
    refresh();
  } });
