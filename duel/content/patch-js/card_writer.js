/* Writes what an author would write by hand: card.toml from a card table, and effect scripts from a few choices ("recipes").
 *
 *   toToml(card)               -> the text of card.toml; every field of the card is kept, comments of an older file are not
 *   slug(name)                 -> the part of an id made from a name: "Volpe delle Lanterne" -> "volpe-delle-lanterne"
 *   timings(card)              -> [{ key, label }] the moments an effect of this card can have
 *   actions(timing)            -> [{ key, label, amount }] what can happen then; amount: { label, low, high, step, start } or null
 *   counts(action)             -> [{ key, label }] whether the amount is fixed or grows with something; empty when it is always fixed
 *   costs(timing)              -> [{ key, label, amount }]
 *   canBeOptional(timing)      -> whether "you can" is a choice
 *   normalize(card, recipe)    -> the recipe with every choice that is not possible replaced by the first one that is
 *   build(recipe)              -> the Lua text. Its first line holds the recipe, so that an editor can show the choices again
 *   parse(text)                -> the recipe when the text is exactly what build writes, null for a script changed by hand
 *   normalizeSummon(recipe)    -> the same for the way a monster is Summoned: { summon, materials, consume, when }, summon one of SUMMONS;
 *                                 a material is { count, zone, archetype, attribute, race, level_min, named, original }, every field optional
 *                                 (named: the id of a card; original: the number of a card of the game)
 *   archetype(text)            -> the name of an archetype as card.toml takes it: "Sky Lord" is sky-lord
 *   archetypeLabel(name)       -> that name for a person to read: sky-lord is Sky Lord
 *   RULES, normalizeRules(card, keys), rulesOf(recipe), RULES_FILE    what the monster can and cannot do as long as it is face-up
 *   RARITIES, nameInk(card, rarity)     the rarities, and { fill, edge } of the name on the card
 *   archetypesOf(recipe)       -> the archetypes an effect or a Summon asks for
 *   ARCHETYPES, FAMILIES       -> the names of the archetypes of the game's own cards, and those it has a list for, see below
 *   SUMMONS, MATERIAL_ZONES, CONSUMES, SUMMON_WHENS, MATERIALS_MAX -> the choices of such a recipe. build and parse take it too
 *
 * The scripts use only what docs/duel-engine/CARD-AUTHORING.md describes. No DOM and no Node API. */
