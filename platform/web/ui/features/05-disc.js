// The disc image: what the button in the middle of the page does before the game runs, also in the menu.
TF.add({ id: 'disc', menu: 'Game', order: 1, kind: 'button', label: 'Open disc image…', keys: 'Ctrl+O', hint: 'The .iso of the North American release. It is read on this device and never uploaded',
  run() {
    if (TF.state.phase === 'idle') { $('iso').click(); return; }
    TF.ask('Open another disc image?', ['The page starts again. What you have not saved in the game is lost.'], [['Cancel'], ['Start again', () => location.reload(), 'primary']]);
  } });
