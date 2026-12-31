// Loading screens (the Ojama Yellow on the disc) run fast: the game counts frames there and there is no disc to wait for.
(() => {
  const apply = (on) => { if (TF.runtimeUp && window.Module && Module._web_set_skip_loading) Module._web_set_skip_loading(on ? 1 : 0); };
  const f = { id: 'fast-loading', menu: 'Options', sep: true, kind: 'toggle', order: 12, label: 'Fast loading and fades', needs: 'running',
    hint: 'Run the loading screens at 8x and make fades four times shorter', value: TF.get('fastload', '1') === '1',
    set(on) { TF.set('fastload', on ? '1' : '0'); apply(on); } };
  TF.add(f);
  TF.on('running', () => apply(f.value));
})();
