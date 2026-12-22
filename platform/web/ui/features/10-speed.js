// Fast-forward: shortens the game's vblank period (host_set_speed). The music follows up to 2x (pre.js).
(() => {
  const apply = (v) => {
    if (!TF.runtimeUp || !window.Module || !Module._web_set_speed) return;
    Module._web_set_speed(+v);
    Module.webAudioSpeed = +v;
  };
  const f = { id: 'speed', kind: 'select', quick: true, order: 10, label: 'Speed', needs: 'running',
    hint: 'Run the game faster. The music follows up to 2x; faster speeds keep the audio at 2x',
    options: [[1, '1×'], [2, '2×'], [4, '4×'], [8, '8×']], value: TF.get('speed', '1'),
    set(v) { TF.set('speed', v); apply(v); } };
  TF.add(f);
  TF.on('running', () => apply(f.value));
})();
