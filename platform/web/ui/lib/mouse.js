// The mouse on the game's picture: what happens on #view goes to the game (web_pointer_*, platform/web/web_host.c), which decides what
// it means. Nothing is interpreted here. TF.mouse.on says whether the game has the mouse now.
'use strict';
TF.mouse = (() => {
  const view = $('view');
  // The picture fills #view, whatever the zoom, the density or the size of the window. A position is sent as if #view had this size.
  const W = 4800, H = 2720;
  const BUTTONS = [1, 2, 4];         // left, right, middle: the bits of PointerEvent.buttons and of HOST_POINTER_* are the same
  const STEP = [100, 3, 1];          // wheel: how much is one step, by deltaMode (pixels, lines, pages)
  let wanted = TF.get('mouse', '1') !== '0', down = 0, inside = false, rest = 0;

  const ready = () => TF.runtimeUp && !!window.Module && !!Module._web_pointer_move;
  const on = () => wanted && ready() && TF.state.phase === 'running';

  function at(e) {
    const r = view.getBoundingClientRect();
    if (!r.width || !r.height) return;
    inside = true;
    Module._web_pointer_move(Math.floor((e.clientX - r.left) / r.width * W), Math.floor((e.clientY - r.top) / r.height * H), W, H);
  }
  // a second button pressed while one is down comes as a move, so every event is compared with the buttons known to be down
  function buttons(now) {
    BUTTONS.forEach((b) => { if ((now ^ down) & b) Module._web_pointer_button(b, now & b ? 1 : 0); });
    down = now & 7;
  }
  function leave() {
    if (ready() && (inside || down)) Module._web_pointer_leave();
    down = 0; inside = false; rest = 0;
  }
  const mouse = (fn) => (e) => { if (on() && e.pointerType === 'mouse') fn(e); };

  view.addEventListener('pointermove', mouse((e) => { at(e); buttons(e.buttons); }));
  view.addEventListener('pointerdown', mouse((e) => {
    view.setPointerCapture(e.pointerId);     // a drag that leaves the picture still ends
    view.focus({ preventScroll: true });
    at(e); buttons(e.buttons);
  }));
  view.addEventListener('pointerup', mouse((e) => { at(e); buttons(e.buttons); }));
  view.addEventListener('pointercancel', mouse(leave));
  view.addEventListener('pointerleave', mouse(leave));
  view.addEventListener('mousedown', (e) => { if (on()) e.preventDefault(); });      // no text selection, no scrolling with the middle button
  view.addEventListener('contextmenu', (e) => { if (on()) e.preventDefault(); });
  view.addEventListener('wheel', (e) => {
    if (!on() || e.ctrlKey) return;          // Ctrl and the wheel zoom the page
    e.preventDefault();
    const d = -e.deltaY / (STEP[e.deltaMode] || 100);
    if (d * rest < 0) rest = 0;              // the other way starts at once
    rest += d;
    const steps = Math.trunc(rest);
    rest -= steps;
    if (steps) Module._web_pointer_wheel(steps);
  }, { passive: false });
  addEventListener('blur', leave);
  document.addEventListener('visibilitychange', () => { if (document.hidden) leave(); });

  return {
    get on() { return on(); },
    get wanted() { return wanted; },
    get down() { return down !== 0; },
    set(v) {
      wanted = !!v; TF.set('mouse', v ? '1' : '0');
      if (!v) leave();
      if (ready()) Module._web_pointer_enable(v ? 1 : 0);
      TF.emit('mouse', wanted);
    },
    // when the game starts; on is what the game starts with (TAGFORCE_MOUSE=0 can still say no)
    start() { if (!wanted && ready()) Module._web_pointer_enable(0); },
  };
})();
