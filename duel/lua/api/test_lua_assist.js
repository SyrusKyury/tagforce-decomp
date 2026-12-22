#!/usr/bin/env node
/* What the editor suggests and explains, on texts with "|" at the cursor. Run by test_lua_assist.py. */
"use strict";
const assert = require("assert"), fs = require("fs"), path = require("path");
const api = JSON.parse(fs.readFileSync(path.join(__dirname, "lua_api.json"), "utf8"));
const assist = require("./lua_assist.js")(api, (type) => (type === "archetype" ? [["sky", "yours"]] : [["me.a", "A"]]));
const at = (s) => [s.replace("|", ""), s.indexOf("|")];
const labels = (s) => assist.complete(...at(s)).items.map((x) => x.label);
const has = (s, ...want) => { const got = labels(s); want.forEach((w) => assert(got.includes(w), `${s}\n  wants ${w}\n  has ${got.join(", ")}`)); return got; };
const never = (s, ...bad) => { const got = labels(s); bad.forEach((w) => assert(!got.includes(w), `${s}\n  must not have ${w}`)); };
/* The text after the first suggestion with this label is taken. */
const taken = (s, label) => { const [text, i] = at(s), c = assist.complete(text, i), x = c.items.find((y) => y.label === label); assert(x, s + " has no " + label); return text.slice(0, c.from) + x.insert + text.slice(c.to); };
const F = "return Effect.trigger {\n    resolve = function(ctx, event, targets, picks)\n        ";

// the start of a file
has("re|", "return Effect.trigger");
has("|", "return Effect.trigger");
has("return |", "Effect.activate", "Summon.special");
has("return Eff|", "Effect.activate");
assert.strictEqual(taken("return Effect.tri|", "trigger"), "return Effect.trigger {\n    |\n}");
// fields, not those already there
has("return Effect.trigger { |", "on", "resolve", "cost", "by");
never("return Effect.trigger { on = \"summon\", |", "on", "when");
has("return Effect.trigger({ |", "on");
assert.strictEqual(labels("return Effect.trigger { o|").slice(0, 3).sort().join(), "observe,on,optional");
assert(taken("return Effect.trigger { reso|", "resolve").includes("function(ctx, event, targets, picks)\n    |\nend,"));
// values
has("return Effect.trigger { on = |", "\"summon\"", "\"destroyed\"");
assert.deepStrictEqual(labels("return Effect.trigger { on = \"dest|").slice(0, 1), ["destroyed"]);
assert.strictEqual(taken("return Effect.trigger { on = \"dest|royed\" }", "summon".replace("summon", "destroyed")), "return Effect.trigger { on = \"destroyed\" }");
has("return Effect.trigger { on = Event.|", "destroyed");
has("return Effect.trigger { optional = |", "true", "false");
has("return Effect.ignition { cost = |", "Cost.discard", "Cost.all");
never("return Effect.ignition { cost = |", "Target.select");
has("return Effect.ignition { cost = Cost.all { |", "Cost.discard");
has("return Effect.ignition { cost = Cost.|", "discard");
has("return Effect.ignition { target = Target.select { zone = \"|", "monster", "graveyard");
has("return Effect.ignition { target = Target.select { |", "zone", "race", "summonable");
has("return Effect.ignition { target = Target.select { zone = \"deck\", archetype = \"|", "sky");
has("return Effect.continuous { apply = { Status.rule(\"|", "piercing");
has("return Effect.continuous { apply = |", "Status.atk");
has("return Effect.continuous { apply = { |", "Status.atk");
has("return Effect.continuous { target = |", "ThisCard", "Target.all");
has("return Summon.fusion { materials = { |", "Material", "Material.named");
has("return Summon.fusion { materials = { Material { |", "race", "original");
never("return Summon.fusion { materials = { Material { |", "atk_min");
// in a function
has(F + "ctx:|", "draw", "destroy", "count");
never(F + "ctx:|", "controller");
has(F + "ctx.|", "controller", "card");
never(F + "ctx.|", "draw");
has(F + "ctx:draw(|", "ctx.controller", "ctx.opponent");
has(F + "ctx:destroy(|", "targets", "picks", "ctx.card");
has(F + "ctx:count { |", "zone", "owner", "race");
has(F + "ctx:count { zone = \"|", "field");
has(F + "event.card.|", "level", "atk");
has(F + "targets[1].|", "atk");
has(F + "targets.first().|", "atk");
has(F + "ctx.card.|", "base_atk");
has(F + "local c = targets[1]\n        c.|", "atk");
has(F + "local quanti = 3\n        qu|", "quanti");
has(F + "ctx:draw(ctx.controller, 1)\n        t|", "targets", "then", "table");
has(F + "if ctx.turn > 2 then ctx:|", "draw");
has(F + "ctx:draw(ctx.controller, 1)\n    end,\n    |", "on", "cost");
has("return Effect.trigger {\n    resolve = function(c, e, t)\n        c:|", "draw");
has("return Effect.trigger {\n    resolve = function(c, e, t)\n        t[1].|", "atk");
assert.strictEqual(taken(F + "ctx:dr|", "draw"), F + "ctx:draw(|)");
// quiet
for (const s of ["-- ctx:|", "local |", F + "ctx.nothing.|", F + "x.|", F + "ctx:draw(ctx.controller, 1|", F + "local s = \"|"]) assert.deepStrictEqual(labels(s), [], s);

