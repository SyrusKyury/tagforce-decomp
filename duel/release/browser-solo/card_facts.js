/* TFFacts: texts, values and passwords of the cards of the game, from the card database of https://ygoprodeck.com (its API gives data to other programs,
 * asks them to keep it and to ask rarely; its pictures are not used: web_art.js). A card is found by its number in Konami's database, which the game uses too.
 *
 *   TFFacts.load(numbers, again) -> { cards: Map(number -> card), byPassword: Map(password -> number) }, or null when they cannot be had
 *      card: { number, name, description, head, atk, def, password, ability, token, scripts }, as the page decodes a card of its own (head: compile_catalog.js)
 *   TFFacts.rows(answers, numbers) -> what is kept: [[number, name, text, head, atk, def, ability, passwords]]        TFFacts.open(rows) -> as load
 *
 * They are asked for once in 30 days and kept in a database of this page. Texts and values are those of today: the game's can differ. */
"use strict";
const TFFacts = (() => {
  const HOME = (typeof TF_FACTS_URL === "string" && new URL(TF_FACTS_URL, location.href).href) || "https://db.ygoprodeck.com/api/v7/cardinfo.php", VERSION = 1, DAYS = 30;
  // the game is from 2006: only cards that had come out by then, so that the answer is a small part of the whole
  const DATES = ["ocg", "tcg"].map((region) => `?misc=yes&startdate=1998-01-01&enddate=2007-12-31&dateregion=${region}`), ALL = "?misc=yes";
  const SUBTYPES = ["normal", "continuous", "equip", "field", "quickplay", "ritual", "counter"];
  const letters = (s) => String(s || "").toLowerCase().replace(/[^a-z]/g, "");
  const code = (table, name) => Number(Object.keys(table).find((k) => letters(table[k]) === letters(name)) || 0);

  function row(c, number) {
    const kind = String(c.type || ""), words = kind + " " + (c.typeline || []).join(" "), frame = letters(c.frameType), t = TFCompile.tables;
    const spell = /spell/i.test(kind), trap = /trap/i.test(kind), stat = (n) => (typeof n === "number" && n >= 0 ? n : -1), ability = (/\b(toon|spirit|union)\b/i.exec(words) || [""])[0].toLowerCase();
    const effect = frame === "effect" || /effect|flip/i.test(words) || Boolean(ability) || Boolean(c.misc_info[0].has_effect && frame !== "normal");
    const head = spell || trap ? [spell ? 2 : 3, Math.max(0, SUBTYPES.indexOf(letters(c.race))), 0, 0, 0, 0, 0, 0]
      : [1, 0, code(t.RACE, c.race), code(t.ATTRIBUTE, c.attribute), Number(c.level) || 0, (effect ? 1 : 0) | (frame === "fusion" ? 2 : 0) | (frame === "ritual" ? 4 : 0), 0, 0];
    return [number, String(c.name || ""), String(c.desc || ""), head, head[0] === 1 ? stat(c.atk) : 0, head[0] === 1 ? stat(c.def) : 0, ability, [...new Set([c.id, ...(c.card_images || []).map((i) => i.id)].filter(Number.isInteger))]];
  }
  function rows(answers, numbers) {
    const want = new Set(numbers), out = new Map();
    for (const answer of answers) {
      for (const c of (answer && Array.isArray(answer.data) ? answer.data : [])) {
        const number = c.misc_info && c.misc_info[0] && Number(c.misc_info[0].konami_id);
        if (want.has(number) && !out.has(number) && !/token/i.test(c.type || "")) { out.set(number, row(c, number)); }
      }
    }
    return [...out.values()];
  }
  function open(kept) {
    const cards = new Map(), byPassword = new Map();
    for (const [number, name, description, head, atk, def, ability, passwords] of kept) {
      cards.set(number, { number, name, description, head, atk, def, ability, password: passwords[0] || 0, token: false, scripts: [] });
      passwords.forEach((p) => { if (!byPassword.has(p)) { byPassword.set(p, number); } });
    }
    return { cards, byPassword };
  }

  function store(mode, work) {
    return new Promise((resolve, reject) => {
      const request = indexedDB.open("tagforce-facts", 1);
      request.onupgradeneeded = () => request.result.createObjectStore("facts");
      request.onerror = () => reject(request.error);
      request.onsuccess = () => {
        const db = request.result, t = db.transaction("facts", mode), r = work(t.objectStore("facts"));
        t.oncomplete = () => { db.close(); resolve(r.result); };
        t.onerror = t.onabort = () => { db.close(); reject(t.error); };
      };
    });
  }
  async function ask(query) {
    const answer = await fetch(HOME + query, { credentials: "omit", referrerPolicy: "no-referrer", signal: AbortSignal.timeout(90000) });
    if (!answer.ok) { throw new Error(String(answer.status)); }
    return answer.json();
  }
  async function read(numbers) {
    let kept = null;
    try { kept = await store("readonly", (s) => s.get("cards")); } catch (e) { /* a browser that keeps nothing */ }
    if (!kept || kept.home !== HOME || kept.version !== VERSION) { kept = null; }
    if (kept && Date.now() - kept.at < DAYS * 864e5) { return open(kept.rows); }
    try {
      const got = await Promise.allSettled(DATES.map(ask));
      let now = rows(got.map((g) => g.value), numbers);
      if (!now.length) { now = rows([await ask(ALL)], numbers); }
      if (!now.length) { throw new Error("none of the cards"); }
      if (got.every((g) => g.status === "fulfilled")) { store("readwrite", (s) => s.put({ home: HOME, version: VERSION, at: Date.now(), rows: now }, "cards")).catch(() => {}); }     // half an answer is not kept
      return open(now);
    } catch (e) { return kept ? open(kept.rows) : null; }
  }
  let asked = null;
  function load(numbers, again) {
    if (!asked || again) { asked = read(numbers); }
    return asked;
  }
  return { load, rows, open };
})();
if (typeof module !== "undefined" && module.exports) { module.exports = TFFacts; }