(function (root) {
  "use strict";
  var MARK = "-- editor: ";

  // ---------------------------------------------------------------- card.toml

  function quoted(s) {
    return JSON.stringify(String(s).replace(/[\ud800-\udbff](?![\udc00-\udfff])|(^|[^\ud800-\udbff])[\udc00-\udfff]/g, "$1")).replace(/\u007f/g, "\\u007f");
  }
  function value(v) { return Array.isArray(v) ? "[" + v.map(value).join(", ") + "]" : typeof v === "string" ? quoted(v) : String(v); }

  function toToml(card) {
    var order = ["schema", "id", "name", "description", "type", "subtype", "race", "attribute", "level", "atk", "def", "abilities", "archetypes", "rarity"];
    var lines = order.filter(function (k) { return card[k] !== undefined; }).map(function (k) { return k + " = " + value(card[k]); });
    function table(head, t) {
      lines.push("", head);
      Object.keys(t).forEach(function (k) { lines.push(k + " = " + value(t[k])); });
    }
    if (card.summon && Object.keys(card.summon).length) { table("[summon]", card.summon); }
    (card.distribution || []).forEach(function (row) { table("[[distribution]]", row); });
    return lines.join("\n") + "\n";
  }

  function slug(name) {
    return name.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-+|-+$/g, "").slice(0, 60).replace(/-+$/, "") || "card";
  }

  // ---------------------------------------------------------------- choices

  function points(start) { return { label: "Points", low: 100, high: 10000, step: 100, start: start }; }
  function cards(high) { return { label: "Cards", low: 1, high: high, step: 1, start: 1 }; }

  /* head: the first lines of the table; group: which actions fit */
  var TIMINGS = {
    normal_summon: { label: "When it is Normal Summoned", make: "trigger", head: ["on = Event.normal_summon"] },
    summon: { label: "When it is Summoned in any way", make: "trigger", head: ["on = Event.summon"] },
    flipped: { label: "When it is flipped face-up", make: "trigger", head: ["on = Event.flipped"] },
    attacks: { label: "When it declares an attack", make: "trigger", head: ["on = Event.attack_declared"] },
    destroyed_battle: { label: "When it is destroyed by battle", make: "trigger", head: ["on = Event.destroyed", 'by = "battle"'] },
    to_graveyard: { label: "When it is sent to the Graveyard", make: "trigger", head: ["on = Event.sent_to_graveyard"] },
    standby: { label: "In each of your Standby Phases", make: "trigger", head: ["on = Event.phase_start", 'phase = "standby"', 'turn = "own"'] },
    ignition: { label: "Once per turn, in your Main Phase", make: "ignition", head: ["limit = Limit.once_per_turn()"] },
    quick: { label: "Once per turn, in either player's turn", make: "quick", head: ["limit = Limit.once_per_turn()"] },
    always: { label: "As long as it is face-up", make: "continuous", head: [] },
    equipped: { label: "To the monster it is equipped to", make: "continuous", head: ["target = EquippedCard"] },
    activate: { label: "When you activate it", make: "activate", head: [] },
    on_attack: { label: "When your opponent attacks", make: "activate", head: ['when = "opponent_attacks"'] },
    on_summon: { label: "When your opponent Summons", make: "activate", head: ['when = "opponent_summons"'] },
    on_activation: { label: "When your opponent activates a card", make: "activate", head: ['when = "opponent_activates"'] },
    ritual: { label: "When you activate it", make: "activate", head: [] }
  };

  var OWN_MONSTER = 'Target.select { controller = "self", zone = "monster", face = "up" }';
  var THEIR_MONSTER = 'Target.select { controller = "opponent", zone = "monster" }';
  /* does: the lines of resolve, N stands for the amount; group: the cards it is about can be limited to an archetype; only: the timings it needs; not: the timings it cannot have */
  var ACTIONS = {
    damage: { label: "Damage your opponent", amount: points(500), grows: true, does: "ctx:damage(ctx.opponent, N)" },
    gain_lp: { label: "Gain life points", amount: points(500), grows: true, does: "ctx:gain_lp(ctx.controller, N)" },
    draw: { label: "Draw cards", amount: cards(3), does: "ctx:draw(ctx.controller, N)" },
    destroy_monster: { label: "Destroy 1 monster your opponent controls", target: THEIR_MONSTER, does: "ctx:destroy(targets)" },
    destroy_spell_trap: { label: "Destroy 1 Spell or Trap your opponent controls", target: 'Target.select { controller = "opponent", zone = "spelltrap" }', does: "ctx:destroy(targets)" },
    destroy_all: { label: "Destroy all monsters your opponent controls", does: "ctx:destroy_monsters(ctx.opponent)" },
    banish_monster: { label: "Banish 1 monster your opponent controls", target: THEIR_MONSTER, does: "ctx:banish(targets)" },
    bounce: { label: "Return 1 monster your opponent controls to the hand", target: THEIR_MONSTER, does: "ctx:return_to_hand(targets)" },
    destroy_attacker: { label: "Destroy the attacking monster", only: ["on_attack"], target: "Target.attacker()", does: "ctx:destroy(targets)" },
    destroy_summoned: { label: "Destroy the Summoned monster", only: ["on_summon"], target: "Target.summoned()", does: "ctx:destroy(targets)" },
    negate: { label: "Negate that activation", only: ["on_activation"], does: "ctx:negate()" },
    boost_atk: { group: true, label: "1 of your monsters gains ATK until the end of the turn", amount: points(500), target: OWN_MONSTER,
      does: "ctx:apply(targets, { Status.atk(N) }, { duration = Duration.end_of_turn() })" },
    boost_def: { group: true, label: "1 of your monsters gains DEF until the end of the turn", amount: points(500), target: OWN_MONSTER,
      does: "ctx:apply(targets, { Status.def(N) }, { duration = Duration.end_of_turn() })" },
    revive: { group: true, label: "Special Summon 1 monster from your Graveyard", does: "ctx:special_summon(targets)",
      target: 'Target.select { controller = "self", zone = "graveyard", type = "monster", summonable = true }' },
    search: { group: true, label: "Add 1 monster from your deck to your hand", amount: { label: "Highest level", low: 1, high: 12, step: 1, start: 4 },
      pick: 'Target.select { controller = "self", zone = "deck", type = "monster", level_max = N }', does: "ctx:return_to_hand(picks)" },
    fusion: { label: "Fusion Summon 1 monster", only: ["activate"], summon: "fusion" },
    ritual: { label: "Ritual Summon 1 monster", only: ["ritual"], summon: "ritual" },
    atk: { label: "Gains ATK", amount: points(300), grows: true, status: "Status.atk(N)" },
    def: { label: "Gains DEF", amount: points(300), grows: true, status: "Status.def(N)" },
    all_atk: { group: true, label: "All your monsters gain ATK", amount: points(300), only: ["always"], all: true, status: "Status.atk(N)" },
    all_def: { group: true, label: "All your monsters gain DEF", amount: points(300), only: ["always"], all: true, status: "Status.def(N)" },
    piercing: { label: "Deals piercing battle damage", status: 'Status.rule("piercing")' },
    two_attacks: { label: "Can attack twice", status: 'Status.rule("two_attacks")' },
    direct_attack: { label: "Can attack directly", status: 'Status.rule("direct_attack")' },
    battle_proof: { label: "Cannot be destroyed by battle", status: 'Status.rule("not_destroyed_by_battle")' },
    effect_proof: { label: "Cannot be destroyed by effects", status: 'Status.rule("not_destroyed_by_effects")' },
    untargetable: { label: "Cannot be chosen as a target", status: 'Status.rule("not_targeted")' },
    cannot_attack: { label: "Cannot attack", status: 'Status.rule("cannot_attack")' }
  };

  /* The rules a monster has as long as it is face-up: name in the engine, words, group. A card has them all in one file, RULES_FILE. The order is the one of
   * HOST_RULE in include/host_cards.h; the first twelve are the rule keys 0x6001 to 0x600C of the project's notes on the game. */
  var RULES_FILE = "effect-rules.lua", RULES = [
    ["cannot_attack", "Cannot attack", "restriction"],
    ["cannot_change_position", "Its battle position cannot be changed", "restriction"],
    ["not_tributed_for_summon", "Cannot be Tributed for a Tribute Summon", "restriction"],
    ["not_targeted", "Cannot be targeted by the opponent's effects", "protection"],
    ["not_destroyed_by_effects", "Cannot be destroyed by effects", "protection"],
    ["not_banished", "Cannot be banished", "protection"],
    ["unaffected_by_spells", "Unaffected by Spells", "protection"],
    ["unaffected_by_traps", "Unaffected by Traps", "protection"],
    ["cannot_change_control", "Its control cannot change", "protection"],
    ["not_tributed", "Cannot be Tributed at all", "restriction"],
    ["not_destroyed_by_battle", "Cannot be destroyed by battle", "protection"],
    ["two_attacks", "Attacks twice in each Battle Phase", "battle"],
    ["direct_attack", "Can attack directly", "battle"],
    ["piercing", "Deals piercing damage", "battle"],
    ["no_battle_damage", "You take no damage from its battles", "battle"]
  ].map(function (r) { return { key: r[0], label: r[1], group: r[2] }; });
  function normalizeRules(card, keys) {
    var out = { rules: RULES.map(function (r) { return r.key; }).filter(function (k) { return keys.indexOf(k) >= 0; }) };
    if (card.type === "spell") { out.equipped = true; }        // an Equip Spell gives them to its monster
    return out;
  }
  /* The rules a recipe gives, also one of the time when each rule was an effect. */
  function rulesOf(r) {
    var m = r && !r.rules && ACTIONS[r.action] && /^Status\.rule\("(\w+)"\)$/.exec(ACTIONS[r.action].status);
    return r && r.rules ? r.rules : m ? [m[1]] : [];
  }

  /* The four rarities of Tag Force, with the number the game keeps in a card (CardProp.prop6_hi). The name has the color of the printed cards: silver
   * for rare, gold for ultra, with a dark edge that keeps them readable on the light frames; for the others the color that is read best on the frame,
   * black on monsters and white on Spells and Traps. */
  var RARITIES = { common: { label: "Common", raw: 0 }, rare: { label: "Rare", raw: 1, fill: "#eef1f6", edge: "#23272e" }, "super": { label: "Super", raw: 3 },
    ultra: { label: "Ultra", raw: 4, fill: "#ffd84d", edge: "#3a2600" } };
  function nameInk(card, rarity) {
    var r = RARITIES[rarity] || RARITIES.common;
    return r.fill ? { fill: r.fill, edge: r.edge } : { fill: card.type === "monster" ? "#000000" : "#ffffff", edge: null };
  }

  var COUNTS = {
    fixed: { label: "in total" },
    own_graveyard: { label: "for each monster in your Graveyard", of: '{ owner = "self", zone = "graveyard", type = "monster" }' },
    own_hand: { label: "for each card in your hand", of: '{ owner = "self", zone = "hand" }' },
    their_field: { label: "for each monster your opponent controls", of: '{ owner = "opponent", zone = "monster" }' }
  };
  var COSTS = {
    none: { label: "Nothing" },
    life: { label: "Pay life points", amount: points(500), lua: "Cost.life_points(N)" },
    discard: { label: "Discard cards", amount: cards(2), lua: "Cost.discard(N)" },
    tribute: { label: "Tribute this card", lua: "Cost.this_card()", make: ["ignition", "quick"] }
  };

  function list(table, keep) {
    return Object.keys(table).filter(keep).map(function (k) { return { key: k, label: table[k].label, amount: table[k].amount || null, group: Boolean(table[k].group) }; });
  }
  function timings(card) {
    var keys;
    if (card.type === "monster") { keys = ["normal_summon", "summon", "flipped", "attacks", "destroyed_battle", "to_graveyard", "standby", "ignition", "quick", "always"]; }
    else if (card.subtype === "equip") { keys = ["equipped"]; }
    else if (card.subtype === "ritual") { keys = ["ritual"]; }
    else if (card.subtype === "field" || card.subtype === "continuous") { keys = ["always"]; }
    else if (card.subtype === "counter") { keys = ["on_activation"]; }
    else { keys = card.type === "trap" ? ["activate", "on_attack", "on_summon", "on_activation"] : ["activate"]; }
    return keys.map(function (k) { return { key: k, label: TIMINGS[k].label }; });
  }
  function actions(timing, card) {
    var passive = TIMINGS[timing].make === "continuous", spell = card && card.type !== "monster";
    return list(ACTIONS, function (k) {
      var a = ACTIONS[k];
      if (a.only && a.only.indexOf(timing) < 0) { return false; }
      if (timing === "ritual") { return k === "ritual"; }
      if (k === "fusion" && card && card.type !== "spell") { return false; }
      if (timing === "always" && spell && !a.all) { return false; }      // a Spell on the field has no ATK of its own
      return passive === Boolean(a.status);
    });
  }
  function counts(action) { return ACTIONS[action].grows ? list(COUNTS, function () { return true; }) : []; }
  function costs(timing) {
    var make = TIMINGS[timing].make;
    return make === "continuous" ? [] : list(COSTS, function (k) { return !COSTS[k].make || COSTS[k].make.indexOf(make) >= 0; });
  }
  function canBeOptional(timing) { return TIMINGS[timing].make === "trigger"; }

  function pickKey(options, key) { return options.some(function (o) { return o.key === key; }) ? key : options.length ? options[0].key : undefined; }
  function bounded(rule, n) {
    n = Math.round(Number(n));
    return Number.isFinite(n) && n !== 0 ? Math.min(rule.high, Math.max(rule.low, n)) : rule.start;
  }
  function normalize(card, r) {
    var out = { timing: pickKey(timings(card), r.timing) }, amount, per, cost;
    out.action = pickKey(actions(out.timing, card), r.action);
    amount = ACTIONS[out.action].amount;
    if (amount) { out.n = r.action === out.action ? bounded(amount, r.n) : amount.start; }
    per = pickKey(counts(out.action), r.per);
    if (per && per !== "fixed") { out.per = per; }
    if (ACTIONS[out.action].group && archetype(r.archetype)) { out.archetype = archetype(r.archetype); }
    cost = pickKey(costs(out.timing), r.cost);
    if (cost && cost !== "none") {
      out.cost = cost;
      if (COSTS[cost].amount) { out.costN = r.cost === cost ? bounded(COSTS[cost].amount, r.costN) : COSTS[cost].amount.start; }
    }
    if (canBeOptional(out.timing) && r.optional) { out.optional = true; }
    return out;
  }

  // ---------------------------------------------------------------- Lua

  var SUMMONS = { special: { label: "From the hand, as a Special Summon", file: "summon-special.lua" }, fusion: { label: "Fusion Summon", file: "summon-fusion.lua" },
    contact: { label: "From the extra deck, without a Fusion card", file: "summon-contact.lua" } };
  var MATERIAL_ZONES = { graveyard: "Your Graveyard", monster: "Your field", hand: "Your hand" };
  var CONSUMES = { banish: "They are banished", send_to_graveyard: "They go to the Graveyard", shuffle_into_deck: "They go back to the deck" };
  var SUMMON_WHENS = { no_own_monsters: "Only if you control no monster", only_opponent_monsters: "Only if your opponent controls a monster and you do not" };
  var MATERIALS_MAX = 5;

  function archetype(text) {
    return String(text || "").normalize("NFD").replace(/[\u0300-\u036f'\u2019]/g, "").toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-/, "").slice(0, 32).replace(/-$/, "");
  }

  /* Archetypes of the game's own cards. For the families the game has a list of its cards (src/BOOT/card_groups.c, card_db.c); their order is
   * the one of HOST_FAMILY in include/host_cards.h. A card belongs to the others when its English name has these words. */
  var FAMILIES = ["Toon", "Archfiend", "Gravekeeper", "Guardian", "Dark Scorpion", "Amazoness", "Ninja", "LV", "Elemental Hero", "Destiny Hero", "Ojama",
    "Batteryman", "Dark World", "B.E.S.", "Ancient Gear", "Sphinx", "Machina", "Harpie", "Roid", "Vehicroid", "Chrysalis", "Neo-Spacian", "Alien", "White Knight",
    "Phantom Beast"];
  var BY_NAME = ["Armed Dragon", "Black Luster", "Blue-Eyes", "Buster Blader", "Chaos", "Charmer", "Chthonian", "Cyber Dragon", "Dark Magician", "Forbidden One",
    "Gearfried", "Goblin", "Gradius", "Horus", "Jinzo", "Koala", "Kuriboh", "Magnet Warrior", "Mokey Mokey", "Monarch", "Mystic Swordsman", "Penguin", "Red-Eyes",
    "Silent Magician", "Silent Swordsman", "Skull Servant", "Ultimate Insect", "Vampire"];
  var LABELS = {}, ARCHETYPES = FAMILIES.concat(BY_NAME).map(function (label) { var name = archetype(label); LABELS[name] = label; return name; });
  function archetypeLabel(name) { return LABELS[name] || name.replace(/(^|-)([a-z0-9])/g, function (_x, dash, c) { return (dash && " ") + c.toUpperCase(); }); }

  function archetypesOf(r) { return !r ? [] : [r].concat(r.materials || []).map(function (x) { return x.archetype; }).filter(Boolean); }

  function normalizeSummon(r) {
    var way = SUMMONS[r.summon] ? r.summon : "special", out = { summon: way }, left = MATERIALS_MAX;
    if (way === "special" && SUMMON_WHENS[r.when]) { out.when = r.when; }
    if (way !== "contact") {
      out.materials = [];
      (Array.isArray(r.materials) && (r.materials.length || out.when) ? r.materials : way === "special" ? [{ zone: "graveyard" }] : [{ race: "dragon" }, { race: "warrior" }]).forEach(function (m) {
        if (left < 1) { return; }
        var one = {}, count = Math.min(left, Math.max(1, Math.round(Number(m.count)) || 1));
        left -= count;
        if (count > 1) { one.count = count; }
        if (way === "special" && MATERIAL_ZONES[m.zone]) { one.zone = m.zone; }        // elsewhere the kind of Summon decides
        if (m.named) { one.named = String(m.named).trim(); }
        else if (/^\d+$/.test(m.original) && m.original >= 4000 && m.original <= 6956) { one.original = Number(m.original); }
        else {
          if (archetype(m.archetype)) { one.archetype = archetype(m.archetype); }
          if (m.attribute) { one.attribute = m.attribute; }
          if (m.race) { one.race = m.race; }
          if (Number(m.level_min) > 1) { one.level_min = Math.min(12, Math.round(Number(m.level_min))); }
        }
        out.materials.push(one);
      });
    }
    if (way === "contact" || (way === "special" && out.materials.length)) { out.consume = CONSUMES[r.consume] ? r.consume : way === "contact" ? "shuffle_into_deck" : "banish"; }
    return out;
  }

  function buildSummon(r) {
    var fields = [];
    if (r.summon === "special") { fields.push('from = "hand"'); }
    if (r.when) { fields.push("when = " + value(r.when)); }
    if (r.materials && r.materials.length) {
      fields.push("materials = {\n        " + r.materials.map(function (m) {
        var keys = ["count", "archetype", "attribute", "race", "level_min", "named", "original", "zone"].filter(function (k) { return m[k] !== undefined; });
        return "Material {" + (keys.length ? " " + keys.map(function (k) { return k + " = " + value(m[k]); }).join(", ") + " " : "") + "}";
      }).join(",\n        ") + "\n    }");
    }
    if (r.summon === "contact") { fields.push('recipe = "fusion"', 'counts_as = "special"'); }
    if (r.consume) { fields.push("consume = " + value(r.consume)); }
    return MARK + JSON.stringify(r) + "\nreturn Summon." + (r.summon === "contact" ? "contact_fusion" : r.summon) + " {\n    " + fields.join(",\n    ") + "\n}\n";
  }

  function build(r) {
    if (r.summon) { return buildSummon(r); }
    if (r.rules) {
      return MARK + JSON.stringify(r) + "\nreturn Effect.continuous {\n" + (r.equipped ? "    target = EquippedCard,\n" : "") + "    apply = {\n        "
        + r.rules.map(function (k) { return "Status.rule(" + value(k) + ")"; }).join(",\n        ") + "\n    }\n}\n";
    }
    var t = TIMINGS[r.timing], a = ACTIONS[r.action], fields = t.head.slice(), per = r.per && COUNTS[r.per].of;
    function fill(s, n) { return s.replace("N", n); }
    function among(s) { return r.archetype ? s.replace(/ \}$/, ", archetype = " + value(r.archetype) + " }") : s; }
    if (r.optional) { fields.push("optional = true"); }
    if (r.cost) { fields.push("cost = " + fill(COSTS[r.cost].lua, r.costN)); }
    if (a.summon) { fields.push('summon = "' + a.summon + '"'); }
    else if (a.status) {
      if (a.all) { fields.push(among('target = Target.all { controller = "self" }')); }
      fields.push("apply = " + fill(a.status, per ? "function(ctx)\n        return " + r.n + " * ctx:count " + per + "\n    end" : r.n));
    } else {
      if (a.target) { fields.push("target = " + among(a.target)); }
      if (a.pick) { fields.push("pick = " + among(fill(a.pick, r.n))); }
      if (per) { fields.push("condition = function(ctx)\n        return ctx:count " + per + " > 0\n    end"); }
      fields.push("resolve = function(ctx, event, targets, picks)\n        " + (per
        ? "local count = ctx:count " + per + "\n        if count > 0 then " + fill(a.does, r.n + " * count") + " end"      // it may have changed since
        : fill(a.does, r.n)) + "\n    end");
    }
    return MARK + JSON.stringify(r) + "\nreturn Effect." + t.make + " {\n    " + fields.join(",\n    ") + "\n}\n";
  }

  function parse(text) {
    if (text.slice(0, MARK.length) !== MARK) { return null; }
    try {
      var r = JSON.parse(text.slice(MARK.length, text.indexOf("\n")));
      return build(r) === text ? r : null;
    } catch (e) { return null; }                          // not ours, or changed by hand: it is shown as a script
  }

  var api = { toToml: toToml, slug: slug, timings: timings, actions: actions, counts: counts, costs: costs, canBeOptional: canBeOptional,
    RULES: RULES, RULES_FILE: RULES_FILE, normalizeRules: normalizeRules, rulesOf: rulesOf, RARITIES: RARITIES, nameInk: nameInk,
    normalize: normalize, build: build, parse: parse, normalizeSummon: normalizeSummon, archetype: archetype, archetypeLabel: archetypeLabel, archetypesOf: archetypesOf, ARCHETYPES: ARCHETYPES, FAMILIES: FAMILIES.map(archetype), SUMMONS: SUMMONS, MATERIAL_ZONES: MATERIAL_ZONES, CONSUMES: CONSUMES, SUMMON_WHENS: SUMMON_WHENS, MATERIALS_MAX: MATERIALS_MAX };
  if (typeof module !== "undefined" && module.exports) { module.exports = api; }
  root.TFWriter = api;
})(typeof globalThis !== "undefined" ? globalThis : this);
