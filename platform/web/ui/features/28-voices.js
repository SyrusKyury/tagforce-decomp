// The voices of the characters. The disc has one set, in Japanese, and the game plays it only when its texts are Japanese too; here it is heard with every language.
(() => {
  const apply = (on) => { if (TF.runtimeUp && window.Module && Module._web_set_voices) Module._web_set_voices(on ? 1 : 0); };
  const f = { id: 'voices', group: 'Tools', kind: 'toggle', order: 1.4, label: 'Japanese voices', needs: 'running',
    hint: 'What the characters say in a duel is heard in Japanese, whatever the language of the game. The volume is in the options of a duel', value: TF.get('voices', '1') === '1',
    set(on) { TF.set('voices', on ? '1' : '0'); apply(on); } };
  TF.add(f);
  TF.on('running', () => apply(f.value));
})();
