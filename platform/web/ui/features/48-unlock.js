// Three copies of every card of the game and of the player, with all their skins, at once (include/host_unlock.h). It changes the save for good as soon as the player saves, so it asks first.
TF.add({ id: 'unlock', menu: 'Options', sep: true, kind: 'button', order: 60, needs: 'running', label: 'Unlock all cards…', hint: 'Three copies of every card, and all their skins. It asks first',
  run() {
    const copy = TF.features.find((f) => f.id === 'save-export');
    const w = TF.ask('Unlock all cards?', ['You get three copies of every card, also of those that you have to find, and every skin of each (Rare to Ghost).',
      'Load your save in the game first. It becomes part of the save the next time you save, and there is no way back: a save cannot forget cards. Download a copy of your saves before.'], [
      ['Cancel'],
      ['Download my saves', () => { copy.run(); return false; }],
      ['Unlock', () => {
        if (!Module._web_unlock_all) { TF.log('unlock: this build of the game cannot do it: run make wasm-web again', 'err'); return; }
        Module._web_unlock_all();
        const from = Date.now(), look = setInterval(() => {                   // the game does it between two pictures
          const n = Module._web_unlocked();
          if (n < 0 && Date.now() - from < 5000) return;
          clearInterval(look);
          if (n < 0) TF.log('unlock: the game does not answer. Load your save first', 'err'); else TF.log(`unlock: three copies of every card, ${n} cards changed. Save in the game to keep them`, 'ok');
          TF.status(n < 0 ? 'no cards were unlocked: load your save first' : n ? `${n} cards unlocked: save in the game to keep them` : 'you had all the cards already', 'running');
        }, 100);
      }, 'danger']]);
    return w;
  } });
