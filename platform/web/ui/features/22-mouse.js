// The switch for the mouse in the game (ui/lib/mouse.js).
(() => {
  TF.add({ id: 'mouse', menu: 'Options', kind: 'toggle', order: 22, label: 'Mouse', value: TF.mouse.wanted,
    hint: 'Play with the mouse. In full screen, rest the pointer at the top edge to see the menus', set(on) { TF.mouse.set(on); } });
  TF.on('running', () => TF.mouse.start());
})();
