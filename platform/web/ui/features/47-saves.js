// A copy of the saves as a .zip, and back. The memory stick of the game is /saves/ms0, kept by pre.js in this browser only.
// With custom cards the copy also says which number each of them has (GC.copyNumbers): a save knows a card only by that, and every browser gives its own.
// Needs ui/lib/packs.js (TX: zip), ui/lib/game_cards.js.
(() => {
  const ROOT = '/saves/ms0', NUMBERS = 'tagforce-numbers.json';
  const walk = (FS, dir, out) => {
    for (const n of FS.readdir(dir)) {
      if (n === '.' || n === '..') continue;
      const p = dir + '/' + n;
      if (FS.isDir(FS.stat(p).mode)) walk(FS, p, out); else out.push({ path: p.slice(ROOT.length + 1), data: FS.readFile(p) });
    }
    return out;
  };

  TF.add({ id: 'save-export', group: 'Tools', section: 'Saves', kind: 'button', order: 30, icon: 'export', label: 'Download my saves', needs: 'running',
    hint: 'A .zip with every save of the game. Do it before trying cards or a new version',
    async run() {
      const FS = Module.FS, files = FS.analyzePath(ROOT).exists ? walk(FS, ROOT, []) : [];
      if (!files.length) { TF.log('saves: there is no save yet', 'err'); return; }
      try {
        const n = await GC.copyNumbers();
        if (['cards', 'characters', 'events', 'decks'].some((k) => Object.keys(n[k]).length)) files.push({ path: NUMBERS, data: new TextEncoder().encode(JSON.stringify(n)) });
      } catch (e) { TF.log('saves: the numbers of your custom cards cannot be read, the copy is without them: ' + (e.message || e), 'err'); }
      TF.download(`tagforce-saves-${new Date().toISOString().slice(0, 10)}.zip`, TX.zipBuild(files));
      TF.log(`saves: ${files.filter((f) => f.path !== NUMBERS).length} files downloaded`, 'ok');
    } });

  TF.add({ id: 'save-import', group: 'Tools', kind: 'file', order: 40, icon: 'import', label: 'Restore saves…', accept: '.zip', needs: 'running',
    hint: 'Puts back a .zip made here, over the saves with the same name. Do it on the title screen',
    async onFiles([f]) {
      if (!f) return;
      try {
        const FS = Module.FS, list = (await TX.zipEntries(f)).filter((e) => !e.name.endsWith('/')), files = [];
        // everything is read and checked before the first file is written
        let numbers = null;
        for (const e of list) {
          if (e.name === NUMBERS) { numbers = new TextDecoder().decode(await TX.zipRead(f, e)); continue; }
          if (!/^PSP\/SAVEDATA\/[^/]+\/[^/]+$/.test(e.name) || e.name.split('/').some((p) => p === '.' || p === '..')) throw new Error('this is not a .zip of saves');
          files.push([e.name, await TX.zipRead(f, e)]);
        }
        if (!files.length) throw new Error('the .zip is empty');
        const used = numbers ? await GC.useNumbers(numbers) : null, had = !numbers && Object.keys((await GC.state()).slots).length > 0;       // first the numbers: a save must never be read with others
        for (const [name, data] of files) {
          const parts = name.split('/');
          for (let i = 1, p = ROOT; i < parts.length; i++) { p += '/' + parts[i - 1]; if (!FS.analyzePath(p).exists) FS.mkdir(p); }
          FS.writeFile(ROOT + '/' + name, data);
        }
        TF.log(`saves: ${files.length} files restored. Wait ten seconds, then reload the page`, 'ok');
        if (used && used.changed) TF.log('saves: your custom cards have the numbers of this copy now', 'ok');
        if (used && used.missing) TF.log('saves: this copy was made with custom cards. Install the same .zip of cards too', 'err');
        if (had) TF.log('saves: this copy does not say which custom card is which. If it comes from another browser cards can be mixed up: download it there again with the new version of the page', 'err');
      } catch (e) { TF.log('saves: nothing restored: ' + (e.message || e), 'err'); }
    } });
})();
