// The View menu: the textures: install patches (PPSSPP texture packs), switch them on and off, export the textures in use as a
// pack to draw over, and extract every image of the disc for reference. Needs ui/lib/packs.js (TX).
(() => {
  const status = (t, s) => TF.status(t, s || 'busy');
  const done = () => TF.status(TF.state.phase === 'running' ? 'running' : 'waiting', TF.state.phase === 'running' ? 'running' : 'idle');

  TF.add({ id: 'tx-install', menu: 'View', section: 'Textures', kind: 'file', order: 10, label: 'Install a texture patch…',
    accept: '.zip', hint: 'A texture pack (.zip with textures.ini and PNGs): a patch holds only the textures it changes',
    async onFiles([f]) {
      if (!f) return;
      const work = TF.progress('Installing ' + f.name);
      try {
        const r = await TX.install(f, (n, t) => { work.set(n, t, `Texture ${n} of ${t}`); status(`installing patch ${n}/${t}`); });
        TF.log(`patch ${r.name} installed (${r.files} files). Reload the page and open the disc again to use it`, 'ok');
        status('patch installed: reload the page', 'idle');
      } catch (e) { TF.log('patch not installed: ' + e.message, 'err'); done(); }
      work.close();
      TF.emit('change');
    } });

  TF.add({ id: 'tx-list', menu: 'View', kind: 'panel', window: true, order: 20, label: 'Installed texture patches…',
    async render(box) {
      const m = await TX.meta();
      if (!m.order.length) { box.append(Object.assign(document.createElement('div'), { className: 'muted', textContent: 'No patches installed' })); return; }
      for (const name of m.order) {
        const row = Object.assign(document.createElement('div'), { className: 'row' });
        const cb = Object.assign(document.createElement('input'), { type: 'checkbox', className: 'switch', checked: !m.disabled.includes(name), title: 'Enabled' });
        cb.onchange = async () => { await TX.setEnabled(name, cb.checked); TF.log(`patch ${name} ${cb.checked ? 'enabled' : 'disabled'}: reload the page`); };
        const rm = Object.assign(document.createElement('button'), { textContent: 'Remove' });
        rm.onclick = async () => { await TX.remove(name); TF.log(`patch ${name} removed: reload the page`); TF.emit('change'); };
        row.append(cb, Object.assign(document.createElement('span'), { textContent: name, title: name }), rm);
        box.append(row);
      }
    } });

  TF.add({ id: 'tx-export', menu: 'View', kind: 'button', order: 30, label: 'Export textures in use', needs: 'running',
    hint: 'A pack with the textures the game has used so far (PNG named by hash + textures.ini). Draw over them, keep only the changed ones: that is a patch',
    run() {
      const FS = Module.FS, dir = '/assets/textures', out = [];
      FS.readdir(dir).forEach((n) => { if (n !== '.' && n !== '..' && !n.endsWith('.tmp')) out.push({ path: n, data: FS.readFile(dir + '/' + n) }); });
      TF.download('tagforce-textures-in-use.zip', TX.zipBuild(out));
      TF.log(`textures exported: ${Math.max(0, out.length - 1)} images; draw over them and install the zip as a patch`, 'ok');
    } });

  TF.add({ id: 'tx-extract', menu: 'View', kind: 'button', order: 40, label: 'Extract all game images', needs: 'disc',
    hint: 'Every image and movie of the disc (PNG, .h264), named like the game\'s files, as a zip. A reference to look at and draw over; takes a while',
    run() {
      if (!TF.state.iso || !(navigator.storage && navigator.storage.getDirectory)) return;
      const w = new Worker('prepare.js'), work = TF.progress('Extracting the images of the game');
      w.onmessage = (e) => {
        const d = e.data;
        if (d.progress) { work.set(d.progress, d.total, `Reading file ${d.progress} of ${d.total}`); status(`extracting game images ${d.progress}/${d.total}`); }
        else if (d.done) { TF.log(d.already ? 'game images already extracted' : `game images extracted: ${d.written} files`); status('packing the zip'); w.postMessage({ zip: true }); }
        else if (d.zipProgress) { work.set(d.zipProgress, d.total, `Packing file ${d.zipProgress} of ${d.total}`); status(`packing ${d.zipProgress}/${d.total}`); }
        else if (d.zip) { TF.download('tagforce-game-images.zip', d.zip); TF.log(`game images zip: ${d.files} files, ${(d.zip.size / 1e6).toFixed(0)} MB`, 'ok'); w.terminate(); work.close(); done(); }
        else if (d.error) { TF.log('extraction failed: ' + d.error, 'err'); w.terminate(); work.close(); done(); }
      };
      w.postMessage({ iso: TF.state.iso });
    } });
})();
