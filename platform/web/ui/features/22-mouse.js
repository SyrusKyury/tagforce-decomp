// The switch for the mouse in the game (ui/lib/mouse.js).
(() => {
  TF.add({ id: 'mouse', kind: 'toggle', quick: true, order: 22, label: 'Mouse', value: TF.mouse.wanted,
    hint: 'Play with the mouse. While it is on, rest the pointer at the top or bottom edge to see the bars', set(on) { TF.mouse.set(on); } });
  TF.on('running', () => TF.mouse.start());
})();
