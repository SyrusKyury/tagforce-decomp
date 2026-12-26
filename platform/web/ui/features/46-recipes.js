// Recipes: a deck of the player is given to a character, who plays it on some days of the story. Needs ui/lib/recipes.js (TFRecipes).
(() => {
  const el = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const R = TFRecipes, say = (e) => TF.log('recipes: ' + (e.message || e), 'err');
  const draft = { deck: '0', character: '', name: '', parts: [1, 2, 3], from: [1, 1], to: [8, 31], unlocked: false };
  const up = () => TF.runtimeUp && window.Module && Module._web_deck_name;
  const read = (at) => { let s = ''; const m = Module.HEAPU8; if (at) for (let c; s.length < 63 && (c = m[at] | m[at + 1] << 8); at += 2) s += String.fromCharCode(c); return s; };
  /* The decks and characters of the running game. The Extra Deck and the Side Deck keep the places the game has for them. */
  const cards = (i) => Object.fromEntries(['main', 'extra', 'side'].map((k, w) => [k, Array.from({ length: Module._web_deck_count(i, w) }, (_, n) => Module._web_deck_card(i, w, n))]));
  const decks = () => Array.from({ length: 49 }, (_, i) => ({ i, at: Module._web_deck_name(i) })).filter((d) => d.at).map((d) => ({ i: d.i, name: read(d.at), n: Module._web_deck_count(d.i, 0) }));
  const people = () => Array.from({ length: 0x98 - 2 }, (_, i) => [i + 2, read(Module._web_character_name(i + 2))]).filter(([, n]) => n).sort((a, b) => a[1].localeCompare(b[1]) || a[0] - b[0]);

  async function keep(s) {
    const bytes = await R.save(s);
    if (up()) { Module.FS.writeFile('/recipes.bin', bytes); Module._web_recipes_changed(); }
  }
  const pick = (options, value, change) => { const e = el('select', { onchange: () => change(e.value) }, ...options.map(([v, text]) => el('option', { value: v, textContent: text }))); e.value = String(value); return e; };
  function day(value, change) {
    const months = R.MONTHS.map((m, i) => [i + 1, m]), days = Array.from({ length: R.DAYS[value[0] - 1] }, (_, i) => [i + 1, i + 1]);
    return [pick(days, value[1], (d) => change([value[0], Number(d)])), pick(months, value[0], (m) => change([Number(m), Math.min(value[1], R.DAYS[m - 1])]))];
  }
  const line = (label, ...kids) => el('div', { className: 'row' }, el('span', { textContent: label }), ...kids);

  function form(box, s, redraw) {
    const list = decks(), all = people();
    if (!list.length || !all.length) { box.append(el('div', { className: 'muted', textContent: 'Load your save first: the decks come from it' })); return; }
    if (!list.some((d) => String(d.i) === draft.deck)) draft.deck = String(list[0].i);
    const chosen = list.find((d) => String(d.i) === draft.deck), set = (x) => { Object.assign(draft, x); redraw(); };
    const name = el('input', { type: 'text', maxLength: 31, placeholder: chosen.name || 'My recipe', value: draft.name, oninput: () => { draft.name = name.value; } });
    box.append(line('Deck', pick(list.map((d) => [d.i, `${d.i ? '' : 'In use: '}${d.name || 'without a name'} (${d.n})`]), draft.deck, (deck) => set({ deck }))),
      line('Character', pick([['', 'Choose…'], ...all.map(([id, n]) => [id, n])], draft.character, (character) => set({ character }))),
      line('Name', name),
      line('Part of the story', ...[1, 2, 3].map((p) => el('label', {}, el('input', { type: 'checkbox', checked: draft.parts.includes(p), onchange: (e) => set({ parts: [1, 2, 3].filter((x) => (x === p ? e.target.checked : draft.parts.includes(x))) }) }), ` ${p}`))),
      line('From', ...day(draft.from, (from) => set({ from }))), line('To', ...day(draft.to, (to) => set({ to }))),
      line('Unlocked from the start', el('input', { type: 'checkbox', className: 'switch', checked: draft.unlocked, onchange: (e) => { draft.unlocked = e.target.checked; } })));
    const who = all.find(([id]) => String(id) === draft.character), now = () => ({ character: Number(draft.character), characterName: who ? who[1] : '', name: draft.name.trim() || chosen.name || 'My recipe', parts: draft.parts, from: draft.from, to: draft.to, unlocked: draft.unlocked, deck: cards(Number(draft.deck)) });
    const same = who ? R.overlaps({ id: 0, ...now() }, s.list) : [], never = R.never(draft);
    if (same.length) box.append(el('div', { className: 'muted', textContent: `On some of these days ${who[1]} has ${same.map((r) => r.name).join(', ')} too: this one will be played there` }));
    if (never.length) box.append(el('div', { className: 'muted', textContent: `Part ${never.join(' and ')} begins later: it will not be played there` }));
    box.append(el('div', { className: 'row' }, el('button', { textContent: 'Give it to the character', onclick: async () => {
      try {
        const t = await R.state(), r = R.add(t, now());
        await keep(t);
        TF.log(`recipes: ${r.characterName} plays ${r.name}. ${R.describe(r)}. A character changes deck at the next day of the story`, 'ok');
        draft.name = draft.character = '';
      } catch (e) { say(e); }
      redraw();
    } })));
  }

  TF.add({ id: 'recipes', group: 'Cards', section: 'Recipes of the characters', kind: 'panel', order: 40,
    async render(box) {
      const redraw = () => { box.textContent = ''; return this.render(box); };
      let s;
      try { s = await R.state(); } catch (e) { box.append(el('div', { className: 'muted', textContent: 'The list of recipes is damaged' })); return; }
      if (up() && TF.state.phase === 'running') form(box, s, redraw);
      else box.append(el('div', { className: 'muted', textContent: 'Start the game to give one of your decks to a character' }));
      for (const r of s.list) {
        const change = (work) => async () => { try { const t = await R.state(); work(t); await keep(t); } catch (e) { say(e); } redraw(); };
        const on = el('input', { type: 'checkbox', className: 'switch', checked: !r.off, title: 'Enabled', onchange: change((t) => { t.list.find((x) => x.id === r.id).off = !r.off; }) });
        const text = `${r.characterName}: ${r.name}`;
        box.append(el('div', { className: 'row' }, on, el('span', { textContent: text, title: `${text}. ${R.describe(r)}${r.unlocked ? '. Unlocked from the start' : ''}` }),
          ...(r.key ? [] : [el('button', { textContent: 'Remove', onclick: change((t) => R.remove(t, r.id)) })])), el('div', { className: 'muted', textContent: R.describe(r) + (r.key ? '. From a patch' : '') }));
      }
    } });
})();
