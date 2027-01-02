// The Cards menu: installs card patches (.zip of the card editor) into the game, switches them on and off, removes them.
// Needs ui/lib/game_cards.js (GC) and the patch reader the build copies next to it (TFPatch).
(() => {
  const el = (tag, props) => Object.assign(document.createElement(tag), props);
  const idle = () => TF.status(TF.state.phase === 'running' ? 'running' : 'waiting', TF.state.phase === 'running' ? 'running' : 'idle');
  const again = () => (TF.state.phase === 'idle' ? '' : '. Reload the page and open the disc again to use them');
  const say = (e) => TF.log('cards: ' + (e.message || e), 'err');

  /* What has arrived, in a window: nobody has to open the console to know whether it worked. */
  function told(r) {
    const rows = [['Cards', r.added || ''], ['Booster packs', r.packs], ['Decks', r.decks], ['Characters', [...r.characters, ...(r.changed || []).map((n) => n + ' (changed)')]], ['Outfits', r.styles], ['Events', r.events || []], ['Banlists', r.banlists || []]].map(([k, v]) => [k, Array.isArray(v) ? v.join(', ') : String(v)]).filter(([, v]) => v);
    TF.window(r.name + ' is installed', (box) => {
      for (const [k, v] of rows) { const p = el('p', {}); p.append(el('b', { textContent: k + ': ' }), v); box.append(p); }
      if (r.styles.length) box.append(el('p', { className: 'muted', textContent: 'Outfits are not worn by themselves: open the PDA, Style.' }));
      if (r.skipped.length) {
        if (r.skipped.some(([, why]) => /unknown field/.test(why))) box.append(el('p', { className: 'warn', textContent: 'This patch was made with a newer TF-Patch Creator than this game knows, so parts of it are missing. Update the game (git pull, then make wasm-web), reload the page and install the patch again.' }));
        box.append(el('p', { textContent: 'What does not work, or not as you may expect:' }));
        for (const [what, why] of r.skipped) box.append(el('p', { className: 'muted', textContent: `${what}: ${why}` }));
      }
      if (TF.state.phase !== 'idle') box.append(el('p', { className: 'warn', textContent: 'The game that is running does not have it yet: save, reload the page and open the disc again.' }));
    });
  }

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
        if ((r.banlists || []).length) TF.log(`cards: banlist${r.banlists.length === 1 ? '' : 's'} ${r.banlists.join(', ')}: in Cards > Banlists you choose the one the game begins with`, 'ok');
        if ((r.changed || []).length) TF.log(`cards: ${r.changed.join(', ')}: changed as the patch says`, 'ok');
        if (r.characters.length) TF.log(`cards: ${r.characters.join(', ')}: in the story, and with a deck of his own in Free Duel`, 'ok');
        r.skipped.forEach(([what, why]) => TF.log(`cards: ${what}: ${why}`));
        if (r.styles.length) TF.log(`cards: ${r.styles.join(', ')}: to wear, in the PDA under Style, Whole outfit or Your own`, 'ok');
        work.close();
        told(r);
        if (r.full.length) TF.log(`cards: no room for ${r.full.join(', ')}: the save has places for ${GC.SLOTS} added cards`, 'err');
      } catch (e) {
        say(e);
        work.close();
        TF.window('The patch was not installed', (box) => { box.append(el('p', { textContent: `${f.name}: ${e.message || e}` }), el('p', { className: 'muted', textContent: 'The game keeps what it had before.' })); });
      }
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

  /* The lists of forbidden and limited cards, the two of the game too: one of them can be the default. Each has its name and its card. */
  TF.add({ id: 'cards-banlists', menu: 'Cards', kind: 'panel', window: true, order: 7, label: 'Banlists…',
    async render(box) {
      const { list, chosen } = await GC.banlists(), pick = async (id, name) => {
        try { await GC.setBanlist(id); TF.log(`cards: ${id ? `the default banlist is ${name}` : 'the game keeps the banlist of the save'}${again()}`, 'ok'); } catch (e) { say(e); }
      };
      const row = (id, name, words, picture) => {
        const radio = el('input', { type: 'radio', name: 'banlist', value: id, checked: id === chosen, onchange: () => pick(id, name) }), text = el('span', {});
        text.append(el('b', { textContent: name }), el('small', { textContent: words }));
        const line = el('label', { className: 'row banlist' });
        line.append(radio, picture, text);
        box.append(line);
      };
      const cover = (l) => {
        const face = el('span', { className: 'cover', textContent: l.picture ? '' : l.name.slice(0, 1) }), show = (src) => { face.textContent = ''; face.style.backgroundImage = `url("${src}")`; };
        const number = typeof l.cover === 'number' ? l.cover : (l.rows || [[]])[0] && (l.rows || [[]])[0][0];
        if (l.picture) show(l.picture);
        else if (number && number < 0x8000 && typeof TFArt !== 'undefined') TFArt.illustration(number).then((i) => { if (i) show(i.toDataURL('image/png')); });      // as in the card editor
        return face;
      };
      box.append(el('p', { className: 'muted', textContent: 'The default is put into a new game, and into your save the next time it is loaded. In the game you can choose another one from the Forbidden/Limited list.' }));
      row('', 'No default', 'The save keeps the list it has', el('span', { className: 'cover', textContent: '–' }));
      for (const l of list) row(l.id, l.name, (l.changed ? 'In the place of one of the game: ' : '') + (l.rows ? TFBanlists.counts(l.rows) : l.about) + (l.lost ? `. ${l.lost} of its cards not installed` : ''), cover(l));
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
      const outfits = s.outfitNames || [];
      if (outfits.length) box.append(el('div', { className: 'muted', textContent: 'Outfits: ' + outfits.join(', ') }));
      if ((s.characters || []).length) box.append(el('div', { className: 'muted', textContent: 'Characters: ' + s.characters.join(', ') }));
      const decks = await TFRecipes.state().catch(() => ({ list: [] }));
      for (const r of decks.list) box.append(el('div', { className: 'muted', textContent: `Deck of ${r.characterName}: ${r.name}. ${TFRecipes.describe(r)}` }));
      for (const [name, why] of packs.out) box.append(el('div', { className: 'muted', textContent: `Not in the shop: ${name}, ${why}` }));
    } });
})();
