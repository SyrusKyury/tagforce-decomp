/* TFLuaAssist: what an editor of card scripts needs to know about the text. No DOM: the editor (duel/release/browser-solo/lua_editor.js), the
 * reference page and the tests use it. It knows no function by itself: every name, text and value comes from lua_api.json.
 *
 *   const assist = TFLuaAssist(api, more)    more(type): names of the page for a type of text ("archetype", "card id") -> [[name, note]]
 *     .tokens(text)          -> [{ kind, text, at }] that cover the whole text; kind: comment, string, number, keyword, name, known, member, field, sign, space
 *     .complete(text, at)    -> { from, to, eager, items: [{ label, insert, note, doc }] }; in insert "|" is where the cursor goes; eager: worth showing
 *                               without being asked, also before the first letter; no items: nothing to offer
 *     .hover(text, at)       -> { from, to, doc } | null
 *     .call(text, at)        -> { doc, active } | null: the function whose brackets hold the cursor and its argument there
 *   doc: { code, text, facts: [[name, text]], rules: [text], link } */
"use strict";
(function (root) {
  const PATTERN = /(--\[\[[\s\S]*?(?:\]\]|$)|--[^\n]*)|("(?:\\.|[^"\\\n])*"?|'(?:\\.|[^'\\\n])*'?|\[\[[\s\S]*?(?:\]\]|$))|(0[xX][0-9a-fA-F]+|\d+(?:\.\d+)?)|([A-Za-z_]\w*)|(\s+)|(\.\.\.?|==|~=|<=|>=|\/\/|<<|>>|::|[^\s\w])/g;
  const KINDS = [null, "comment", "string", "number", "name", "space", "sign"];
  const slug = (s) => s.toLowerCase().replace(/[^a-z0-9_ -]/g, "").trim().replace(/ /g, "-");

  function TFLuaAssist(api, more = () => []) {
    const keywords = new Set(api.keywords), entries = new Map(api.entries.map((e) => [e.name, e]));
    const spaces = new Set(api.entries.filter((e) => !e.of && e.name.includes(".")).map((e) => e.name.split(".")[0]));
    const globals = new Set([...spaces, ...api.entries.filter((e) => !e.of && !e.name.includes(".")).map((e) => e.name)]);
    const last = (name) => name.split(/[.:]/).pop();
    const fieldsOf = (e) => {
      const own = e.fields || [], out = own.concat((e.include || []).flatMap((g) => api.fields[g]).filter((f) => !own.some((o) => o.name === f.name) && !(e.without || []).includes(f.name)));
      return out;
    };

    function split(text) {
      const out = [];
      for (const m of text.matchAll(PATTERN)) {
        const k = m.slice(1).findIndex((x) => x !== undefined) + 1;
        out.push({ kind: KINDS[k] === "name" && keywords.has(m[0]) ? "keyword" : KINDS[k], text: m[0], at: m.index });
      }
      return out;
    }

    // ---- what a chain such as event.card or targets[1] is: { entry } a described thing, { type } a value of a type, { space } the front of a name
    const typeOf = (known) => (!known ? null : known.type || (known.entry && known.entry.returns) || null);
    function member(before, sep, name) {
      if (before.space) { const e = entries.get(before.space + "." + name); return e ? { entry: e } : before.space === "Event" && api.values.event.items[name] !== undefined ? { value: ["event", name] } : null; }
      const type = typeOf(before), e = type && api.entries.find((x) => x.of === type && last(x.name) === name);
      return e ? { entry: e } : null;
    }
    /* Reads a chain that begins at the token i; returns what it is and the token after it. */
    function chain(t, i, locals) {
      const name = t[i].text;
      let is = locals.has(name) ? locals.get(name) : api.variables[name] ? { type: api.variables[name], variable: name } : spaces.has(name) && !entries.has(name) ? { space: name } : entries.has(name) ? { entry: entries.get(name), space: spaces.has(name) ? name : undefined } : null;
      if (name === "Event") { is = { space: "Event", entry: entries.get("Event") }; }
      for (i++; i < t.length; i++) {
        if ((t[i].text === "." || t[i].text === ":") && t[i + 1] && t[i + 1].kind === "name") { is = is && member(is, t[i].text, t[i + 1].text); i++; }
        else if (t[i].text === "[" || t[i].text === "(") {
          const open = t[i].text, close = open === "[" ? "]" : ")";
          let depth = 0;
          for (; i < t.length; i++) { depth += t[i].text === open ? 1 : t[i].text === close ? -1 : 0; if (!depth) { break; } }
          if (open === "[") { is = typeOf(is) === "Cards" ? { type: "Card" } : null; } else { is = typeOf(is) && { type: typeOf(is) }; }
        } else { break; }
      }
      return [is, i];
    }
    /* The first token of the chain that ends before the token i. */
    function begin(t, i) {
      for (;;) {
        if (i < 0) { return 0; }
        if (t[i].text === "]" || t[i].text === ")") {
          const close = t[i].text, open = close === "]" ? "[" : "(";
          let depth = 0;
          for (; i >= 0; i--) { depth += t[i].text === close ? 1 : t[i].text === open ? -1 : 0; if (!depth) { break; } }
          i--;
        } else if (t[i].kind === "name") {
          if (i > 1 && (t[i - 1].text === "." || t[i - 1].text === ":")) { i -= 2; } else { return i; }
        } else { return i + 1; }
      }
    }

    /* Goes through the tokens before the cursor and keeps the open brackets and blocks. */
    function outline(t) {
      const stack = [], locals = new Map(), top = () => stack[stack.length - 1];
      for (let i = 0; i < t.length; i++) {
        const { text, kind } = t[i];
        if (text === "(" || text === "{" || text === "[") {
          const f = { open: text, at: t[i].at, keys: new Set(), key: null, arg: 0 }, p = t[i - 1], up = top();
          if (p && (p.kind === "name" || p.text === "]" || p.text === ")") && text !== "[") {
            const [is] = chain(t.slice(0, i), begin(t, i - 1), locals);
            f.entry = is && is.entry;
          } else if (text === "{" && up && up.open === "(" && p && p.text === "(") { f.entry = up.entry; f.inside = true; }
          else if (text === "{" && up && (holder(up) || {}).table && !up.list) { f.entry = tableOf(holder(up)); }     // a field that takes a table with fields
          else if (text === "{" && up) { f.list = holder(up); }                  // a list of what the field or argument takes
          stack.push(f);
        } else if (text === ")" || text === "}" || text === "]") { while (stack.length && top().open !== { ")": "(", "}": "{", "]": "[" }[text]) { stack.pop(); } stack.pop(); }
        else if (kind === "keyword") {
          if (text === "function") {
            const up = top(), takes = up && holder(up);
            stack.push({ open: "block", takes });
            let n = 0;
            for (let k = i + 1; k < t.length && t[k].text !== ")"; k++) {
              if (t[k].kind === "name") { const type = takes && takes.args && api.variables[takes.args[n]]; locals.set(t[k].text, type ? { type, variable: takes.args[n] } : null); n++; }
            }
          } else if (text === "if" || text === "do" || text === "repeat") { stack.push({ open: "block" }); }
          else if (text === "end" || text === "until") { while (stack.length && top().open !== "block") { stack.pop(); } stack.pop(); }
          else if (text === "local" && t[i + 1] && t[i + 1].kind === "name") {
            const name = t[i + 1].text, value = t[i + 2] && t[i + 2].text === "=" && t[i + 3] && t[i + 3].kind === "name" ? chain(t, i + 3, locals) : null;
            const type = value && (!t[value[1]] || !"+-*/<>=".includes(t[value[1]].text)) && typeOf(value[0]);
            locals.set(name, type ? { type } : null);
          }
        } else if (text === "," || text === ";") { const f = top(); if (f) { f.key = null; f.arg++; } }
        else if (kind === "name" && t[i + 1] && t[i + 1].text === "=" && top() && top().open === "{") { top().key = text; top().keys.add(text); }
      }
      return { stack, locals, top: top() };
    }
    const tableOf = (x) => ({ name: x.name, kind: "function", takes: "table", summary: x.text, fields: api.fields[x.table] });
    /* The field or the argument described by the frame at this place. */
    function holder(f) {
      if (f.list) { return f.list; }
      if (!f.entry) { return null; }
      if (f.open === "{") { return f.key ? fieldsOf(f.entry).find((x) => x.name === f.key) || null : f.entry.takes === "list" ? (f.entry.params || [])[0] || null : null; }
      return f.open === "(" && !f.inside ? (f.entry.params || [])[f.arg] || null : null;
    }

    // ---- words about a thing
    const valueFacts = (x) => (x.values ? Object.entries(api.values[x.values].items).map(([n, s]) => [`"${n}"`, s]) : []);
    const typeWords = (x) => (x.type === "integer" && x.min !== undefined ? `integer, ${x.min} to ${x.max}` : x.type === "function" ? `function(${x.args.join(", ")})` : x.type === "choice" ? "text" : x.type);
    const partDoc = (x) => ({ code: `${x.name}: ${typeWords(x)}`, text: x.text + (x.required ? " Required." : x.default !== undefined ? ` Default: ${x.default}.` : ""), facts: valueFacts(x), rules: [] });
    function signature(e) {
      if (e.kind === "library") { return e.signature; }
      if (e.kind === "property" || e.kind === "constant") { return e.name + (e.returns ? ": " + e.returns : ""); }
      const inside = e.takes === "table" ? " { ... }" : e.takes === "list" ? " { a, b, ... }"
        : "(" + (e.params || []).map((p, i) => (p.optional || p.default ? `[${i ? ", " : ""}${p.name}]` : (i ? ", " : "") + p.name)).join("") + ")";
      return e.name + inside + (e.returns ? " -> " + e.returns : "");
    }
    const entryDoc = (e) => ({ code: signature(e), text: e.summary + (e.where === "resolve" ? " Only in resolve." : ""), rules: e.rules || [], link: e.kind === "library" ? "lua-itself" : e.kind === "property" && !e.rules && !e.examples ? "properties-of-" + e.name.split(".")[0] : slug(e.name),
      facts: e.values ? valueFacts(e) : (e.params || []).map((p) => [p.name, `${typeWords(p)}. ${p.text}`]) });

    // ---- suggestions
    const item = (label, insert, note, doc) => ({ label, insert, note, doc });
    const call = (e, name = e.name) => name + (e.kind === "library" ? "(|)" : e.kind === "property" || e.kind === "constant" ? "" : e.returns === "Effect" || e.returns === "Summon" ? " {\n    |\n}" : e.takes === "table" ? " { | }" : e.takes === "list" ? " { | }" : (e.params || []).length ? "(|)" : "()");
    const ofEntry = (e, name) => item(name || e.name, call(e, name), e.returns || "", entryDoc(e));
    const giving = (type) => api.entries.filter((e) => e.returns === type && !e.of).map((e) => ofEntry(e));
    const body = (x) => { const a = x.args[1] === "event" ? x.args.slice(0, x.name === "resolve" ? undefined : 2) : x.args; return `function(${a.join(", ")})\n    |\nend`; };
    /* Values for a field or argument. quoted: the cursor is in a text already. */
    function valuesFor(x, quoted) {
      const text = (n, note) => item(quoted ? n : `"${n}"`, quoted ? n : `"${n}"`, note, { code: `${x.name} = "${n}"`, text: note || x.text, facts: [], rules: [] });
      if (x.table && !quoted) { return [item("{ ... }", "{ | }", "", partDoc(x)), ...(x.values ? valuesFor({ ...x, table: undefined }, quoted) : [])]; }
      if (x.values) { return Object.entries(api.values[x.values].items).map(([n, note]) => text(n, note)); }
      if (x.type === "archetype" || x.type === "card id") { return more(x.type).map(([n, note]) => text(n, note)); }
      if (quoted) { return []; }
      const types = x.type.replace(/^list of /, "").split(/ or /);
      return types.flatMap((type) => type === "boolean" ? ["true", "false"].map((b) => item(b, b, "", partDoc(x)))
        : type === "function" ? [item("function", body(x), x.args.join(", "), partDoc(x))]
          : type === "side" ? ["ctx.controller", "ctx.opponent"].map((n) => ofEntry(entries.get(n)))
            : type === "Card" ? [ofEntry(entries.get("ctx.card"))] : type === "Cards" ? ["targets", "picks"].map((n) => item(n, n, "Cards", { code: n, text: api.types.Cards.text, facts: [], rules: [] }))
              : type === "reach" ? ["ThisCard", "EquippedCard", "Target.all"].map((n) => ofEntry(entries.get(n)))
                : type === "options" ? [item("{ duration = ... }", "{ duration = Duration.end_of_turn() }", "", partDoc(x))] : giving(type));
    }
    const fieldItem = (f) => item(f.name, f.name + " = " + (f.type === "function" ? body(f) + "," : f.table && !f.values ? "{ | }," : (f.values && !f.table) || f.type === "archetype" || f.type === "card id" ? '"|",' : "|,"), f.required ? "required" : typeWords(f).split("(")[0], partDoc(f));
    /* Best first: what begins with the word, then what has it inside. */
    function pick(list, word) {
      const w = word.toLowerCase(), rank = (x) => { const l = x.label.toLowerCase().replace(/^"/, ""); return !w || l.startsWith(w) || last(l).startsWith(w) ? 0 : l.includes(w) ? 1 : 2; };
      return list.map((x, i) => [rank(x), i, x]).filter(([r]) => r < 2).sort((a, b) => a[0] - b[0] || a[1] - b[1]).map(([, , x]) => x);
    }

    function complete(text, at) {
      const none = { from: at, to: at, eager: false, items: [] }, all = split(text.slice(0, at)), end = all[all.length - 1];
      if (end && end.kind === "comment" && !/\n$/.test(end.text)) { return none; }
      const t = all.filter((x) => x.kind !== "space" && x.kind !== "comment"), now = t[t.length - 1];
      const open = end && end.kind === "string" && !(end.text.length > 1 && end.text.endsWith(end.text[0]));
      if (open) {
        const { top } = outline(t), x = top && (top.key || top.open === "(" || top.list) ? holder(top) : null, from = end.at + 1, word = text.slice(from, at);
        let to = at;
        while (/[\w-]/.test(text[to] || "")) { to++; }
        return x ? { from, to, eager: true, items: pick(valuesFor(x, true), word).filter((y) => y.insert !== word) } : none;
      }
      if (end && (end.kind === "string" || end.kind === "number")) { return none; }
      const typing = end && (end.kind === "name" || end.kind === "keyword"), word = typing ? end.text : "", from = at - word.length;
      let to = at;
      while (/\w/.test(text[to] || "")) { to++; }
      const before = typing ? t.slice(0, -1) : t, p = before[before.length - 1], result = (items, eager = true) => ({ from, to, eager: eager || word !== "", items: pick(items, word).filter((x) => x.insert !== word) });
      if (p && (p.text === "." || p.text === ":")) {
        const { locals } = outline(before.slice(0, -1)), start = begin(before, before.length - 2), [is] = before[start] ? chain(before.slice(0, -1), start, locals) : [null];
        if (!is) { return none; }
        if (is.space === "Event") { return result(Object.entries(api.values.event.items).map(([n, s]) => item(n, n, s, { code: "Event." + n, text: s || entries.get("Event").summary, facts: [], rules: [] }))); }
        if (is.space) { return result(api.entries.filter((e) => e.name.startsWith(is.space + ".")).map((e) => ofEntry(e, last(e.name)))); }
        return result(api.entries.filter((e) => e.of === typeOf(is) && (e.name.includes(":") === (p.text === ":"))).map((e) => ofEntry(e, last(e.name))));
      }
      const { top, locals } = outline(before);
      if (top && top.open === "{" && top.entry && !top.key && !top.list && top.entry.takes === "table") {
        return result(fieldsOf(top.entry).filter((f) => !top.keys.has(f.name) || f.name === word).map(fieldItem));
      }
      const x = top && top.open !== "block" ? holder(top) : null, fresh = p && ["=", ",", "(", "{"].includes(p.text);
      if (x && fresh) { const some = valuesFor(x, false); if (some.length || !typing) { return result(some); } }
      if (p && (p.kind === "keyword" ? ["local", "function", "for", "goto"].includes(p.text) : p.kind === "name")) { return none; }
      const names = [...new Set([...locals.keys()])].map((n) => { const v = locals.get(n); return item(n, n, (v && v.type) || "", { code: n + (v && v.type ? ": " + v.type : ""), text: v && v.type && api.types[v.type] ? api.types[v.type].text : "", facts: [], rules: [] }); });
      const start = !top, makers = api.entries.filter((e) => e.kind === "function" && (e.returns === "Effect" || e.returns === "Summon"));
      if (start) { return result([...makers.map((e) => item((p && p.text === "return" ? "" : "return ") + e.name, (p && p.text === "return" ? "" : "return ") + call(e), "", entryDoc(e))), item("local", "local ", "", null)], false); }
      return result([...names, ...[...globals].map((n) => (entries.has(n) ? ofEntry(entries.get(n)) : item(n, n, "", { code: n, text: "", facts: [], rules: [] }))), ...api.keywords.map((k) => item(k, k, "", null))], false);
    }

    // ---- help on a word
    function hover(text, at) {
      const all = split(text), k = all.findIndex((x) => at >= x.at && at < x.at + x.text.length), here = all[k];
      if (!here || !["name", "string"].includes(here.kind)) { return null; }
      const found = (doc) => ({ from: here.at, to: here.at + here.text.length, doc });
      const t = all.slice(0, k + 1).filter((x) => x.kind !== "space" && x.kind !== "comment"), next = all.slice(k + 1).find((x) => x.kind !== "space" && x.kind !== "comment"), { top, locals } = outline(t.slice(0, -1));
      if (here.kind === "string") {
        const x = top && holder(top), name = here.text.slice(1, -1);
        if (!x) { return null; }
        const note = x.values && api.values[x.values].items[name];
        return found(note === undefined && x.values ? partDoc(x) : { code: `${x.name} = "${name}"`, text: note || x.text, facts: [], rules: [] });
      }
      if (next && next.text === "=" && top && top.open === "{" && top.entry) { const f = fieldsOf(top.entry).find((x) => x.name === here.text); if (f) { return found(partDoc(f)); } }
      const [is] = chain(t, begin(t, t.length - 1), locals);
      if (!is) { return null; }
      if (is.value) { return found({ code: "Event." + is.value[1], text: api.values.event.items[is.value[1]] || entries.get("Event").summary, facts: [], rules: [] }); }
      if (is.entry) { return found(entryDoc(is.entry)); }
      return is.type && api.types[is.type] ? found({ code: `${here.text}: ${is.type}`, text: api.types[is.type].text, facts: [], rules: [] }) : null;
    }

    function callAt(text, at) {
      const { stack } = outline(split(text.slice(0, at)).filter((x) => x.kind !== "space" && x.kind !== "comment"));
      for (let i = stack.length - 1; i >= 0 && stack[i].open !== "block"; i--) {
        const f = stack[i];
        if (f.open === "(" && f.entry && f.entry.params && f.entry.params.length) { return { doc: entryDoc(f.entry), active: Math.min(f.arg, f.entry.params.length - 1) }; }
        if (f.open === "{" && !f.list) { break; }
      }
      return null;
    }

    function tokens(text) {
      const all = split(text), t = all.filter((x) => x.kind !== "space" && x.kind !== "comment");
      t.forEach((x, i) => {
        if (x.kind !== "name") { return; }
        const p = t[i - 1], n = t[i + 1];
        x.kind = p && (p.text === "." || p.text === ":") ? "member" : n && n.text === "=" && p && (p.text === "{" || p.text === ",") ? "field" : globals.has(x.text) ? "known" : "name";
      });
      return all;
    }
    return { tokens, complete, hover, call: callAt };
  }
  if (typeof module !== "undefined" && module.exports) { module.exports = TFLuaAssist; }
  root.TFLuaAssist = TFLuaAssist;
})(typeof globalThis !== "undefined" ? globalThis : this);
