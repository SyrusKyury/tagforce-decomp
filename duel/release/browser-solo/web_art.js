/* TFArt: the pictures of the cards of the game from https://artworks.ygoresources.com, which offers them to web apps like deck viewers
 * (https://github.com/yugioh-artworks/artworks-index). A card has the same number there, in Konami's database, and in the game.
 *
 *   TFArt.ready()          -> whether there are pictures: reads the index, once in 30 days, and keeps the part of it that is needed
 *   TFArt.illustration(number) -> a promise of a canvas with the illustration alone, without the frame of the card, or null
 *   TFArt.image(number)    -> a promise of the picture, or of null when there is none or the site cannot be reached
 *
 * Paths are never guessed, as that site asks: they come from its index. Pictures are asked for one at a time, when a card is seen; the browser keeps them. */
"use strict";
const TFArt = (() => {
  const HOME = (typeof TF_ART_URL === "string" && new URL(TF_ART_URL, location.href).href) || "https://artworks.ygoresources.com/", FIRST = 4007, LAST = 6957, DAYS = 30, STORE = "tagforce-art";
  let paths = null, asked = null;
  const got = new Map();

  function store(mode, work) {
    return new Promise((resolve, reject) => {
      const request = indexedDB.open(STORE, 1);
      request.onupgradeneeded = () => request.result.createObjectStore("index");
      request.onerror = () => reject(request.error);
      request.onsuccess = () => {
        const db = request.result, t = db.transaction("index", mode), r = work(t.objectStore("index"));
        t.oncomplete = () => { db.close(); resolve(r.result); };
        t.onerror = t.onabort = () => { db.close(); reject(t.error); };
      };
    });
  }
  /* The index -> { number: path } of the cards the game can have. Of several pictures the first, as printed. */
  function wanted(index) {
    const out = {};
    for (let n = FIRST; n <= LAST; n++) {
      const all = index && index.cards && index.cards[n], first = all && all[Object.keys(all).sort((a, b) => a - b)[0]], path = first && (first.bestTCG || first.bestArt);
      if (typeof path === "string") { out[n] = path; }
    }
    if (!Object.keys(out).length) { throw new Error("no pictures in the index"); }
    return out;
  }
  async function read() {
    let kept = null;
    try { kept = await store("readonly", (s) => s.get("paths")); } catch (e) { /* a browser that keeps nothing */ }
    if (kept && kept.home === HOME && Date.now() - kept.at < DAYS * 864e5) { return kept.paths; }
    try {
      const answer = await fetch(new URL("manifest.json", HOME), { credentials: "omit", referrerPolicy: "no-referrer", signal: AbortSignal.timeout(20000) });
      if (!answer.ok) { throw new Error(String(answer.status)); }
      const now = wanted(await answer.json());
      store("readwrite", (s) => s.put({ home: HOME, at: Date.now(), paths: now }, "paths")).catch(() => {});
      return now;
    } catch (e) { return kept && kept.home === HOME ? kept.paths : null; }
  }
  async function ready() {
    asked = asked || read();
    paths = await asked;
    return Boolean(paths);
  }
  function picture(address) {
    return new Promise((resolve, reject) => {
      const i = new Image(), late = setTimeout(() => { i.src = ""; reject(new Error("no answer")); }, 20000);
      i.crossOrigin = "anonymous"; i.referrerPolicy = "no-referrer";                // without the first a canvas could not be drawn with it
      i.onload = () => { clearTimeout(late); resolve(i); };
      i.onerror = () => { clearTimeout(late); reject(new Error("no picture")); };
      i.src = address;
    });
  }
  function image(number) {
    if (!got.has(number)) {
      got.set(number, (async () => {
        if (!await ready() || !paths[number]) { return null; }
        const url = new URL(paths[number], HOME);
        if (!/^https?:$/.test(url.protocol)) { return null; }
        for (let left = 2; ; left--) {                                             // a slow or broken connection: asked for again
          try { return await picture(url.href); } catch (e) { if (!left) { throw e; } await new Promise((r) => setTimeout(r, 1500)); }
        }
      })().catch(() => { got.delete(number); return null; }));                    // the next time it is seen it is asked for again
    }
    return got.get(number);
  }
  /* The pictures are whole cards, 256 x 372, and there are none of the illustration alone: it is always in the same place of the card. */
  const INSIDE = [32 / 256, 69 / 372, 192 / 256, 192 / 372];
  async function illustration(number) {
    const i = await image(number);
    if (!i) { return null; }
    const [x, y, w, h] = INSIDE.map((v, k) => Math.round(v * (k % 2 ? i.naturalHeight : i.naturalWidth))), c = Object.assign(document.createElement("canvas"), { width: w, height: h });
    c.getContext("2d").drawImage(i, x, y, w, h, 0, 0, w, h);
    return c;
  }
  return { ready, image, illustration };
})();
