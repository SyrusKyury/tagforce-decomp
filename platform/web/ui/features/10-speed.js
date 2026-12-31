// Fast-forward: shortens the game's vblank period (host_set_speed). The music follows up to 2x (pre.js).
(() => {
  const apply = (v) => {
    if (!TF.runtimeUp || !window.Module || !Module._web_set_speed) return;
    Module._web_set_speed(+v);
    Module.webAudioSpeed = +v;
  };
  const f = { id: 'speed', menu: 'Options', section: 'Speed', kind: 'select', order: 10, label: 'Speed', needs: 'running',
    hint: 'Run the game faster. The music follows up to 2x; faster speeds keep the audio at 2x',
    options: [[1, 'Normal'], [2, 'Fast'], [4, 'Faster'], [8, 'Extreme']], value: TF.get('speed', '1'),
    set(v) { TF.set('speed', v); apply(v); } };
  if (!f.options.some(([v]) => String(v) === String(f.value))) f.value = 1;
  TF.add(f);
  TF.fact(10, () => (TF.state.phase === 'running' ? f.options.find(([v]) => String(v) === String(f.value))[1] : ''));
  let frames = -1, at = 0, shown = '';
  TF.fact(20, () => {                                      // the pictures of the last second
    if (TF.state.phase !== 'running' || !Module._web_frames) return '';
    const now = performance.now(), n = Module._web_frames();
    if (now - at > 900) { shown = frames >= 0 ? Math.round((n - frames) * 1000 / (now - at)) + ' fps' : ''; frames = n; at = now; }
    return shown;
  });
  TF.on('running', () => apply(f.value));
})();
