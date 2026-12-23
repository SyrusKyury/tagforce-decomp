/* TFLua: a text field for card scripts with colors, line numbers, suggestions while typing, help on hover and the arguments of a call.
 *
 *   TFLua.create({ value, label, change(text), names(type) })  -> { element, area, problem(line, text) }
 *   TFLua.show(text)   -> an element with the colored text
 *     area      the textarea itself: what it holds is the script. The colored text lies behind it and is only drawn
 *     problem   marks a line (0 = none) with a message
 *
 * What there is to suggest and explain comes from duel/lua/api: lua_api.json (TF_LUA_API) read by lua_assist.js. Nothing here names a function. */
"use strict";
const TFLua = (() => {
  const make = (tag, className, ...kids) => { const e = document.createElement(tag); e.className = className; e.append(...kids); return e; };
  const REFERENCE = "https://syruskyury.github.io/tagforce-decomp/lua/#", INDENT = "    ";
  let next = 0;

  /* Text with `code` in it. */
  function prose(tag, className, text) {
    const e = make(tag, className);
    text.split(/`([^`]+)`/).forEach((part, i) => { if (part) { e.append(i % 2 ? make("code", "", part) : part); } });
    return e;
  }
  function describe(assist, doc, active) {
    const box = make("div", "lua-doc"), code = make("div", "lua-code");
    assist.tokens(doc.code).forEach((t) => code.append(make("span", "t-" + t.kind, t.text)));
    box.append(code);
    if (doc.text) { box.append(prose("p", "", doc.text)); }
    if (doc.facts.length) {
      const list = make("dl", "");
      doc.facts.forEach(([name, text], i) => { const dt = make("dt", i === active ? "now" : "", name); list.append(dt, prose("dd", i === active ? "now" : "", text)); });
      box.append(list);
    }
    if (doc.rules.length && active === undefined) { const list = make("ul", ""); doc.rules.forEach((r) => list.append(prose("li", "", r))); box.append(list); }
    if (doc.link && active === undefined) { const a = make("a", "", "Reference"); a.href = REFERENCE + doc.link; a.target = "_blank"; a.rel = "noopener"; box.append(a); }
    return box;
  }

  /* The same colors for a script that is only shown. */
  function show(text) {
    const pre = make("pre", "lua-shown");
    TFLuaAssist(TF_LUA_API, () => []).tokens(text).forEach((t) => pre.append(t.kind === "space" ? t.text : make("span", "t-" + t.kind, t.text)));
    return pre;
  }

  function create({ value, label, change, names }) {
    const assist = TFLuaAssist(TF_LUA_API, names);
    const area = make("textarea", ""), paint = make("pre", "lua-paint"), gutter = make("div", "lua-gutter"), list = make("ul", "lua-list"), side = make("div", "lua-side"), pop = make("div", "lua-pop", list, side), tip = make("div", "lua-tip"), hint = make("div", "lua-tip lua-call");
    const text = make("div", "lua-text", paint, area), element = make("div", "lua", gutter, text, pop, tip, hint), id = "lua-" + next++;
    let shown = null, at = 0, wrong = [0, ""], timer = 0, asked = false, leave = false, hovered = "";
    Object.assign(area, { value, spellcheck: false, wrap: "off", autocomplete: "off" });
    list.id = id;
    list.setAttribute("role", "listbox");
    paint.setAttribute("aria-hidden", "true");
    gutter.setAttribute("aria-hidden", "true");
    Object.entries({ "aria-label": label, autocapitalize: "off", autocorrect: "off", role: "combobox", "aria-multiline": "true", "aria-autocomplete": "list", "aria-expanded": "false", "aria-controls": id }).forEach(([k, v]) => area.setAttribute(k, v));
    pop.hidden = tip.hidden = hint.hidden = true;

    // ---- drawing
    function draw() {
      const lines = area.value.split("\n").length;
      paint.replaceChildren(...assist.tokens(area.value).map((t) => (t.kind === "space" ? t.text : make("span", "t-" + t.kind, t.text))), "\n");
      gutter.replaceChildren(...Array.from({ length: lines }, (_, i) => make("span", i + 1 === wrong[0] ? "wrong" : "", String(i + 1))));
      area.rows = Math.max(6, lines);
      if (wrong[0]) { const mark = make("i", "lua-wrong"); mark.style.top = `calc(var(--line) * ${wrong[0] - 1})`; paint.append(mark); }
      follow();
    }
    function follow() { paint.style.transform = `translateX(${-area.scrollLeft}px)`; }
    /* The text is monospaced and never wraps, so a place in it is a line and a column. */
    function measure() {
      const style = getComputedStyle(area), m = make("span", "", "0".repeat(100));
      m.style.cssText = "position:absolute;visibility:hidden";
      paint.append(m);
      const w = m.getBoundingClientRect().width / 100;
      m.remove();
      return { w, h: parseFloat(style.lineHeight), x: parseFloat(style.paddingLeft), y: parseFloat(style.paddingTop) };
    }
    /* Puts a box under (or above) a place in the text, inside the window. */
    function place(box, index, above) {
      const m = measure(), lines = area.value.slice(0, index).split("\n"), field = text.offsetLeft;
      const left = field + m.x + lines[lines.length - 1].length * m.w - area.scrollLeft, top = m.y + (lines.length - 1) * m.h;
      box.hidden = false;
      const outer = element.getBoundingClientRect(), size = box.getBoundingClientRect(), space = document.documentElement.clientWidth - 12;
      box.style.left = Math.max(12 - outer.left, Math.min(left, space - outer.left - size.width)) + "px";
      const up = above ? outer.top + top - size.height - 6 > 60 : outer.top + top + m.h + size.height > innerHeight && outer.top + top - size.height > 60;
      box.style.top = (up ? top - size.height - 6 : top + m.h + 4) + "px";
    }

    // ---- changing the text: as typing, so that Undo knows it
    function put(from, to, insert) {
      const cursor = insert.indexOf("|"), plain = insert.replace("|", "");
      area.setSelectionRange(from, to);
      if (!document.execCommand("insertText", false, plain)) { area.setRangeText(plain, from, to, "end"); area.dispatchEvent(new Event("input", { bubbles: true })); }
      if (cursor >= 0) { area.setSelectionRange(from + cursor, from + cursor); }
    }
    const indentAt = (index) => /^[ ]*/.exec(area.value.slice(area.value.lastIndexOf("\n", index - 1) + 1))[0];

    // ---- suggestions
    function close() { pop.hidden = true; shown = null; asked = false; area.setAttribute("aria-expanded", "false"); area.removeAttribute("aria-activedescendant"); }
    function mark(n) {
      at = n;
      [...list.children].forEach((o, i) => o.setAttribute("aria-selected", String(i === at)));
      area.setAttribute("aria-activedescendant", list.children[at].id);
      list.children[at].scrollIntoView({ block: "nearest" });
      const { doc } = shown.items[at];
      side.replaceChildren(...(doc ? [describe(assist, doc)] : []));
      side.hidden = !doc;
    }
    function suggest(force) {
      const found = area.selectionStart === area.selectionEnd ? assist.complete(area.value, area.selectionStart) : { items: [] };
      if (!found.items.length || !(force || asked || found.eager)) { close(); return; }
      shown = found;
      asked = asked || force;
      hideTip();
      list.replaceChildren(...found.items.slice(0, 60).map((x, i) => {
        const o = make("li", "", make("b", "", x.label), make("span", "", x.note || ""));
        o.id = id + "-" + i;
        o.setAttribute("role", "option");
        o.onpointerdown = (e) => { e.preventDefault(); take(i); };
        return o;
      }));
      area.setAttribute("aria-expanded", "true");
      mark(0);
      place(pop, found.from, false);
    }
    function take(n) {
      const { from, to, items } = shown, pad = indentAt(from), insert = items[n].insert.replace(/\n/g, "\n" + pad);
      close();
      put(from, to, insert);
      suggest(false);                                  // what can follow, for example a value after "zone = "
      help();
    }

    // ---- help
    function hideTip() { tip.hidden = true; hovered = ""; clearTimeout(timer); }
    function help() {
      const call = pop.hidden && assist.call(area.value, area.selectionStart);
      hint.hidden = !call;
      if (call) { hint.replaceChildren(describe(assist, { ...call.doc, text: "" }, call.active)); place(hint, area.selectionStart, true); }
    }
    area.addEventListener("pointermove", (e) => {
      if (e.pointerType === "touch" || e.buttons) { return; }
      const m = measure(), box = area.getBoundingClientRect(), row = Math.floor((e.clientY - box.top - m.y) / m.h), column = Math.floor((e.clientX - box.left - m.x + area.scrollLeft) / m.w);
      const lines = area.value.split("\n"), inside = row >= 0 && row < lines.length && column >= 0 && column < lines[row].length, index = lines.slice(0, row).reduce((n, l) => n + l.length + 1, 0) + column;
      const found = inside && pop.hidden ? assist.hover(area.value, index) : null, bad = row + 1 === wrong[0] && inside ? wrong[1] : "";
      const key = found || bad ? (found ? found.from : "") + "/" + bad : "";
      if (key === hovered) { return; }
      clearTimeout(timer);
      if (!key) { timer = setTimeout(hideTip, 250); return; }
      timer = setTimeout(() => {
        hovered = key;
        tip.replaceChildren(...(bad ? [make("p", "lua-bad", bad)] : []), ...(found ? [describe(assist, found.doc)] : []));
        hint.hidden = true;
        place(tip, found ? found.from : index, false);
      }, 350);
    });
    area.addEventListener("pointerleave", () => { clearTimeout(timer); timer = setTimeout(hideTip, 250); });
    tip.addEventListener("pointerenter", () => clearTimeout(timer));
    tip.addEventListener("pointerleave", hideTip);

    // ---- keys
    area.addEventListener("keydown", (e) => {
      if (e.isComposing) { return; }
      const { key } = e, open = !pop.hidden, start = area.selectionStart, end = area.selectionEnd;
      if ((e.ctrlKey || e.metaKey) && key === " ") { e.preventDefault(); suggest(true); return; }
      if (open && (key === "ArrowDown" || key === "ArrowUp")) { e.preventDefault(); const n = list.children.length; mark((at + (key === "ArrowDown" ? 1 : n - 1)) % n); return; }
      if (open && (key === "Enter" || key === "Tab") && !e.shiftKey) { e.preventDefault(); take(at); return; }
      if ((key === "," || key === '"') && start === end && area.value[start] === key && (key === "," || (area.value.slice(area.value.lastIndexOf("\n", start - 1) + 1, start).split('"').length % 2 === 0))) { e.preventDefault(); close(); area.setSelectionRange(start + 1, start + 1); return; }      // the one a suggestion wrote
      if (key === "Escape") { if (open || !tip.hidden || !hint.hidden) { e.preventDefault(); } close(); hideTip(); hint.hidden = true; leave = true; return; }      // then Tab goes to the next field
      if (key === "Tab" && !leave) {
        e.preventDefault();
        const first = area.value.lastIndexOf("\n", start - 1) + 1, block = area.value.slice(first, end);
        if (e.shiftKey || block.includes("\n")) {
          const moved = block.replace(e.shiftKey ? /^ {1,4}/gm : /^(?=.)/gm, e.shiftKey ? "" : INDENT);
          if (moved !== block) { put(first, end, moved.replace("|", "|")); if (block.includes("\n")) { area.setSelectionRange(first, first + moved.length); } }
        } else { put(start, end, INDENT.slice((start - first) % 4)); }
      } else if (key === "Enter" && !e.ctrlKey && !e.metaKey) {
        e.preventDefault();
        const line = area.value.slice(area.value.lastIndexOf("\n", start - 1) + 1, start), pad = /^ */.exec(line)[0], deeper = /[{(]\s*$|\b(then|do|else|repeat)\s*$|\bfunction\s*\w*\([^()]*\)\s*$/.test(line), closes = /^\s*[})]/.test(area.value.slice(end));
        put(start, end, "\n" + pad + (deeper ? INDENT : "") + "|" + (deeper && closes ? "\n" + pad : ""));
      }
      if (key !== "Shift") { leave = false; }
    });
    area.addEventListener("input", (e) => {
      wrong = [0, ""];
      draw();
      change(area.value);
      if (document.activeElement !== area) { return; }
      const typed = e.data;
      if (e.inputType === "deleteContentBackward" ? shown !== null : typed && typed.length === 1 && !/[)\]};]/.test(typed)) { suggest(false); } else { close(); }
      help();
    });
    area.addEventListener("scroll", () => { follow(); if (shown) { place(pop, shown.from, false); } });
    area.addEventListener("click", () => { close(); help(); });
    area.addEventListener("keyup", (e) => { if (/^(Arrow(Left|Right)|Home|End|Page)/.test(e.key)) { close(); help(); } else if (/^Arrow/.test(e.key) && pop.hidden) { help(); } });
    area.addEventListener("blur", () => { close(); hint.hidden = true; });
    draw();
    return { element, area, problem(line, message) { if (line !== wrong[0] || message !== wrong[1]) { wrong = [line, message]; draw(); } } };
  }
  return { create, show };
})();
