// The opponents' hands face-up, to try cards out and to see why the computer does what it does. Only what is seen changes, no rule of the duel.
(() => {
  const apply = (on) => { if (TF.runtimeUp && window.Module && Module._web_set_show_hands) Module._web_set_show_hands(on ? 1 : 0); };
  const f = { id: 'show-hands', group: 'Tools', section: 'Trying cards out', kind: 'toggle', order: 1, label: "Show the opponents' hands", needs: 'running',
    hint: 'The cards in the hand of the other side lie face-up. It can be switched during a duel', value: TF.get('hands', '') === '1',
    set(on) { TF.set('hands', on ? '1' : ''); apply(on); } };
  TF.add(f);
  TF.on('running', () => apply(f.value));
})();
