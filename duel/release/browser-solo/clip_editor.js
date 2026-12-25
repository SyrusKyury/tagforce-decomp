/* The videos of a card in the card editor (docs/features/F458/FEATURE.md): any video that the browser can play becomes the small format of the game.
 *
 *   TFClip.make(file, { background, signal, progress(0..1) }) -> Promise of the bytes of a clip: the first 5 seconds. background: 15 pictures each
 *        second, without sound, cut to fill the screen; a still picture is good too. Rejects with a message for the author, or AbortError
 *   TFClip.read(bytes) -> { rate, pictures: [JPEG bytes], sound: Int16Array, seconds }
 *   TFClip.build(rate, pictures, sound) -> the bytes of a clip; read(build(...)) gives the same
 *   TFClip.panel(list, changed) -> the rows of the form in the element list:
 *        open({ moment: bytes }), show([[moment, words, background]]), files() -> [{ path, bytes }] of the rows shown, drop(moment), busy(), close() */
"use strict";
const TFClip = (() => {
  const { width: W, height: H, seconds: SECONDS, soundRate: SOUND } = TFPatch.CLIP;
  const LIMIT = 6 * 1024 * 1024, QUALITIES = [0.82, 0.7, 0.55, 0.4, 0.25], WAIT = 15000, BIG_SOUND = 500 * 1024 * 1024;
  const UNREADABLE = "This browser cannot read this video.";
  const el = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const canvasOf = () => el("canvas", { width: W, height: H });
  const stopped = (signal) => { if (signal && signal.aborted) { throw new DOMException("Cancelled.", "AbortError"); } };

  /* Waits for an event of the video; an error, a cancel and a video that does not answer end it. */
  function once(video, name, start, signal) {
    return new Promise((resolve, reject) => {
      const end = (done, value) => { clearTimeout(timer); video.removeEventListener(name, good); video.removeEventListener("error", bad); if (signal) { signal.removeEventListener("abort", cancel); } done(value); };
      const good = () => end(resolve), bad = () => end(reject, new Error(UNREADABLE)), cancel = () => end(reject, new DOMException("Cancelled.", "AbortError")), timer = setTimeout(bad, WAIT);
      video.addEventListener(name, good);
      video.addEventListener("error", bad);
      if (signal) { signal.addEventListener("abort", cancel); }
      start();
    });
  }

  function drawInto(context, source, w, h, fill) {
    const scale = (fill ? Math.max : Math.min)(W / w, H / h), dw = Math.round(w * scale), dh = Math.round(h * scale);
    context.fillStyle = "#000";
    context.fillRect(0, 0, W, H);
    context.drawImage(source, Math.round((W - dw) / 2), Math.round((H - dh) / 2), dw, dh);
  }
  async function jpeg(canvas, quality) {
    const blob = await new Promise((r) => canvas.toBlob(r, "image/jpeg", quality));
    if (!blob || blob.type !== "image/jpeg") { throw new Error("This browser cannot make the pictures of the video."); }
    return new Uint8Array(await blob.arrayBuffer());
  }

  /* One channel, 22050 samples each second; none when the file has no sound or the browser cannot read it. */
  async function soundOf(file, seconds) {
    const n = Math.min(SECONDS * SOUND, Math.round(seconds * SOUND));
    if (file.size > BIG_SOUND) { return new Int16Array(0); }
    try {
      const context = new OfflineAudioContext(1, n, SOUND), source = context.createBufferSource();
      source.buffer = await context.decodeAudioData(await file.arrayBuffer());
      source.connect(context.destination);
      source.start();
      const wave = (await context.startRendering()).getChannelData(0);
      return wave.some((x) => x) ? Int16Array.from(wave, (x) => Math.max(-32768, Math.min(32767, Math.round(x * 32767)))) : new Int16Array(0);
    } catch (e) { return new Int16Array(0); }
  }

  const sizeOf = (pictures, sound) => 16 + 4 * (pictures.length + 1) + pictures.reduce((n, p) => n + p.length, 0) + 2 * sound.length;
  function build(rate, pictures, sound) {
    const out = new Uint8Array(sizeOf(pictures, sound)), v = new DataView(out.buffer);
    out.set([84, 70, 67, 76]);                                                        // TFCL
    v.setUint16(4, 1, true);
    v.setUint16(6, rate, true);
    v.setUint32(8, pictures.length, true);
    v.setUint32(12, sound.length, true);
    let at = 16 + 4 * (pictures.length + 1);
    pictures.forEach((p, i) => { v.setUint32(16 + 4 * i, at, true); out.set(p, at); at += p.length; });
    v.setUint32(16 + 4 * pictures.length, at, true);
    sound.forEach((x, i) => v.setInt16(at + 2 * i, x, true));
    return out;
  }

  /* The pictures again with lower quality until the clip has at most LIMIT bytes. */
  async function shrink(pictures, sound, canvas, context, signal) {
    for (const quality of QUALITIES.slice(1)) {
      if (sizeOf(pictures, sound) <= LIMIT) { return pictures; }
      const smaller = [];
      for (const p of pictures) {
        stopped(signal);
        const image = await createImageBitmap(new Blob([p], { type: "image/jpeg" }));
        context.drawImage(image, 0, 0);
        image.close();
        smaller.push(await jpeg(canvas, quality));
      }
      pictures = smaller;
    }
    if (sizeOf(pictures, sound) > LIMIT) { throw new Error("This video is too heavy: it does not fit in 6 MB."); }
    return pictures;
  }

  async function make(file, { background = false, signal, progress = () => {} } = {}) {
    const canvas = canvasOf(), context = canvas.getContext("2d", { alpha: false }), rate = background ? 15 : 30;
    if (background && /^image\//.test(file.type)) {
      let image;
      try { image = await createImageBitmap(file); } catch (e) { throw new Error("This file is not a picture the browser can read."); }
      drawInto(context, image, image.width, image.height, true);
      return build(rate, [await jpeg(canvas, QUALITIES[0])], new Int16Array(0));
    }
    const video = el("video", { muted: true, preload: "auto", playsInline: true }), url = URL.createObjectURL(file);
    try {
      await once(video, "loadeddata", () => { video.src = url; }, signal);
      if (!video.videoWidth) { throw new Error(UNREADABLE); }
      // recordings of a browser do not say how long they are until one looks for the end
      if (!Number.isFinite(video.duration)) { await once(video, "seeked", () => { video.currentTime = 1e7; }, signal); }
      const length = Number.isFinite(video.duration) ? video.duration : video.currentTime;
      const count = Math.max(1, Math.min(SECONDS * rate, Math.round(length * rate))), pictures = [];
      for (let i = 0; i < count; i++) {
        await once(video, "seeked", () => { video.currentTime = Math.min((i + 0.5) / rate, length); }, signal);
        drawInto(context, video, video.videoWidth, video.videoHeight, background);
        pictures.push(await jpeg(canvas, QUALITIES[0]));
        stopped(signal);
        progress((i + 1) / count);
      }
      const sound = background ? new Int16Array(0) : await soundOf(file, count / rate);
      const bytes = build(rate, await shrink(pictures, sound, canvas, context, signal), sound);
      stopped(signal);
      if (TFPatch.clipProblem(bytes)) { throw new Error("The video could not be converted: " + TFPatch.clipProblem(bytes) + "."); }
      return Object.assign(bytes, { cut: length > SECONDS + 0.05 });
    } finally {
      video.removeAttribute("src");
      video.load();
      URL.revokeObjectURL(url);
    }
  }

  function read(bytes) {
    const v = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength), count = v.getUint32(8, true), rate = v.getUint16(6, true), at = (i) => v.getUint32(16 + 4 * i, true);
    return { rate, seconds: count / rate, pictures: Array.from({ length: count }, (_, i) => bytes.subarray(at(i), at(i + 1))), sound: Int16Array.from({ length: v.getUint32(12, true) }, (_, i) => v.getInt16(at(count) + 2 * i, true)) };
  }

  /* A clip on the page: the first picture, and the whole at a click. */
  function view(bytes, words) {
    const clip = read(bytes), canvas = canvasOf(), context = canvas.getContext("2d");
    const button = el("button", { type: "button", className: "clip-view" }, canvas);
    let run = 0, audio = null;
    const draw = async (i) => { const image = await createImageBitmap(new Blob([clip.pictures[i]], { type: "image/jpeg" })); context.drawImage(image, 0, 0); image.close(); };
    const label = () => { button.setAttribute("aria-label", (run % 2 ? "Stop: " : "Play: ") + words); button.classList.toggle("playing", run % 2 === 1); };
    const stop = () => { if (run % 2) { run++; } if (audio) { audio.close(); audio = null; } label(); };
    const play = async () => {
      const mine = ++run, begin = performance.now();
      label();
      if (clip.sound.length) {
        try {
          audio = new AudioContext();
          const buffer = audio.createBuffer(1, clip.sound.length, SOUND), source = audio.createBufferSource();
          buffer.copyToChannel(Float32Array.from(clip.sound, (x) => x / 32768), 0);
          source.buffer = buffer;
          source.connect(audio.destination);
          source.start();
        } catch (e) { audio = null; }
      }
      for (let i = 0; run === mine && i < clip.pictures.length; i = Math.floor((performance.now() - begin) * clip.rate / 1000)) {
        await draw(i);
        await new Promise((r) => setTimeout(r, 8));
      }
      if (run === mine) { stop(); draw(0); }
    };
    button.onclick = () => { if (run % 2) { stop(); draw(0); } else { play(); } };
    label();
    draw(0).catch(() => {});
    return { element: button, stop, about: `${clip.seconds < 0.1 ? "A picture" : clip.seconds.toFixed(1) + " seconds, " + (clip.sound.length ? "with sound" : "without sound")}, ${(bytes.length / 1048576).toFixed(1)} MB.` };
  }

  function panel(list, changed) {
    const clips = new Map(), jobs = new Map(), notes = new Map(), views = new Map();
    let rows = [];
    const forget = (moment) => { if (views.has(moment)) { views.get(moment).stop(); views.delete(moment); } };
    function drop(moment) {
      if (jobs.has(moment)) { jobs.get(moment).control.abort(); jobs.delete(moment); }
      forget(moment);
      clips.delete(moment);
      notes.delete(moment);
    }
    async function choose(moment, background, file) {
      if (!file) { return; }
      const job = { control: new AbortController(), bar: el("progress", { max: 1, value: 0 }) };
      notes.delete(moment);
      jobs.set(moment, job);
      draw();
      try {
        const bytes = await make(file, { background, signal: job.control.signal, progress: (part) => { job.bar.value = part; } });
        if (jobs.get(moment) !== job) { return; }
        forget(moment);
        clips.set(moment, bytes);
        if (bytes.cut) { notes.set(moment, `Only the first ${SECONDS} seconds are used.`); }
        jobs.delete(moment);
        changed();
      } catch (e) {
        if (jobs.get(moment) !== job) { return; }                                       // cancelled, or the form shows another card
        jobs.delete(moment);
        notes.set(moment, e.message || String(e));
      }
      draw();
    }
    function draw() {
      list.replaceChildren(...rows.map(([moment, words, background]) => {
        const job = jobs.get(moment), bytes = clips.get(moment), ghost = (textContent, onclick) => { const b = el("button", { type: "button", className: "ghost", textContent, onclick }); b.setAttribute("aria-label", textContent + ": " + words); return b; };
        if (bytes && !views.has(moment)) { views.set(moment, view(bytes, words)); }
        const shown = bytes ? views.get(moment) : null, actions = el("div", { className: "actions" });
        if (job) {
          job.bar.setAttribute("aria-label", "Converting: " + words);
          actions.append(job.bar, ghost("Cancel", () => { job.control.abort(); jobs.delete(moment); draw(); }));
        } else {
          const input = el("input", { type: "file", accept: background ? "video/*,image/*" : "video/*", onchange: () => { choose(moment, background, input.files[0]); } });
          input.setAttribute("aria-label", (bytes ? "Change" : "Choose") + " the video: " + words);
          if (bytes) { actions.append(ghost("Remove", () => { drop(moment); draw(); changed(); })); }
          actions.append(el("label", { className: "pick" }, bytes ? "Change" : "Choose a video", input));
        }
        const item = el("li", {}, ...(shown ? [shown.element] : []), el("div", { className: "clip-words" }, el("h4", { textContent: words }), el("p", { className: "help", role: "status", textContent: [job ? "Converting…" : shown ? shown.about : "", notes.get(moment) || ""].filter(Boolean).join(" ") })), actions);
        item.dataset.clip = moment;
        return item;
      }));
    }
    const close = () => { [...jobs.keys()].forEach((m) => { jobs.get(m).control.abort(); }); jobs.clear(); [...views.keys()].forEach(forget); clips.clear(); notes.clear(); };
    return {
      open(given) { close(); rows = []; list.replaceChildren(); Object.entries(given).forEach(([moment, bytes]) => { if (!TFPatch.clipProblem(bytes)) { clips.set(moment, bytes); } }); },
      show(now) { if (JSON.stringify(now) !== JSON.stringify(rows)) { rows = now; draw(); } },
      has: (moment) => clips.has(moment),
      files: () => rows.filter(([moment]) => clips.has(moment)).map(([moment]) => ({ path: moment + ".clip", bytes: clips.get(moment) })),
      drop, close, busy: () => jobs.size > 0,
    };
  }

  return { make, build, read, panel, LIMIT };
})();
