/* TFTune: plays one of the 23 tracks of the game that a script of the story can name, from the author's own disc (TFDisc.track), in the event editor.
 * They are ATRAC3+, which no browser plays: at3_wasm.js has the decoder of FFmpeg for it (tools/at3_build.py); a copy of the editor can be without it.
 *
 *   TFTune.play(number)    -> a promise; an Error whose message is for the author says why it is not heard
 *   TFTune.stop()
 *   TFTune.number()        -> the track that plays or is being read, or 0
 *   TFTune.decode(bytes)   -> a promise of { left, right, loop: [first, last] or null }, samples of a RIFF file; null when it cannot be read */
"use strict";
const TFTune = (() => {
  const RATE = 44100, KEPT = 3;
  let program = null, context = null, source = null, now = 0, asked = 0;      // asked: counts play and stop; a track that is ready after another one was asked for is not started
  const ready = new Map();                                // track -> its AudioBuffer and loop, the last ones

  async function decode(bytes) {
    program = program || await WebAssembly.compile(Uint8Array.from(atob(TF_AT3), (c) => c.charCodeAt(0)));
    const e = (await WebAssembly.instantiate(program, {})).exports, at = e.at3_room(bytes.length);
    new Uint8Array(e.memory.buffer).set(bytes, at);
    const samples = e.at3_open(bytes.length), skip = e.at3_skip();
    if (!samples) { return null; }
    const out = [new Float32Array(samples), new Float32Array(samples)], first = e.at3_loop(0), last = e.at3_loop(1);
    for (let done = -skip, n; done < samples && (n = e.at3_next()); done += n) {
      for (const c of [0, 1]) {
        const from = Math.max(0, -done), some = Math.min(n, samples - done) - from;
        if (some > 0) { out[c].set(new Float32Array(e.memory.buffer, e.at3_out(c) + 4 * from, some), done + from); }
      }
    }
    return { left: out[0], right: out[1], loop: first >= 0 && last > first ? [first, Math.min(last + 1, samples)] : null };
  }

  function stop() {
    now = 0; asked++;
    if (source) { source.stop(); source.disconnect(); source = null; }
  }
  async function play(number) {
    stop();
    now = number;
    const mine = asked;
    try {
      context = context || new AudioContext();
      context.resume();
      if (!ready.has(number)) {
        const bytes = await TFDisc.track(number);
        if (!bytes) { throw new Error(await TFDisc.facts() ? "Give your disc once more with “Add your disc” on the page of the cards: it was read before the editor knew the music of the game." : "To hear the music of the game, use “Add your disc” on the page of the cards."); }
        if (typeof TF_AT3 === "undefined" || !TF_AT3) { throw new Error("This copy of the editor cannot play the music of the game."); }
        await new Promise((go) => setTimeout(go));         // the button says that it plays before the decoder works
        const sound = await decode(bytes);
        if (!sound) { throw new Error("This track of your disc cannot be read."); }
        const buffer = context.createBuffer(2, sound.left.length, RATE);
        buffer.copyToChannel(sound.left, 0); buffer.copyToChannel(sound.right, 1);
        ready.set(number, { buffer, loop: sound.loop });
        if (ready.size > KEPT) { ready.delete(ready.keys().next().value); }
      }
      if (mine !== asked) { return; }
      const { buffer, loop } = ready.get(number), volume = context.createGain();
      source = context.createBufferSource();
      Object.assign(source, { buffer, loop: true });
      if (loop) { source.loopStart = loop[0] / RATE; source.loopEnd = loop[1] / RATE; }
      volume.gain.value = 0.6;
      source.connect(volume).connect(context.destination);
      source.start();
    } catch (e) { if (mine !== asked) { return; } stop(); throw e; }
  }
  return { play, stop, decode, number: () => now };
})();
if (typeof module !== "undefined" && module.exports) { module.exports = TFTune; }
