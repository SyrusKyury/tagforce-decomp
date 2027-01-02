/* The pack builder: a booster pack for the shop of the game (docs/features/F434/FEATURE.md). cards.js opens it and keeps what it makes.
 * The pack is a row of cards for each rarity, the best on top; the card in front and the search are card_table.js.
 *
 *   TFPackEditor.open(start, host)
 *   A card can be there in several rarities, once in each.
 *   start: { pack: a table of pack.toml or null, with its picture { type, bytes } if it has one, own: { card id: [rarity] }, isNew }
 *   host: { own() -> [{ id, name, rarity, extra, card, art }] the author's cards that can be in a pack, check(draft) -> why the game cannot sell it or null,
 *           save(draft), remove(), close() }
 *   draft: { pack: the table for pack.toml, own: { card id: [rarity] }, picture: PNG bytes or null }; own cards name their packs in their own card.toml
 *   TFPackEditor.toToml(pack) -> the text of pack.toml */
"use strict";
const TFPackEditor = (() => {
  const $ = (id) => document.getElementById(id);
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  const RARITIES = [["common", "Common"], ["rare", "Rare"], ["super-rare", "Super Rare"], ["ultra-rare", "Ultra Rare"], ["ultimate-rare", "Ultimate Rare"], ["secret-rare", "Secret Rare"], ["ghost-rare", "Ghost Rare"]], BEST = [...RARITIES].reverse(), SHORT = { common: "C", rare: "R", "super-rare": "SR", "ultra-rare": "UR", "ultimate-rare": "UtR", "secret-rare": "ScR", "ghost-rare": "GR" };
  const LABEL = Object.fromEntries(RARITIES), RANK = Object.fromEntries(RARITIES.map(([k], i) => [k, i]));
  const FROM_CARD = { common: "common", rare: "rare", super: "super-rare", ultra: "ultra-rare", ultimate: "ultimate-rare", secret: "secret-rare", ghost: "ghost-rare" };
  const ODDS = { common: 0, rare: 14, "super-rare": 4, "ultra-rare": 2, "ultimate-rare": 1, "secret-rare": 1, "ghost-rare": 1 };      // 20 packs of the game: 14 rare, 4 super, 2 ultra; the last three are not in its packs

  let host, start, picture = null, cards = [], dirty = false, dressed = false, into = "";   // cards: those of card_table.js with rarity; into: where the search puts them, "" for the rarity each card has
  const fusion = new Set((typeof TF_GAME_LISTS === "undefined" ? "" : TF_GAME_LISTS).split(/\r?\n/).map((l) => /^fusion (\d+)$/.exec(l)).filter(Boolean).map((m) => Number(m[1])));

  const quoted = (s) => JSON.stringify(String(s)).replace(/\u007f/g, "\\u007f");
  function toToml(pack) {
    const value = (v) => (typeof v === "string" ? quoted(v) : String(v)), lines = [];
    ["schema", "id", "name", "price", "slots", "message", "look", "replaces"].forEach((k) => { if (pack[k] !== undefined) { lines.push(k + " = " + value(pack[k])); } });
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
      ...(message ? { message } : {}), look: old.replaces || Number($("p-look").value), ...(old.replaces ? { replaces: old.replaces } : {}), rarity: odds() };
    const game = cards.filter((c) => c.own === null);
    if (game.length) { pack.game_card = game.map((c) => ({ number: c.number, rarity: c.rarity })); }
    return { pack, own: Object.fromEntries(cards.filter((c) => c.own !== null).map((c) => [c.own, raritiesOf(c.key)])), picture };
  }

  /* What no pack can be saved with. */
  const wrong = (now) => (!now.pack.name ? "Give the pack a name." : !(now.pack.price <= 65535) ? "The price is a number from 0 to 65535." : !(now.pack.slots >= 1 && now.pack.slots <= 10) ? "A pack has 1 to 10 cards."
    : TFPatch.packProblems(now.pack)[0] || null);
  /* Why the pack cannot be sold, in words for the author. */
  function problem(now) {
    const dead = RARITIES.find(([name]) => name !== "common" && count(name) && !(whole("p-odds-" + name) > 0));
    return wrong(now) || (dead ? `The odds of the ${dead[1]} cards must be at least 1, or the cards would never come out.` : host.check(now));
  }

  /* The rarities in which a card is in the pack, the best one first. */
  const raritiesOf = (key) => BEST.map(([k]) => k).filter((k) => has(key, k)), has = (key, rarity) => cards.some((c) => c.key === key && c.rarity === rarity), best = (key) => raritiesOf(key)[0];
  const percent = (x) => (x > 0 && x < 0.1 ? "under 0.1%" : (x >= 10 ? Math.round(x) : Math.round(x * 10) / 10) + "%");
  function show() {
    const now = draft(), why = problem(now), all = now.pack.rarity.reduce((n, r) => n + r.weight, 0), others = now.pack.slots - 1;
    $("p-state").className = "badge " + (why ? "bad" : "good");
    $("p-state").textContent = why ? "Not in the shop" : "Ready";
    $("p-why").textContent = why || "";
    const best = now.pack.rarity.map((r) => `${LABEL[r.name]} ${Math.round(r.weight * 100 / all)}%`).join(", ");
    $("p-best").textContent = cards.length ? `The best card of a pack: ${best}.` + (others > 0 ? ` The other ${others === 1 ? "one is" : others + " are"} Common.` : "") : "";
    $("p-count").textContent = RARITIES.filter(([k]) => count(k)).map(([k, label]) => `${count(k)} ${label}`).join(" · ");
    for (const [k] of RARITIES) {
      const n = count(k), row = now.pack.rarity.find((x) => x.name === k), share = n && row ? row.weight * 100 / all : 0, dead = k !== "common" && n && !row;
      $("p-n-" + k).textContent = n === 1 ? "1 card" : n + " cards";
      $("p-chance-" + k).className = dead ? "bad" : "muted";
      $("p-chance-" + k).textContent = dead ? "never comes out" : [share ? `in ${percent(share)} of the packs` + (n > 1 ? `, each card ${percent(share / n)}` : "") : "", k === "common" && n && others > 0 ? (others === 1 ? "the other card" : `the other ${others} cards`) + " of a pack" : ""].filter(Boolean).join(" · ");
    }
    $("p-what").textContent = `${Number.isNaN(now.pack.price) ? "?" : now.pack.price} DP · ${Number.isNaN(now.pack.slots) ? "?" : now.pack.slots} ${now.pack.slots === 1 ? "card" : "cards"} a pack`;
    T.steps();
    $("p-clear").disabled = !cards.length;
    $("p-open").disabled = Boolean(why);
    return why;
  }
  function changed() { dirty = true; delete $("p-cancel").dataset.sure; delete $("p-delete").dataset.sure; $("p-error").textContent = ""; show(); }

  // ---- the rarity a card has by itself: one of the game as its shop marks it (game_lists.txt), one of the author as he wrote on the card
  const itsOwn = (c) => (c.own === null ? TFFace.gameRarity(c.number) : FROM_CARD[c.rarity === undefined ? (host.own().find((x) => x.id === c.own) || {}).rarity : c.rarity]) || "common";

  // ---- the rows
  function put(card, rarity) {
    if (has(card.key, rarity)) { return; }
    T.change(() => { cards.push({ ...card, rarity }); }, `${card.name}: ${[rarity, ...raritiesOf(card.key)].map((k) => LABEL[k]).join(" and ")}.`);
  }
  /* From one row to another; one that is there already is not there twice. */
  function move(card, rarity) {
    if (card.rarity === rarity) { return; }
    T.change(() => { cards = cards.filter((c) => !(c.key === card.key && (c.rarity === card.rarity || c.rarity === rarity))); cards.push({ ...card, rarity }); }, `${card.name}: ${LABEL[rarity]}.`);
  }
  const toggle = (card, rarity) => { if (has(card.key, rarity)) { take(card.key, { rarity }); } else { put(T.card(card.key), rarity); } };
  const wanted = (card) => into || itsOwn(T.card(card.key));
  const add = (card) => { if (has(card.key, wanted(card))) { T.tell(`${card.name} is in the pack already: ${LABEL[wanted(card)]}. Choose another rarity to add it once more.`, true); } else { put(T.card(card.key), wanted(card)); } };
  function take(key, tile) { const c = cards.find((x) => x.key === key && (!tile || !tile.rarity || x.rarity === tile.rarity)); if (c) { T.change(() => { cards = cards.filter((x) => x !== c); }, `${c.name}, ${LABEL[c.rarity]}, taken out.`); } }
  function aim(rarity) {
    into = rarity;
    document.querySelectorAll("#pack [data-into]").forEach((b) => b.setAttribute("aria-pressed", String(b.dataset.into === rarity)));
    document.querySelectorAll("#p-table .p-row").forEach((e) => e.classList.toggle("aim", e.dataset.rarity === rarity));
  }
  const rowAt = (el) => el.closest && el.closest(".p-row");
  const T = TFCardTable("p", {
    section: $("pack"), extra: (c) => (c.own === null ? fusion.has(c.number) : c.extra), add, take, follow: true,
    controls: `<div class="p-rarities" role="group" aria-label="Rarity in this pack">${BEST.map(([k, l]) => `<button type="button" data-set="${k}" class="p-${k}">${l}</button>`).join("")}</div><button id="p-front-less" type="button" class="ghost">Take out</button>`,
    above: `<div class="p-into"><span>Add as</span><div role="group" aria-label="Rarity of the cards you add"><button type="button" data-into="" class="p-own" title="The rarity the card has in the game">As in the game</button>${BEST.map(([k, l]) => `<button type="button" data-into="${k}" class="p-${k}" title="${l}" aria-label="${l}">${SHORT[k]}</button>`).join("")}</div></div>`,
    hint: "Point at a card to read it. Two clicks, the right button or + put it in the pack with the rarity it has in the game, or the one you chose. Drag it from row to row to change its rarity. The buttons below the card in front, or the keys 1 to 7, put it in a second rarity too, or take it out of one.",
    badge: (key) => raritiesOf(key).map((k) => SHORT[k]).join(" "), closed: (c) => has(c.key, wanted(c)),
    counted: (c) => { const now = raritiesOf(c.key); document.querySelectorAll("#p-front [data-set]").forEach((b) => { b.setAttribute("aria-pressed", String(now.includes(b.dataset.set))); b.disabled = Boolean(c.gone) && !now.length; }); $("p-front-less").disabled = !now.length; },
    key: (e, card, inTable) => { const rarity = inTable && /^[1-7]$/.test(e.key) ? RARITIES[Number(e.key) - 1][0] : null; if (rarity) { toggle(card, rarity); } return Boolean(rarity); },
    over: (from, el) => { const row = rowAt(el); return row ? ["", row] : from.hit || $("p-table").contains(el) ? null : ["over-out", null]; },
    drop: (from, el) => { const row = rowAt(el); if (row) { (from.hit ? put : move)(from.card, row.dataset.rarity); } else { take(from.card.key, from.card); } },
    state: () => cards.map((c) => [c.key, c.rarity]),
    restore: (rows) => { cards = rows.map(([key, rarity]) => ({ ...T.card(key), rarity })); },
    draw: () => { cards.sort(T.inOrder); T.lay(RARITIES.map(([k, l]) => [$("p-cards-" + k), cards.filter((c) => c.rarity === k).map((c) => T.tile(c, `${c.name}, ${l}`))])); },
    changed: () => changed(), show: () => show(),
    file: (f, bring) => (/^image\//.test(f.type) ? choosePicture(f) : bring(f)),
    bring: (list) => several(list.map(([c]) => ({ ...c, rarity: wanted(c) }))),
  });
  /* Puts in those that are not there yet -> how many of them are in the pack now */
  function several(list) {
    const fresh = list.filter((c) => !has(c.key, c.rarity));
    T.change(() => { cards.push(...fresh); });
    return list.length;
  }

  let opening = 0;
  /* What a pack without a picture of its own shows on the page of the packs: its best card of the author. */
  async function coverOf() {
    const list = cards.filter((c) => c.own !== null).map((c) => host.own().find((x) => x.id === c.own)).filter((x) => x && x.art).sort((a, b) => RANK[best("own:" + b.id)] - RANK[best("own:" + a.id)] || b.card.atk - a.card.atk);
    if (!list.length) { return null; }
    const image = await createImageBitmap(new Blob([list[0].art.bytes], { type: list[0].art.type })), c = make("canvas", { width: 300, height: 600 }), k = Math.max(300 / image.width, 600 / image.height), g = c.getContext("2d");
    g.imageSmoothingQuality = "high";
    g.drawImage(image, (300 - k * image.width) / 2, (600 - k * image.height) / 2, k * image.width, k * image.height);
    return c;
  }
  // ---- a pack as the shop gives it: host_pack_open in platform/pc/packs.c
  function openPack() {
    const now = draft().pack, any = (list) => list[Math.floor(Math.random() * list.length)], all = now.rarity.reduce((n, r) => n + r.weight, 0);
    let at = Math.floor(Math.random() * all);
    const row = now.rarity.find((r) => { at -= r.weight; return at < 0; }), best = any(cards.filter((c) => c.rarity === row.name)), got = [best];
    while (got.length < now.slots) {
      const left = cards.filter((c) => !got.some((g) => g.key === c.key)), common = left.filter((c) => c.rarity === "common");
      got.push(any(common.length ? common : left));
    }
    $("p-opened-cards").replaceChildren(...[...got.slice(1), best].map((c) => make("figure", { className: "p-" + c.rarity }, Object.assign(T.tile(c, `${c.name}, ${LABEL[c.rarity]}`), { onclick: () => T.front(c) }), make("figcaption", { textContent: LABEL[c.rarity] }))));
    if (!$("p-opened").open) { $("p-opened").showModal(); }
    const now_ = ++opening, name = now.name, figures = [...$("p-opened-cards").children].map((e, i, l) => ({ e, tone: getComputedStyle(e).getPropertyValue("--tone"), best: i === l.length - 1 }));
    TFPackOpening.stop($("p-opened-show"));
    requestAnimationFrame(async () => {                    // of several in a row only the last one is seen
      if (now_ !== opening || !$("p-opened").open) { return; }
      if ($("p-opened-skip").checked) { return; }
      const front = picture ? GC.packCanvases(await createImageBitmap(new Blob([picture], { type: "image/png" })), 2).front : null, cover = front ? null : await coverOf().catch(() => null);
      if (now_ === opening && $("p-opened").open) { TFPackOpening.play($("p-opened-show"), { front, cover, name, hue: TFFace.hue(name), figures }); }
    });
  }

  // ---- a picture of the author's own
  const NAMES = { front: "The pack", box: "Front of the box", side: "Side of the box", icon: "On the shelf" };
  async function drawPicture() {
    const shown = picture;
    $("p-art-remove").hidden = !picture;
    const instead = (start.pack || {}).replaces;
    $("p-look").closest("label").hidden = Boolean(picture || instead);
    if (!picture) {
      $("p-art-view").replaceChildren();
      const real = instead && await TFDisc.packPicture(instead).catch(() => null);
      if (real && !picture && (start.pack || {}).replaces === instead) { real.setAttribute("role", "img"); real.setAttribute("aria-label", "The pack of the game"); $("p-art-view").replaceChildren(make("figure", {}, real, make("figcaption", { className: "muted", textContent: "As in the game" }))); }
      return;
    }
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
  function close() { dirty = false; if ($("p-opened").open) { $("p-opened").close(); } T.end(); host.close(); }
  function dress() {
    if (dressed) { return; }
    dressed = true;
    $("p-look").replaceChildren(...[1, 2, 3, 4].map((row) => make("optgroup", { label: "Row " + row }, ...Array.from({ length: 12 }, (_, i) => make("option", { value: (row - 1) * 12 + i + 1, textContent: `Row ${row}, pack ${i + 1}` })))));
    document.querySelectorAll("#pack [data-into]").forEach((b) => { b.onclick = () => aim(b.dataset.into); });
    document.querySelectorAll("#p-front [data-set]").forEach((b) => { b.onclick = () => { if (T.chosen()) { toggle(T.chosen(), b.dataset.set); } }; });
    $("p-front-less").onclick = () => { const c = T.chosen(); if (c && raritiesOf(c.key).length) { T.change(() => { cards = cards.filter((x) => x.key !== c.key); }, c.name + " taken out."); } };
    $("p-clear").onclick = () => T.change(() => { cards = []; }, "The pack is empty. Undo brings it back.");
    $("p-own").onclick = () => T.change(() => { cards = [...new Map(cards.map((c) => [c.key, { ...c, rarity: itsOwn(T.card(c.key)) }])).values()]; }, "Every card has the rarity of the game. Undo brings the others back.");
    $("p-open").onclick = $("p-opened-again").onclick = openPack;
    try { $("p-opened-skip").checked = localStorage.getItem("tf-pack-skip") === "1"; } catch (e) { /* this browser keeps nothing */ }
    $("p-opened-skip").onchange = (e) => { if (e.target.checked) { TFPackOpening.stop($("p-opened-show")); } try { localStorage.setItem("tf-pack-skip", e.target.checked ? "1" : "0"); } catch (x) { /* only until the page is closed */ } };
    $("p-opened-close").onclick = () => $("p-opened").close();
    $("p-opened").addEventListener("close", () => { opening++; TFPackOpening.stop($("p-opened-show")); });
    ["p-name", "p-price", "p-slots", "p-message", "p-look", ...RARITIES.map(([k]) => "p-odds-" + k)].forEach((id) => { $(id).oninput = $(id).onchange = changed; });
    $("p-art").onchange = (e) => { const f = e.target.files[0]; e.target.value = ""; choosePicture(f); };
    $("p-art-remove").onclick = () => { picture = null; $("p-art-note").textContent = ""; changed(); drawPicture(); };
    $("p-all").onclick = () => several(host.own().filter((c) => !raritiesOf("own:" + c.id).length).map((c) => ({ ...T.card("own:" + c.id), rarity: FROM_CARD[c.rarity] || "common" })));
    $("p-cancel").onclick = () => { if (!dirty || $("p-cancel").dataset.sure) { close(); } else { $("p-error").textContent = "Your changes are not saved. Press Close again to drop them."; $("p-cancel").dataset.sure = "1"; } };
    $("p-delete").onclick = async () => {
      if (!$("p-delete").dataset.sure) { $("p-error").textContent = (start.pack || {}).replaces ? "Press Undo the changes again: the pack will be as the game has it." : "Press Delete pack again to delete it. Its cards stay."; $("p-delete").dataset.sure = "1"; return; }
      try { await host.remove(); close(); } catch (e) { $("p-error").textContent = e.message || String(e); }
    };
    $("p-form").onsubmit = async (e) => {
      e.preventDefault();
      const now = draft(), why = wrong(now);
      if (why) { $("p-error").textContent = "Not saved. " + why; $("p-settings").open = Boolean(now.pack.name); return; }     // one without cards can be saved and finished later
      try { await host.save(now); close(); } catch (error) { $("p-error").textContent = error.message || String(error); }
    };
    addEventListener("beforeunload", (e) => { if (dirty) { e.preventDefault(); } });
  }
  function open(what, newHost) {
    host = newHost;
    start = what;
    T.begin(host.own());
    dress();
    const pack = start.pack || {}, weights = Object.fromEntries((pack.rarity || []).map((r) => [r.name, r.weight]));
    cards = [...Object.entries(start.own).flatMap(([id, list]) => list.map((rarity) => ({ ...T.card("own:" + id), rarity }))), ...(pack.game_card || []).map((c) => ({ ...T.card("game:" + c.number), rarity: c.rarity }))];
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
    $("p-error").textContent = "";
    $("p-all").hidden = !host.own().length;
    $("p-delete").hidden = start.isNew;
    $("p-delete").textContent = pack.replaces ? "Undo the changes" : "Delete pack";
    $("p-instead").hidden = !pack.replaces; $("p-page").hidden = Boolean(pack.replaces);
    if (pack.replaces) { $("p-instead").textContent = `Pack ${pack.replaces} of the game. It stands where it stood, and is unlocked and sold out as before; its cards, their rarities, the odds, the name, the price and the picture are as you leave them here.`; }
    delete $("p-cancel").dataset.sure;
    delete $("p-delete").dataset.sure;
    aim("");
    T.begun(cards.length ? "table" : "search");
    show();
    dirty = false;
    if (start.isNew && !pack.replaces) { $("p-name").focus({ preventScroll: true }); }
  }
  /* A pack of the disc (TFDisc.packs) as a table of pack.toml. The best card is a Rare one 14 times out of 20, a Super 4 and an Ultra 2; what has no such cards counts for the next lower rarity (shop_pack_open). */
  function ofGame(p) {
    const weight = [0, 14, 4, 2];
    for (let k = 3; k > 0; k--) { if (!p.list[k].length) { weight[k - 1] += weight[k]; weight[k] = 0; } }
    return { schema: 1, name: p.name.slice(0, 40), price: p.price, slots: p.slots, ...(p.message ? { message: p.message.slice(0, 120) } : {}), look: p.number, replaces: p.number, rarity: weight.map((w, k) => ({ name: RARITIES[k][0], weight: w })).filter((r) => r.weight && p.list[RANK[r.name]].length),
      game_card: p.list.flatMap((l, k) => [...new Set(l)].map((number) => ({ number, rarity: RARITIES[k][0] }))) };
  }
  return { open, toToml, ofGame };
})();
