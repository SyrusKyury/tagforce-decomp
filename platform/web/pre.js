// Runs inside the emscripten module scope before the game starts (main thread only).
//  - node (tests):    TAGFORCE_HOSTDIR=<extracted ISO dir> is mounted with NODEFS at /disc and used as TAGFORCE_ROOT.
//  - browser:         TAGFORCE_ROOT=/iso is the virtual disc (platform/web/web_disc.c, the I/O worker of index.html);
//                     the memory stick (saves) is /saves, kept in IndexedDB.
Module.preRun = Module.preRun || [];
// Web Audio output (platform/web/web_audio.c): rings of 44.1 kHz stereo S16 frames in shared memory, mixed here
if (typeof document !== 'undefined') {
  (function () {
    var ctx, rings = [], i32, s16, RF = 8192;
    Module.webAudioStats = { calls: 0, frames: 0, peak: 0 };
    function mix(e) {
      var L = e.outputBuffer.getChannelData(0), R = e.outputBuffer.getChannelData(1), n = L.length, k, j, p, rd, wr, m, at, c, sp = Math.min(Module.webAudioSpeed || 1, 2);   /* the game cannot produce more than ~2x in real time: see docs/wasm.md */
      L.fill(0); R.fill(0); Module.webAudioStats.calls++;
      for (j = rings.length - 1; j >= 0; j--) {
        p = rings[j];
        if (!Atomics.load(i32, (p >> 2) + 2)) { rings.splice(j, 1); continue; }
        rd = Atomics.load(i32, p >> 2) >>> 0; wr = Atomics.load(i32, (p >> 2) + 1) >>> 0;
        // fast-forward: the game runs `sp` times faster, so it produces `sp` times the samples per second; each output
        // sample averages `sp` consecutive ones (the music plays at `sp` times the pitch, in step with the game)
        m = Math.min(Math.floor(((wr - rd) >>> 0) / sp), n);
        for (k = 0; k < m; k++) {
          var sl = 0, sr = 0;
          for (c = 0; c < sp; c++) {
            at = ((rd + k * sp + c) & (RF - 1)) * 2 + ((p + 16) >> 1);
            sl += s16[at]; sr += s16[at + 1];
          }
          L[k] += sl / sp / 32768; R[k] += sr / sp / 32768;
          if (Math.abs(sl / sp) > Module.webAudioStats.peak) Module.webAudioStats.peak = Math.abs(sl / sp);
        }
        Atomics.store(i32, p >> 2, (rd + m * sp) | 0); Module.webAudioStats.frames += m; (Module.webAudioStats.ring = Module.webAudioStats.ring || {})[p] = (Module.webAudioStats.ring[p] || 0) + m;
      }
    }
    Module.webAudioAdd = function (p) {
      if (!ctx) {
        ctx = new (window.AudioContext || window.webkitAudioContext)({ sampleRate: 44100, latencyHint: 'interactive' });
        i32 = new Int32Array(Module.HEAPU8.buffer); s16 = new Int16Array(Module.HEAPU8.buffer);
        var sp = ctx.createScriptProcessor(2048, 0, 2);
        sp.onaudioprocess = mix; sp.connect(ctx.destination);
        Module.webAudioNode = sp;
        var go = function () { if (ctx.state !== 'running') ctx.resume(); };
        ['keydown', 'pointerdown', 'click'].forEach(function (ev) { addEventListener(ev, go, true); });
        go();
      }
      rings.push(p);
    };
  })();
}
Module.preRun.push(function () {
  ENV.TAGFORCE_TTF = '/font.ttf';
  var fbs = ['/font_fb0.ttf', '/font_fb1.ttf'].filter(function (f) { return FS.analyzePath(f).exists; });
  if (fbs.length) ENV.TAGFORCE_TTF_FALLBACK = fbs.join(':');
  if (typeof process !== 'undefined' && process.env && process.env.TAGFORCE_HOSTDIR) {
    FS.mkdir('/disc');
    FS.mount(NODEFS, { root: process.env.TAGFORCE_HOSTDIR }, '/disc');
    ENV.TAGFORCE_ROOT = '/disc';
    Object.keys(process.env).forEach(function (k) { if (k.indexOf('TAGFORCE_') === 0 && k !== 'TAGFORCE_HOSTDIR') ENV[k] = process.env[k]; });
    ENV.TAGFORCE_ROOT = '/disc';
    if (process.env.TAGFORCE_ASSETS_HOST) {   // tests: the extracted assets go to a host folder
      FS.mkdir('/assets');
      FS.mount(NODEFS, { root: process.env.TAGFORCE_ASSETS_HOST }, '/assets');
      ENV.TAGFORCE_ASSETS = '/assets';
    } else {
      ENV.TAGFORCE_ASSETS = '0';
    }
    if (process.env.TAGFORCE_DUMP_EVERY) {   // thread state on stderr, like `kill -USR1` on the Linux host
      setInterval(function () { if (Module._host_dump_threads) Module._host_dump_threads(); }, +process.env.TAGFORCE_DUMP_EVERY);
    }
    return;
  }
  // every IDBFS sync (populate at start, flush every 5 s) goes through one queue: a new one starts only when the
  // previous has finished, so they never overlap ("2 FS.syncfs operations in flight at once")
  var syncQueue = [], syncBusy = false, persistTimer = 0;
  function queueSync(populate, done) {
    syncQueue.push({ populate: populate, done: done });
    if (!syncBusy) nextSync();
  }
  function nextSync() {
    var job = syncQueue.shift();
    if (!job) { syncBusy = false; return; }
    syncBusy = true;
    FS.syncfs(job.populate, function () { if (job.done) job.done(); nextSync(); });
  }
  function startPersist() {
    if (persistTimer) return;
    persistTimer = setInterval(function () { if (!syncBusy) queueSync(false); }, 5000);
  }
  ENV.TAGFORCE_ROOT = '/iso';
  ENV.TAGFORCE_SAVE = '/saves/ms0';
  // extracted assets (textures as PNG, platform/pc/texmod.c): persistent in IndexedDB, never replaced once written
  if (typeof indexedDB !== 'undefined' && typeof IDBFS !== 'undefined') {
    ENV.TAGFORCE_ASSETS = '/assets';
    FS.mkdir('/assets');
    FS.mount(IDBFS, {}, '/assets');
    addRunDependency('assets');
    queueSync(true, function () { removeRunDependency('assets'); });
    // texture packs installed from the View menu (OPFS, platform/web/textures.js) are copied into /mods at start
    ENV.TAGFORCE_MODS = '/mods';
    FS.mkdir('/mods');
    // the player's own cards, made ready by the Cards menu (ui/lib/game_cards.js) for platform/pc/cards.c
    if (navigator.storage && navigator.storage.getDirectory) {
      addRunDependency('cards');
      (async function () {
        try {
          var dir = await (await navigator.storage.getDirectory()).getDirectoryHandle('tagforce-cards');
          var bytes = new Uint8Array(await (await (await dir.getFileHandle('cards.bin')).getFile()).arrayBuffer());
          if (bytes.length) { FS.writeFile('/cards.bin', bytes); ENV.TAGFORCE_CARDS = '/cards.bin'; }
          // and the booster packs, for platform/pc/packs.c
          bytes = new Uint8Array(await (await (await dir.getFileHandle('packs.bin')).getFile()).arrayBuffer());
          if (bytes.length) { FS.writeFile('/packs.bin', bytes); ENV.TAGFORCE_PACKS = '/packs.bin'; }
          // and the videos, for platform/pc/clip.c: up to 128 MB, so the file takes this memory over
          bytes = new Uint8Array(await (await (await dir.getFileHandle('clips.bin')).getFile()).arrayBuffer());
          if (bytes.length) { FS.writeFile('/clips.bin', bytes, { canOwn: true }); ENV.TAGFORCE_CLIPS = '/clips.bin'; }
          // and the characters, for platform/pc/characters.c
          bytes = new Uint8Array(await (await (await dir.getFileHandle('characters.bin')).getFile()).arrayBuffer());
          if (bytes.length) { FS.writeFile('/characters.bin', bytes); ENV.TAGFORCE_CHARACTERS = '/characters.bin'; }
          // and the events, for platform/pc/events.c
          bytes = new Uint8Array(await (await (await dir.getFileHandle('events.bin')).getFile()).arrayBuffer());
          if (bytes.length) { FS.writeFile('/events.bin', bytes); ENV.TAGFORCE_EVENTS = '/events.bin'; }
        } catch (e) { /* no cards installed */ }
        try {     // the recipes of the characters (ui/lib/recipes.js), for platform/pc/recipes.c
          bytes = new Uint8Array(await (await (await dir.getFileHandle('recipes.bin')).getFile()).arrayBuffer());
          if (bytes.length) FS.writeFile('/recipes.bin', bytes);
        } catch (e) { /* none */ }
        try {     // music of events (ui/lib/music.js), for platform/pc/music.c
          bytes = new Uint8Array(await (await (await dir.getFileHandle('music.bin')).getFile()).arrayBuffer());
          if (bytes.length) { FS.writeFile('/music.bin', bytes, { canOwn: true }); ENV.TAGFORCE_MUSIC = '/music.bin'; }
        } catch (e) { /* none */ }
        try {     // full-screen pictures of events (ui/lib/pictures.js), for platform/pc/pictures.c
          bytes = new Uint8Array(await (await (await dir.getFileHandle('pictures.bin')).getFile()).arrayBuffer());
          if (bytes.length) { FS.writeFile('/pictures.bin', bytes, { canOwn: true }); ENV.TAGFORCE_PICTURES = '/pictures.bin'; }
        } catch (e) { /* none */ }
        try {     // walking figures and expressions of the author (ui/lib/looks.js), for platform/pc/looks.c
          bytes = new Uint8Array(await (await (await dir.getFileHandle('looks.bin')).getFile()).arrayBuffer());
          if (bytes.length) { FS.writeFile('/looks.bin', bytes, { canOwn: true }); ENV.TAGFORCE_LOOKS = '/looks.bin'; }
        } catch (e) { /* none */ }
        try {     // what the player can wear (ui/lib/styles.js), for platform/pc/styles.c
          bytes = new Uint8Array(await (await (await dir.getFileHandle('styles.bin')).getFile()).arrayBuffer());
          if (bytes.length) { FS.writeFile('/styles.bin', bytes); ENV.TAGFORCE_STYLES = '/styles.bin'; }
        } catch (e) { /* those of the game */ }
        try {     // the lists of forbidden and limited cards (ui/lib/banlists.js), for platform/pc/banlists.c
          bytes = new Uint8Array(await (await (await dir.getFileHandle('banlists.bin')).getFile()).arrayBuffer());
          if (bytes.length) { FS.writeFile('/banlists.bin', bytes); ENV.TAGFORCE_BANLISTS = '/banlists.bin'; }
        } catch (e) { /* none */ }
        ENV.TAGFORCE_RECIPES = '/recipes.bin';     // the menu can write it while the game runs
        removeRunDependency('cards');
      })();
    }
    if (navigator.storage && navigator.storage.getDirectory) {
      addRunDependency('packs');
      (async function () {
        try {
          var root = await (await navigator.storage.getDirectory()).getDirectoryHandle('tagforce-assets'), meta = { order: [], disabled: [] };
          try { meta = JSON.parse(await (await (await root.getFileHandle('packs.json')).getFile()).text()); } catch (e) {}
          var packs = await root.getDirectoryHandle('packs'), names = [];
          async function copy(dir, to) {
            for await (var ent of dir.entries()) {
              if (ent[1].kind === 'directory') { try { FS.mkdir(to + '/' + ent[0]); } catch (e) {} await copy(ent[1], to + '/' + ent[0]); }
              else FS.writeFile(to + '/' + ent[0], new Uint8Array(await (await ent[1].getFile()).arrayBuffer()));
            }
          }
          for (var name of meta.order) {
            if (meta.disabled.indexOf(name) >= 0) continue;
            FS.mkdir('/mods/' + name);
            await copy(await packs.getDirectoryHandle(name), '/mods/' + name);
            names.unshift(name);   // the pack installed last wins
          }
          FS.writeFile('/mods/mods.txt', names.join('\n') + '\n');
        } catch (e) { /* no packs installed */ }
        removeRunDependency('packs');
      })();
    }
  } else {
    ENV.TAGFORCE_ASSETS = '0';
  }
  if (Module.webEnv) Object.keys(Module.webEnv).forEach(function (k) { ENV[k] = Module.webEnv[k]; });
  if (typeof indexedDB !== 'undefined' && typeof IDBFS !== 'undefined') {
    FS.mkdir('/saves');
    FS.mount(IDBFS, {}, '/saves');
    addRunDependency('saves');
    queueSync(true, function () {
      try { FS.mkdir('/saves/ms0'); } catch (e) {}
      removeRunDependency('saves');
    });
    startPersist();
  } else {
    FS.mkdir('/saves');
    FS.mkdir('/saves/ms0');
  }
});
