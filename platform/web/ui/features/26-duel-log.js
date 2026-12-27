// The log of each duel in words, to read again and for reports about the computer player: who did what, both hands at the start of a turn, what the computer thought
// of its moves (platform/pc/duel_log.c). The last ten stay in this browser. After a duel a button to save it stands in the bar until the next one begins.
(() => {
  const KEY = 'duel-logs', KEPT = 10;
  let seen = 0, read = 0, now = null;                                   // the duel that is read: { when, text, over }

  const kept = () => { try { const l = JSON.parse(TF.get(KEY, '[]')); return Array.isArray(l) ? l.filter((d) => d && typeof d.text === 'string') : []; } catch (e) { return []; } };
  function keep(duel) {
    const list = [...kept().filter((d) => d.when !== duel.when), duel].slice(-KEPT);
    for (; list.length; list.shift()) {                                 // no room in the browser: the oldest one goes
      try { TF.set(KEY, JSON.stringify(list)); return true; } catch (e) { /* one less */ }
    }
    return false;
  }
  const all = () => { const l = kept(); return now && !now.kept ? [...l.filter((d) => d.when !== now.when), now] : l; };
  const file = (d) => { const t = new Date(d.when), two = (n) => String(n).padStart(2, '0'); return `tagforce-duel-${t.getFullYear()}-${two(t.getMonth() + 1)}-${two(t.getDate())}-${two(t.getHours())}${two(t.getMinutes())}.txt`; };
  const words = (d) => `${new Date(d.when).toLocaleString()}${d.over ? '' : ' (not finished)'}\n${d.text}`;
  const save = (name, text) => TF.download(name, new Blob([text], { type: 'text/plain;charset=utf-8' }));
  const last = () => { const l = all(); if (l.length) save(file(l[l.length - 1]), words(l[l.length - 1])); else TF.log('duel log: no duel yet', 'err'); };

  // the game goes on writing while this reads; the text of a duel only grows
  function look() {
    if (!TF.runtimeUp || !window.Module || !Module._web_duel_log) return;
    const state = Module._web_duel_log_state(), size = Module._web_duel_log_size(), number = state >> 1, over = (state & 1) === 1;
    if (!number) return;
    if (number !== seen) {
      if (now && !now.kept) keep({ when: now.when, text: now.text, over: now.over });      // given up, or left
      seen = number; read = 0; now = { when: Date.now(), text: '', over: false, kept: false };
      if (button.quick) { button.quick = false; TF.emit('change'); }
    }
    if (size !== read) {
      const at = Module._web_duel_log();
      now.text = new TextDecoder().decode(Module.HEAPU8.slice(at, at + size));
      read = size;
    }
    if (over && !now.over && Module._web_duel_log_state() === state) {
      now.over = true;
      now.kept = keep({ when: now.when, text: now.text, over: true });
      button.quick = true;
      TF.log('duel log: the duel is over; "Save duel log" keeps it as a file', 'ok');
      TF.emit('change');
    }
  }
  const button = { id: 'duel-log', group: 'Tools', section: 'Duels', kind: 'button', order: 2, icon: 'export', label: 'Save duel log',
    hint: 'The last duel in words, as a text file: every move, both hands, and what the computer thought of its moves', run: () => { look(); last(); } };
  TF.add(button);
  TF.add({ id: 'duel-logs', group: 'Tools', kind: 'button', order: 3, icon: 'export', label: 'Save the last 10 duel logs', hint: 'All in one text file. They stay in this browser',
    run() { look(); const l = all(); if (l.length) save('tagforce-duels.txt', l.map(words).join('\n\n' + '#'.repeat(60) + '\n\n')); else TF.log('duel log: no duel yet', 'err'); } });
  setInterval(look, 1000);
  addEventListener('pagehide', () => { look(); if (now && !now.kept && now.text) keep({ when: now.when, text: now.text, over: now.over }); });
  TF.duelLog = { look, all };
})();
