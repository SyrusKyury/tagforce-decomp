// Whole dialogs at once instead of letter by letter (forces the game's fastest text speed).
(() => {
  const apply = (on) => { if (TF.runtimeUp && window.Module && Module._web_set_text_instant) Module._web_set_text_instant(on ? 1 : 0); };
  const f = { id: 'instant-text', menu: 'Options', kind: 'toggle', order: 20, label: 'Instant text', needs: 'running',
    hint: 'Show whole dialogs at once instead of letter by letter', value: TF.get('instant', '') === '1',
    set(on) { TF.set('instant', on ? '1' : ''); apply(on); } };
  TF.add(f);
  TF.on('running', () => apply(f.value));
})();
