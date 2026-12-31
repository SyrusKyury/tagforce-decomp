// Duels with another player over the internet: the game's own wireless mode (platform/pc/adhoc.c) on a link between the two pages (ui/lib/link.js). A window
// makes a room or joins one; the game opens it by itself when its wireless mode looks for somebody.
(() => {
  const el = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  let link = null, box = null, at = 0, open = false, asked = false, code = '', words = '', text = '', step = '', starting = null;
  const running = () => TF.runtimeUp && window.Module && Module._web_link_ready;

  /* What both must have alike: the build of the game, and the cards it was started with. */
  const FORMAT = 2;                                        // goes up when what is compared changes: an older page cannot be told from other cards
  async function hello() {
    let same = { cards: '', numbers: '' }, build = '';
    try { build = (await (await fetch('ui/manifest.json', { cache: 'no-cache' })).json()).build || ''; } catch (e) { /* a page of its own */ }
    try {
      const bytes = Module.FS && Module.FS.analyzePath('/cards.bin').exists ? Module.FS.readFile('/cards.bin') : null;
      if (bytes) { same = await GC.sameAs(bytes); }
    } catch (e) { same = { cards: '?', numbers: '' }; TF.log('online: your custom cards cannot be read: ' + (e.message || e), 'err'); }
    return { v: FORMAT, build, ...same };
  }
  function drain() {
    if (!link || (link.state !== 'open' && link.state !== 'lost')) { return; }
    for (let n; (n = Module._web_link_next()) > 0;) { link.send(Module.HEAPU8.slice(at, at + n)); }
  }
  async function begin(how) {
    if (link) { return; }
    words = step = text = code = '';
    starting = how;
    draw();
    link = TFLink.create({ hello: await hello(), onmessage: (bytes) => { if (bytes.length <= 1024) { Module.HEAPU8.set(bytes, at); Module._web_link_put(bytes.length); } },
      onstate: (state, why) => {
        words = why;
        if (state === 'open') { if (!open) { Module._web_link_set(link.me); } TF.log(open ? 'online: connected again' : 'online: connected', 'ok'); open = true; }
        if (state === 'lost') { TF.log('online: ' + why + ' Trying again', 'err'); }
        if (state === 'closed') { if (open) { Module._web_link_set(0); } open = false; link = null; code = text = step = ''; TF.log('online: ' + why, 'err'); }
        TF.emit('change');
        draw();
        notice();
      } });
    link.onlog = (what) => TF.log('online: ' + what);
    starting = null;
  }
  /* ---- the duel waits: for a line that is gone, for a game that does not run, for nobody. After a minute the player can go. */
  const GO = 60000;
  let bar = null, why = '', since = 0, still = 0, frames = -1, moved = Date.now(), title = '';
  function look() {
    if (!open || !link || !running()) { return; }
    const now = Date.now(), f = Module._web_frames(), duel = Module._web_link_duel(), theirs = link.news;
    if (f !== frames) { frames = f; moved = now; }
    const paused = now - moved > 3000;
    link.tell({ paused, duel });
    // both games run, there is a duel, and nobody is asked anything: no scene of the game is as long as this
    still = !paused && duel === 1 && theirs.duel === 1 && link.state === 'open' ? still || now : 0;
    notice();
    if (document.hidden && theirs.duel) { title = title || document.title; document.title = 'Your friend is waiting'; } else if (title) { document.title = title; title = ''; }
  }
  function notice() {
    const now = Date.now(), next = !link || !open ? '' : link.state === 'lost' ? 'The connection was lost. Looking for the other player…' : link.news.paused ? 'The other player has the game paused.' : still && now - still > GO ? 'The duel stands still.' : '';
    if (next !== why) { why = next; since = now; }
    if (!why) { if (bar) { bar.remove(); bar = null; } return; }
    if (!bar) { bar = el('div', { className: 'online-bar' }); bar.setAttribute('role', 'status'); }
    const go = why === 'The duel stands still.' || now - since > GO, home = document.fullscreenElement || document.body;
    if (bar.dataset.now !== why + go) {
      bar.dataset.now = why + go;
      bar.replaceChildren(el('span', { textContent: why }), ...(go ? [el('button', { type: 'button', textContent: 'Wait', onclick: () => { since = Date.now(); if (still) { still = since; } notice(); } }), el('button', { type: 'button', textContent: 'Leave the duel', onclick: () => link && link.close() })] : []));
    }
    if (bar.parentNode !== home) { home.append(bar); }
  }
  const quiet = (work) => work.catch((e) => { words = e.message || String(e); draw(); });

  function draw() {
    if (!box) { return; }
    const button = (textContent, onclick, more) => el('button', { type: 'button', textContent, onclick, ...more }), note = (textContent) => el('p', { className: 'muted', textContent });
    const close = button(asked && !open ? 'Back to the game' : 'Close', hide), parts = [];
    if (open) {
      parts.push(el('p', { textContent: link.state === 'lost' ? 'The connection was lost. Looking for the other player…' : 'You are connected.' }), note(`In the game open Free Duel and its wireless mode. ${link.me === 1 ? 'You can be the host' : 'The other player can be the host'}, the other one joins. Keep this page in sight during the duel.`),
        el('div', { className: 'row' }, button('Disconnect', () => link.close()), close));
    } else if (link || starting) {
      if (code) { parts.push(note('Tell this code to your friend:'), el('output', { className: 'room-code', textContent: code }), note('Waiting for the other player…')); }
      else if (step === 'offer' || step === 'answer') {
        const all = el('textarea', { readOnly: true, rows: 4, value: text, ariaLabel: 'Text for the other player' });
        parts.push(note(step === 'offer' ? '1. Send this text to your friend, all of it.' : '2. Send this text back to your friend. The game connects when he has put it in.'), all, button('Copy the text', async () => { all.select(); try { await navigator.clipboard.writeText(text); words = 'Copied.'; } catch (e) { words = 'Copy it by hand.'; } draw(); }));
        if (step === 'offer') { const back = el('textarea', { rows: 3, placeholder: 'The text your friend sends back', ariaLabel: 'Text from the other player' }); parts.push(note('2. Put here the text he sends back.'), back, button('Connect', () => quiet(link.accept(back.value)))); }
      } else { parts.push(note('Connecting…')); }
      parts.push(el('div', { className: 'row' }, button('Cancel', () => { if (link) { link.close(); } })));
    } else {
      const room = el('input', { type: 'text', maxLength: 9, placeholder: 'Code', autocomplete: 'off', spellcheck: false, className: 'room-in', ariaLabel: 'Code of the room' }), theirs = el('textarea', { rows: 3, placeholder: 'The text of your friend', ariaLabel: 'Text from the other player' });
      const join = el('form', { className: 'row room-join' }, room, el('button', { type: 'submit', textContent: 'Join' }));
      join.onsubmit = (e) => { e.preventDefault(); const typed = room.value; quiet(begin('join').then(() => link && link.join(typed))); };
      parts.push(note('Duel with a friend. You both need the same custom cards, or none.'),
        button('Create a room', () => quiet(begin('host').then(async () => { if (link) { code = await link.host(); draw(); } })), { className: 'primary' }), join,
        el('details', {}, el('summary', { textContent: 'Without a code' }), note('If the service that lets you meet is not there: you send each other two long texts.'),
          button('I begin', () => quiet(begin('offer').then(async () => { if (link) { text = await link.offer(); step = 'offer'; draw(); } }))), theirs,
          button('Answer his text', () => { const typed = theirs.value; quiet(begin('answer').then(async () => { try { text = await link.answer(typed); step = 'answer'; } catch (e) { if (link) { link.close(); } throw e; } draw(); })); })),
        el('div', { className: 'row' }, close));
    }
    const status = el('p', { className: 'room-said', textContent: words });
    status.setAttribute('role', 'status');
    box.replaceChildren(el('b', { textContent: 'Play online' }), ...parts.slice(0, -1), status, parts[parts.length - 1]);
  }
  function show() {
    if (box) { return; }
    box = el('dialog', { className: 'place-ask room' });
    box.setAttribute('aria-label', 'Play online');
    ['keydown', 'keyup'].forEach((t) => box.addEventListener(t, (e) => e.stopPropagation()));           // letters are for the code, not for the game
    box.addEventListener('close', hide);
    (document.fullscreenElement || document.body).append(box);
    draw();
    box.showModal();
  }
  function hide() {
    if (!box) { return; }
    const b = box;
    box = null;
    b.close(); b.remove();
    if (asked && !open && running()) { if (link) { link.close(); } Module._web_link_cancel(); }           // the game stops waiting
    asked = false;
  }
  TF.add({ id: 'online', menu: 'Online', kind: 'button', order: 5, needs: 'running', label: 'Play online…', hint: 'Duel with a friend in the wireless mode of Free Duel', run: show });
  TF.add({ id: 'online-end', menu: 'Online', kind: 'button', order: 10, needs: 'running', label: 'Disconnect', hint: 'Ends the connection with the other player', run() { if (link) { link.close(); } else { TF.log('online: you are not connected'); } } });
  TF.fact(40, () => (TF.state.phase !== 'running' ? '' : !link ? 'Online: off' : link.state === 'open' ? 'Online: connected' : link.state === 'lost' ? 'Online: connection lost' : 'Online: waiting'));
  TF.on('running', () => {
    if (!running()) { return; }
    at = Module._web_link_ready();
    Module.linkOut = drain;
    setInterval(() => {
      const wants = Module._web_link_wanted() === 1;
      if (wants && !asked) { asked = true; show(); }
      if (!wants && asked && open) { asked = false; }
      drain();
    }, 250);
    setInterval(look, 1000);
  });
  addEventListener('pagehide', () => { if (link) { link.close(); } });
})();