// hover
const doc = (s) => { const h = assist.hover(...at(s)); return h && h.doc.code; };
assert.strictEqual(doc("return Effect.tri|gger { on = \"summon\" }"), "Effect.trigger { ... } -> Effect");
assert.strictEqual(doc("return Effect.trigger { op|tional = true }"), "optional: boolean");
assert.strictEqual(doc("return Effect.trigger { on = \"sum|mon\" }"), "on = \"summon\"");
assert.strictEqual(doc(F + "ctx:dr|aw(ctx.controller, 1)"), "ctx:draw(side, n)");
assert.strictEqual(doc(F + "return event.card.lev|el"), "card.level: integer");
assert.strictEqual(doc(F + "tar|gets"), "targets: Cards");
assert.strictEqual(doc("return Effect.trigger { on = Event.sum|mon }"), "Event.summon");
assert.strictEqual(doc("return Effect.trigger { nothing| = 1 }"), null);
assert.strictEqual(doc("-- Effect.tri|gger"), null);
// arguments
const call = (s) => { const c = assist.call(...at(s)); return c && [c.doc.code, c.active]; };
assert.deepStrictEqual(call(F + "ctx:damage(ctx.opponent, |"), ["ctx:damage(side, n)", 1]);
assert.strictEqual(call(F + "ctx:count { |"), null);

// every described name can be found and explained; the tokens are the whole text
for (const e of api.entries) {
  for (const x of e.examples || []) {
    assert.strictEqual(assist.tokens(x.lua).map((t) => t.text).join(""), x.lua);
    for (let i = 0; i <= x.lua.length; i++) { assist.complete(x.lua, i); assist.hover(x.lua, i); assist.call(x.lua, i); }
  }
  const sep = e.name.includes(":") ? ":" : ".", front = { Context: "ctx", Event: "event", Card: "event.card", Cards: "targets" }[e.of];
  if (e.of) { has(F + front + sep + "|", e.name.split(/[.:]/).pop()); } else if (e.name.includes(".")) { has(F + "x = " + e.name.split(".")[0] + ".|", e.name.split(".")[1]); }
  const known = assist.hover(F + "x = " + (e.of ? front + sep + e.name.split(/[.:]/).pop() : e.name), (F + "x = " + (e.of ? front + sep + e.name.split(/[.:]/).pop() : e.name)).length - 1);
  assert(known, "no help on " + e.name);
}
console.log("ok");
