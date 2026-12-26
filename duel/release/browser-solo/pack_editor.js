/* The form of a booster pack for the shop of the game (docs/features/F434/FEATURE.md). cards.js opens it and keeps what it makes.
 *
 *   TFPackEditor.open(start, host)
 *   start: { pack: a table of pack.toml or null, with its picture { type, bytes } if it has one, own: { card id: rarity }, isNew }
 *   host: { own() -> [{ id, name, rarity }] the author's cards that can be in a pack, check(draft) -> why the game cannot sell it or null,
 *           save(draft), remove(), close() }
 *   draft: { pack: the table for pack.toml, own: { card id: rarity }, picture: PNG bytes or null }; own cards name their packs in their own card.toml
 *   TFPackEditor.toToml(pack) -> the text of pack.toml */
"use strict";
const TFPackEditor = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const RARITIES = [["common", "Common"], ["rare", "Rare"], ["super-rare", "Super Rare"], ["ultra-rare", "Ultra Rare"]];
  const FROM_CARD = { common: "common", rare: "rare", super: "super-rare", ultra: "ultra-rare" };
  const ODDS = { common: 0, rare: 14, "super-rare": 4, "ultra-rare": 2 };      // 20 packs of the game: 14 rare, 4 super, 2 ultra
  const GAME = new Map(typeof TF_GAME_CARDS === "undefined" ? [] : TF_GAME_CARDS);
  const now = (number) => (typeof TF_GAME_MOVED !== "undefined" && TF_GAME_MOVED[number]) || number;      // the number of the disc for one the list had wrong
  const HIGHEST = 6957, SHOWN = 40;

  let host, start, picture = null, cards = [], dirty = false, found = new Map(), dressed = false;   // cards: [{ key, name, own: id or null, number, rarity }]

  const quoted = (s) => JSON.stringify(String(s)).replace(/\u007f/g, "\\u007f");
  function toToml(pack) {
    const value = (v) => (typeof v === "string" ? quoted(v) : String(v)), lines = [];
    ["schema", "id", "name", "price", "slots", "message", "look"].forEach((k) => { if (pack[k] !== undefined) { lines.push(k + " = " + value(pack[k])); } });
    ["rarity", "game_card"].forEach((k) => (pack[k] || []).forEach((row) => { lines.push("", `[[${k}]]`, ...Object.keys(row).map((x) => x + " = " + value(row[x]))); }));
    return lines.join("\n") + "\n";
  }

  const whole = (id) => (/^\d+$/.test($(id).value.trim()) ? Number($(id).value) : NaN);
  const count = (rarity) => cards.filter((c) => c.rarity === rarity).length;
  /* The odds that count: those of rarities that the pack has. Without any of them the best card is a Common one. */
  function odds() {
    const rows = RARITIES.map(([name]) => ({ name, weight: whole("p-odds-" + name) || 0 })).filter((r) => r.weight > 0 && count(r.name));
    return rows.length ? rows : [{ name: "common", weight: 1 }];
  }
  function draft() {
    const old = start.pack || {}, message = $("p-message").value.trim();
    const pack = { ...(old.schema ? { schema: old.schema } : {}), id: old.id || "custom." + TFWriter.slug($("p-name").value.trim() || "pack"), name: $("p-name").value.trim(), price: whole("p-price"), slots: whole("p-slots"),
      ...(message ? { message } : {}), look: Number($("p-look").value), rarity: odds() };
    const game = cards.filter((c) => c.own === null);
    if (game.length) { pack.game_card = game.map((c) => ({ number: c.number, rarity: c.rarity })); }
    return { pack, own: Object.fromEntries(cards.filter((c) => c.own !== null).map((c) => [c.own, c.rarity])), picture };
  }

  /* What no pack can be saved with. */
  const wrong = (now) => (!now.pack.name ? "Give the pack a name." : !(now.pack.price <= 65535) ? "The price is a number from 0 to 65535." : !(now.pack.slots >= 1 && now.pack.slots <= 10) ? "A pack has 1 to 10 cards."
    : TFPatch.packProblems(now.pack)[0] || null);
  /* Why the pack cannot be sold, in words for the author. */
  function problem(now) {
    const dead = RARITIES.find(([name]) => name !== "common" && count(name) && !(whole("p-odds-" + name) > 0));
    return wrong(now) || (dead ? `The odds of the ${dead[1]} cards must be at least 1, or the cards would never come out.` : host.check(now));
  }

  function show() {
    const now = draft(), why = problem(now), all = now.pack.rarity.reduce((n, r) => n + r.weight, 0);
    $("p-state").className = "badge " + (why ? "bad" : "good");
    $("p-state").textContent = why ? "Not in the shop" : "Ready";
    $("p-why").textContent = why || "";
    const best = now.pack.rarity.map((r) => `${RARITIES.find(([k]) => k === r.name)[1]} ${Math.round(r.weight * 100 / all)}%`).join(", ");
    $("p-best").textContent = cards.length ? `The best card of a pack: ${best}.` + (now.pack.slots > 1 ? ` The other ${now.pack.slots === 2 ? "one is" : now.pack.slots - 1 + " are"} Common.` : "") : "";
    $("p-count").textContent = cards.length ? RARITIES.filter(([k]) => count(k)).map(([k, label]) => `${count(k)} ${label}`).join(" · ") : "No cards yet. Search one above.";
    return why;
  }
  function changed() { dirty = true; delete $("p-cancel").dataset.sure; delete $("p-delete").dataset.sure; $("p-error").textContent = ""; show(); }

  function drawCards() {
    const rank = (c) => RARITIES.findIndex(([k]) => k === c.rarity);
    cards.sort((a, b) => rank(b) - rank(a) || a.name.localeCompare(b.name));
    $("p-cards").replaceChildren(...cards.map((c) => {
      const rarity = make("select", { onchange: () => { c.rarity = rarity.value; drawCards(); changed(); } }, ...RARITIES.map(([value, label]) => make("option", { value, selected: value === c.rarity, textContent: label })));
      rarity.setAttribute("aria-label", "Rarity of " + c.name);
      const drop = make("button", { type: "button", className: "ghost drop", textContent: "×", onclick: () => { cards = cards.filter((x) => x !== c); drawCards(); changed(); } });
      drop.setAttribute("aria-label", "Take out " + c.name);
      const li = make("li", {}, make("span", {}, c.name, make("span", { className: "muted", textContent: c.own === null ? "Card of the game, " + c.number : c.gone ? "Yours, but not in a patch that is on" : "Yours" })), rarity, drop);
      li.dataset.key = c.key;
      return li;
    }));
  }

  // ---- adding cards
  const ownKey = (id) => "own:" + id, gameKey = (n) => "game:" + n;
  const ofGame = (listed, rarity = "common") => { const number = now(listed); return { key: gameKey(number), name: GAME.get(number) || "Card " + number, own: null, number, rarity }; };
  const ofMine = (c, rarity) => ({ key: ownKey(c.id), name: c.name, own: c.id, rarity: rarity || FROM_CARD[c.rarity] || "common" });
  function find(typed) {
    const words = typed.trim().toLowerCase(), has = new Set(cards.map((c) => c.key)), fits = (name) => name.toLowerCase().includes(words), first = (a, b) => b[0].toLowerCase().startsWith(words) - a[0].toLowerCase().startsWith(words);
    const mine = host.own().filter((c) => !has.has(ownKey(c.id)) && fits(c.name)).map((c) => [c.name, "yours", ofMine(c)]);
    const game = words.length < 2 ? [] : [...GAME].filter(([n, name]) => !has.has(gameKey(n)) && (fits(name) || String(n) === words)).map(([n, name]) => [name, "the game's, " + n, ofGame(n)]);
    if (/^\d{4}$/.test(words) && Number(words) >= 4007 && Number(words) <= HIGHEST && !GAME.has(Number(words)) && !has.has(gameKey(Number(words)))) { game.push(["Card " + words, "the game's", ofGame(Number(words))]); }
    found = new Map();
    return [...mine.sort(first), ...game.sort(first)].slice(0, SHOWN).map(([name, where, card]) => {
      const label = found.has(name) ? `${name} (${where})` : name;           // two cards can have the same name
      found.set(label, card);
      return [label, where];
    });
  }
  function put(list) {
    const has = new Set(cards.map((c) => c.key)), fresh = list.filter((c) => !has.has(c.key));
    cards.push(...fresh);
    drawCards();
    if (fresh.length) { changed(); }
  }

  // ---- a picture of the author's own
  const NAMES = { front: "The pack", box: "Front of the box", side: "Side of the box", icon: "On the shelf" };
  async function drawPicture() {
    const shown = picture;
    $("p-art-remove").hidden = !picture;
    $("p-look").closest("label").hidden = Boolean(picture);
    if (!picture) { $("p-art-view").replaceChildren(); return; }
    const image = await createImageBitmap(new Blob([picture], { type: "image/png" })), all = GC.packCanvases(image);
    if (picture !== shown) { return; }
    const small = make("canvas", { width: 20, height: 40 });
    small.getContext("2d").drawImage(all.icon, 0, 0);
    all.icon = small;
    $("p-art-view").replaceChildren(...["front", "box", "side", "icon"].map((k) => { all[k].setAttribute("role", "img"); all[k].setAttribute("aria-label", NAMES[k]); return make("figure", {}, all[k], make("figcaption", { className: "muted", textContent: NAMES[k] })); }));
  }
  /* A picture that came with the patch: the editor keeps PNG. */
  async function pngOf(p) {
    if (p.type === "image/png") { return p.bytes; }
    try {
      const image = await createImageBitmap(new Blob([p.bytes], { type: p.type })), c = make("canvas", { width: image.width, height: image.height });
      c.getContext("2d").drawImage(image, 0, 0);
      return new Uint8Array(await (await new Promise((done) => c.toBlob(done, "image/png"))).arrayBuffer());
    } catch (e) { return null; }
  }
  /* Kept as a PNG of 512 x 1024: the middle of the picture, twice as high as wide. */
  async function choosePicture(file) {
    let image;
    if (!file) { return; }
    try { image = await createImageBitmap(file); } catch (e) { $("p-art-note").textContent = "This file is not a picture the browser can read."; return; }
    const h = Math.min(image.height, image.width * 2), w = h / 2, c = make("canvas", { width: 512, height: 1024 }), g = c.getContext("2d");
    g.fillStyle = "#fff"; g.fillRect(0, 0, 512, 1024);
    g.imageSmoothingQuality = "high";
    g.drawImage(image, (image.width - w) / 2, (image.height - h) / 2, w, h, 0, 0, 512, 1024);
    picture = new Uint8Array(await (await new Promise((done) => c.toBlob(done, "image/png"))).arrayBuffer());
    $("p-art-note").textContent = Math.abs(image.height / image.width - 2) > 0.02 ? "Only the middle of the picture is used: a pack is twice as high as wide." : "";
    changed();
    await drawPicture();
  }

  // ---- the form
  function close() { dirty = false; $("pack").hidden = true; host.close(); }
  function dress() {
    if (dressed) { return; }
    dressed = true;
    $("p-look").replaceChildren(...[1, 2, 3, 4].map((row) => make("optgroup", { label: "Row " + row }, ...Array.from({ length: 12 }, (_, i) => make("option", { value: (row - 1) * 12 + i + 1, textContent: `Row ${row}, pack ${i + 1}` })))));
    const search = $("p-search");
    search.closest(".combo").append(TFEditor.suggest(search, false, () => {
      const card = found.get(search.value);
      if (card) { search.value = ""; put([card]); }
    }, { label: "Cards", find }));
    ["p-name", "p-price", "p-slots", "p-message", "p-look", ...RARITIES.map(([k]) => "p-odds-" + k)].forEach((id) => { $(id).oninput = $(id).onchange = changed; });
    $("p-art").onchange = (e) => { const f = e.target.files[0]; e.target.value = ""; choosePicture(f); };
    $("p-art-remove").onclick = () => { picture = null; $("p-art-note").textContent = ""; changed(); drawPicture(); };
    $("p-all").onclick = () => put(host.own().map((c) => ofMine(c)));
    $("p-cancel").onclick = () => { if (!dirty || $("p-cancel").dataset.sure) { close(); } else { $("p-error").textContent = "Your changes are not saved. Press Cancel again to drop them."; $("p-cancel").dataset.sure = "1"; } };
    $("p-delete").onclick = async () => {
      if (!$("p-delete").dataset.sure) { $("p-error").textContent = "Press Delete pack again to delete it. Its cards stay."; $("p-delete").dataset.sure = "1"; return; }
      try { await host.remove(); close(); } catch (e) { $("p-error").textContent = e.message || String(e); }
    };
    $("p-form").onsubmit = async (e) => {
      e.preventDefault();
      const now = draft(), why = wrong(now);
      if (why) { $("p-error").textContent = "Not saved. " + why; return; }     // one without cards can be saved and finished later
      try { await host.save(now); close(); } catch (error) { $("p-error").textContent = error.message || String(error); }
    };
    addEventListener("beforeunload", (e) => { if (dirty) { e.preventDefault(); } });
  }
  function open(what, newHost) {
    host = newHost;
    start = what;
    dress();
    const pack = start.pack || {}, mine = new Map(host.own().map((c) => [c.id, c])), weights = Object.fromEntries((pack.rarity || []).map((r) => [r.name, r.weight]));
    cards = [...Object.entries(start.own).map(([id, rarity]) => (mine.has(id) ? ofMine(mine.get(id), rarity) : { ...ofMine({ id, name: id }, rarity), gone: true })), ...(pack.game_card || []).map((c) => ofGame(c.number, c.rarity))];
    $("h-pack").textContent = start.isNew ? "New booster pack" : "Edit booster pack";
    $("p-name").value = pack.name || "";
    $("p-price").value = pack.price === undefined ? 150 : pack.price;
    $("p-slots").value = pack.slots === undefined ? 5 : pack.slots;
    $("p-message").value = pack.message || "";
    $("p-look").value = String(pack.look || 1);
    picture = null;
    $("p-art-note").textContent = "";
    drawPicture();
    if (pack.picture) { const mine = start; pngOf(pack.picture).then((bytes) => { if (start === mine && bytes) { picture = bytes; drawPicture(); } }); }
    const onlyCommon = Object.keys(weights).length === 1 && weights.common && !cards.some((c) => c.rarity !== "common");      // written when there was nothing better
    RARITIES.forEach(([k]) => { $("p-odds-" + k).value = onlyCommon || weights[k] === undefined ? ODDS[k] : weights[k]; });
    $("p-search").value = $("p-error").textContent = "";
    $("p-all").hidden = !mine.size;
    $("p-delete").hidden = start.isNew;
    delete $("p-cancel").dataset.sure;
    delete $("p-delete").dataset.sure;
    $("pack").hidden = false;
    drawCards();
    show();
    dirty = false;
    window.scrollTo(0, 0);
    $("p-name").focus({ preventScroll: true });
  }
  return { open, toToml };
})();
