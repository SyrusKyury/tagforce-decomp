// The whole screen for the game: the menus leave, and come back when the pointer rests at the top edge.
TF.add({ id: 'fullscreen', menu: 'View', kind: 'button', order: 1, label: 'Fullscreen', keys: 'F11',
  hint: 'Rest the pointer at the top edge to see the menus', run() { if (document.fullscreenElement) document.exitFullscreen(); else document.body.requestFullscreen(); } });
