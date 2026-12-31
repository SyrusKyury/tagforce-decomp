// What the keys do now, in words: the bindings are those of Options > Keys and gamepad.
TF.add({ id: 'keys', menu: 'Help', kind: 'panel', window: true, order: 1, label: 'Keys of the game…', keys: 'F1',
  render(box) {
    const I = TF.input, row = (...words) => el('div', { className: 'bind' }, ...words.map((t) => el('span', { textContent: t })));
    box.append(el('div', { className: 'bind head' }, ...['Button', 'Keyboard', 'Gamepad'].map((t) => el('span', { textContent: t }))), ...I.buttons.map((b) => row(b.label, I.keyName(I.bind[b.id].key), I.padName(I.bind[b.id].pad))));
    if (TF.mouse.wanted) box.append(el('p', { className: 'muted', textContent: 'With the mouse: the left button chooses, the right one goes back, the wheel scrolls.' }));
    box.append(el('p', { className: 'muted', textContent: 'F11: full screen. Ctrl+O: open a disc image. Change the keys in Options > Keys and gamepad.' }));
  } });
