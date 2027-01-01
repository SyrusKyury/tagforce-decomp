/* Every list of the forms can be searched by writing. A <select> stays where it is and keeps the value, so that the forms work as before; over it lies a field to write
 * in, with the choices that fit below, their icons and groups. A list that is made later gets one too. */
"use strict";
(() => {
  const plain = (s) => s.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase(), done = new WeakSet(), value = Object.getOwnPropertyDescriptor(HTMLSelectElement.prototype, "value"), index = Object.getOwnPropertyDescriptor(HTMLSelectElement.prototype, "selectedIndex");
  const make = (tag, props, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
  let count = 0;

  function upgrade(select) {
    if (done.has(select) || select.multiple || !select.parentNode) { return; }
    done.add(select);
    const id = "find-" + (++count), field = make("input", { type: "text", autocomplete: "off", spellcheck: false, className: "find-in" }), icon = make("span", { className: "find-icon" }), list = make("ul", { id, className: "combo-list", hidden: true, popover: "manual" }), box = make("span", { className: "find" });
    let at = 0, hits = [], written = false;
    field.setAttribute("role", "combobox"); field.setAttribute("aria-autocomplete", "list"); field.setAttribute("aria-controls", id); field.setAttribute("aria-expanded", "false");
    list.setAttribute("role", "listbox");
    select.before(box);
    box.append(select, icon, field, list);
    select.addEventListener("focus", () => field.focus());      // a click on the label of the select
    if (!select.getAttribute("aria-label")) {                 // the words of the label, without those of the list
      const label = select.closest("label") || (select.id && document.querySelector(`label[for="${select.id}"]`));
      if (label) { field.setAttribute("aria-label", [...label.childNodes].filter((n) => n.nodeType === 3 || (n.nodeType === 1 && !n.contains(select) && n !== box)).map((n) => n.textContent).join(" ").trim()); }
    }
    select.tabIndex = -1; select.setAttribute("aria-hidden", "true"); select.classList.add("find-real");
    const words = (o) => (o.label || o.textContent || "").trim();
    function show() {
      const o = select.options[select.selectedIndex], own = o && o.querySelector(".ico");
      if (!written) { field.value = o ? words(o) : ""; }
      icon.replaceChildren(...(own ? [own.cloneNode(true)] : [])); box.classList.toggle("with-icon", Boolean(own));
      field.disabled = select.disabled; box.hidden = select.hidden;
      if (select.getAttribute("aria-label")) { select.id = select.id || id + "-of"; field.setAttribute("aria-labelledby", select.id); }
    }
    /* The list is above everything, also above what cuts the form (a panel, a window): its place is that of the field on the screen. */
    function place() {
      const r = field.getBoundingClientRect(), below = innerHeight - r.bottom - 8, above = r.top - 8, up = below < 220 && above > below;
      list.classList.toggle("up", up);
      list.style.cssText = `min-width:${r.width}px;max-height:${Math.max(90, Math.min(300, up ? above : below))}px;${up ? `bottom:${innerHeight - r.top + 3}px` : `top:${r.bottom + 3}px`};left:0`;
      list.style.left = Math.max(8, Math.min(r.left, innerWidth - list.offsetWidth - 8)) + "px";
    }
    const follow = (e) => { const r = field.getBoundingClientRect(); if (r.bottom < 0 || r.top > innerHeight) { close(); } else if (!list.contains(e.target)) { place(); } };
    const close = () => { removeEventListener("scroll", follow, true); removeEventListener("resize", place); if (!list.hidden && list.matches(":popover-open")) { list.hidePopover(); } list.hidden = true; written = false; field.setAttribute("aria-expanded", "false"); field.removeAttribute("aria-activedescendant"); show(); };
    function open() {
      const want = plain(written ? field.value.trim() : "");
      hits = [...select.options].filter((o) => !o.disabled && !o.hidden && plain(words(o)).includes(want));
      if (want) { hits.sort((a, b) => Number(plain(words(b)).startsWith(want)) - Number(plain(words(a)).startsWith(want))); }
      at = written ? 0 : Math.max(0, hits.indexOf(select.options[select.selectedIndex]));
      let group = null;
      list.replaceChildren(...hits.flatMap((o, i) => {
        const g = !want && o.parentNode.nodeName === "OPTGROUP" ? o.parentNode.label : null, own = o.querySelector(".ico"), line = make("li", { id: id + "-" + i }, ...(own ? [own.cloneNode(true)] : []), make("span", { textContent: words(o) || "\u2014" }));
        line.setAttribute("role", "option"); line.setAttribute("aria-selected", String(o.selected));
        line.onpointerdown = (e) => { e.preventDefault(); take(o); };
        line.onpointerenter = () => { at = i; mark(false); };
        const head = g && g !== group ? [make("li", { className: "group", textContent: g })] : [];
        group = g;
        head.forEach((x) => x.setAttribute("role", "presentation"));
        return [...head, line];
      }), ...(hits.length ? [] : [make("li", { className: "group", textContent: "Nothing fits" })]));
      list.hidden = false;
      if (list.showPopover && !list.matches(":popover-open")) { list.showPopover(); }
      addEventListener("scroll", follow, true); addEventListener("resize", place);
      field.setAttribute("aria-expanded", "true");
      place();
      mark(true);
    }
    function mark(scroll) {
      list.querySelectorAll("[data-on]").forEach((e) => { delete e.dataset.on; });
      const e = document.getElementById(id + "-" + at);
      if (e) { e.dataset.on = ""; field.setAttribute("aria-activedescendant", e.id); if (scroll) { e.scrollIntoView({ block: "nearest" }); } }
    }
    function take(o) {
      const other = !o.selected;
      value.set.call(select, o.value); index.set.call(select, o.index);
      close();
      if (other) { ["input", "change"].forEach((t) => select.dispatchEvent(new Event(t, { bubbles: true }))); }
    }
    field.addEventListener("click", (e) => { e.preventDefault(); if (list.hidden) { field.select(); open(); } });
    field.addEventListener("focus", () => field.select());
    field.addEventListener("input", (e) => { e.stopPropagation(); written = true; open(); });
    field.addEventListener("change", (e) => e.stopPropagation());        // only a choice is a change
    field.addEventListener("blur", close);
    field.addEventListener("keydown", (e) => {
      if (e.key === "ArrowDown" || e.key === "ArrowUp") { e.preventDefault(); if (list.hidden) { open(); return; } at = (at + (e.key === "ArrowDown" ? 1 : -1) + hits.length) % Math.max(1, hits.length); mark(true); }
      else if (e.key === "Enter") { if (!list.hidden) { e.preventDefault(); if (hits[at]) { take(hits[at]); } } }
      else if (e.key === "Escape" && !list.hidden) { e.preventDefault(); e.stopPropagation(); close(); }
    });
    // a form that sets the value itself sends no event
    Object.defineProperty(select, "value", { configurable: true, get() { return value.get.call(select); }, set(v) { value.set.call(select, v); show(); } });
    Object.defineProperty(select, "selectedIndex", { configurable: true, get() { return index.get.call(select); }, set(v) { index.set.call(select, v); show(); } });
    select.addEventListener("change", show);
    select.focus = () => field.focus();
    new MutationObserver(show).observe(select, { childList: true, subtree: true, attributes: true, attributeFilter: ["disabled", "hidden", "selected", "aria-label"] });
    if (select.form) { select.form.addEventListener("reset", () => setTimeout(show)); }
    show();
  }
  const all = (root) => { if (root.nodeName === "SELECT") { upgrade(root); } else if (root.querySelectorAll) { root.querySelectorAll("select").forEach(upgrade); } };
  all(document);
  new MutationObserver((list) => list.forEach((m) => m.addedNodes.forEach(all))).observe(document.body, { childList: true, subtree: true });
})();
