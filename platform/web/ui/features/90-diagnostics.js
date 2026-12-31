TF.add({ id: 'console', menu: 'View', sep: true, kind: 'toggle', order: 90, label: 'Console', hint: 'The game\'s log, under the game',
  get value() { return TF.consoleOpen(); }, set value(v) { /* the panel itself says it */ }, set(on) { TF.console(on); } });
// Tools for bug reports: the log with the state of every game thread, and the whole game memory.
TF.add({ id: 'report', menu: 'Help', sep: true, kind: 'button', order: 10, icon: 'report', label: 'Save report', needs: 'running',
  hint: 'The log and the state of every game thread, as a text file',
  run() {
    if (Module._host_dump_threads) Module._host_dump_threads();   // the thread dump goes to the log (stderr)
    setTimeout(() => TF.download('tagforce-report.txt', new Blob([`${new Date().toISOString()}\n${navigator.userAgent}\n\n${$('log').innerText}\n`], { type: 'text/plain' })), 500);
  } });

TF.add({ id: 'memdump', menu: 'Help', kind: 'button', order: 20, icon: 'memory', label: 'Dump memory', needs: 'running',
  hint: 'The whole game memory, gzipped (large)',
  async run() {   // the wasm memory is one SharedArrayBuffer: copy it out in slices and gzip it (zero pages shrink to nothing)
    const mem = Module.HEAPU8, step = 32 << 20;
    TF.log(`dumping ${mem.length >> 20} MB...`);
    const cs = new CompressionStream('gzip'), w = cs.writable.getWriter(), out = new Response(cs.readable).blob();
    for (let o = 0; o < mem.length; o += step) await w.write(mem.slice(o, Math.min(o + step, mem.length)));
    await w.close();
    const blob = await out;
    TF.download('tagforce-memory.bin.gz', blob);
    TF.log(`memory dump: ${(blob.size / 1e6).toFixed(1)} MB gzipped`, 'ok');
  } });
