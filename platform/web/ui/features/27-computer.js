// Who plays against you: the game's own computer, with its lists of cards and conditions, or the one that tries its moves first (include/host_think.h). The log of a duel
// says which one it was.
(() => {
  const apply = (on) => { if (TF.runtimeUp && window.Module && Module._web_set_computer_tries) Module._web_set_computer_tries(on ? 1 : 0); };
  const f = { id: 'computer-tries', group: 'Tools', kind: 'toggle', order: 1.5, label: 'Experimental computer player', needs: 'running',
    hint: 'Off: the opponents play as in the original game. On: they try their moves before they make one. From the next turn', value: TF.get('computer-tries', '') === '1',
    set(on) { TF.set('computer-tries', on ? '1' : ''); apply(on); } };
  TF.add(f);
  TF.on('running', () => apply(f.value));
})();
