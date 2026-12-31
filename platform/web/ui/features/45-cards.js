// The Cards menu: installs card patches (.zip of the card editor) into the game, switches them on and off, removes them.
// Needs ui/lib/game_cards.js (GC) and the patch reader the build copies next to it (TFPatch).
(() => {
  const el = (tag, props) => Object.assign(document.createElement(tag), props);
  const idle = () => TF.status(TF.state.phase === 'running' ? 'running' : 'waiting', TF.state.phase === 'running' ? 'running' : 'idle');
  const again = () => (TF.state.phase === 'idle' ? '' : '. Reload the page and open the disc again to use them');
  const say = (e) => TF.log('cards: ' + (e.message || e), 'err');

  TF.on('ready', () => { GC.refresh().catch(say).then(count); });
  let cards = 0;
  const count = async () => { try { const s = await GC.state(); cards = s.count === undefined ? 0 : s.count; } catch (e) { cards = 0; } TF.facts(); };
  TF.on('change', count);
  TF.fact(30, () => (cards ? `${cards} custom card${cards === 1 ? '' : 's'}` : ''));

  TF.add({ id: 'cards-editor', menu: 'Cards', sep: true, kind: 'link', order: 40, label: 'Open TF-Patch Creator',
    href: 'https://syruskyury.github.io/tagforce-decomp/demo/cards.html', hint: 'Make cards in a new tab and download them as a .zip, then install it here' });

  TF.add({ id: 'cards-install', menu: 'Cards', kind: 'file', order: 10, label: 'Install a card patch…',
    accept: '.zip', hint: 'A .zip made with the card editor. Monsters, Spells and Traps enter with the Summons and effects made from the editor\'s choices: the console says which cannot. You own 3 copies of each, but for those that have to be found. Booster packs are on the second page of the shop (L or R), decks of characters are played on their days of the story. First take a copy of your saves (Game)',
    async onFiles([f]) {
      if (!f) return;
      TF.status('installing cards', 'busy');
      const work = TF.progress('Installing ' + f.name);
      try {
        const r = await GC.install(f, (n, t, text) => work.set(n, t, text));
        const packs = r.packs.length ? ` and ${r.packs.length} booster pack${r.packs.length === 1 ? '' : 's'} (${r.packs.join(', ')})` : '';
        const decks = r.decks.length ? ` and ${r.decks.length} deck${r.decks.length === 1 ? '' : 's'} of characters (${r.decks.join(', ')})` : '';
        TF.log(`cards: ${r.name} installed, ${r.added} card${r.added === 1 ? '' : 's'}${packs}${decks} for the game${again()}`, 'ok');
        if ((r.events || []).length) TF.log(`cards: ${r.events.length === 1 ? 'the event' : 'the events'} ${r.events.join(', ')}: in the story, on ${r.events.length === 1 ? 'its' : 'their'} days`, 'ok');
        if ((r.changed || []).length) TF.log(`cards: ${r.changed.join(', ')}: changed as the patch says`, 'ok');
        if (r.characters.length) TF.log(`cards: ${r.characters.join(', ')}: in the story, and with a deck of his own in Free Duel`, 'ok');
        r.skipped.forEach(([what, why]) => TF.log(`cards: ${what}: ${why}`));
        if (r.full.length) TF.log(`cards: no room for ${r.full.join(', ')}: the save has places for ${GC.SLOTS} added cards`, 'err');
      } catch (e) { say(e); }
      work.close();
      idle();
      TF.emit('change');
    } });

  TF.add({ id: 'cards-numbers', menu: 'Cards', order: 50, needs: 'running', label: 'Save the list of card numbers',
    hint: 'A text file with the number and name of every card of your disc, for the card editor: a material or an effect of a card of the game is chosen by number',
    run() {
      const lines = TF.runtimeUp && window.Module && Module._web_card_name ? GC.numbers((id) => Module._web_card_name(id), Module.HEAPU8) : [];
      if (!lines.length) { TF.log('cards: the game has not loaded its cards yet: wait for the title screen'); return; }
      TF.download('tagforce-card-numbers.txt', new Blob(['\ufeff' + lines.join('\r\n') + '\r\n'], { type: 'text/plain;charset=utf-8' }));
      TF.log(`cards: ${lines.length} numbers saved`, 'ok');
    } });

  TF.add({ id: 'cards-list', menu: 'Cards', kind: 'panel', window: true, order: 5, label: 'Installed cards…',
    async render(box) {
      let s;
      try { s = await GC.state(); } catch (e) { box.append(el('div', { className: 'muted', textContent: 'The list of installed cards is damaged' })); return; }
      if (!s.order.length) { box.append(el('div', { className: 'muted', textContent: 'No cards installed' })); return; }
      for (const name of s.order) {
        const row = el('div', { className: 'row' }), cb = el('input', { type: 'checkbox', className: 'switch', checked: !s.disabled.includes(name), title: 'Enabled' });
        cb.onchange = async () => {
          try { await GC.setEnabled(name, cb.checked); TF.log(`cards: ${name} ${cb.checked ? 'enabled' : 'disabled'}${again()}`); } catch (e) { say(e); }
        };
        const rm = el('button', { textContent: 'Remove', title: 'Take its cards out of your decks first' });
        rm.onclick = async () => { try { await GC.remove(name); TF.log(`cards: ${name} removed${again()}`); } catch (e) { say(e); } TF.emit('change'); };
        row.append(cb, el('span', { textContent: name, title: name }), rm);
        box.append(row);
      }
      const films = s.clips || { cards: 0, out: [] };
      if (films.cards) {
        const row = el('label', { className: 'row' }), cb = el('input', { type: 'checkbox', className: 'switch', checked: !s.noClips, title: 'Videos of cards and characters' });
        cb.onchange = async () => { try { await GC.setClips(cb.checked); TF.log(`cards: videos ${cb.checked ? 'on' : 'off'}${again()}`); } catch (e) { say(e); } };
        row.append(cb, el('span', { textContent: `Videos of cards and characters (${films.cards})` }));
        box.append(row);
      }
      for (const [name, why] of films.out) box.append(el('div', { className: 'muted', textContent: `${name}: ${why}` }));
      const packs = s.packs || { in: [], out: [] };
      if (packs.in.length) box.append(el('div', { className: 'muted', textContent: 'In the shop: ' + packs.in.join(', ') }));
      if (((s.scenes || {}).in || []).length) box.append(el('div', { className: 'muted', textContent: 'Events: ' + s.scenes.in.join(', ') }));
      if ((s.characters || []).length) box.append(el('div', { className: 'muted', textContent: 'Characters: ' + s.characters.join(', ') }));
      const decks = await TFRecipes.state().catch(() => ({ list: [] }));
      for (const r of decks.list) box.append(el('div', { className: 'muted', textContent: `Deck of ${r.characterName}: ${r.name}. ${TFRecipes.describe(r)}` }));
      for (const [name, why] of packs.out) box.append(el('div', { className: 'muted', textContent: `Not in the shop: ${name}, ${why}` }));
    } });
})();
