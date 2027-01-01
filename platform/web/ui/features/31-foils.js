// The rarities of the cards (docs/skins.md): how a card looks in a rarity. Off: every card is seen as a common one; what was found and chosen stays in the save.
(() => {
  const apply = (on) => { if (TF.runtimeUp && window.Module && Module._web_set_foils) Module._web_set_foils(on ? 1 : 0); };
  const f = { id: 'foils', menu: 'Options', kind: 'toggle', order: 31, label: 'Shiny cards', needs: 'running',
    hint: 'A card shines in the rarity you chose for it. You find the rarities in the packs, and choose one with L and R on the page of the card', value: TF.get('foils', '1') === '1',
    set(on) { TF.set('foils', on ? '1' : '0'); apply(on); } };
  TF.add(f);
  TF.on('running', () => apply(f.value));
})();
