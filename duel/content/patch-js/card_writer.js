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
 *   RARITIES, nameInk(card, rarity)     the rarities, and { fill } of the name on the card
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
    var order = ["schema", "id", "name", "description", "type", "subtype", "race", "attribute", "level", "atk", "def", "frame", "abilities", "archetypes", "rarity", "replaces", "copies", "counters_max", "password", "obtain", "names", "filters", "token"];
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
    flipped: { label: "FLIP: when it is flipped face-up", make: "trigger", head: ["on = Event.flipped"] },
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
    ["no_battle_damage", "You take no damage from its battles", "battle"],
    ["not_destroyed_by_battle_once", "Once per turn, not destroyed by battle", "protection"],
    ["not_destroyed_by_effects_once", "Once per turn, not destroyed by effects", "protection"],
    ["not_destroyed_once", "Once per turn, not destroyed by battle or effects", "protection"],
    ["counter_instead", "Loses 1 counter instead of being destroyed", "protection"],
    ["not_attacked", "Cannot be attacked", "protection"],
    ["attacked_first", "The opponent can only attack this monster", "battle"],
    ["two_tributes", "Counts as 2 Tributes for a Tribute Summon", "battle"],
    ["attacks_all", "Attacks every monster of the opponent once", "battle"],
    ["attacks_in_defense", "Can attack in Defense Position, with its ATK", "battle"],
    ["must_attack", "Has to attack if it can", "restriction"],
    ["unaffected_by_monsters", "Unaffected by the effects of other monsters", "protection"],
    ["unaffected_by_opponent", "Unaffected by the opponent's effects", "protection"],
    ["banished_when_leaves", "Is banished when it leaves the field", "restriction"],
    ["from_hand", "Can be activated from the hand, in the opponent's turn too", "activation"],
    ["set_turn", "Can be activated in the turn it is Set", "activation"],
    ["negates_destroyed", "Negates the effects of monsters it destroys by battle", "battle"],
    ["summon_unanswered", "Nobody can answer or negate its Summon", "protection"]
  ].map(function (r) { return { key: r[0], label: r[1], group: r[2] }; });
  /* The rules a card can have: a monster and an Equip Spell those of monsters, a Trap and a Quick-Play Spell how they are activated. */
  function rulesFor(card) {
    var own = card.type === "trap" || (card.type === "spell" && card.subtype === "quick-play");
    return card.type === "monster" || card.subtype === "equip" ? RULES.filter(function (r) { return r.group !== "activation"; }) : own ? RULES.filter(function (r) { return r.group === "activation"; }) : [];
  }
  function normalizeRules(card, keys) {
    var out = { rules: rulesFor(card.type === "spell" && !card.subtype ? { type: "spell", subtype: "equip" } : card).map(function (r) { return r.key; }).filter(function (k) { return keys.indexOf(k) >= 0; }) };
    if (card.type === "spell" && card.subtype !== "quick-play") { out.equipped = true; }        // an Equip Spell gives them to its monster
    return out;
  }
  /* The rules a recipe gives, also one of the time when each rule was an effect. */
  function rulesOf(r) {
    var m = r && !r.rules && ACTIONS[r.action] && /^Status\.rule\("(\w+)"\)$/.exec(ACTIONS[r.action].status);
    return r && r.rules ? r.rules : m ? [m[1]] : [];
  }

  /* The four rarities of Tag Force, and three that its packs do not have: the game keeps their number and shows them as common cards. With the number the game keeps in a card (CardProp.prop6_hi). The name has the color of the printed cards: silver
   * for rare, gold for ultra, with a dark edge that keeps them readable on the light frames; for the others the color that is read best on the frame,
   * black on monsters and white on Spells and Traps. */
  var RARITIES = { common: { label: "Common", raw: 0 }, rare: { label: "Rare", raw: 1, fill: "#eef1f6" }, "super": { label: "Super", raw: 3 },
    ultra: { label: "Ultra", raw: 4, fill: "#ffd84d" }, ultimate: { label: "Ultimate", raw: 5 }, secret: { label: "Secret", raw: 6 }, ghost: { label: "Ghost", raw: 7 } };
  /* How many a deck can have, the forbidden and limited list of the game (inv_get_limit). */
  var COPIES = [["3", "3: no limit"], ["2", "2: Semi-Limited"], ["1", "1: Limited"], ["0", "0: Forbidden"]];
  var OBTAINS = [["start", "3 copies from the start"], ["found", "Has to be found"]];
  /* 8 digits that no card of `taken` has. random() gives a number from 0 to below 1. */
  function freePassword(taken, random) {
    for (;;) {
      var p = String(1 + Math.floor(random() * 99999999)).padStart(8, "0");
      if (taken.indexOf(p) < 0) { return p; }
    }
  }
  function nameInk(card, rarity) {
    var r = RARITIES[rarity] || RARITIES.common;
    return { fill: r.fill || (card.type === "monster" ? "#000000" : "#ffffff") };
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
  /* The kinds of monster with rules of their own in the game. Its card.toml has them among the abilities. */
  var CLASSES = {
    toon: { label: "Toon", help: "It cannot attack in the turn it is Summoned. While you control Toon World it can attack directly, unless your opponent has a Toon: then it has to attack that. It is destroyed when Toon World is destroyed." },
    spirit: { label: "Spirit", help: "It cannot be Special Summoned. In the End Phase of the turn it is Normal Summoned or flipped face-up it returns to the hand." },
    union: { label: "Union", help: "Once per turn it equips itself to one of your monsters, or comes back from there. In battle it is destroyed instead of that monster. What it gives is an effect with the moment To the monster it is equipped to." },
    gemini: { label: "Gemini", help: "Face-up on the field and in the Graveyard it is a Normal Monster, without its effects. You can Normal Summon it again when it is face-up on the field: then it is an Effect Monster until it leaves. One of its 4 effects is that Normal Summon." },
    flip: { label: "Flip", help: "Its effect happens when it is flipped face-up: by a Flip Summon, by an attack or by an effect. That is the effect with the moment FLIP, which is added below. Every monster with such an effect is a Flip monster for the game and for the filters, also one of another kind." } };
  function classOf(card) {
    if (!card || (card.type && card.type !== "monster")) { return ""; }
    return CLASSES[card.ability] ? card.ability : (card.abilities || []).filter(function (a) { return CLASSES[a]; })[0] || "";
  }
  /* A Token is only ever on the field, and it is gone when it leaves it. */
  var TOKEN_TIMINGS = ["always", "ignition", "quick", "quick_activation", "summon", "attacks", "standby", "end_phase", "battle_end", "battle_damage", "destroys", "battles", "battled", "any_summon", "spell", "targeted", "control_changed", "position_changed", "negated", "would_be_destroyed"];
  /* What happens to other cards or to a player, for a card that is face-up on the field. */
  var WATCHES = ["another_destroyed", "another_sent_to_graveyard", "another_banished", "another_returned_to_hand", "another_returned_to_deck", "another_attacks", "another_battles", "another_position_changed", "chain_over", "player_draws", "player_gains_lp", "player_damaged"];
  function timings(card) {
    var keys;
    if (card.type === "monster" && card.token) { keys = TOKEN_TIMINGS.slice(); }
    else if (card.type === "monster") { keys = ["normal_summon", "summon", "flipped", "attacks", "destroyed_battle", "to_graveyard", "standby", "battle_end", "draw_phase", "ignition", "quick", "quick_activation", "always", "discarded", "milled", "destroyed", "destroyed_effect", "would_be_destroyed", "end_phase",
      "leaves_field", "banished", "battle_damage", "destroys", "any_summon", "spell", "targeted", "attacked", "battles", "battled", "drawn", "added_to_hand", "returned_to_deck", "control_changed", "position_changed", "negated", "from_hand", "from_hand_quick", "from_hand_activation", "from_graveyard"]; }
    else if (card.subtype === "equip") { keys = ["equipped", "activate"].concat(EQUIP_TIMINGS); }
    else if (card.subtype === "ritual") { keys = ["ritual"]; }
    else if (card.subtype === "field" || card.subtype === "continuous") { keys = ["always", "ignition", "standby", "end_phase", "battle_end", "draw_phase", "any_summon", "spell", "activate"].concat(card.type === "trap" ? ["on_attack", "on_summon", "on_activation"] : [], ["leaves_field", "to_graveyard", "destroyed"]); }
    else if (card.subtype === "counter") { keys = ["on_activation", "on_summon_try"]; }
    else { keys = card.type === "trap" ? ["activate", "on_attack", "on_summon", "on_activation", "on_summon_try"].concat(Object.keys(ANSWERS)) : card.subtype === "quick-play" ? ["activate", "on_attack", "on_summon", "on_activation"].concat(Object.keys(ANSWERS)) : ["activate"]; }
    if (card.type === "monster" && !card.token) { keys.push("own_summon"); }
    if (card.type === "monster" ? !card.token : card.subtype === "continuous" || (card.type === "trap" && card.subtype !== "counter")) { keys.push("equipped"); }        // with "Equip this card to a monster"
    if (card.type !== "monster" && !isEquip(card) && keys.indexOf("equipped") >= 0) { keys = keys.concat(EQUIP_TIMINGS.filter(function (k) { return k !== "ignition" && keys.indexOf(k) < 0; })); }
    if (keys.indexOf("always") >= 0) { keys = keys.concat(WATCHES); }
    if (keys.indexOf("always") >= 0 || keys.indexOf("equipped") >= 0) { keys.push("other_destroyed"); }
    if (card.type !== "monster" && card.subtype !== "ritual") { keys.push("from_graveyard"); }
    if (card.type === "spell" || card.type === "trap") { keys.push("set_destroyed"); }
    if ((card.type === "spell" || card.type === "trap") && card.subtype !== "ritual" && keys.indexOf("to_graveyard") < 0) { keys.push("to_graveyard"); }
    return keys.map(function (k) { return { key: k, label: (TIMINGS[k] || PROGRAM_TIMINGS[k]).label }; });
  }
  /* The moments of an Equip Spell beside its activation; in battle it is its monster that does something. */
  var EQUIP_TIMINGS = ["ignition", "equipped_attacks", "equipped_battle_damage", "equipped_destroys", "equipped_battled", "to_graveyard", "destroyed", "destroyed_effect", "leaves_field", "standby", "end_phase", "battle_end"];
  function isEquip(card) { return Boolean(card) && card.type === "spell" && card.subtype === "equip"; }
  /* The short choices of a Spell or Trap that stays on the field are only about what holds as long as it is there. */
  function isShort(timing, card) {
    if (card && card.type !== "monster" && (["to_graveyard", "leaves_field", "destroyed"].indexOf(timing) >= 0 || (["continuous", "field"].indexOf(card.subtype) >= 0 && ["activate", "on_attack", "on_summon", "on_activation"].indexOf(timing) >= 0))) { return false; }
    return Boolean(TIMINGS[timing]) && !(isEquip(card) && timing !== "equipped") && !(card && !isEquip(card) && timing === "equipped") && !(card && card.type !== "monster" && ["ignition", "standby"].indexOf(timing) >= 0); }
  function actions(timing, card) {
    if (!isShort(timing, card)) { return []; }    // a moment only the programs have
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
    var make = (TIMINGS[timing] || PROGRAM_TIMINGS[timing]).make;
    return make === "continuous" ? [] : list(COSTS, function (k) { return !COSTS[k].make || COSTS[k].make.indexOf(make) >= 0; });
  }
  /* "If ... you can": what the player may refuse can miss its timing, unless the card says it does not. */
  function canBeOptional(timing) { return timing !== "would_be_destroyed" && timing !== "other_destroyed" && (TIMINGS[timing] || PROGRAM_TIMINGS[timing]).make === "trigger"; }

  function pickKey(options, key) { return options.some(function (o) { return o.key === key; }) ? key : options.length ? options[0].key : undefined; }
  function bounded(rule, n) {
    n = Math.round(Number(n));
    return Number.isFinite(n) && n !== 0 ? Math.min(rule.high, Math.max(rule.low, n)) : rule.start;
  }
  function normalize(card, r) {
    if (r.program) { return normalizeProgram(card, r); }
    var out = { timing: pickKey(timings(card).filter(function (t) { return isShort(t.key, card); }), r.timing) }, amount, per, cost;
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

  // ---------------------------------------------------------------- programs: any condition, any cost and up to PROGRAM_STEPS actions
  /* { program: 1, timing, optional, cost, if, do: [step] }
   *   cost   { kind: COST_KINDS, n, filter }
   *   if     { kind: "count", side, from: [zone], filter, cmp: "at_least" | "at_most", n }, { kind: "life", side, cmp, n } or { kind: "counters", cmp, n }
   *          { kind: "did", who: DEED_WHO, what: DEEDS or POINTS, when: DEED_WHENS, cmp, n, filter, cause }, { kind: "phase", side, phases: [PHASES] },
   *          { kind: "compare", of: "cards" | "life", cmp: "more" | "fewer" | "equal", from, filter }
   *   cause  where the event comes from, of the moment (causeOf) and of a "did" condition (deedCauseOf): { by: BYS, why: [WHYS], how: [HOWS], from, to: [zone],
   *          card: the filter of the card that did it, used: of one of the monsters used for the Summon }
   *   ifs, costs   more of them, each with join: "and" | "or"; "and" binds more. A cost can have up_to: true, the player pays with 1 to n cards
   *   waits  "hand" | "graveyard" | "banished": where the card is while it waits for one of the moments in WAITS
   *   per can also be { paid: true }, { chosen: true } or { die: true }; a filter like: { card: LIKE_CARDS, named: LIKE_NAMED, level, atk, def: LIKE_STATS, same: [LIKE_SAME] },
   *   the card compared with another one the effect knows
   *   turn   whose, for the moments in TURNS; one_of: true, the player chooses one of the actions, chooser: "opponent" does; chance { kind: CHANCES, min }
   *   step   { verb: VERBS, side, from: [zone], pick: PICKS, count, filter, n, per: { side, from, filter } or { counters: true }, rules: [key],
   *            mode: MODES, until: "field" | "next_turn", if_did, maybe: true, the effect can be used when this action is not possible, by: "opponent", top: n, place: PLACES, position: POSITIONS, dest: "opponent",
   *            up_to: true, the player can stop before count cards; no_target: true, of: { card: OF_CARDS, stat: STATS } (then n is a percentage of it, or points for each Level),
   *            token: the id of a Token card, or original: the number of a Token of the game (GAME_TOKENS); then without attribute, race, level, n, def, keep, attribute, race, level, def, forbid: [FORBIDS] }
   *   filter { card, monster: [], spell: [], attribute, race, level_min, level_max, atk_min, atk_max, def_min, def_max, archetype, named, original,
   *            cards: [id or number], instead of named and original for more than one card; attribute, race and archetype can be lists too: one of them is enough,
   *            face, position, other }
   * Every field that is missing accepts anything. normalizeProgram keeps only what the verb can use. */
  var PROGRAM_STEPS = 5;
  var TURNS = { battle_end: ["Your turn", "The opponent's turn", "Every turn"],
    standby: ["Your turn", "The opponent's turn", "Every turn"], end_phase: ["Your turn", "The opponent's turn", "Every turn"],
    any_summon: ["You Summon it", "The opponent Summons it", "Either player"], other_destroyed: ["Your monster", "The opponent's monster", "Either player's"], another_destroyed: ["Your card", "The opponent's card", "Either player's"],
    another_sent_to_graveyard: ["Your card", "The opponent's card", "Either player's"], another_banished: ["Your card", "The opponent's card", "Either player's"], another_returned_to_hand: ["Your card", "The opponent's card", "Either player's"], another_returned_to_deck: ["Your card", "The opponent's card", "Either player's"], another_attacks: ["Your monster", "The opponent's monster", "Either player's"],
    player_draws: ["You", "Your opponent", "Either player"], player_gains_lp: ["You", "Your opponent", "Either player"], player_damaged: ["You", "Your opponent", "Either player"], spell: ["Your Spell", "The opponent's Spell", "Either player's"],
    another_battles: ["Your monster", "The opponent's monster", "Either player's"], another_position_changed: ["Your monster", "The opponent's monster", "Either player's"] };
  /* A Trap or Quick-Play Spell that is activated when something happens: the same events as those a card on the field waits for. */
  var ANSWERS = { on_destroyed: "another_destroyed", on_sent_to_graveyard: "another_sent_to_graveyard", on_banished: "another_banished", on_returned_to_hand: "another_returned_to_hand", on_draw: "player_draws", on_gain_lp: "player_gains_lp", on_damage: "player_damaged", on_battle: "another_battles" };
  Object.keys(ANSWERS).forEach(function (k) { TURNS[k] = TURNS[ANSWERS[k]]; });
  /* Answers to what a player does: the opponent, if the author does not say otherwise ("self" or "both"). */
  var DOES = ["on_attack", "on_summon", "on_activation", "quick_activation", "from_hand_activation"], DOERS = { "": "Your opponent", self: "You", both: "Either player" };
  /* What an activation has to target. */
  var AIM_TIMINGS = ["on_activation", "quick_activation", "from_hand_activation"], AIMS = { "this": "This card", yours: "A card you control", any: "Any card" };
  /* What an attack is declared on. */
  var ATTACK_AIMS = { any: "A monster", player: "The player: a direct attack" }, ATTACK_TIMINGS = ["on_attack", "another_attacks"];
  function aimsOf(card, timing) {
    if (ATTACK_TIMINGS.indexOf(timing) >= 0) { return Object.keys(ATTACK_AIMS); }
    return AIM_TIMINGS.indexOf(timing) < 0 ? [] : Object.keys(AIMS).filter(function (k) { return k !== "this" || timing === "quick_activation"; });
  }
  /* What an activation has to do: one of these is enough. [as a choice, in words] */
  var EFFECTS = { destroy_monster: ["Destroys a monster", "destroys a monster"], destroy_spell_trap: ["Destroys a Spell or Trap", "destroys a Spell or Trap"], damage: ["Inflicts damage", "inflicts damage"], damage_you: ["Inflicts damage to you", "inflicts damage to you"],
    discard_you: ["Makes you discard", "makes you discard"], special_summon: ["Special Summons", "Special Summons a monster"], draw: ["Draws cards", "draws cards"], graveyard: ["Uses cards in a Graveyard", "takes or targets cards in a Graveyard"] };
  /* The cards an action takes can be linked to this card: what happens to them when it leaves the field. */
  var LINKS = { keep: "Nothing happens to them", destroy: "They are destroyed", banish: "They are banished", hand: "They return to the hand", deck: "They return to the Deck", graveyard: "They go to the Graveyard", control: "Control of them goes back" };
  var LINK_VERBS = ["choose", "summon", "control", "position", "face_down", "face_up", "atk", "def", "disable", "rule", "level", "attribute", "race", "banish", "counter"];
  function canLink(card, timing, verb, pick) {
    return !passiveTiming(timing) && LINK_VERBS.indexOf(verb) >= 0 && ["choose", "all", "random", "culprit", "other", "chosen"].indexOf(pick) >= 0 && (!card || card.type === "monster" || ["continuous", "field", "equip"].indexOf(card.subtype) >= 0);
  }
  /* Kinds of counters, in the order of the numbers in cards.bin (include/host_cards.h): the first two are the game's own. */
  var COUNTERS = { spell: "Spell Counter", a: "A-Counter", venom: "Venom Counter", fog: "Fog Counter", ice: "Ice Counter", clock: "Clock Counter", wedge: "Wedge Counter", bushido: "Bushido Counter", psychic: "Psychic Counter",
    shine: "Shine Counter", worm: "Worm Counter", plant: "Plant Counter", thunder: "Thunder Counter", dragon: "Dragon Counter", gem: "Gem Counter", feather: "Feather Counter", time: "Time Counter", deck: "Deck Counter",
    one: "Counter of your own 1", two: "Counter of your own 2", three: "Counter of your own 3" };
  var COUNTERS_ON = { this: "this card", self: "your field", opponent: "your opponent's field", both: "the field" };
  function counterKind(x, any) { return Object.prototype.hasOwnProperty.call(COUNTERS, x) && x !== "spell" ? x : any && x === "any" ? "any" : undefined; }
  function counterWord(kind, n) { return (kind === "any" ? "counter" : kind && COUNTERS[kind].indexOf("Counter of your own") === 0 ? "counter \"" + COUNTERS[kind].slice(-1) + "\"" : COUNTERS[kind || "spell"]) + (n === 1 || !n ? "" : "s"); }
  /* What a player can declare; a filter or a change can ask for it as long as the card is on the field. */
  var DECLARES = { race: "A Type", attribute: "An attribute", level: "A Level", kind: "Monster, Spell or Trap", name: "A card name" };
  var PLACES = { top: "On top", bottom: "On the bottom", shuffle: "Shuffled into it" }, POSITIONS = { defense: "Face-up Defense", face_down: "Face-down Defense" };
  var FORBIDS = { attack: "declare attacks", battle_phase: "begin the Battle Phase", spell_trap: "activate Spells and Traps", special_summon: "Special Summon",
    normal_summon: "Normal Summon or Set monsters", draw: "draw in the next Draw Phase", battle_damage: "take battle damage", monster_effects: "activate the effects of monsters", next_turn: "take the next turn",
    standby: "have a Standby Phase", main_1: "have a Main Phase 1", main_2: "have a Main Phase 2", spells: "activate Spells", traps: "activate Traps",
    deck_to_hand: "add cards from the Deck to the hand, except by drawing them", banish: "banish cards", tribute_summon: "Tribute Summon monsters" };
  /* As long as a card is there, and only then; and those that can be about some monsters only. */
  var STANDING = ["deck_to_hand", "banish", "tribute_summon"], SUMMON_FORBIDS = ["special_summon", "normal_summon", "tribute_summon"], CARD_FORBIDS = ["spell_trap", "spells", "traps", "monster_effects"];
  var ONE_KINDS = { race: "Type", attribute: "attribute" };
  function forbidsSome(timing, forbid) { return passiveTiming(timing) && [SUMMON_FORBIDS, CARD_FORBIDS].some(function (all) { return (forbid || []).every(function (k) { return all.indexOf(k) >= 0; }); }); }
  var SIDES = { self: "yours", opponent: "your opponent's", both: "both players'" };
  var ZONES = { monster: "Monster Zone", spell_trap: "Spell and Trap Zone", hand: "Hand", deck: "Deck", graveyard: "Graveyard", banished: "Banished", extra: "Extra Deck" };
  var PICKS = { choose: "You choose", all: "All that fit", random: "At random", self: "This card", culprit: "The card it is about", chosen: "The cards chosen before",
    equipped: "The equipped monster", used: "The cards used for its Summon", other: "The other card" };
  var ON_FIELD = ["monster", "spell_trap"];
  /* who: amounts of a player; from: zones the cards can come from; to: cards move there */
  var VERBS = {
    damage: { label: "Damage", who: true, amount: points(500), per: true },
    gain_lp: { label: "Gain life points", who: true, amount: points(500), per: true },
    life: { label: "Double, halve or set life points", who: true },
    draw: { label: "Draw", who: true, amount: cards(5), per: true },
    mill: { label: "Send cards from the top of the Deck to the Graveyard", who: true, amount: cards(10), per: true },
    destroy: { label: "Destroy", from: ON_FIELD },
    pay: { label: "Pay life points", amount: points(500) },
    reveal: { label: "Reveal cards", from: ["hand", "monster", "spell_trap", "deck", "extra"] },
    excavate: { label: "Reveal cards from the top of a Deck", who: true, amount: { label: "Cards", low: 1, high: 60, step: 1, start: 1 }, per: true },
    declare: { label: "Declare a Type, an attribute, a name...", who: true },
    open_hand: { label: "A hand stays revealed", who: true, timings: ["always"] },
    banish: { label: "Banish", from: ["monster", "spell_trap", "hand", "graveyard", "deck", "extra"] },
    send: { label: "Send to the Graveyard", from: ["monster", "spell_trap", "hand", "deck", "extra", "banished"] },
    discard: { label: "Discard cards", from: ["hand"] },
    place: { label: "Put a Spell or Trap on the field", from: ["hand", "deck", "graveyard", "banished"], mine: true },
    move: { label: "Move to another zone of the field", from: ["monster", "spell_trap"] },
    to_hand: { label: "Return or add to the hand", from: ["monster", "spell_trap", "graveyard", "deck", "banished"] },
    to_deck: { label: "Return to the Deck", from: ["monster", "spell_trap", "hand", "graveyard", "banished", "deck"] },
    own_summon: { label: "It comes", timings: ["own_summon"] },
    summon: { label: "Special Summon", from: ["hand", "deck", "graveyard", "banished", "extra", "spell_trap"], usual: 5, monsters: true, dest: true },
    atk: { label: "Change ATK", from: ["monster"], monsters: true, amount: { label: "Points (negative to lower)", low: -10000, high: 10000, step: 100, start: 500 }, per: true },
    def: { label: "Change DEF", from: ["monster"], monsters: true, amount: { label: "Points (negative to lower)", low: -10000, high: 10000, step: 100, start: 500 }, per: true },
    position: { label: "Change the battle position", from: ["monster"], monsters: true },
    face_down: { label: "Turn face-down", from: ["monster"], monsters: true },
    face_up: { label: "Turn face-up", from: ["monster"], monsters: true },
    control: { label: "Take control", from: ["monster"], monsters: true, theirs: true },
    negate: { label: "Negate that activation", timings: ["on_activation", "quick_activation", "from_hand_activation"] },
    fusion: { label: "Fusion Summon 1 monster" },
    ritual: { label: "Ritual Summon 1 monster" },
    ritual_material: { label: "Is worth more for a Ritual Summon", from: ["monster"], monsters: true, timings: ["always"], monster: true },
    rule: { label: "Has rules", temporary: "Give rules until the end of the turn", from: ["monster"], monsters: true, rules: true },
    disable: { label: "Negate the effects of cards", from: ON_FIELD },
    level: { label: "Change the Level", from: ["monster"], monsters: true, amount: { label: "Levels (negative to lower)", low: -12, high: 12, step: 1, start: 1 } },
    attribute: { label: "Change the attribute", from: ["monster"], monsters: true },
    name: { label: "Give the name of another card", from: ["monster"], monsters: true },
    race: { label: "Change the type", from: ["monster"], monsters: true },
    counter: { label: "Put or remove counters", from: ON_FIELD, amount: { label: "Counters (negative to remove)", low: -99, high: 99, step: 1, start: 1 }, per: true },
    wear: { label: "Equip this card to a monster", from: ["monster"], monsters: true },
    lay: { label: "Put monsters in your Spell & Trap Zone, as Continuous Spells", from: ["monster", "hand", "deck", "graveyard", "banished"], monsters: true, mine: true },
    equip: { label: "Equip a monster to this one", from: ["monster", "hand", "graveyard", "deck", "banished"], usual: 3, monsters: true, amount: { label: "ATK it gives", low: 0, high: 10000, step: 100, start: 500 } },
    attach: { label: "Equip this card to a monster", from: ["monster", "graveyard"], monsters: true, dest: false },
    swap: { label: "Exchange control with this monster", from: ["monster"], monsters: true, theirs: true },
    token: { label: "Special Summon Tokens", dest: true },
    negate_attack: { label: "Negate the attack", timings: ["on_attack", "another_attacks", "attacked"] },
    negate_summon: { label: "Negate the Summon and destroy the monster", timings: ["on_summon_try"] },
    end_battle: { label: "End the Battle Phase" },
    forbid: { label: "A player cannot...", who: true },
    one_kind: { label: "Only monsters of 1 Type or attribute", who: true, timings: ["always"] },
    block: { label: "Close free zones, as long as this card is there", who: true, amount: { label: "Zones", low: 1, high: 5, step: 1, start: 1 } },
    look_hand: { label: "Look at a hand", who: true },
    look_deck: { label: "Look at the top of a Deck", who: true, amount: { label: "Cards", low: 1, high: 10, step: 1, start: 3 } },
    order: { label: "Put the top cards of a Deck in any order", who: true, amount: { label: "Cards", low: 2, high: 10, step: 1, start: 3 } },
    damage_rule: { label: "Change the damage a player takes", who: true },
    more_summons: { label: "More Normal Summons", who: true, amount: { label: "How many more", low: 1, high: 5, step: 1, start: 1 } },
    hand_limit: { label: "Change the hand limit", who: true, amount: { label: "Cards at the end of the turn", low: 0, high: 60, step: 1, start: 7 }, timings: ["always"] },
    draw_more: { label: "Draw more in the Draw Phase", who: true, amount: { label: "Cards more", low: 1, high: 5, step: 1, start: 1 }, timings: ["always"] },
    banish_instead: { label: "Cards are banished instead of going to the Graveyard", who: true, timings: ["always"] },
    win: { label: "Win the duel", who: true },
    give: { label: "Give monsters the effects below that are for them", from: ["monster"], monsters: true },
    copy: { label: "This card takes the name and effects of another monster", from: ["monster", "graveyard", "banished"], monsters: true },
    wake: { label: "Make a Gemini monster an Effect Monster", from: ["monster"], monsters: true },
    union: { label: "Equip itself to a monster, or come back (Union)", from: ["monster"], monsters: true, timings: ["ignition"] },
    immune: { label: "Is unaffected by some cards", from: ["monster"], monsters: true, timings: ["always", "equipped"] },
    battle_damage: { label: "Change its battle damage", from: ["monster"], monsters: true, timings: ["always", "equipped"] },
    attack_cost: { label: "Attacks at a cost", from: ["monster"], monsters: true, timings: ["always", "equipped"], amount: points(500) },
    retarget: { label: "Make it attack another monster", from: ["monster"], monsters: true, timings: ["on_attack", "another_attacks", "attacked"] },
    attack_player: { label: "Make it a direct attack", timings: ["on_attack", "another_attacks", "attacked"] },
    attack_again: { label: "Can attack once more", from: ["monster"], monsters: true },
    swap_stats: { label: "Swap ATK and DEF", from: ["monster"], monsters: true },
    become_monster: { label: "This card becomes a monster" },
    choose: { label: "Choose cards for the next actions", from: ["monster", "spell_trap", "hand", "graveyard", "banished"] },
    perish: { label: "This card is destroyed", from: ON_FIELD, timings: ["always"] },
    tributes: { label: "Normal Summon with other Tributes", from: ["hand"], monsters: true, amount: { label: "Tributes", low: 0, high: 3, step: 1, start: 1 }, timings: ["always"] },
    two_tributes: { label: "Counts as 2 Tributes for some monsters", from: ["monster"], monsters: true, timings: ["always"], monster: true },
    use_for: { label: "What it can be Tributed or used for", from: ["monster"], monsters: true, timings: ["always", "equipped"] },
    summon_if: { label: "Can be Summoned only if the condition is met", from: ["hand"], monsters: true, timings: ["always"], monster: true },
    set_again: { label: "Set this card again, instead of sending it to the Graveyard" },
    throw: { label: "Nothing else: only the throw, which the card remembers" },
    nothing: { label: "Nothing else: only the cost" }
  };
  /* Where a Fusion Summon takes its materials, and what becomes of them; without a word the first two, and to the Graveyard. */
  var FUSION_FROM = ["monster", "hand"], FUSION_ZONES = ["monster", "hand", "deck", "graveyard", "banished"], RITE_ZONES = ["hand", "deck", "graveyard", "banished"];
  var NAME_PLACES = ["field", "graveyard"];
  var RITUAL_MATERIALS = { whole: "It is enough alone", graveyard: "It can be banished from the Graveyard for it" };
  var FUSED = { "": "Go to the Graveyard", banish: "Are banished", deck: "Are shuffled into the Deck" };
  /* What use_for speaks about; the order is that of HOST_USE_. */
  var USES = { summon: "Tributed for a Tribute Summon", cost: "Tributed for a cost or an effect", ritual: "used for a Ritual Summon", fusion: "used for a Fusion Summon" };
  var CONTINUOUS_VERBS = ["atk", "def", "swap_stats", "rule", "immune", "damage_rule", "more_summons", "hand_limit", "open_hand", "draw_more", "banish_instead", "disable", "level", "attribute", "race", "forbid", "one_kind", "control", "battle_damage", "attack_cost", "perish", "tributes", "two_tributes", "use_for", "ritual_material", "summon_if", "name"];
  /* The actions in the order an editor shows them. */
  /* The actions that take cards from a zone to another, by where they go: for an author they are one action. */
  var MOVES = { to_hand: "The hand", to_deck: "The Deck", send: "The Graveyard", banish: "The banished cards", summon: "The Monster Zone (Special Summon)", place: "The Spell and Trap Zone", move: "Another zone of the same field" };
  var VERB_GROUPS = [["Cards", ["to_hand", "to_deck", "send", "banish", "place", "move", "discard", "destroy", "perish", "choose", "equip", "wear", "lay", "banish_instead"]], ["Summon", ["summon", "token", "become_monster", "fusion", "ritual", "ritual_material", "tributes", "two_tributes", "use_for", "summon_if", "more_summons"]],
    ["Monsters", ["atk", "def", "swap_stats", "attack_again", "battle_damage", "attack_cost", "level", "attribute", "race", "name", "copy", "give", "rule", "immune", "union", "wake", "attach", "position", "face_down", "face_up", "control", "swap", "counter"]],
    ["Life points", ["damage", "gain_lp", "pay", "life", "damage_rule"]], ["Deck and hand", ["draw", "mill", "draw_more", "hand_limit", "reveal", "excavate", "declare", "look_hand", "open_hand", "look_deck", "order"]],
    ["Stop something", ["negate", "negate_summon", "negate_attack", "retarget", "attack_player", "disable", "end_battle", "set_again", "block", "one_kind", "forbid"]], ["The duel", ["win", "throw", "nothing"]]];
  var DAMAGE_CHANGES = { none: "They take none", half: "It is halved", double: "It is doubled", reflect: "The other player takes it" };
  var DAMAGE_RULES = Object.assign({}, DAMAGE_CHANGES, { turn: "Damage is gained, a gain is damage" });
  var DAMAGE_KINDS = { battle: "Battle damage", effects: "Effect damage", gained: "Life points they gain" };
  var LIMITS = { name: "Once per turn, all copies together", duel: "Once per duel, all copies together" };
  /* Effects with the same number are one choice of the player: how many of them he can take in one activation. */
  var GROUPS = { one: "Only one of them", more: "One or more of them" }, GROUPS_MAX = 7;
  function canGroup(timing) { return ["always", "equipped", "own_summon", "would_be_destroyed", "other_destroyed", "ritual"].indexOf(timing) < 0; }
  var INSTEAD_BY = { battle: "Only in battle", effects: "Only by an effect" };
  var COST_KINDS = { none: { label: "Nothing" }, life: { label: "Pay life points", amount: points(500) },
    half_life: { label: "Pay half your life points" },
    discard: { label: "Discard cards", amount: cards(5), filter: true },
    tribute_self: { label: "Tribute this card", make: ["ignition", "quick"] },
    tribute: { label: "Tribute your monsters", amount: cards(3), filter: true },
    banish_grave: { label: "Banish cards of your Graveyard", amount: cards(5), filter: true },
    send_field: { label: "Send your cards from the field to the Graveyard", amount: cards(3), filter: true },
    to_hand: { label: "Return your cards from the field to the hand", amount: cards(3), filter: true },
    to_deck: { label: "Return cards of your hand to the Deck", amount: cards(5), filter: true },
    banish_hand: { label: "Banish cards of your hand", amount: cards(5), filter: true },
    reveal: { label: "Reveal cards of your hand", amount: cards(5), filter: true },
    banish_field: { label: "Banish your cards from the field", amount: cards(3), filter: true },
    grave_to_deck: { label: "Return cards of your Graveyard to the Deck", amount: cards(5), filter: true },
    send_deck: { label: "Send cards from your Deck to the Graveyard", amount: cards(5), filter: true },
    mill: { label: "Send the top cards of your Deck to the Graveyard", amount: cards(10) },
    send_self: { label: "Send this card to the Graveyard", self: true },
    banish_self: { label: "Banish this card", self: true },
    self_to_hand: { label: "Return this card to the hand", self: true },
    move: { label: "Move cards", amount: cards(5), filter: true },
    counters: { label: "Remove counters", amount: { label: "Counters", low: 1, high: 99, step: 1, start: 1 }, make: ["activate", "trigger", "ignition", "quick", "continuous", "summon"] } };
  /* Where the cards of a cost "move" can go; Tributes are monsters of the field. */
  var GOES = { graveyard: "To the Graveyard", banished: "Banished", hand: "To the hand", deck: "To the Deck", tribute: "Tributed" };
  var MONSTER_KINDS = ["normal", "effect", "fusion", "ritual", "flip"], SPELL_KINDS = ["normal", "continuous", "equip", "field", "quick-play", "ritual", "counter"];
  var CARD_TYPES = { monster: "Monster", spell: "Spell", trap: "Trap" };
  var PROGRAM_TIMINGS = { own_summon: { label: "To Special Summon it by its own way", make: "summon" }, battle_end: { label: "At the end of the Battle Phase", make: "trigger" }, draw_phase: { label: "Instead of your normal draw", make: "trigger" },
    discarded: { label: "When it is discarded from the hand", make: "trigger" }, milled: { label: "When it is sent from the Deck to the Graveyard", make: "trigger" },
    destroyed: { label: "When it is destroyed, by battle or by an effect", make: "trigger" },
    destroyed_effect: { label: "When it is destroyed by a card effect", make: "trigger" }, end_phase: { label: "In the End Phase", make: "trigger" },
    leaves_field: { label: "When it leaves the field", make: "trigger" }, banished: { label: "When it is banished", make: "trigger" },
    battle_damage: { label: "When it inflicts battle damage to the opponent", make: "trigger" }, destroys: { label: "When it destroys a monster by battle", make: "trigger" },
    equipped_attacks: { label: "When the equipped monster declares an attack", make: "trigger" }, equipped_battle_damage: { label: "When the equipped monster inflicts battle damage to the opponent", make: "trigger" },
    equipped_destroys: { label: "When the equipped monster destroys a monster by battle", make: "trigger" },
    battles: { label: "When it battles a monster, before the damage", make: "trigger" }, battled: { label: "When it has battled a monster, after the damage", make: "trigger" },
    equipped_battled: { label: "When the equipped monster has battled a monster, after the damage", make: "trigger" },
    any_summon: { label: "When another monster is Summoned", make: "trigger" }, spell: { label: "When a Spell resolves", make: "trigger" },
    targeted: { label: "When a card effect targets it", make: "trigger" }, drawn: { label: "When it is drawn", make: "trigger" },
    on_summon_try: { label: "When the opponent would Summon a monster", make: "activate" },
    would_be_destroyed: { label: "Instead of being destroyed", make: "trigger" },
    other_destroyed: { label: "Instead of another monster being destroyed", make: "trigger" },
    another_destroyed: { label: "When another card is destroyed", make: "trigger" }, another_sent_to_graveyard: { label: "When another card is sent to the Graveyard", make: "trigger" },
    another_banished: { label: "When another card is banished", make: "trigger" }, another_attacks: { label: "When another monster attacks", make: "trigger" },
    another_battles: { label: "When a monster battles, during damage calculation", make: "trigger" }, another_position_changed: { label: "When the battle position of another monster changes", make: "trigger" },
    chain_over: { label: "After a chain of 2 or more", make: "trigger" }, on_battle: { label: "When a monster battles, during damage calculation", make: "activate" },
    player_draws: { label: "When a player draws", make: "trigger" }, player_gains_lp: { label: "When a player gains life points", make: "trigger" },
    player_damaged: { label: "When a player takes damage", make: "trigger" },
    attacked: { label: "When it is attacked", make: "trigger" },
    added_to_hand: { label: "When it is added or returned to the hand, not drawn", make: "trigger" }, returned_to_deck: { label: "When it is returned to the Deck", make: "trigger" },
    control_changed: { label: "When the other player takes control of it", make: "trigger" }, position_changed: { label: "When its battle position changes", make: "trigger" },
    negated: { label: "When its effect or activation is negated", make: "trigger" },
    another_returned_to_hand: { label: "When another card returns to the hand", make: "trigger" }, another_returned_to_deck: { label: "When another card returns to the Deck", make: "trigger" },
    on_destroyed: { label: "When a card is destroyed", make: "activate" }, on_sent_to_graveyard: { label: "When a card is sent to the Graveyard", make: "activate" }, on_banished: { label: "When a card is banished", make: "activate" },
    on_returned_to_hand: { label: "When a card returns to the hand", make: "activate" }, on_draw: { label: "When a player draws", make: "activate" }, on_gain_lp: { label: "When a player gains life points", make: "activate" }, on_damage: { label: "When a player takes damage", make: "activate" },
    set_destroyed: { label: "When it is destroyed while it is Set", make: "trigger" },
    quick_activation: { label: "In answer, when your opponent activates a card", make: "quick" }, from_hand_activation: { label: "From your hand, when your opponent activates a card", make: "quick", from: "hand" },
    from_hand: { label: "Once per turn, in your Main Phase, from your hand", make: "ignition", from: "hand" },
    from_hand_quick: { label: "Once per turn, in either player's turn, from your hand", make: "quick", from: "hand" },
    from_graveyard: { label: "Once per turn, in your Main Phase, from your Graveyard", make: "ignition", from: "graveyard" } };
  var MODES = { set: "Becomes a value", double: "Is doubled", half: "Is halved" };
  /* What an amount can be taken from: a card, or the life points of a player. "each": the very monster an action changes. "chosen": those of the last
   * action that chose cards, together. A number that is on the field and face-up is the one of now; of a card that has left, the last one it had. */
  var OF_CARDS = { self: "This card", each: "The monster that changes", chosen: "The cards chosen before", culprit: "The monster it is about",
    cards: "Cards somewhere, together", paid: "The cards that paid the cost", other: "The other card", used: "The cards used for its Summon", behind: "The LP your opponent has more than you", ahead: "The LP you have more than your opponent", event: "The points it is about", you: "Your life points", opponent: "Your opponent's life points" };
  var STATS = { atk: "ATK", def: "DEF", base_atk: "Original ATK", base_def: "Original DEF", level: "Level", counters: "Counters" };
  var OF_VERBS = ["damage", "gain_lp", "life", "atk", "def", "equip", "level", "draw", "counter"], OF_LIFE = ["you", "opponent", "behind", "ahead", "event"];
  var EVENT_POINTS = ["player_gains_lp", "player_damaged", "on_gain_lp", "on_damage", "battle_damage", "equipped_battle_damage"];
  /* Its part in a battle: for the moments in ROLE_TIMINGS, and for "only if the monster it battles is". */
  var ROLES = { attacker: "When it attacks", target: "When it is attacked", direct: "When it attacks directly" }, ROLE_TIMINGS = ["battles", "battled", "equipped_battled"];
  /* The actions that can ask about the monster it battles: they hold only while the damage is calculated then. */
  var FOE_VERBS = ["atk", "def", "rule", "battle_damage"];
  var WHOSE_DAMAGE = { inflicts: "What it inflicts", takes: "What its player takes from its battles" }, PAYS = { life: "Life points", tribute: "Tribute another monster" };
  /* What a throw can give, when each action says its results: the number of heads, or of the die. */
  function resultsOf(c) { return !c || !c.each ? [] : c.kind === "die" ? [1, 2, 3, 4, 5, 6] : c.kind === "coin" ? [0, 1, 2, 3].slice(0, whole(c.coins, 1, 3, 1) + 1) : []; }
  function resultWords(c, list) {
    if (c.kind === "die") { return "on " + list.join(", ").replace(/, (\d)$/, " or $1"); }
    if ((c.coins || 1) === 1) { return "on " + list.map(function (n) { return n ? "heads" : "tails"; }).join(" or "); }
    return "on " + list.join(" or ") + " head" + (list.length === 1 && list[0] === 1 ? "" : "s");
  }
  var CHANCES = { none: "No", coin: "Toss a coin: only on heads", die: "Roll a die: only on a high enough result" };

  // ---- what has happened, for a condition: by a card, or by a player, whose points are counted. [as a choice, in words]
  var DEEDS = { attacked: "Attacked", was_attacked: "Was attacked", destroyed_monster: "Destroyed a monster by battle", battle_damage: "Inflicted battle damage",
    normal_summoned: "Was Normal Summoned", flip_summoned: "Was Flip Summoned", special_summoned: "Was Special Summoned", activated: "Was activated, or its effect", targeted: "Was targeted",
    was_destroyed: "Was destroyed", sent_to_graveyard: "Was sent to the Graveyard", was_banished: "Was banished", discarded: "Was discarded", tributed: "Was Tributed",
    left_field: "Left the field", returned_to_hand: "Returned to the hand", drawn: "Was drawn",
    returned_to_deck: "Returned to the Deck", control_changed: "Was taken by the other player", position_changed: "Changed its battle position", negated: "Was negated" };
  var POINTS = { gained_lp: "Gained life points", took_damage: "Took damage", took_battle_damage: "Took battle damage", took_effect_damage: "Took effect damage", paid_lp: "Paid life points" };
  var DEED_WHENS = { turn: "This turn", last_turn: "Last turn", duel: "In this duel", summoned: "Since it was Summoned" };
  var DEED_WHO = { this: "This card", self: "One of your cards", opponent: "One of your opponent's cards", both: "Any card" };
  var PHASES = { draw: "Draw Phase", standby: "Standby Phase", main_1: "Main Phase 1", battle: "Battle Phase", main_2: "Main Phase 2", end: "End Phase" };
  var COMPARES = { more: "You have more", fewer: "You have fewer", equal: "You have as many" };
  var CARDS_MAX = 8;                                // cards one filter can name
  var CLAUSES = 5;                                  // conditions, and costs, at most
  /* The moments a card can also wait for in the hand, in the Graveyard or banished. */
  var WAITS = ["standby", "end_phase", "battle_end", "draw_phase", "any_summon", "spell", "another_destroyed", "another_sent_to_graveyard", "another_banished", "another_returned_to_hand", "another_returned_to_deck", "another_attacks", "another_battles", "another_position_changed", "chain_over", "player_draws", "player_gains_lp", "player_damaged"];
  function waitsIn(card, timing) { return WAITS.indexOf(timing) < 0 || (card && card.token) ? [] : card && card.type !== "monster" ? ["graveyard", "banished"] : ["hand", "graveyard", "banished"]; }
  // ---- a card compared with another one that the effect knows
  var LIKE_CARDS = { each: "The monster that changes", self: "This card", chosen: "The cards chosen before", paid: "The cards that paid the cost", culprit: "The card it is about", declared: "What was declared", shown: "The cards this effect has revealed", column: "The column this card is in" };
  var LIKE_NAMED = { by: "It is named in the text of that card", names: "Its text names that card", either: "One of the two names the other" };
  var LIKE_STATS = { higher: "Higher", lower: "Lower", equal: "The same" }, LIKE_SAME = { race: "Type", attribute: "Attribute", archetype: "Archetype", name: "Name" };
  /* Which cards the filters of an effect can be compared with. at: as for normalizeStep, nothing outside of an action */
  function likesOf(timing, at) {
    var active = timing !== "always" && timing !== "equipped", a = at || {};
    return ["self", active && a.before && "chosen", active && a.paid && "paid", active && culpritOf(timing) && "culprit", "declared", active && a.shown && "shown", "column"].filter(Boolean);
  }

  function whole(v, low, high, start) { var n = Math.round(Number(v)); return v !== "" && v !== null && Number.isFinite(n) ? Math.min(high, Math.max(low, n)) : start; }
  function some(list, allowed) { return allowed.filter(function (x) { return Array.isArray(list) && list.indexOf(x) >= 0; }); }
  /* One value stays as it is; several, each once, are a list: a card needs only one of them. */
  function several(v, clean) {
    var list = (Array.isArray(v) ? v : [v]).map(clean).filter(function (x, i, all) { return x && all.indexOf(x) === i; });
    return list.length > 1 ? list : list[0];
  }
  function listOf(v) { return v === undefined || v === "" || v === null ? [] : Array.isArray(v) ? v : [v]; }
  function keyword(x) { return /^[a-z][a-z-]*$/.test(x || "") ? x : ""; }
  function gameNumber(x) { return /^\d+$/.test(x) && x >= 4000 && x <= 6957 ? Number(x) : 0; }
  /* What a filter or a material asks for by name: one card is `named` (the author's) or `original` (a number of the game), more are `cards`. */
  function cardsOf(f) { return f.cards ? f.cards : f.named ? [f.named] : f.original ? [f.original] : []; }
  /* What has happened to a card; of those that fit only the best. */
  var WAS = { destroyed_battle: "Was destroyed by battle", destroyed_effect: "Was destroyed by an effect", destroyed: "Was destroyed", sent: "Was sent to the Graveyard", special: "Was Special Summoned", normal: "Was Normal Summoned",
    tribute: "Was Tribute Summoned", flipped: "Was Flip Summoned", attacked: "Has attacked", banished: "Was banished", tributed: "Was Tributed", discarded: "Was discarded", equipped: "Has an Equip Card", counters: "Has counters", linked: "Is linked to this card" };
  var WAS_NOW = ["equipped", "counters", "linked"];          // no "when" and no "by which card"
  var RANKS = { high_atk: "The highest ATK", low_atk: "The lowest ATK", high_def: "The highest DEF", low_def: "The lowest DEF", high_level: "The highest Level", low_level: "The lowest Level" };
  var NOT_OF_A_NAME = ["face", "position", "other", "material", "was", "counter", "counters", "this_turn", "by_this"];      // for a card that is not on the field, or that nobody has seen yet
  /* like: the cards it can be compared with (likesOf). more: { rank, different }: an action chooses, or cards are counted */
  function normalizeFilter(f, only, like, more) {
    var out = {}, kind;
    if (!f) { f = {}; }
    kind = only || (CARD_TYPES[f.card] ? f.card : "");
    if (kind && !only) { out.card = kind; }
    if (kind === "monster" || kind === "") {
      if (some(f.monster, MONSTER_KINDS).length) { out.monster = some(f.monster, MONSTER_KINDS); }
      ["attribute", "race"].forEach(function (k) { var v = several(f[k], keyword); if (v) { out[k] = v; } });
      if (whole(f.level_min, 1, 12, 1) > 1) { out.level_min = whole(f.level_min, 1, 12, 1); }
      if (whole(f.level_max, 1, 12, 12) < 12) { out.level_max = whole(f.level_max, 1, 12, 12); }
      ["atk_min", "def_min"].forEach(function (k) { if (whole(f[k], 0, 10000, 0) > 0) { out[k] = whole(f[k], 0, 10000, 0); } });
      ["atk_max", "def_max"].forEach(function (k) { if (f[k] !== undefined && f[k] !== "" && f[k] !== null) { out[k] = whole(f[k], 0, 10000, 10000); } });
    }
    if ((kind === "spell" || kind === "trap" || kind === "") && some(f.spell, SPELL_KINDS).length) { out.spell = some(f.spell, SPELL_KINDS); }
    var kin = several(f.archetype, archetype), cards = several(Array.isArray(f.cards) ? f.cards : f.named ? [String(f.named)] : [f.original], function (x) { return typeof x === "string" && !/^\d+$/.test(x.trim()) ? x.trim() : gameNumber(x); });
    if (kin) { out.archetype = kin; }
    if (Array.isArray(cards)) { out.cards = cards.slice(0, CARDS_MAX); } else if (cards) { out[typeof cards === "string" ? "named" : "original"] = cards; }
    if (f.face === "up" || f.face === "down") { out.face = f.face; }
    if (f.position === "attack" || f.position === "defense") { out.position = f.position; }
    if (f.other) { out.other = true; }
    if (f.material && (kind === "monster" || kind === "")) { out.material = true; }
    if (WAS[f.was]) {
      out.was = f.was;
      if (f.was === "counters") { if (counterKind(f.counter, true)) { out.counter = f.counter; } if (whole(f.counters, 1, 16, 1) > 1) { out.counters = whole(f.counters, 1, 16, 1); } }
      if (WAS_NOW.indexOf(f.was) < 0) { if (f.this_turn) { out.this_turn = true; } if (f.by_this) { out.by_this = true; } }
    }
    if (more && more.rank && RANKS[f.rank] && (kind === "monster" || kind === "")) { out.rank = f.rank; }
    if (more && more.different && f.different) { out.different = true; }
    if (f.like && !out.counter && !out.counters && like && like.indexOf(f.like.card) >= 0) {
      out.like = { card: f.like.card };
      if (f.like.card === "declared" && f.like.shown && like.indexOf("shown") >= 0) { out.like.shown = true; }
    }
    if (out.like && ["declared", "shown", "column"].indexOf(out.like.card) < 0) {
      if (LIKE_NAMED[f.like.named]) { out.like.named = f.like.named; }
      if (kind === "monster" || kind === "") { ["level", "atk", "def"].forEach(function (k) { if (LIKE_STATS[f.like[k]]) { out.like[k] = f.like[k]; } }); }
      var same = some(f.like.same, kind === "monster" || kind === "" ? Object.keys(LIKE_SAME) : ["archetype", "name"]);
      if (same.length) { out.like.same = same; }
    }
    return out;
  }

  function programVerbs(card, timing) {
    var passive = timing === "always" || timing === "equipped", spell = card && card.type !== "monster";
    return Object.keys(VERBS).filter(function (k) {
      var v = VERBS[k];
      if (v.timings && v.timings.indexOf(timing) < 0) { return false; }
      if (timing === "own_summon") { return k === "own_summon"; }
      if (timing === "equipped" && v.who) { return false; }
      if (v.monster && card && card.type !== "monster") { return false; }
      if (timing === "ritual") { return k === "ritual"; }
      if (k === "become_monster") { return Boolean(card) && card.type === "trap" && card.subtype === "continuous" && (timing === "activate" || timing === "ignition" || (timing || "").indexOf("on_") === 0); }
      if (k === "throw" && isEquip(card) && timing === "activate") { return false; }        // who has the card is chosen without a throw
      if (k === "set_again") { return Boolean(spell) && ["normal", "quick-play", "counter"].indexOf(card.subtype || "normal") >= 0 && (timing === "activate" || (timing || "").indexOf("on_") === 0); }
      if (k === "union" && classOf(card) !== "union") { return false; }
      if (k === "attach") { return false; }                 // the first action of an Equip Spell, and only that one: normalizeProgram
      if (k === "control" && passive && !(timing === "equipped" && isEquip(card))) { return false; }
      if ((k === "equip" || k === "swap" || k === "copy") && spell) { return false; }
      if (k === "name" && timing === "equipped") { return false; }
      if (passive) { return CONTINUOUS_VERBS.indexOf(k) >= 0; }
      return true;
    });
  }
  /* The cards an amount of this action can be taken from; before: an earlier action chooses cards. */
  function ofCards(card, timing, verb, before, paid) {
    var passive = timing === "always" || timing === "equipped", monster = !card || card.type === "monster";
    if (OF_VERBS.indexOf(verb) < 0) { return []; }
    return Object.keys(OF_CARDS).filter(function (k) {
      if (verb === "level" && (passive || OF_LIFE.indexOf(k) >= 0 || k === "each")) { return false; }
      if ((verb === "draw" || verb === "counter") && (OF_LIFE.indexOf(k) >= 0 || k === "each" || k === "used" || k === "paid")) { return false; }
      if (k === "event") { return EVENT_POINTS.indexOf(timing) >= 0; }
      if (k === "self" || k === "used") { return monster && timing !== "equipped"; }
      if (k === "each") { return verb === "atk" || verb === "def" || verb === "equip"; }
      if (k === "chosen") { return Boolean(before) && !passive; }
      if (k === "culprit") { return Boolean(culpritOf(timing)); }
      if (k === "other") { return Boolean(otherOf(timing)); }
      if (k === "paid") { return Boolean(paid) && !passive; }
      return true;
    });
  }
  /* What holds as long as a card is there cannot ask for the ATK of now: that would depend on itself. */
  function statsFor(timing, from, verb) { return Object.keys(STATS).filter(function (k) { return k === "counters" ? from !== "used" && from !== "paid" : verb !== "draw" && verb !== "counter"; }).filter(function (k) { return from === "used" || (timing !== "always" && timing !== "equipped") || (k !== "atk" && k !== "def"); }); }
  function ofAmount(verb, of, mode) {
    if (verb === "level") { return { label: "Times its Level", low: 1, high: 1, step: 1, start: 1 }; }
    if (of.stat === "counters" && (verb === "draw" || verb === "counter")) { return { label: verb === "draw" ? "Cards for each counter" : "Counters for each (negative to remove)", low: verb === "draw" ? 1 : -9, high: verb === "draw" ? 5 : 9, step: 1, start: 1 }; }
    var level = of.stat === "level" || of.stat === "counters", less = (verb === "atk" || verb === "def") && !mode;
    return level ? { label: of.stat === "level" ? "Points for each Level" : "Points for each counter", low: less ? -5000 : 1, high: 5000, step: 50, start: 100 } : { label: "Percent of it", low: less ? -1000 : 1, high: 1000, step: 50, start: 100 };
  }
  /* This action can target: it chooses one card on the field when the effect is activated. Only the first action does, or the one the player picks. */
  /* Cards everybody sees can be targets: those of the field, and of the Graveyard or banished for what takes them from there. */
  var OPEN_VERBS = ["choose", "banish", "send", "to_hand", "to_deck", "summon", "equip", "copy"];
  function canTarget(step) {
    if (step.pick !== "choose" || step.by || step.verb === "move" || step.verb === "discard" || step.verb === "reveal") { return false; }
    return step.from.every(function (z) { return ON_FIELD.indexOf(z) >= 0; }) ||
      (OPEN_VERBS.indexOf(step.verb) >= 0 && !step.top && step.from.every(function (z) { return ON_FIELD.indexOf(z) >= 0 || z === "graveyard" || z === "banished"; }));
  }
  function choosesCards(step) { return step.verb === "fusion" || step.verb === "ritual" || step.verb === "excavate" || ["choose", "all", "random"].indexOf(step.pick) >= 0; }
  function picksFor(card, timing, verb, before) {
    var v = VERBS[verb], passive = timing === "always" || timing === "equipped", monster = !card || card.type === "monster";
    if (!v.from && v.who) { return []; }
    if (verb === "perish" || v.monster) { return ["self"]; }
    if (verb === "name" && passive) { return ["self"]; }
    if (passive) { return timing === "equipped" ? ["equipped"] : monster && verb !== "disable" ? ["self", "all"] : ["all"]; }
    if (!v.from) { return []; }
    var out = ["choose", "all", "random"], stays = ["ignition", "standby", "end_phase", "battle_end", "draw_phase", "any_summon", "spell"].indexOf(timing) >= 0, equip = isEquip(card), gone = equip && ["to_graveyard", "destroyed", "destroyed_effect", "leaves_field"].indexOf(timing) >= 0;
    if (verb === "attach") { return ["choose"]; }
    if (verb === "retarget") { return ["choose", "random"].concat(monster && !before ? ["self"] : []); }
    if (/^equipped_/.test(timing)) { stays = true; }
    if (!equip && card && card.type === "trap" && EQUIP_TIMINGS.indexOf(timing) >= 0) { equip = true; gone = false; }        // a Trap that has equipped itself
    if (verb === "wear") { return ["choose", "random"].concat(before ? ["chosen"] : [], culpritOf(timing) === "card" || ["on_attack", "on_summon", "any_summon"].indexOf(timing) >= 0 ? ["culprit"] : []); }
    if (verb === "copy") { return ["choose", "random"].concat(before ? ["chosen"] : []); }
    if (verb === "lay") { return ["choose", "random", "all"].concat(monster ? ["self"] : [], before ? ["chosen"] : []); }
    if (!monster && (timing === "from_graveyard" || gone) && ["to_hand", "to_deck", "banish"].indexOf(verb) >= 0) { out.push("self"); }
    if ((monster && ["control", "swap", "equip"].indexOf(verb) < 0) || (!monster && stays && ["destroy", "banish", "send", "to_hand", "counter"].indexOf(verb) >= 0)) { out.push("self"); }
    if (monster && ["to_hand", "to_deck", "summon", "banish"].indexOf(verb) >= 0) { out.push("used"); }
    if (verb === "choose") { return ["choose", "random", "all"]; }
    if (verb === "discard" || verb === "reveal") { return ["choose", "random", "all"]; }
    if (verb === "place") { return !monster && timing === "from_graveyard" ? ["choose", "random", "self"] : ["choose", "random"].concat(before ? ["chosen"] : []); }
    if (verb === "move") { return ["choose", "random"].concat(monster || stays ? ["self"] : []); }
    if (verb === "union") { return ["choose"]; }
    if (verb === "wake") { return (classOf(card) === "gemini" && timing === "ignition" ? ["self"] : []).concat(["choose", "all", "random"], before ? ["chosen"] : []); }
    if (equip && timing !== "from_graveyard" && v.from && v.from.indexOf("monster") >= 0) { out.push("equipped"); }
    if (before) { out.push("chosen"); }
    if (culpritOf(timing) === "card" && ["destroy", "banish", "send", "to_hand", "to_deck", "summon", "atk", "def", "position", "control", "disable", "face_down", "level"].indexOf(verb) >= 0) { out.push("culprit"); }
    if (((timing === "on_attack" || timing === "on_summon" || timing === "any_summon") && ["summon", "face_up", "equip", "swap", "counter"].indexOf(verb) < 0) ||
        (timing === "spell" && ["destroy", "banish", "send", "to_hand", "to_deck"].indexOf(verb) >= 0)) { out.push("culprit"); }
    if (otherOf(timing) && ["destroy", "banish", "send", "to_hand", "to_deck", "atk", "def", "position", "control", "disable", "face_down", "level", "rule"].indexOf(verb) >= 0) { out.push("other"); }
    return out;
  }
  function programCosts(card, timing, waits) {
    var make = (TIMINGS[timing] || PROGRAM_TIMINGS[timing]).make, place = waits || placeOf(timing);
    return make === "continuous" ? [] : Object.keys(COST_KINDS).filter(function (k) {
      if (k === "tribute_self" && waits) { return waits !== "banished"; }
      if (COST_KINDS[k].self && (place || STAYS_AT.indexOf(timing) < 0)) { return false; }
      return (!COST_KINDS[k].make || COST_KINDS[k].make.indexOf(make) >= 0) && !(k === "tribute_self" && card && card.type !== "monster" && !place);
    });
  }
  /* Where the card is while its effect can be used, when that is not the field; what it does to pay with itself. */
  var STAYS_AT = ["equipped_attacks", "equipped_battle_damage", "equipped_destroys", "equipped_battled", "battles", "battled", "ignition", "quick", "quick_activation", "standby", "end_phase", "attacks", "attacked", "destroys", "battle_damage", "normal_summon", "summon", "targeted"].concat(WAITS);
  function placeOf(timing) { return (PROGRAM_TIMINGS[timing] || {}).from || ""; }
  function selfCost(timing, waits) { return { hand: "Discard this card", graveyard: "Banish this card" }[waits || placeOf(timing)] || COST_KINDS.tribute_self.label; }
  /* How long a change can last; the first is the usual one. */
  function lastWords(until) { return until === "field" ? " for as long as it stays on the field" : until === "next_turn" ? " until the end of the next turn" : until === "damage_step" ? " until the end of the Damage Step" : " until the end of the turn"; }
  function lasts(timing, verb) {
    if (timing === "always" || timing === "equipped") { return []; }
    if (["atk", "def", "swap_stats", "level", "attribute", "race", "disable", "rule"].indexOf(verb) >= 0) { return ["", "damage_step", "next_turn", "field"]; }
    if (["name", "copy", "give"].indexOf(verb) >= 0) { return ["", "next_turn", "field"]; }
    if (verb === "control") { return ["", "field"]; }
    return verb === "forbid" ? ["", "damage_step", "next_turn"] : [];
  }

  /* The Tokens of the game: number, name, the card that brings them. From the numbers in src/libduel_eng, where the effects of those cards are.
   * Those that copy another monster (0x1602, 0x1608, 0x19ED) are nothing without it, so they are not here. Of Tokens with more pictures it is the
   * first number: the next ones take the next pictures (card_id_remap in src/BOOT/card_db.c). */
  var GAME_TOKENS = [[0x14F9, "Sheep", "Scapegoat"], [0x1730, "Lamb", "Stray Lambs"], [0x14F8, "Kuriboh", "Multiply"], [0x1670, "Ojama", "Ojama Trio"],
    [0x1422, "Army Ant", "Multiplication of Ants"], [0x1813, "Block", "Blockman"], [0x15BD, "Poisonous Snake", "Cobra Jar"], [0x189C, "Double Dude", "Destiny Hero - Double Dude"],
    [0x19EE, "Fluff", "Dandylion"], [0x13FB, "Insect Monster", "Insect Queen"], [0x15BE, "Lekunga", "Lekunga"], [0x1639, "Metal Fiend", "Fiendish Sanctuary"],
    [0x195A, "Phantasm", "Raviel, Lord of Phantasms"], [0x19BA, "Phantasmal Martyr", "Phantasmal Martyrs"], [0x14FA, "Slime", "Jam Breeding Machine"],
    [0x189B, "Synthetic Seraphim", "Synthetic Seraphim"], [0x1815, "Tricky", "Tricky Spell 4"], [0x154E, "Wicked", "Statue of the Wicked"],
    [0x1603, "Wicked Plant", "Des Dendle"]].map(function (t) { return { number: t[0], label: t[1], from: t[2] }; });
  function gameToken(n) { return GAME_TOKENS.filter(function (t) { return t.number === Number(n); })[0] || null; }

  // ---- where an event comes from: whose card did it, which one, why, from where, to where, how a monster was Summoned and with what
  var WHYS = { effect: "By an effect", cost: "As a cost", tribute: "Tributed", material: "As a Fusion Material", battle: "In battle", rule: "By the rules, not by an effect" };
  var HOWS = { normal: "Normal Summon", tribute: "Tribute Summon", flip: "Flip Summon", special: "Special Summon", fusion: "Fusion Summon", ritual: "Ritual Summon" };
  var BYS = { self: "Yours", opponent: "Your opponent's", "this": "This card itself" };
  var CAUSE_FROM = ["monster", "spell_trap", "hand", "deck", "graveyard", "banished", "extra"], SUMMON_FROM = ["hand", "deck", "graveyard", "banished", "extra"], CAUSE_TO = ["hand", "deck", "graveyard", "banished", "extra"];
  /* What can be asked about an event: the fields, and for why, how and from the choices that can happen at it. */
  function asks(fields, whys, hows, from) {
    return { fields: fields.split(" "), whys: whys ? whys.split(" ") : Object.keys(WHYS).slice(0, 5), hows: hows ? hows.split(" ") : Object.keys(HOWS), from: from || CAUSE_FROM.filter(function (z) { return z !== "graveyard"; }) };
  }
  var PILES_WHY = "effect cost material", TWO = "effect battle", PAID = "effect cost", COMES = asks("how from by card used", "", "", SUMMON_FROM);
  /* The moments of a program ... */
  var CAUSES = { destroyed_battle: asks("card"), destroyed: asks("by why card", TWO), destroyed_effect: asks("by card"), to_graveyard: asks("by why from card"), leaves_field: asks("by why to card"),
    banished: asks("by why from card", PILES_WHY, "", CAUSE_FROM), discarded: asks("by why card", PAID), milled: asks("by why card", PAID), normal_summon: asks("how used", "", "normal tribute"), summon: COMES, any_summon: COMES, on_summon: COMES,
    on_summon_try: asks("how"), targeted: asks("by card"), another_destroyed: asks("by why card", TWO), another_sent_to_graveyard: asks("by why from card"), another_banished: asks("by why from card", PILES_WHY, "", CAUSE_FROM),
    flipped: asks("why by card", "effect battle rule"), drawn: asks("why by card", "effect rule"), player_draws: asks("why by card", "effect rule"), player_gains_lp: asks("by card"), player_damaged: asks("why by card", TWO),
    added_to_hand: asks("by why from card", PAID, "", CAUSE_FROM), returned_to_deck: asks("by why from card", PILES_WHY, "", CAUSE_FROM), control_changed: asks("by card"), position_changed: asks("why by card", "effect rule"), negated: asks("by card"),
    another_returned_to_hand: asks("by why from card", PAID, "", CAUSE_FROM), another_returned_to_deck: asks("by why from card", PILES_WHY, "", CAUSE_FROM), another_position_changed: asks("why by card", "effect rule") };
  Object.keys(ANSWERS).forEach(function (k) { CAUSES[k] = CAUSES[ANSWERS[k]]; });
  CAUSES.set_destroyed = CAUSES.destroyed;
  /* ... and what a condition can remember. */
  var DEED_CAUSES = { was_attacked: asks("card"), normal_summoned: asks("how used", "", "normal tribute"), special_summoned: asks("by card how from used", "", "special fusion ritual", SUMMON_FROM), targeted: asks("by card"), was_destroyed: CAUSES.destroyed,
    sent_to_graveyard: CAUSES.to_graveyard, was_banished: CAUSES.banished, discarded: CAUSES.discarded, tributed: asks("why by card", "effect cost rule"), left_field: CAUSES.leaves_field, returned_to_hand: CAUSES.added_to_hand, drawn: CAUSES.drawn,
    returned_to_deck: CAUSES.returned_to_deck, control_changed: CAUSES.control_changed, position_changed: CAUSES.position_changed, negated: CAUSES.negated,
    gained_lp: CAUSES.player_gains_lp, took_damage: CAUSES.player_damaged, took_battle_damage: asks("card"), took_effect_damage: asks("by card"), paid_lp: asks("card") };
  function causeOf(timing) { return CAUSES[timing] || null; }
  function deedCauseOf(what) { return DEED_CAUSES[what] || null; }
  function normalizeCause(can, c, fightsOnly) {
    var out = {}, has = function (k) { return can.fields.indexOf(k) >= 0; };
    if (!can || !c) { return undefined; }
    if (has("by") && BYS[c.by]) { out.by = c.by; }
    if (has("why") && some(c.why, can.whys).length) { out.why = some(c.why, can.whys); }
    if (has("from") && some(c.from, can.from).length) { out.from = some(c.from, can.from); }
    if (has("how") && some(c.how, can.hows).length) { out.how = some(c.how, can.hows); }
    if (has("to") && some(c.to, CAUSE_TO).length) { out.to = some(c.to, CAUSE_TO); }
    ["card", "used"].forEach(function (k) {
      if (!has(k)) { return; }
      out[k] = normalizeFilter(c[k], fightsOnly || k === "used" ? "monster" : "", ["self"]);
      delete out[k].other;
      if (!Object.keys(out[k]).length) { delete out[k]; }
    });
    return Object.keys(out).length ? out : undefined;
  }
  /* The other card an event is about can be described too. "monster": only monsters make sense. */
  var WHICH = { other_destroyed: "monster", any_summon: "monster", on_summon: "monster", on_summon_try: "monster", destroys: "monster", equipped_destroys: "monster", battles: "monster", battled: "monster", equipped_battled: "monster", another_attacks: "monster", attacked: "monster", another_battles: "monster", on_battle: "monster", another_position_changed: "monster", on_activation: "", quick_activation: "", from_hand_activation: "", on_destroyed: "", on_sent_to_graveyard: "", on_banished: "", on_returned_to_hand: "", spell: "", another_destroyed: "", another_sent_to_graveyard: "", another_banished: "", another_returned_to_hand: "", another_returned_to_deck: "" };
  /* What "the card it is about" is at a moment: "card" can be anything anywhere, "monster" is on the field; "" when there is none. */
  function culpritOf(timing) {
    if (["on_attack", "on_summon", "any_summon"].indexOf(timing) >= 0) { return "monster"; }
    if (ANSWERS[timing] || timing === "set_destroyed") { return culpritOf(ANSWERS[timing] || "destroyed"); }
    return ["destroyed_battle", "destroyed", "destroyed_effect", "to_graveyard", "leaves_field", "banished", "discarded", "milled", "destroys", "equipped_destroys", "targeted", "another_destroyed", "another_sent_to_graveyard", "another_banished", "another_attacks", "another_battles", "another_position_changed", "attacked", "battles", "battled", "equipped_battled", "another_returned_to_hand", "another_returned_to_deck", "added_to_hand", "returned_to_deck", "control_changed", "position_changed", "negated", "player_gains_lp", "player_damaged"].indexOf(timing) >= 0 ? "card" : "";
  }
  var DOER = ["destroyed_battle", "destroyed", "destroyed_effect", "to_graveyard", "leaves_field", "banished", "discarded", "milled", "targeted", "added_to_hand", "returned_to_deck", "control_changed", "position_changed", "negated", "player_gains_lp", "player_damaged", "on_gain_lp", "on_damage", "set_destroyed"];
  /* The other card of such a moment, for an action or an amount: its name, "" when there is none. */
  function otherOf(timing) {
    timing = ANSWERS[timing] || timing;
    if (ATTACK_TIMINGS.indexOf(timing) >= 0) { return "The monster that is attacked"; }
    if (timing === "another_battles") { return "The monster it battles"; }
    return ["another_destroyed", "another_sent_to_graveyard", "another_banished", "another_returned_to_hand", "another_returned_to_deck", "another_position_changed"].indexOf(timing) >= 0 ? "The card that did it" : "";
  }
  /* Its name for the author. */
  function culpritName(timing) { return ROLE_TIMINGS.indexOf(timing) >= 0 ? "The monster it battles" : DOER.indexOf(timing) >= 0 ? (timing === "destroyed_battle" ? "The monster that did it" : "The card that did it") : timing === "destroys" || timing === "equipped_destroys" ? "The monster it destroyed" : timing === "attacked" ? "The monster that attacks" : "The card it is about"; }
  /* An action can be left for later: these verbs, about a card that is known by then or about a player. */
  var LATERS = { end_phase: "In the End Phase", standby: "In your next Standby Phase" };
  function canWait(timing, verb, pick) {
    return !passiveTiming(timing) && timing !== "ritual" && (["damage", "gain_lp", "draw"].indexOf(verb) >= 0 || (["destroy", "banish", "send", "to_hand", "to_deck", "summon"].indexOf(verb) >= 0 && ["self", "culprit", "chosen"].indexOf(pick) >= 0));
  }

  function passiveTiming(timing) { return timing === "always" || timing === "equipped"; }
  /* The cards a condition can be about; before: an earlier action chooses cards. */
  function aboutCards(card, timing, before, verb) {
    if (passiveTiming(timing) && FOE_VERBS.indexOf(verb) >= 0) { return aboutCards(card, timing, before).concat("foe"); }
    if (timing === "equipped") { return ["each"]; }
    return [isEquip(card) && timing !== "activate" && timing !== "from_graveyard" && "each", before && "chosen", (!card || card.type === "monster") && "self", culpritOf(timing) && "culprit"].filter(Boolean);
  }
  function normalizeAbout(card, timing, c, before, at) {
    var out;
    if (!c || aboutCards(card, timing, before, at && at.verb).indexOf(c.card) < 0) { return undefined; }
    out = { card: c.card };
    if (c.card === "foe") {
      if (ROLES[c.role]) { out.role = c.role; }
      if (c.not && c.role !== "direct") { out.not = true; }
      out.filter = c.role === "direct" ? {} : normalizeFilter(c.filter, "monster", ["each"].concat(likesOf(timing)));
      return out;
    }
    if (c.not) { out.not = true; }
    out.filter = normalizeFilter(c.filter, c.card === "chosen" || (c.card === "culprit" && culpritOf(timing) === "card") ? "" : "monster", likesOf(timing, at || { before: before }).filter(function (k) { return k !== c.card; }));
    return out;
  }
  /* A condition; null when it is none. */
  function normalizeIf(card, timing, i) {
    var out, c, from;
    if (!i) { return null; }
    if (i.kind === "card") { c = normalizeAbout(card, timing, i, false); return c ? Object.assign({ kind: "card" }, c) : null; }
    var cmp = i.cmp === "at_most" ? "at_most" : "at_least";
    if (i.kind === "used" && (!card || card.type === "monster")) { c = normalizeFilter(i.filter, "monster", likesOf(timing)); out = { kind: "used", cmp: cmp, n: whole(i.n, 0, 20, 1) }; if (Object.keys(c).length) { out.filter = c; } return out; }
    if (i.kind === "counters") {
      out = { kind: "counters", cmp: cmp, n: whole(i.n, 0, 99, 1) };
      if (counterKind(i.counter, true)) { out.counter = i.counter; }
      if (i.on !== "this" && COUNTERS_ON[i.on]) { out.on = i.on; }
      return out;
    }
    if (i.kind === "thrown") { return { kind: "thrown", cmp: cmp, n: whole(i.n, 0, 6, 1) }; }
    if (i.kind === "chain" && !passiveTiming(timing)) { return { kind: "chain", cmp: cmp, n: whole(i.n, 1, 16, 2) }; }
    if (i.kind === "battle") {
      out = { kind: "battle", who: i.who === "self" || i.who === "opponent" || i.who === "both" || (card && card.type !== "monster" && !isEquip(card)) ? (SIDES[i.who] ? i.who : "self") : "this" };
      if (ROLES[i.role]) { out.role = i.role; }
      if (out.who !== "this") { c = normalizeFilter(i.filter, "monster", ["self"]); if (Object.keys(c).length) { out.filter = c; } }
      return out;
    }
    if (i.kind === "count" || i.kind === "life") {
      out = { kind: i.kind, side: SIDES[i.side] ? i.side : "self", cmp: cmp, n: whole(i.n, 0, i.kind === "life" ? 60000 : 60, i.kind === "life" ? 1000 : 1) };
      if (i.kind === "count") {
        from = some(i.from, Object.keys(ZONES));
        out.from = from.length ? from : ["monster"];
        out.filter = normalizeFilter(i.filter, "", likesOf(timing), { different: true });
      }
      return out;
    }
    if (i.kind === "did") {
      var points = Boolean(POINTS[i.what]), what = points || DEEDS[i.what] ? i.what : "attacked", who = DEED_WHO[i.who] ? i.who : "this";
      if (points && who === "this") { who = "self"; }
      out = { kind: "did", who: who, what: what, when: DEED_WHENS[i.when] && (i.when !== "summoned" || who === "this") ? i.when : "turn", cmp: cmp, n: whole(i.n, 0, points ? 60000 : 60, points ? 1000 : 1) };
      if (!points && who !== "this") { c = normalizeFilter(i.filter, "", likesOf(timing)); if (Object.keys(c).length) { out.filter = c; } }
      c = normalizeCause(deedCauseOf(what), i.cause, what === "was_attacked" || what === "took_battle_damage");
      if (c) { out.cause = c; }
      return out;
    }
    if (i.kind === "phase") {
      from = some(i.phases, Object.keys(PHASES));
      return { kind: "phase", side: SIDES[i.side] ? i.side : "both", phases: from.length ? from : ["battle"] };
    }
    if (i.kind === "compare") {
      out = { kind: "compare", of: i.of === "life" ? "life" : "cards", cmp: COMPARES[i.cmp] ? i.cmp : "fewer" };
      if (out.of === "cards") {
        from = some(i.from, Object.keys(ZONES));
        out.from = from.length ? from : ["monster"];
        c = normalizeFilter(i.filter, "", likesOf(timing));
        if (Object.keys(c).length) { out.filter = c; }
      }
      return out;
    }
    return null;
  }
  /* The card is not on the field when it pays. */
  function placeOfCost(timing, waits) { return Boolean(waits || placeOf(timing)) || timing === "activate" || timing === "own_summon"; }
  function normalizeCost(card, timing, waits, c) {
    var kind = c && programCosts(card, timing, waits).indexOf(c.kind) >= 0 ? c.kind : "none", rule = COST_KINDS[kind], out = { kind: kind };
    if (kind === "none") { return null; }
    if (rule.amount) { out.n = whole(c.n, rule.amount.low, rule.amount.high, rule.amount.start); }
    if (kind === "counters") { if (counterKind(c.counter, true)) { out.counter = c.counter; } if ((c.on !== "this" && COUNTERS_ON[c.on]) || placeOfCost(timing, waits)) { out.on = c.on !== "this" && COUNTERS_ON[c.on] ? c.on : "both"; } }
    if (kind === "move") {
      out.side = SIDES[c.side] ? c.side : "self";
      out.to = GOES[c.to] ? c.to : "graveyard";
      out.from = out.to === "tribute" ? ["monster"] : some(c.from, Object.keys(ZONES)).filter(function (z) { return z !== out.to; });
      if (!out.from.length) { out.from = [out.to === "hand" ? "monster" : "hand"]; }
    }
    if (rule.filter) { out.filter = normalizeFilter(c.filter, kind === "tribute" || (out.from && out.from.join() === "monster") ? "monster" : "", likesOf(timing)); if (c.up_to && out.n > 1) { out.up_to = true; } }
    return out;
  }
  /* The first of a list stays where a program without a list has it; the others follow with how they are joined to it. */
  function normalizeList(first, more, one) {
    var all = [first].concat(Array.isArray(more) ? more : []).map(function (x) {
      var y = one(x);
      if (y && x !== first) { y = Object.assign({ join: x.join === "or" ? "or" : "and" }, y); }
      return y;
    }).filter(Boolean).slice(0, CLAUSES);
    if (all.length) { delete all[0].join; }
    return all;
  }
  function costsOf(p) { return p.cost ? [p.cost].concat(p.costs || []) : []; }
  function ifsOf(p) { return p.if ? [p.if].concat(p.ifs || []) : []; }
  /* The ways to pay: the costs between two "or" belong together. */
  function waysOf(list) { return list.reduce(function (ways, c) { if (!ways.length || c.join === "or") { ways.push([]); } ways[ways.length - 1].push(c); return ways; }, []); }
  function paysCards(c) { return Boolean(COST_KINDS[c.kind].filter || COST_KINDS[c.kind].self || c.kind === "tribute_self" || c.kind === "mill"); }

  /* at: { first: it can target, before: an earlier action chooses cards, paid: cards pay the cost, die: a die is rolled } */
  function normalizeStep(card, timing, s, at) {
    var verbs = at.attach ? ["attach"] : programVerbs(card, timing), verb = verbs.indexOf(s.verb) >= 0 ? s.verb : verbs[0], v = VERBS[verb], out = { verb: verb }, picks, pick;
    if (v.who) { out.side = s.side === "self" || s.side === "opponent" || s.side === "both" ? s.side : ["damage", "forbid", "look_hand", "open_hand", "damage_rule", "block", "one_kind"].indexOf(verb) >= 0 && !(verb === "damage_rule" && s.side === undefined && passiveTiming(timing)) ? "opponent" : "self"; }
    if (verb === "win" && out.side === "both") { out.side = "self"; }
    if (["look_hand", "look_deck", "order", "excavate", "declare"].indexOf(verb) >= 0 && out.side === "both") { out.side = "opponent"; }
    if (verb === "counter") {
      if (counterKind(s.counter, Boolean(s.all) || s.n < 0)) { out.counter = s.counter; }
      if (s.all) { out.all = true; s = Object.assign({}, s, { of: undefined, per: undefined, number: undefined, n: -1 }); }        // it needs no number
    }
    if (verb === "one_kind") { out.what = ONE_KINDS[s.what] ? s.what : "race"; }
    if (verb === "declare") { out.what = DECLARES[s.what] ? s.what : "race"; }
    var active = timing !== "always" && timing !== "equipped";
    if ((verb === "atk" || verb === "def") && active && MODES[s.mode]) { out.mode = s.mode; }
    if (verb === "level" && s.mode === "set") { out.mode = "set"; }
    if (verb === "tributes") { out.mode = s.mode === "fewer" ? "fewer" : "set"; }
    if (verb === "life") { out.mode = MODES[s.mode] ? s.mode : "half"; }
    if (verb === "level" && s.of && s.mode !== "set") { s = Object.assign({}, s, { of: undefined }); }
    var ofs = out.mode === "double" || out.mode === "half" || (verb === "life" && out.mode !== "set") ? [] : ofCards(card, timing, verb, at.before, at.paid);
    if (s.of && ofs.indexOf(s.of.card) >= 0) {
      out.of = { card: s.of.card };
      if (OF_LIFE.indexOf(s.of.card) < 0) { out.of.stat = [s.of.stat, "base_" + s.of.stat, statsFor(timing, s.of.card, verb)[0]].filter(function (x) { return statsFor(timing, s.of.card, verb).indexOf(x) >= 0; })[0]; if (out.of.stat === "counters" && counterKind(s.of.counter, true)) { out.of.counter = s.of.counter; } }
      if (s.of.card === "used") { var usedWhich = normalizeFilter(s.of.filter, "monster", ["self"]); if (Object.keys(usedWhich).length) { out.of.filter = usedWhich; } }
      if (s.of.card === "cards") {
        var ofFrom = some(s.of.from, Object.keys(ZONES));
        out.of.side = SIDES[s.of.side] ? s.of.side : "self";
        out.of.from = ofFrom.length ? ofFrom : ["monster"];
        out.of.filter = normalizeFilter(s.of.filter, "monster", likesOf(timing, at));
      }
      if (verb === "level") { out.of.stat = "level"; }
      var rule = ofAmount(verb, out.of, out.mode);
      out.n = whole(s.n, rule.low, rule.high, rule.start) || rule.start;
    }
    else if (verb === "life" && out.mode === "set") { out.n = whole(s.n, 1, 10000, 1000); }
    else if (verb === "tributes") { out.n = out.mode === "set" ? whole(s.n, 0, 3, 1) : whole(s.n, 1, 3, 1); }
    else if (out.mode === "set") { out.n = verb === "level" ? whole(s.n, 1, 12, 4) : whole(s.n, 0, 10000, 0); }
    else if (verb === "draw" && s.mode === "until") { out.mode = "until"; out.n = whole(s.n, 1, 10, 5); }
    else if (v.amount && !out.mode) {
      out.n = whole(s.n, v.amount.low, v.amount.high, v.amount.start);
      if (verb === "counter" && out.all) { out.n = -1; }
      if (out.n === 0 && verb !== "equip" && verb !== "hand_limit") { out.n = v.amount.start; }
    }
    if (at.results && at.results.length && Array.isArray(s.on)) {
      out.on = at.results.filter(function (n) { return s.on.map(Number).indexOf(n) >= 0; });
      if (!out.on.length || out.on.length === at.results.length) { delete out.on; }
    }
    if (s.until && lasts(timing, verb).indexOf(s.until) > 0) { out.until = s.until; }
    if (s.only) { out.only = normalizeAbout(card, timing, s.only, at.before, Object.assign({}, at, { verb: verb })); }
    if (!out.only) { delete out.only; }
    if (active && s.if_did && !out.only) { out.if_did = true; }
    if (active && s.maybe && !out.only && !out.if_did && !at.first && VERBS[verb].from) { out.maybe = true; }
    if (verb === "battle_damage") {
      out.change = DAMAGE_CHANGES[s.change] ? s.change : "half";
      if (s.whose === "takes") { out.whose = "takes"; }
    }
    if (verb === "attack_cost" && s.pay === "tribute") { out.pay = "tribute"; delete out.n; }
    if (verb === "damage_rule") {
      out.change = DAMAGE_RULES[s.change] ? s.change : "half";
      if (DAMAGE_KINDS[s.damage]) { out.damage = s.damage; }
    }
    if (verb === "negate" && s.keep) { out.keep = true; }
    if (verb === "token" && /^[a-z][a-z0-9_-]*\.[a-z0-9][a-z0-9._-]*$/.test(s.token || "")) { out.token = s.token; }
    else if (verb === "token" && gameToken(s.original)) { out.original = Number(s.original); }
    var plain = verb === "token" && !out.token && !out.original;
    if (verb === "attribute" || plain) { out.attribute = /^[a-z]+$/.test(s.attribute || "") ? s.attribute : "dark"; }
    if (s.attribute === "declared" && plain) { out.attribute = "dark"; }
    if (verb === "race" || plain) { out.race = /^[a-z][a-z-]*$/.test(s.race || "") ? s.race : "fiend"; }
    if (out.race === "declared" && plain) { out.race = "fiend"; }
    if (verb === "token") {
      if (plain) {
        out.level = whole(s.level, 1, 12, 1);
        out.n = whole(s.n, 0, 10000, 0);
        out.def = whole(s.def, 0, 10000, 0);
      }
      out.count = whole(s.count, 1, 5, 1);
      if (s.number) { out.number = normalizeNumber(card, timing, s.number, at); if (!out.number) { delete out.number; } }
    }
    if (verb === "become_monster") {
      s = Object.assign({}, s, s.attribute === "declared" ? { attribute: "" } : {}, s.race === "declared" ? { race: "" } : {});
      return Object.assign(out, { attribute: /^[a-z]+$/.test(s.attribute || "") ? s.attribute : "dark", race: /^[a-z][a-z-]*$/.test(s.race || "") ? s.race : "fiend", level: whole(s.level, 1, 12, 4),
        n: whole(s.n, 0, 10000, 1000), def: whole(s.def, 0, 10000, 1000) }, s.position === "defense" ? { position: "defense" } : {}, s.if_did && !out.only ? { if_did: true } : {});
    }
    if (verb === "own_summon") {
      if (s.dest === "opponent") { out.dest = "opponent"; }
      if (s.alone) { out.alone = true; }
      return out;
    }
    if (v.dest) {
      if (s.dest === "opponent") { out.dest = "opponent"; }
      if (verb === "token" ? s.position === "defense" : POSITIONS[s.position]) { out.position = s.position; }
    }
    if (verb === "forbid") {
      out.forbid = Object.keys(FORBIDS).filter(function (k) { return (s.forbid || []).indexOf(k) >= 0; });
      if (!out.forbid.length) { out.forbid = ["attack"]; }
      // these phases of this turn are over before anything can happen
      if (!active) { out.forbid = out.forbid.filter(function (k) { return k !== "next_turn"; }); if (!out.forbid.length) { out.forbid = ["attack"]; } }
      else { out.forbid = out.forbid.filter(function (k) { return STANDING.indexOf(k) < 0; }); if (!out.forbid.length) { out.forbid = ["attack"]; } }
      if (active && (out.forbid.indexOf("standby") >= 0 || out.forbid.indexOf("main_1") >= 0)) { out.until = "next_turn"; }
      if (s.filter && forbidsSome(timing, out.forbid)) {
        var barred = normalizeFilter(s.filter, SUMMON_FORBIDS.indexOf(out.forbid[0]) >= 0 ? "monster" : "", ["self"]);
        NOT_OF_A_NAME.forEach(function (k) { delete barred[k]; });
        if (Object.keys(barred).length) { out.filter = barred; if (s.except) { out.except = true; } }
      }
    }
    if (v.from) {
      picks = picksFor(card, timing, verb, at.before);
      pick = picks.indexOf(s.pick) >= 0 ? s.pick : picks[0];
      out.pick = pick;
      if (pick === "choose" || pick === "all" || pick === "random") {
        out.side = v.theirs ? "opponent" : verb === "discard" && s.side !== "opponent" && (s.side !== "both" || pick !== "all") ? "self" : s.side === "self" || s.side === "opponent" || s.side === "both" ? s.side : verb === "tributes" ? "self" : "opponent";
        out.from = some(s.from, v.from);
        if (!out.from.length) { out.from = [v.from[0]]; }
        if (pick !== "all") { out.count = verb === "move" || verb === "retarget" || verb === "wear" || verb === "copy" ? 1 : whole(s.count, 1, 5, 1); }
        if (pick === "choose" && out.count > 1 && s.up_to) { out.up_to = true; }
        // whose hand it is chooses what is discarded, if the author does not say otherwise
        if (verb === "discard" && pick === "choose") { if (s.by === "self" && out.side === "opponent") { out.by = "self"; } }
        else if (pick === "choose" && s.by === "opponent" && verb !== "summon") { out.by = "opponent"; }
        // nobody sees the hand of the other player before it is shown
        if (verb === "reveal" && out.side !== "self" && pick === "choose" && out.from.some(function (z) { return ON_FIELD.indexOf(z) < 0; })) { out.pick = pick = "random"; delete out.up_to; delete out.by; }
        if (at.first && active && s.no_target && canTarget(out)) { out.no_target = true; }
        if (out.from.indexOf("deck") >= 0 && whole(s.top, 0, 20, 0) > 0) { out.top = whole(s.top, 0, 20, 0); }
        out.filter = normalizeFilter(s.filter, v.monsters || (out.from.length === 1 && out.from[0] === "monster") ? "monster" : "", likesOf(timing, at), { rank: active, different: active });
        if (active && out.filter.different && at.first && canTarget(out)) { out.no_target = true; }      // targets are chosen one by one by the game
        if (active && s.number && pick !== "all" && numbers(verb)) { out.number = normalizeNumber(card, timing, s.number, at); if (!out.number) { delete out.number; } else if (pick === "choose" && s.up_to) { out.up_to = true; } }
      }
    }
    if (verb === "attach") {                       // a monster of the field, or one that comes back for it
      out.count = 1;
      if (out.from.length > 1) { out.from = ["monster"]; }
      if (out.from[0] === "graveyard" && s.position === "defense") { out.position = "defense"; }
      ["by", "no_target", "up_to", "only", "if_did"].forEach(function (k) { delete out[k]; });
    }
    if (verb === "union") {                        // the choice is always the same: one of your face-up monsters
      out.side = "self"; out.count = 1;
      delete out.by; delete out.no_target; delete out.up_to;
    }
    if (verb === "immune") {
      out.against = { side: s.against && SIDES[s.against.side] ? s.against.side : "opponent", filter: normalizeFilter(s.against && s.against.filter, "", ["self"]) };
      delete out.against.filter.other;
      if (s.except && Object.keys(out.against.filter).length) { out.except = true; }
    }
    if (verb === "use_for") {                      // for which cards a monster can be used, or not
      out.uses = Object.keys(USES).filter(function (k) { return !Array.isArray(s.uses) || !s.uses.length ? k === "summon" : s.uses.indexOf(k) >= 0; });
      if (!out.uses.length) { out.uses = ["summon"]; }
      var goal = normalizeFilter(s.fits, out.uses.indexOf("cost") < 0 ? "monster" : "", ["self"]);
      delete goal.other;
      NOT_OF_A_NAME.forEach(function (k) { delete goal[k]; });
      if (Object.keys(goal).length) { out.fits = goal; }
      if (s.never) { out.never = true; } else if (s.alone || !out.fits) { out.alone = true; }
    }
    if (verb === "tributes" || verb === "two_tributes") {
      var made = normalizeFilter(s.fits, "monster", ["self"]);
      delete made.other;
      if (verb === "two_tributes") { NOT_OF_A_NAME.forEach(function (k) { delete made[k]; }); }
      if (Object.keys(made).length) { out.fits = made; }
      if (verb === "tributes" && s.instead) { out.instead = true; }
      if (verb === "tributes" && s.no_set) { out.no_set = true; }
      if (verb === "tributes" && out.filter) { NOT_OF_A_NAME.forEach(function (k) { delete out.filter[k]; }); }
    }
    if (verb === "name") {
      var called = cardsOf(s.fits || {}).slice(0, 1).map(function (x) { return /^\d+$/.test(String(x)) ? gameNumber(x) : String(x).trim(); })[0];
      if (active && s.as === "chosen" && at.before && pick !== "chosen") { out.as = "chosen"; }
      else { out.fits = typeof called === "string" && called ? { named: called } : { original: called || 4007 }; }
      if (!active) { out.where = NAME_PLACES.filter(function (z) { return !Array.isArray(s.where) || !s.where.length || s.where.indexOf(z) >= 0; }); if (!out.where.length) { out.where = NAME_PLACES.slice(); } }
    }
    if (verb === "ritual_material") {
      var rites = normalizeFilter(s.fits, "monster", ["self"]);
      NOT_OF_A_NAME.concat("monster").forEach(function (k) { delete rites[k]; });
      if (Object.keys(rites).length) { out.fits = rites; }
      out.way = RITUAL_MATERIALS[s.way] ? s.way : "whole";
    }
    if (verb === "block" && s.zone === "spell_trap") { out.zone = "spell_trap"; }
    if (verb === "summon_if") { out.summons = SUMMON_FORBIDS.slice(0, 2).filter(function (k) { return !Array.isArray(s.summons) || !s.summons.length || s.summons.indexOf(k) >= 0; }); if (!out.summons.length) { out.summons = SUMMON_FORBIDS.slice(); } }
    if (verb === "more_summons") {
      var more = normalizeFilter(s.filter, "monster", ["self"]);
      NOT_OF_A_NAME.forEach(function (k) { delete more[k]; });
      if (Object.keys(more).length) { out.filter = more; }
    }
    if (verb === "place" && s.face_up) { out.face_up = true; }
    if (verb === "equip" && s.onto && at.before && pick !== "chosen") { out.onto = true; }
    if (verb === "summon" && s.ignore) { out.ignore = true; }
    if (verb === "fusion" || verb === "ritual") {
      var among = some(s.from, FUSION_ZONES), which = normalizeFilter(s.filter, "monster", likesOf(timing, at));
      NOT_OF_A_NAME.concat("monster").forEach(function (k) { delete which[k]; });
      if (among.length && among.join() !== FUSION_FROM.join()) { out.from = among; }
      if (s.consume && FUSED[s.consume]) { out.consume = s.consume; }
      if (Object.keys(which).length) { out.filter = which; }
      var wants = normalizeFilter(s.fits, "monster", likesOf(timing, at));
      if (Object.keys(wants).some(function (k) { return k !== "card"; })) { out.fits = wants; }
      if (s.both) { out.both = true; }
      if (s.itself && (!card || card.type === "monster")) { out.itself = true; }
      if (verb === "fusion" && s.without_spell) { out.without_spell = true; }
      if (verb === "ritual") {
        var where = some(s.where, RITE_ZONES);
        if (where.length && where.join() !== "hand") { out.where = where; }
        if (s.exact) { out.exact = true; }
        if (timing !== "ritual" || out.from || out.consume || out.filter || out.fits || out.both || out.where || out.exact) { out.from = among.length ? among : FUSION_FROM.slice(); }        // without all of them it is the game's own
      }
    }
    if (verb === "to_deck" && !PLACES[s.place] && out.from && out.from.indexOf("deck") >= 0) { out.place = "top"; }
    if (verb === "to_deck" && PLACES[s.place] && (s.place !== "shuffle" || out.place)) { out.place = s.place; }
    if (verb === "excavate" && s.stop) { out.stop = true; out.filter = normalizeFilter(s.filter, "", likesOf(timing, at)); }
    if (v.rules) {
      out.rules = RULES.filter(function (r) { return r.group !== "activation"; }).map(function (r) { return r.key; }).filter(function (k) { return (s.rules || []).indexOf(k) >= 0; });
      if (!out.rules.length) { out.rules = [RULES[0].key]; }
    }
    if (LATERS[s.later] && canWait(timing, verb, out.pick)) { out.later = s.later; }
    if (LINKS[s.link] && canLink(card, timing, verb, out.pick)) { out.link = s.link; }
    if (out.of || out.mode === "until") { return out; }
    if (v.per && s.per && s.per.counters) { out.per = { counters: true }; if (counterKind(s.per.counter, true)) { out.per.counter = s.per.counter; } }
    else if (v.per && s.per && s.per.paid && at.paid && active) { out.per = { paid: true }; }
    else if (v.per && s.per && s.per.chosen && at.before && active) { out.per = { chosen: true }; }
    else if (v.per && s.per && s.per.die && at.die && active) { out.per = { die: true }; }
    else if (v.per && s.per && s.per.link && active) { out.per = { link: true }; }
    else if (v.per && s.per && s.per.used && (!card || card.type === "monster") && timing !== "equipped") {
      out.per = { used: true };
      var usedPer = normalizeFilter(s.per.filter, "monster", ["self"]);
      if (Object.keys(usedPer).length) { out.per.filter = usedPer; }
    }
    else if (v.per && s.per && !s.per.paid && !s.per.chosen && !s.per.die && !s.per.used && !s.per.link) {
      var from = some(s.per.from, Object.keys(ZONES));
      out.per = { side: SIDES[s.per.side] ? s.per.side : "self", from: from.length ? from : ["graveyard"], filter: normalizeFilter(s.per.filter, "", likesOf(timing, at), { different: true }) };
    }
    return out;
  }

  /* The actions that can take as many cards as a number says, and that number: like `per`. */
  function numbers(verb) { return ["destroy", "banish", "send", "discard", "reveal", "place", "to_hand", "to_deck", "summon", "position", "face_down", "face_up", "control", "choose", "token"].indexOf(verb) >= 0; }
  function normalizeNumber(card, timing, n, at) {
    if (n.paid) { return at.paid ? { paid: true } : null; }
    if (n.chosen) { return at.before ? { chosen: true } : null; }
    if (n.die) { return at.die ? { die: true } : null; }
    if (n.used) { return !card || card.type === "monster" ? { used: true } : null; }
    var from = some(n.from, Object.keys(ZONES));
    return { side: SIDES[n.side] ? n.side : "self", from: from.length ? from : ["monster"], filter: normalizeFilter(n.filter, "", likesOf(timing, at), { different: true }) };
  }

  /* An effect this card gives to monsters (action `give`): it is written like one of a monster, "this card" is the monster that has it. */
  var GIVEN_CARD = { type: "monster", subtype: "effect" };
  function givenTimings() { var keys = ["always", "attacks", "attacked", "battles", "battled", "destroys", "battle_damage", "targeted", "standby", "end_phase", "battle_end", "any_summon", "spell"].concat(WATCHES); return timings(GIVEN_CARD).filter(function (t) { return keys.indexOf(t.key) >= 0; }); }
  function normalizeProgram(card, r) {
    if (r.given) { card = GIVEN_CARD; }
    var keys = (r.given ? givenTimings() : timings(card)).map(function (t) { return t.key; }), out = { program: 1, timing: keys.indexOf(r.timing) >= 0 ? r.timing : keys[0] };
    if (r.given) { out.given = true; r = Object.assign({}, r, { waits: undefined }); }
    var make = (TIMINGS[out.timing] || PROGRAM_TIMINGS[out.timing]).make, passive = make === "continuous", steps, k, c, pays = [], conditions;
    if (canBeOptional(out.timing) && (r.optional || out.timing === "draw_phase")) { out.optional = true; }
    if (out.optional && out.timing !== "draw_phase" && r.in_time) { out.in_time = true; }
    if (TURNS[out.timing] && (r.turn === "opponent" || r.turn === "both")) { out.turn = r.turn; }
    if (DOES.indexOf(out.timing) >= 0 && (r.turn === "self" || r.turn === "both")) { out.turn = r.turn; }
    if (r.aims && aimsOf(card, out.timing).indexOf(r.aims.card) >= 0) {
      out.aims = { card: r.aims.card };
      if (r.aims.card !== "this" && r.aims.card !== "player") { c = normalizeFilter(r.aims.filter, ATTACK_TIMINGS.indexOf(out.timing) >= 0 ? "monster" : "", ["self"]); delete c.other; if (Object.keys(c).length) { out.aims.filter = c; } }
    }
    if (AIM_TIMINGS.indexOf(out.timing) >= 0 && some(r.does, Object.keys(EFFECTS)).length) { out.does = some(r.does, Object.keys(EFFECTS)); }
    if (waitsIn(card, out.timing).indexOf(r.waits) >= 0) { out.waits = r.waits; }
    if (!passive) { pays = normalizeList(r.cost, r.costs, function (x) { return normalizeCost(card, out.timing, out.waits, x); }); }
    steps = (Array.isArray(r.do) && r.do.length ? r.do : [{}]).slice(0, PROGRAM_STEPS);
    var attach = isEquip(card) && out.timing === "activate";      // it says first who can have the card
    if (attach && (!steps[0] || steps[0].verb !== "attach")) { steps = [{ verb: "attach", side: "both", from: ["monster"] }].concat(r.do && r.do.length ? steps : []).slice(0, PROGRAM_STEPS); }
    if (attach) { steps = steps.filter(function (x, n) { return n === 0 || !x || x.verb !== "attach"; }); }
    var one = Boolean(!passive && !attach && r.one_of && steps.length > 1);
    out.do = steps.reduce(function (done, s, n) {
      return done.concat(normalizeStep(card, out.timing, s || {}, { first: one || n === 0, before: !one && done.some(choosesCards), shown: !one && done.some(function (d) { return d.verb === "reveal" || d.verb === "excavate"; }), paid: pays.some(paysCards), die: Boolean(!attach && r.chance && (r.chance.kind === "die" || (r.chance.kind === "coin" && r.chance.each && !one))), results: !attach && !one ? resultsOf(r.chance) : [], attach: attach && n === 0 }));
    }, []);
    if (one) { out.one_of = true; if (r.chooser === "opponent") { out.chooser = "opponent"; } out.do.forEach(function (x) { delete x.if_did; delete x.maybe; }); }
    delete out.do[0].if_did;
    delete out.do[0].maybe;
    if (!passive && LIMITS[r.limit]) { out.limit = r.limit; }
    if (!passive && canGroup(out.timing) && whole(r.group, 0, GROUPS_MAX, 0)) { out.group = whole(r.group, 0, GROUPS_MAX, 0); if (r.group_more) { out.group_more = true; } }
    if (out.timing === "other_destroyed") { out.which = normalizeFilter(r.which, "monster", ["self"]); }
    else if (WHICH[out.timing] !== undefined) {
      c = normalizeFilter(r.which, WHICH[out.timing], ["self"]);
      if (Object.keys(c).length) { out.which = c; }
    }
    if (ROLE_TIMINGS.indexOf(out.timing) >= 0 && (r.role === "attacker" || r.role === "target")) { out.role = r.role; }
    c = normalizeCause(causeOf(out.timing), r.cause, out.timing === "destroyed_battle");
    if (c) { out.cause = c; }
    if ((out.timing === "would_be_destroyed" || out.timing === "other_destroyed") && INSTEAD_BY[r.by]) { out.by = r.by; }
    if (out.timing === "own_summon") { out.do = [out.do[0]]; delete out.one_of; delete out.chooser; delete out.optional; delete out.in_time; r = Object.assign({}, r, { chance: undefined }); }
    // these replace everything else the effect does
    for (k = 0; k < out.do.length; k++) {
      if (["nothing", "throw", "union"].indexOf(out.do[k].verb) >= 0 || (out.do[k].verb === "wake" && out.do[k].pick === "self") || out.timing === "ritual") { out.do = [out.do[k]]; delete out.one_of; delete out.chooser; delete out.do[0].if_did; delete out.do[0].only; }
    }
    if (out.do[0].verb === "throw") {                // a coin, when nothing else is said
      if (out.timing !== "draw_phase") { delete out.optional; delete out.in_time; }
      if (!r.chance || !r.chance.each) { r = Object.assign({}, r, { chance: { kind: r.chance && r.chance.kind === "die" ? "die" : "coin", each: true, coins: 1 } }); }
    }
    if (!passive) {
      if (attach) { r = Object.assign({}, r, { chance: undefined }); }
      if (r.chance && r.chance.each && !out.one_of && (r.chance.kind === "coin" || r.chance.kind === "die")) {
        out.chance = { kind: r.chance.kind, each: true };
        if (r.chance.kind === "coin") { out.chance.coins = whole(r.chance.coins, 1, 3, 1); }
      }
      else if (r.chance && r.chance.kind === "coin") { out.chance = { kind: "coin" }; }
      else if (r.chance && r.chance.kind === "die") { out.chance = { kind: "die", min: whole(r.chance.min, 1, 6, 4) }; }
      if (out.do[0].verb === "nothing") {              // then there is a cost, and nothing for a coin to decide
        delete out.chance;
        if (!pays.length) { pays = [normalizeCost(card, out.timing, out.waits, { kind: "discard" })]; }
      }
      if (pays.length) { out.cost = pays[0]; }
      if (pays.length > 1) { out.costs = pays.slice(1); }
    }
    if (!out.chance || !out.chance.each) { out.do.forEach(function (x) { delete x.on; }); }
    conditions = normalizeList(r.if, r.ifs, function (x) { return normalizeIf(card, out.timing, x); });
    // without a condition it could never stay
    if (!conditions.length && out.do.some(function (x) { return x.verb === "perish" && !x.only; })) { conditions = [{ kind: "count", side: "both", cmp: "at_most", n: 0, from: ["spell_trap"], filter: { card: "spell", spell: ["field"], face: "up" } }]; }
    if (conditions.length) { out.if = conditions[0]; }
    if (conditions.length > 1) { out.ifs = conditions.slice(1); }
    return out;
  }

  /* The same effect as a program, for one made from the earlier, shorter choices; null when it is not one of them. */
  function upgrade(card, r) {
    if (!r || r.summon) { return null; }
    if (r.program) { return r; }
    if (r.rules) { return { program: 1, timing: card.subtype === "equip" ? "equipped" : "always", do: [{ verb: "rule", pick: card.subtype === "equip" ? "equipped" : "self", rules: r.rules }] }; }
    var a = ACTIONS[r.action], out = { program: 1, timing: r.timing }, step, among = r.archetype ? { archetype: r.archetype } : {};
    if (!a) { return null; }
    var theirs = function (verb, zone) { return { verb: verb, side: "opponent", from: [zone || "monster"], pick: "choose", count: 1 }; };
    step = { damage: { verb: "damage", side: "opponent" }, gain_lp: { verb: "gain_lp", side: "self" }, draw: { verb: "draw", side: "self" },
      destroy_monster: theirs("destroy"), destroy_spell_trap: theirs("destroy", "spell_trap"), banish_monster: theirs("banish"), bounce: theirs("to_hand"),
      destroy_all: { verb: "destroy", side: "opponent", from: ["monster"], pick: "all" },
      destroy_attacker: { verb: "destroy", pick: "culprit" }, destroy_summoned: { verb: "destroy", pick: "culprit" }, negate: { verb: "negate" },
      fusion: { verb: "fusion" }, ritual: { verb: "ritual" },
      boost_atk: { verb: "atk", side: "self", from: ["monster"], pick: "choose", count: 1, filter: Object.assign({ face: "up" }, among) },
      boost_def: { verb: "def", side: "self", from: ["monster"], pick: "choose", count: 1, filter: Object.assign({ face: "up" }, among) },
      revive: { verb: "summon", side: "self", from: ["graveyard"], pick: "choose", count: 1, filter: among },
      search: { verb: "to_hand", side: "self", from: ["deck"], pick: "choose", count: 1, filter: Object.assign({ card: "monster", level_max: r.n }, among) },
      atk: { verb: "atk", pick: card.subtype === "equip" ? "equipped" : "self" }, def: { verb: "def", pick: card.subtype === "equip" ? "equipped" : "self" },
      all_atk: { verb: "atk", pick: "all", side: "self", from: ["monster"], filter: among }, all_def: { verb: "def", pick: "all", side: "self", from: ["monster"], filter: among },
      piercing: { verb: "rule", rules: ["piercing"] }, two_attacks: { verb: "rule", rules: ["two_attacks"] }, direct_attack: { verb: "rule", rules: ["direct_attack"] },
      battle_proof: { verb: "rule", rules: ["not_destroyed_by_battle"] }, effect_proof: { verb: "rule", rules: ["not_destroyed_by_effects"] },
      untargetable: { verb: "rule", rules: ["not_targeted"] }, cannot_attack: { verb: "rule", rules: ["cannot_attack"] } }[r.action];
    if (!step) { return null; }
    step = Object.assign({}, step);
    if (step.verb === "rule") { step.pick = card.subtype === "equip" ? "equipped" : "self"; }
    if (a.amount && r.action !== "search") { step.n = r.n; }
    if (r.per) { step.per = { own_graveyard: { side: "self", from: ["graveyard"], filter: { card: "monster" } }, own_hand: { side: "self", from: ["hand"] },
      their_field: { side: "opponent", from: ["monster"] } }[r.per]; }
    if (r.optional) { out.optional = true; }
    if (r.cost) { out.cost = r.cost === "tribute" ? { kind: "tribute_self" } : { kind: r.cost, n: r.costN }; }
    out.do = [step];
    return out;
  }

  /* A program that says what one of the short choices says is written as that one: the test duels play those too. */
  function compact(card, program) {
    var full = normalizeProgram(card, program), want = JSON.stringify(full), found = null, step = full.do[0];
    if (full.do.length === 1 && TIMINGS[full.timing]) {
      actions(full.timing, card).forEach(function (a) {
        if (found || rulesOf({ action: a.key }).length) { return; }
        var filter = step.filter || {}, r = normalize(card, { timing: full.timing, action: a.key, n: a.key === "search" ? filter.level_max : step.n,
          per: step.per && step.per.from ? (step.per.from[0] === "hand" ? "own_hand" : step.per.side === "opponent" ? "their_field" : "own_graveyard") : "fixed",
          archetype: filter.archetype, cost: full.cost ? (full.cost.kind === "tribute_self" ? "tribute" : full.cost.kind) : "none", costN: full.cost && full.cost.n,
          optional: full.optional });
        if (JSON.stringify(normalizeProgram(card, upgrade(card, r))) === want) { found = r; }
      });
    }
    return found || full;
  }

  // ---- in words, as a card would say it
  function likeWords(l, many) {
    if (l.card === "declared") { return ["of what was declared" + (l.shown ? ", among the revealed cards" : "")]; }
    if (l.card === "shown") { return ["among the revealed cards"]; }
    if (l.card === "column") { return ["in the column of this card"]; }
    var to = { self: "this card", chosen: "the chosen card", paid: "the card that paid the cost", culprit: "the card it is about", each: "the monster that battles it" }[l.card], words = [];
    var names = { race: "Type", attribute: "Attribute", archetype: "archetype", name: "name" };
    ["level", "atk", "def"].forEach(function (k) {
      var stat = k === "level" ? "Level" : k.toUpperCase();
      if (l[k]) { words.push(l[k] === "equal" ? "the same " + stat + " as" : (l[k] === "higher" ? "a higher " : "a lower ") + stat + " than"); }
    });
    if (l.same) { words.push("the same " + l.same.map(function (k) { return names[k]; }).join(" and ") + " as"); }
    words = words.length ? ["with " + words.join(" and ") + " " + to] : [];
    if (l.named) { words.unshift({ by: "named in the text of " + to, names: "whose text names " + to, either: "that " + (many ? "name " : "names ") + to + " or " + (many ? "are" : "is") + " named by it" }[l.named] + (words.length ? "," : "")); }
    return words;
  }
  function filterWords(f, many, zone) {
    var words = [], s = many ? "s" : "";
    f = f || {};
    if (f.face) { words.push("face-" + f.face); }
    if (f.position) { words.push(f.position + " position"); }
    if (f.other) { words.push("other"); }
    if (f.level_min && f.level_max && f.level_min === f.level_max) { words.push("Level " + f.level_min); }
    else {
      if (f.level_min) { words.push("Level " + f.level_min + " or higher"); }
      if (f.level_max) { words.push("Level " + f.level_max + " or lower"); }
    }
    if (f.attribute) { words.push(listOf(f.attribute).join(" or ").toUpperCase().replace(/ OR /g, " or ")); }
    if (f.race) { words.push(listOf(f.race).map(archetypeLabel).join(" or ")); }
    if (f.monster) { words.push(f.monster.map(archetypeLabel).join(" or ")); }
    if (f.spell) { words.push(f.spell.map(archetypeLabel).join(" or ")); }
    if (f.archetype) { words.push(listOf(f.archetype).map(function (a) { return '"' + archetypeLabel(a) + '"'; }).join(" or ")); }
    var type = f.card || (zone === "monster" ? "monster" : "");
    words.push(f.cards ? f.cards.map(function (x) { return theCard(x); }).join(" or ") : f.named ? theCard(f.named) : f.original ? theCard(f.original) : type ? CARD_TYPES[type] + s : zone === "spell_trap" ? "Spell or Trap card" + s : "card" + s);
    if (f.atk_min) { words.push("with " + f.atk_min + " or more ATK"); }
    if (f.atk_max !== undefined) { words.push("with " + f.atk_max + " or less ATK"); }
    if (f.def_min) { words.push("with " + f.def_min + " or more DEF"); }
    if (f.def_max !== undefined) { words.push("with " + f.def_max + " or less DEF"); }
    if (f.material) { words.push("used as Fusion Material"); }
    if (f.was) {
      var did = f.was !== "counters" || (!f.counter && !f.counters) ? WAS[f.was] : "Has " + (f.counters ? f.counters + " or more " : "") + counterWord(f.counter, f.counters || 2) ;
      words.push("that " + (many ? did.replace(/^Was/, "were").replace(/^Has/, "have").replace(/^Is/, "are") : did.charAt(0).toLowerCase() + did.slice(1)) + (f.by_this ? " by this card" : "") + (f.this_turn ? " this turn" : ""));
    }
    if (f.rank) { words.push("with " + RANKS[f.rank].charAt(0).toLowerCase() + RANKS[f.rank].slice(1)); }
    if (f.different) { words.push("with different names"); }
    if (f.like) { words = words.concat(likeWords(f.like, many)); }
    return words.join(" ");
  }
  function placeWords(side, from) {
    var whose = side === "opponent" ? "your opponent's " : side === "both" ? "either " : "your ";
    var names = from.map(function (z) { return { monster: "Monster Zone", spell_trap: "Spell and Trap Zone", hand: "hand", deck: "Deck", graveyard: "Graveyard", banished: "banished cards", extra: "Extra Deck" }[z]; });
    return whose + names.join(" or ");
  }
  function perWords(p) { return p.counters ? " for each " + counterWord(p.counter) + " on this card" : p.paid ? " for each card that paid the cost" : p.chosen ? " for each of those cards" : p.die ? " x the result of the die" : p.link ? " x its number in the chain" : p.used ? " for each " + (p.filter ? filterWords(p.filter, false, "monster") : "card") + " used for its Summon" : " for each " + filterWords(p.filter, false, p.from.length === 1 ? p.from[0] : "") + " in " + placeWords(p.side, p.from); }
  function ofWords(step, what) {
    var o = step.of, life = { you: "your LP", opponent: "your opponent's LP", behind: "the LP your opponent has more than you", ahead: "the LP you have more than your opponent", event: "those points" }[o.card] || "";
    if (o.card === "cards") { what = "all " + filterWords(o.filter, true, o.from.length === 1 ? o.from[0] : "") + " in " + placeWords(o.side, o.from); }
    else
if (o.filter) { what = "the " + filterWords(o.filter, true, "monster") + " used for its Summon"; }
    if (o.stat === "level") { return step.n + " x the Level of " + ofCard(o.card, what); }
    if (o.stat === "counters") { return Math.abs(step.n) + " for each " + counterWord(o.counter) + " on " + ofCard(o.card, what); }
    return (Math.abs(step.n) === 100 ? "" : Math.abs(step.n) === 50 ? "half " : step.n === 200 || step.n === -200 ? "twice " : Math.abs(step.n) + "% of ")
      + (life || "the " + STATS[o.stat].replace("Original", "original") + " of " + ofCard(o.card, what));
  }
  function ofCard(card, what) { return { self: "this card", each: what || "that monster", chosen: "the chosen cards", culprit: "the monster it is about", other: "the other card", paid: "the cards that paid the cost", used: what || "the cards used for its Summon", cards: what }[card]; }
  /* "as many as ..." after the cards an action takes. */
  function numberWords(step) {
    var n = step.number, each = step.count > 1 ? step.count + " for each of " : "as many as ";
    return " (" + each + (n.paid ? "the cards that paid the cost" : n.chosen ? "the cards chosen before" : n.die ? "the result of the die" : n.used ? "the cards used for its Summon" : filterWords(n.filter, true, n.from.length === 1 ? n.from[0] : "") + " in " + placeWords(n.side, n.from)) + ")";
  }
  function stepWords(step, passive) { return (step.maybe ? "if possible, " : "") + (step.later === "end_phase" ? "in the End Phase, " : step.later ? "in your next Standby Phase, " : "") + stepNow(step, passive) + (step.link ? linkWords(step.link) : ""); }
  function linkWords(link) { return " (linked to this card" + (link === "keep" ? "" : ": when it leaves the field, " + LINKS[link].charAt(0).toLowerCase() + LINKS[link].slice(1)) + ")"; }
  function stepNow(step, passive) {
    var v = VERBS[step.verb], who = step.side === "opponent" ? "your opponent" : step.side === "both" ? "each player" : "you", what;
    var per = step.per ? perWords(step.per) : "";
    if (step.verb === "nothing") { return "nothing else"; }
    if (step.verb === "throw") { return "nothing else"; }
    if (step.verb === "set_again") { return "Set this card again instead of sending it to the Graveyard"; }
    if (step.verb === "damage_rule") {
      if (step.damage === "gained" || step.change === "turn") {
        var them = step.side === "self" ? "you" : step.side === "both" ? "a player" : "your opponent", gets = step.damage === "gained" ? "the life points " + them + " would gain" : (step.damage === "battle" ? "the battle damage " : step.damage === "effects" ? "the effect damage " : "the damage ") + them + " would take";
        return gets + { none: " are nothing", half: " are halved", double: " are doubled", reflect: " go to the other player", turn: step.damage === "gained" ? " are damage instead" : " is gained as life points instead" }[step.change] + (passive ? "" : " this turn");
      }
      var kind = step.damage === "battle" ? "battle damage" : step.damage === "effects" ? "effect damage" : "damage";
      if (step.change === "reflect") {
        return (step.side === "opponent" ? "you take the " + kind + " your opponent would take" : step.side === "both" ? "the other player takes the " + kind + " a player would take"
          : "your opponent takes the " + kind + " you would take") + (passive ? "" : " this turn");
      }
      return { none: who + (who === "you" ? " take no " : " takes no "), half: who + (who === "you" ? " take half the " : " takes half the "), double: who + (who === "you" ? " take double the " : " takes double the ") }[step.change]
        + kind + (passive ? "" : " this turn");
    }
    if (step.verb === "more_summons") { return who + " can Normal Summon " + (step.filter ? filterWords(step.filter, true, "monster") + " " : "") + step.n + " more time" + (step.n > 1 ? "s" : "") + (passive ? " each turn" : " this turn"); }
    if (step.verb === "hand_limit") { return (step.side === "opponent" ? "your opponent's hand limit" : step.side === "both" ? "the hand limit of each player" : "your hand limit") + " is " + step.n; }
    if (step.verb === "draw_more") { return who + " draw" + (who === "you" ? "" : "s") + " " + step.n + " more card" + (step.n > 1 ? "s" : "") + " in the Draw Phase"; }
    if (step.verb === "banish_instead") { return "banish " + (step.side === "opponent" ? "your opponent's cards" : step.side === "both" ? "all cards" : "your cards") + " instead of sending them to the Graveyard"; }
    if (step.verb === "perish") { return "this card is destroyed"; }
    if (step.verb === "pay") { return "you pay " + step.n + " LP"; }
    if (step.verb === "win") { return who + " win" + (who === "you" ? "" : "s") + " the duel"; }
    if (step.of && (step.verb === "damage" || step.verb === "gain_lp")) {
      return step.verb === "damage" ? "inflict damage to " + who + " equal to " + ofWords(step) : who + " gain" + (who === "you" ? "" : "s") + " LP equal to " + ofWords(step);
    }
    if (step.verb === "life") {
      return (step.side === "opponent" ? "your opponent's LP" : step.side === "both" ? "the LP of each player" : "your LP")
        + (step.mode === "set" ? " become " + (step.of ? "equal to " + ofWords(step) : step.n) : step.mode === "double" ? " are doubled" : " are halved");
    }
    if (step.verb === "damage") { return "inflict " + step.n + " damage to " + who + per; }
    if (step.verb === "gain_lp") { return who + " gain" + (who === "you" ? "" : "s") + " " + step.n + " LP" + per; }
    if (step.mode === "until") { return who + " draw" + (who === "you" ? "" : "s") + " until " + (who === "you" ? "you have " : "that hand has ") + step.n + " card" + (step.n > 1 ? "s" : ""); }
    if (step.verb === "draw") { return who + " draw" + (who === "you" ? "" : "s") + " " + step.n + " card" + (step.n > 1 ? "s" : "") + per; }
    if (step.verb === "mill") { return "send the top " + step.n + " card" + (step.n > 1 ? "s" : "") + " of " + (step.side === "self" ? "your" : step.side === "both" ? "each player's" : "your opponent's") + " Deck to the Graveyard" + per; }
    if (step.verb === "negate") { return "negate that activation" + (step.keep ? "" : ", and if you do, destroy that card"); }
    if (step.verb === "negate_attack") { return "negate the attack"; }
    if (step.verb === "negate_summon") { return "negate that Summon, and destroy that monster"; }
    if (step.verb === "end_battle") { return "end the Battle Phase"; }
    if (step.verb === "forbid") {
var now = step.forbid.filter(function (k) { return k !== "draw"; }).map(function (k) { return FORBIDS[k]; });
      if (step.filter && SUMMON_FORBIDS.indexOf(step.forbid[0]) < 0) { return who + " cannot " + now.join(" or ") + (step.except ? ", except " : ", if they are ") + filterWords(step.filter, true, ""); }
      if (step.filter && step.forbid.indexOf("tribute_summon") >= 0) { return who + " cannot " + now.join(" or ").replace(/ monsters/g, "") + " " + (step.except ? "monsters, except " : "") + filterWords(step.filter, true, "monster"); }
      if (step.filter) { return who + " cannot " + (step.forbid.length > 1 ? "Summon " : step.forbid[0] === "special_summon" ? "Special Summon " : "Normal Summon or Set ") + (step.except ? "monsters, except " : "") + filterWords(step.filter, true, "monster"); }
      return who + " cannot " + (now.length ? now.join(" or ") + (passive ? "" : step.until ? lastWords(step.until) : " this turn") : "")
        + (step.forbid.indexOf("draw") < 0 ? "" : (now.length ? ", nor " : "") + FORBIDS.draw);
    }
    var whoseDeck = step.side === "opponent" ? "your opponent's" : "your";
    if (step.verb === "declare") { return (step.side === "opponent" ? "your opponent declares " : "declare ") + { race: "1 Type", attribute: "1 attribute", level: "1 Level", kind: "monster, Spell or Trap", name: "1 card name" }[step.what]; }
    if (step.verb === "open_hand") { return (step.side === "opponent" ? "your opponent's hand stays" : step.side === "both" ? "both hands stay" : "your hand stays") + " revealed"; }
    if (step.verb === "excavate") {
      return step.stop ? "reveal cards from the top of " + whoseDeck + " Deck until " + step.n + " " + filterWords(step.filter, step.n > 1, "") + (step.n > 1 ? " are" : " is") + " found" + per
        : "reveal the top " + (step.n > 1 ? step.n + " cards" : "card") + " of " + whoseDeck + " Deck" + per;
    }
    if (step.verb === "look_hand") { return "look at " + whoseDeck + " hand"; }
    if (step.verb === "look_deck") { return "look at the top " + step.n + " cards of " + whoseDeck + " Deck"; }
    if (step.verb === "order") { return "put the top " + step.n + " cards of " + whoseDeck + " Deck in any order"; }
    if (step.verb === "become_monster") { return "Special Summon this card as a monster (" + archetypeLabel(step.race) + "/" + step.attribute.toUpperCase() + "/Level " + step.level + "/ATK " + step.n + "/DEF " + step.def + ")" + (step.position ? " in Defense Position" : "") + ", still a Trap"; }
    if (step.verb === "token") {
      return "Special Summon " + (step.number ? "" : step.count + " ").trim() + (step.token ? ' "' + step.token + '"' : step.original ? " " + gameToken(step.original).label : "") + " Token" + (step.count > 1 || step.number ? "s" + (step.number ? numberWords(step) : "") : "")
        + (step.token || step.original ? "" : " (" + archetypeLabel(step.race) + "/" + step.attribute.toUpperCase() + "/Level " + step.level + "/ATK " + step.n + "/DEF " + step.def + ")")
        + (step.dest ? " to your opponent's field" : "") + (step.position ? " in Defense Position" : "");
    }
    if (step.verb === "fusion") {
      return "Fusion Summon 1 " + (step.filter ? filterWords(step.filter, false, "monster").replace(/\bMonster\b/, "Fusion Monster") : "Fusion Monster") + " from your Extra Deck"
        + (step.from || step.consume ? ", using monsters of " + placeWords("self", step.from || FUSION_FROM) + (step.consume === "banish" ? ", which are banished" : step.consume ? ", which are shuffled into the Deck"
          : step.from.indexOf("graveyard") >= 0 ? " (those of the Graveyard are banished)" : "") : "") + materialWords(step) + (step.without_spell ? ", also one that cannot be Summoned with a Spell" : "");
    }
    if (step.verb === "attack_player") { return "the attack becomes a direct attack"; }
    if (step.verb === "ritual") {
      return "Ritual Summon 1 " + (step.filter ? filterWords(step.filter, false, "monster").replace(/\bMonster\b/, "Ritual Monster") : "Ritual Monster") + " from " + placeWords("self", step.where || ["hand"])
        + (step.from ? (step.consume || step.from.some(function (z) { return FUSION_FROM.indexOf(z) < 0; }) ? ", using" : ", by Tributing") + " monsters of " + placeWords("self", step.from) + " whose Levels " + (step.exact ? "equal its Level exactly" : "equal or exceed its Level")
          + (step.consume === "banish" ? ", which are banished" : step.consume ? ", which are shuffled into the Deck" : step.from.indexOf("graveyard") >= 0 ? " (those of the Graveyard are banished)" : "") : "") + materialWords(step);
    }
    if (step.verb === "one_kind") { return who + " can have monsters of only 1 " + ONE_KINDS[step.what] + "; the others go to the Graveyard"; }
    if (step.verb === "block") { return step.n + " free " + (step.zone ? "Spell & Trap" : "Monster") + " Zone" + (step.n > 1 ? "s" : "") + (step.side === "self" ? " of yours" : step.side === "opponent" ? " of your opponent" : " of each player") + " cannot be used as long as this card is on the field"; }
    if (step.verb === "ritual_material") {
      var rite = "the Ritual Summon of " + (step.fits ? filterWords(step.fits, true, "monster") : "any monster");
      return step.way === "graveyard" ? "this card can be banished from the Graveyard as a material for " + rite : "this card can be the whole requirement for " + rite;
    }
    if (step.verb === "summon_if") { return "this card can be " + (step.summons.length > 1 ? "" : step.summons[0] === "special_summon" ? "Special " : "Normal ") + "Summoned only then"; }
    if (step.verb === "two_tributes") { return "this card counts as 2 Tributes for the Tribute Summon of " + (step.fits ? filterWords(step.fits, true, "monster") : "any monster"); }
    if (step.verb === "tributes") {
      return (step.pick === "self" ? "this card" : filterWords(step.filter, true, "monster") + " in " + placeWords(step.side, ["hand"])) + (step.instead ? " can only be Normal Summoned " : " can be Normal Summoned ") + (step.no_set ? "(not Set) " : "")
        + (step.mode === "set" && step.n === 0 ? "without Tributes" : "with " + step.n + (step.mode === "set" ? "" : " fewer") + " Tribute" + (step.n > 1 ? "s" : "") + (step.fits ? " (" + filterWords(step.fits, true, "monster") + ")" : ""));
    }
    if (step.pick === "self") { what = "this card"; }
    else if (step.pick === "culprit") { what = "that monster"; }
    else if (step.pick === "equipped") { what = "the equipped monster"; }
    else if (step.pick === "chosen") { what = "the chosen cards"; }
    else if (step.pick === "used") { what = "the cards used for its Summon"; }
    else if (step.pick === "other") { what = "the other card"; }
    else {
      var numbered = step.number ? numberWords(step) : "";
      var many = step.pick === "all" || step.count > 1 || Boolean(numbered), zone = step.from.length === 1 ? step.from[0] : "";
      what = (step.by === "self" ? "(you choose) " : step.by ? "(your opponent chooses) " : "") + (step.pick === "all" ? "all " : (step.up_to ? "up to " : "") + (numbered ? "" : step.count + (step.pick === "random" ? " random " : " "))) + (numbered ? (step.pick === "random" ? "random " : "") : "") + filterWords(step.filter, many, zone)
        + (step.from.length === 1 && zone === "monster" && step.side !== "both" ? (step.side === "self" ? " you control" : " your opponent controls")
          : " in " + placeWords(step.side, step.from)) + (step.top ? " among the top " + step.top + " cards of the Deck" : "") + numbered + (step.no_target ? " (without targeting)" : "");
    }
    var time = passive ? "" : lastWords(step.until);
    if (step.verb === "reveal") { return "reveal " + what; }
    if (step.verb === "choose") { return "choose " + what; }
    if (step.verb === "discard") {
      what = (step.pick === "all" ? "all " : (step.up_to ? "up to " : "") + step.count + (step.pick === "random" ? " random " : " ")) + filterWords(step.filter, step.pick === "all" || step.count > 1, "");
      return step.side === "opponent" ? (step.by ? "your opponent discards " + what + " of your choice" : "your opponent discards " + what) : step.side === "both" ? "each player discards " + what : "you discard " + what;
    }
    if (step.verb === "place") { return (step.face_up ? "place " : "Set ") + what + (step.face_up ? " face-up" : "") + " on your field"; }
    if (step.verb === "battle_damage") {
      var hurt = step.whose === "takes" ? "the battle damage the controller of " + what + " takes from its battles" : "the battle damage " + what + (step.pick === "all" ? " inflict" : " inflicts");
      return hurt + { none: " becomes 0", half: " is halved", double: " is doubled", reflect: " is taken by the other player instead" }[step.change];
    }
    if (step.verb === "attack_cost") { return "to attack with " + what + " its controller has to " + (step.pay ? "Tribute another monster" : "pay " + step.n + " LP"); }
    if (step.verb === "use_for") {
      var usable = step.uses.map(function (k) { return USES[k]; }).join(" or ").replace(/or Tributed for/g, "or for").replace("Summon or used for a Fusion", "Summon or for a Fusion");
      var goals = step.fits && filterWords(step.fits, true, step.uses.indexOf("cost") < 0 ? "monster" : "");
      return what + (step.never ? " cannot be " : goals ? " can be " : " can only be ") + usable + (goals ? (step.never ? " of " : " only of ") + goals : "") + (step.alone ? ", and for nothing else" : "");
    }
    if (step.verb === "retarget") { return "the attack goes on against " + what + " instead"; }
    if (step.verb === "move") { return "move " + what + " to another zone"; }
    if (step.verb === "attack_again") { return what + " can attack once more"; }
    if (step.verb === "swap_stats" && passive) { return "the ATK and DEF of " + what + " are swapped"; }
    if (step.verb === "swap_stats") { return "exchange the ATK and DEF of " + what + time; }
    if (step.verb === "disable") { return "negate the effects of " + what + time; }
    if (step.verb === "level") { return "the Level of " + what + (step.mode ? " becomes " + step.n : (step.n > 0 ? " goes up by " : " goes down by ") + Math.abs(step.n)) + time; }
    if (step.verb === "attribute") { return what + " becomes " + step.attribute.toUpperCase() + time; }
    if (step.verb === "race") { return what + " becomes " + archetypeLabel(step.race) + "-Type" + time; }
    if (step.verb === "counter") {
      if (step.all) { return "remove all " + counterWord(step.counter, 2) + " from " + what; }
      return (step.n > 0 ? "put " : "remove ") + (step.of ? counterWord(step.counter, 2) + ", " + ofWords(step, what) + "," : Math.abs(step.n) + " " + counterWord(step.counter, Math.abs(step.n)) + per) + (step.n > 0 ? " on " : " from ") + what;
    }
    if (step.verb === "name") {
      var other = step.as ? "the name of the card chosen before" : "the name of " + theCard(step.fits.named || step.fits.original).replace(/^copy of /, "");
      return step.where ? "the name of this card is " + other.replace(/^the name of /, "that of ") + " " + step.where.map(function (z) { return z === "field" ? "on the field" : "in the Graveyard"; }).join(" and ") : what + (step.count > 1 || step.pick === "all" ? " get " : " gets ") + other + lastWords(step.until);
    }
    if (step.verb === "wear") { return "equip this card to " + what; }
    if (step.verb === "give") { return what + (step.count > 1 || step.pick === "all" ? " get" : " gets") + " the effect this card gives" + time; }
    if (step.verb === "copy") { return "this card takes the name and the effects of " + what + ", instead of its own," + time; }
    if (step.verb === "lay") { return "place " + what + " in your Spell & Trap Zone as Continuous Spells"; }
    if (step.verb === "equip") { return "equip " + what + " to " + (step.onto ? "the monster chosen before" : "this card") + (step.of ? ", which gains ATK equal to " + ofWords(step, "that monster") : step.n ? ", which gains " + step.n + " ATK" : ""); }
    if (step.verb === "swap") { return "exchange control of this card and " + what; }
    if (step.verb === "control") { return "take control of " + what + (step.until ? "" : time); }
    if (step.mode) {
      return step.verb.toUpperCase() + " of " + what + (step.mode === "set" ? " becomes " + (step.of ? "equal to " + ofWords(step) : step.n) : step.mode === "double" ? " is doubled" : " is halved")
        + time;
    }
    if (step.of) { return what + (step.n > 0 ? " gains " : " loses ") + step.verb.toUpperCase() + " equal to " + ofWords(step).replace("-", "") + time; }
    if (step.verb === "atk" || step.verb === "def") { return what + (step.n > 0 ? " gains " : " loses ") + Math.abs(step.n) + " " + step.verb.toUpperCase() + per + time; }
    if (step.verb === "attach") {
      return step.from[0] === "monster" ? "equip this card to " + what.replace(/^1 /, "1 face-up ").replace("face-up face-up", "face-up") : "Special Summon " + what + (step.position ? " in Defense Position" : "") + " and equip it with this card";
    }
    if (step.verb === "wake") { return step.pick === "self" ? "Normal Summon this card again; it becomes an Effect Monster" : what + (step.count > 1 || step.pick === "all" ? ", if Gemini, become Effect Monsters" : ", a Gemini, becomes an Effect Monster"); }
    if (step.verb === "union") { return "equip this card to " + what + ", or if it is equipped, Special Summon it"; }
    if (step.verb === "immune") {
      return what + (step.pick === "all" ? " are" : " is") + " unaffected by the effects of " + { self: "your ", opponent: "your opponent's ", both: "all " }[step.against.side] + (step.except ? "cards, except " : "") + filterWords(step.against.filter, true, "");
    }
    if (step.verb === "rule") { return what + ": " + step.rules.map(function (k) { return RULES.filter(function (r) { return r.key === k; })[0].label.toLowerCase(); }).join(", ") + time; }
    var verbs = { destroy: ["destroy", ""], banish: ["banish", ""], send: ["send", " to the Graveyard"], to_hand: ["add", " to the hand"], to_deck: ["return", step.place === "top" ? " to the top of the Deck" : step.place === "bottom" ? " to the bottom of the Deck" : " to the Deck"],
      summon: ["Special Summon", (step.dest ? " to your opponent's field" : "") + (step.position ? " in " + POSITIONS[step.position] + " Position" : "") + (step.ignore ? ", ignoring its Summoning conditions" : "")], position: ["change the battle position of", ""], face_down: ["turn", " face-down"], face_up: ["turn", " face-up"] }[step.verb];
    return verbs[0] + " " + what + verbs[1];
  }
  function causeWords(c) {
    var out = [], or = function (list, names) { return list.map(function (k) { return names[k]; }).join(" or "); }, from = { monster: "the Monster Zone", spell_trap: "the Spell and Trap Zone", hand: "the hand", deck: "the Deck", graveyard: "the Graveyard", banished: "the banished cards", extra: "the Extra Deck" };
    if (c.how) { out.push(or(c.how, HOWS)); }
    if (c.from) { out.push("from " + or(c.from, from)); }
    if (c.why) { out.push(or(c.why, { effect: "by an effect", cost: "as a cost", tribute: "Tributed", material: "as Fusion Material", battle: "in battle", rule: "by the rules" })); }
    if (c.to) { out.push("to " + or(c.to, from)); }
    if (c.used) { out.push("using a " + filterWords(c.used, false, "monster")); }
    if (c.by === "this") { out.push("by this card" + (c.card ? ", a " + filterWords(c.card, false, "") : "")); }
    else if (c.by || c.card) { out.push("by " + (c.by === "opponent" ? "your opponent's " : c.by === "self" ? "your " : "a ") + filterWords(c.card, false, "")); }
    return " (" + out.join(", ") + ")";
  }
  function aboutWords(c) {
    if (c.card === "foe") {
      if (c.role === "direct") { return "it attacks directly, during damage calculation only"; }
      return "it " + ({ attacker: "attacks", target: "is attacked by" }[c.role] || "battles") + " " + (c.not ? "a monster that is not " : "") + "a " + filterWords(c.filter, false, "monster") + ", during damage calculation only";
    }
    return ({ chosen: "the chosen card", self: "this card", culprit: "that monster", each: "the equipped monster" })[c.card] + " is " + (c.not ? "not " : "") + "a " + filterWords(c.filter, false, c.card === "chosen" ? "" : "monster");
  }
  function ifWords(i) {
    if (i.kind === "card") { return aboutWords(i); }
    if (i.kind === "used") { return (i.cmp === "at_least" ? "at least " : "at most ") + i.n + " " + (i.filter ? filterWords(i.filter, i.n !== 1, "monster") : i.n === 1 ? "card" : "cards") + (i.n === 1 ? " was" : " were") + " used for its Summon"; }
    if (i.kind === "thrown") { return i.n === 0 && i.cmp === "at_most" ? "the last toss of this card was tails" : i.n === 1 && i.cmp === "at_least" ? "the last toss of this card was heads" : "the last throw of this card was " + i.n + (i.cmp === "at_least" ? " or higher" : " or lower"); }
    if (i.kind === "chain") { return "it is Chain Link " + i.n + (i.cmp === "at_least" ? " or higher" : " or lower"); }
    if (i.kind === "battle") {
      var fighter = i.who === "this" ? "this card" : "a " + filterWords(i.filter, false, "monster") + (i.who === "self" ? " you control" : i.who === "opponent" ? " your opponent controls" : "");
      return fighter + ({ attacker: " attacks", target: " is attacked", direct: " attacks directly" }[i.role] || " battles");
    }
    if (i.kind === "counters") { return (!i.on ? "this card has " : i.on === "both" ? "there are " : (i.on === "self" ? "you have " : "your opponent has ")) + (i.cmp === "at_least" ? "at least " : "at most ") + i.n + " " + counterWord(i.counter, i.n || 2) + (i.on ? " on the field" : ""); }
    if (i.kind === "life") { return (i.side === "self" ? "your" : i.side === "opponent" ? "your opponent's" : "each player's") + " LP are " + i.n + (i.cmp === "at_least" ? " or more" : " or less"); }
    if (i.kind === "phase") { return "it is " + (i.side === "both" ? "the " : i.side === "self" ? "your " : "your opponent's ") + i.phases.map(function (k) { return PHASES[k]; }).join(" or "); }
    if (i.kind === "compare") {
      var than = { more: " than your opponent", fewer: " than your opponent", equal: " as your opponent" }[i.cmp], many = { more: "more ", fewer: i.of === "life" ? "less " : "fewer ", equal: "as " + (i.of === "life" ? "much " : "many ") }[i.cmp];
      return "you have " + many + (i.of === "life" ? "LP" : filterWords(i.filter, true, i.from.length === 1 ? i.from[0] : "") + " in " + placeWords("self", i.from).replace(/^your /, "the ")) + than;
    }
    if (i.kind === "did") {
      var when = { turn: " this turn", last_turn: " last turn", duel: " in this duel", summoned: i.cause && /summoned$/.test(i.what) ? "" : " since it was Summoned" }[i.when] + (i.cause ? causeWords(i.cause) : "");
      if (POINTS[i.what]) {
        return (i.who === "self" ? "you" : i.who === "opponent" ? "your opponent" : "the players") + " " + { gained_lp: "gained", took_damage: "took", took_battle_damage: "took", took_effect_damage: "took", paid_lp: "paid" }[i.what] + " " + i.n
          + (i.cmp === "at_least" ? " or more " : " or less ") + { gained_lp: "LP", took_damage: "damage", took_battle_damage: "battle damage", took_effect_damage: "effect damage", paid_lp: "LP" }[i.what] + when;
      }
      var who = i.who === "this" ? "this card" : (i.cmp === "at_least" && i.n > 1 ? "" : i.n === 0 ? "no " : "a ") + filterWords(i.filter, false, "") + (i.who === "self" ? " of yours" : i.who === "opponent" ? " of your opponent" : "");
      var deed = DEEDS[i.what].charAt(0).toLowerCase() + DEEDS[i.what].slice(1);
      if (i.cmp === "at_most" && i.n === 0) { return i.who === "this" ? "this card has not done this" + when + ": " + deed : who + " " + deed + when; }
      return who + " " + deed + (i.cmp === "at_least" && i.n <= 1 ? "" : (i.cmp === "at_least" ? " at least " : " at most ") + i.n + " time" + (i.n === 1 ? "" : "s")) + when;
    }
    return "there " + (i.n === 1 ? "is " : "are ") + (i.cmp === "at_least" ? "at least " : "at most ") + i.n + " " + filterWords(i.filter, i.n !== 1, i.from.length === 1 ? i.from[0] : "") + " in " + placeWords(i.side, i.from);
  }
  function costWords(c, program) {
    if (c.kind === "move") {
      var many = c.n > 1 || c.up_to, field = c.from.length === 1 && c.from[0] === "monster", whose = c.side === "self" ? " you control" : c.side === "opponent" ? " your opponent controls" : " on the field";
      return { graveyard: "send ", banished: "banish ", hand: "return ", deck: "return ", tribute: "Tribute " }[c.to] + (c.up_to ? "1 to " : "") + c.n + " " + filterWords(c.filter, many, c.from.length === 1 ? c.from[0] : "")
        + (field ? whose : " from " + placeWords(c.side, c.from)) + { graveyard: " to the Graveyard", banished: "", hand: " to the hand", deck: " to the Deck", tribute: "" }[c.to];
    }
    var n = (c.up_to ? "1 to " : "") + c.n, what = filterWords(c.filter, c.n > 1, c.kind === "tribute" ? "monster" : "");
    return { life: "pay " + n + " LP", half_life: "pay half your LP", discard: "discard " + n + " " + what, tribute_self: selfCost(program.timing, program.waits),
      tribute: "Tribute " + n + " " + what, banish_grave: "banish " + n + " " + what + " of your Graveyard",
      to_hand: "return " + n + " " + what + " from your field to the hand", to_deck: "return " + n + " " + what + " from your hand to the Deck",
      reveal: "reveal " + n + " " + what + " of your hand",
      banish_hand: "banish " + n + " " + what + " from your hand", banish_field: "banish " + n + " of your " + what + " from the field",
      send_field: "send " + n + " of your " + what + " from the field to the Graveyard",
      grave_to_deck: "return " + n + " " + what + " from your Graveyard to the Deck", send_deck: "send " + n + " " + what + " from your Deck to the Graveyard",
      mill: "send the top " + (c.n > 1 ? n + " cards" : "card") + " of your Deck to the Graveyard",
      send_self: "send this card to the Graveyard", banish_self: "banish this card", self_to_hand: "return this card to the hand",
      counters: "remove " + n + " " + counterWord(c.counter, c.n) + " from " + COUNTERS_ON[c.on || "this"] }[c.kind];
  }
  function materialWords(step) {
    return (step.both ? ", also face-up monsters of your opponent" : "") + (step.itself ? ", this card among them" : "") + (step.fits ? ", using only " + filterWords(step.fits, true, "monster") : "");
  }
  /* The question about one way to pay. */
  /* What the game asks has the names of the cards; the scripts keep their numbers and ids. names: the number or id of a card -> its name, or nothing */
  var cardNames = null;
  function named(names, words) { cardNames = names || null; try { return words(); } finally { cardNames = null; } }
  function theCard(x) { var name = cardNames && cardNames(x); return name ? '"' + name + '"' : typeof x === "string" ? '"' + x + '"' : "copy of card " + x; }
  function wayQuestion(way, program, names) { return named(names, function () { return question(way.map(function (c, k) { return (k ? " and " : "") + costWords(c, program); }).join("")); }); }
  /* What the actions before action k have chosen is the monster of a Fusion Summon. */
  function fusionBefore(program, k) { var last = program.do.slice(0, k).filter(choosesCards).pop(); return Boolean(last) && (last.verb === "fusion" || last.verb === "ritual"); }
  /* The action before about cards has brought one monster: "the chosen card" is that one. */
  function broughtBefore(program, k) { var last = program.do.slice(0, k).filter(choosesCards).pop(); return Boolean(last) && (last.verb === "fusion" || last.verb === "ritual" || (last.verb === "summon" && last.pick !== "all" && !last.number && !(Number(last.count) > 1))); }
  function describe(program) { return (program.given ? "For the monster it gives this to: " : "") + describeOne(program); }
  function describeOne(program) {
    var t = TIMINGS[program.timing] || PROGRAM_TIMINGS[program.timing], c = program.cost, i = program.if, text = t.label, cost = "", steps;
    if (program.timing === "own_summon") { text = "You can Special Summon it " + (program.do[0].dest ? "to your opponent's field " : "") + "by its own way"; }
    if (program.timing === "always" && program.do.every(function (x) { return x.verb === "summon_if" || (x.verb === "tributes" && x.pick === "self"); })) { text = "While it is not on the field"; }
    if (program.timing === "always" && program.do.every(function (x) { return x.verb === "ritual_material" || x.verb === "name"; })) { text = "Wherever it is"; }
    if (program.waits) { text += ", while this card is " + (program.waits === "banished" ? "banished" : "in your " + (program.waits === "hand" ? "hand" : "Graveyard")); }
    if (program.turn && TURNS[program.timing]) { text += " (" + TURNS[program.timing][program.turn === "opponent" ? 1 : 2] + ")"; }
    if (program.timing === "other_destroyed" && program.which && Object.keys(program.which).length) { text = text.replace("another monster", "another " + filterWords(program.which, false, "monster")); }
    else if (program.which && Object.keys(program.which).length) {
      text = text.replace(/another card|a card|another monster|a monster|a Spell/, function (x) { return (x.indexOf("another") === 0 ? "another " : "a ") + filterWords(program.which, false, WHICH[program.timing]); });
    }
    if (program.turn && DOES.indexOf(program.timing) >= 0) {
      text = text.replace(/your opponent (\w+)s\b/i, function (x, verb) { return program.turn === "self" ? "you " + verb : "a player " + verb + "s"; });
    }
    if (program.aims && ATTACK_TIMINGS.indexOf(program.timing) >= 0) { text += program.aims.card === "player" ? ", directly" : ", and the target is a " + filterWords(program.aims.filter, false, "monster"); }
    else if (program.aims) { text += " that targets " + (program.aims.card === "this" ? "this card" : "a " + filterWords(program.aims.filter, false, "") + (program.aims.card === "yours" ? " you control" : "")); }
    if (program.does) { text += " that " + program.does.map(function (k) { return EFFECTS[k][1]; }).join(" or "); }
    if (program.role) { text += program.role === "attacker" ? " (it attacks)" : " (it is attacked)"; }
    if (program.cause) { text += causeWords(program.cause); }
    if (program.by) { text += program.by === "battle" ? " in battle" : " by an effect"; }
    if (program.limit) { text += program.limit === "duel" ? " (once per duel, all copies)" : " (once per turn, all copies)"; }
    if (i) { text += ", if " + ifsOf(program).map(function (x) { return (x.join ? " " + x.join + " " : "") + ifWords(x); }).join(""); }
    if (c) { cost = costsOf(program).map(function (x) { return (x.join ? " " + x.join + " " : "") + costWords(x, program); }).join(""); }
    if (program.timing === "own_summon") { return text + ": " + (cost || "it costs nothing") + (program.do[0].alone ? ", and you cannot Normal Summon or Set in that turn" : "") + "."; }
    if (program.do[0].verb === "nothing") { return (program.in_time ? text.replace(/^When /, "If ") : text) + ": " + (program.optional ? "you can " : "") + cost + "."; }
    if (program.in_time) { text = text.replace(/^When /, "If "); }
    var bare = culpritOf(program.timing) === "card" && ["destroyed_battle", "destroys", "equipped_destroys", "another_attacks", "battles", "battled", "equipped_battled"].indexOf(program.timing) < 0;
    steps = (program.one_of ? (program.chooser ? "your opponent chooses one of these: " : "one of these: ") : "") + program.do.map(function (step, k) {
      var brought = !program.one_of && broughtBefore(program, k), words = (k === 0 ? (step.only ? "if " + aboutWords(step.only) + ", " : "") : program.one_of ? "; or " + (step.only ? "if " + aboutWords(step.only) + ", " : "") : step.if_did ? ", and if you do, " : step.only ? ", then, if " + aboutWords(step.only) + ", " : step.on ? "; " : ", then ") + (step.on ? resultWords(program.chance, step.on) + " " : "") + stepWords(step, t.make === "continuous");
      if (brought) { words = words.replace(/the chosen cards?/g, "that monster"); }
      return bare && (step.pick === "culprit" || (step.only && step.only.card === "culprit") || (step.of && step.of.card === "culprit")) ? words.replace(/that monster|the monster it is about/g, "that card") : words;
    }).join("");
    var luck = !program.chance ? "" : program.chance.each ? (program.chance.kind === "die" ? "roll a die; " : program.chance.coins > 1 ? "toss a coin " + program.chance.coins + " times; " : "toss a coin; ") : program.chance.kind === "coin" ? "toss a coin, and on heads " : program.chance.min === 1 ? "roll a die, and " : "roll a die, and on " + program.chance.min + " or higher ";
    if (program.chance && program.chance.kind === "coin") { steps = steps.replace(/the result of the die/g, "the number of heads"); }
    return text + ": " + (cost ? cost + "; " : "") + luck + (program.optional ? "you can " : "") + steps + ".";
  }

  /* The questions of the game for a choice between actions, or between effects for the same moment. */
  function question(text) { text = text.charAt(0).toUpperCase() + text.slice(1).replace(/\.$/, ""); return (text.length > 110 ? text.slice(0, 107) + "..." : text) + "?"; }
  /* chooser: "opponent" reads it, for whom "you" is the other one */
  function stepQuestion(step, chooser, names) { return named(names, function () {
    if (chooser === "opponent") {
      step = JSON.parse(JSON.stringify(step), function (k, x) { return (k === "side" || k === "by") && x === "self" ? "opponent" : (k === "side" || k === "by") && x === "opponent" ? "self" : x; });
      if (VERBS[step.verb].dest) { if (step.dest) { delete step.dest; } else { step.dest = "opponent"; } }
    }
    return question(stepWords(step, false));
  }); }
  function effectQuestion(program, names) { return named(names, function () { return question(describeOne(program).replace(/^[^:]*: /, "")); }); }

  /* The same as Lua, for duel/lua/effects/lua_game_effect.inc. */
  var LUA_COSTS = { life: "life_points", discard: "discard", tribute: "tribute", banish_grave: "banish_from_graveyard", send_field: "send_from_field", counters: "counters", to_hand: "return_to_hand", to_deck: "return_to_deck", banish_hand: "banish_from_hand", banish_field: "banish_from_field",
    grave_to_deck: "return_from_graveyard_to_deck", send_deck: "send_from_deck", mill: "mill", reveal: "reveal", send_self: "send_this_card", banish_self: "banish_this_card", self_to_hand: "return_this_card" };
  var LUA_USES = { summon: "tribute_summon", cost: "cost", ritual: "ritual_summon", fusion: "fusion_summon" };
  var LUA_ACTIONS = { open_hand: "reveal_hand", excavate: "reveal_top_cards", become_monster: "becomes_monster", own_summon: "comes", perish: "destroy_itself", tributes: "change_tributes", summon_if: "summon_only_if", use_for: "limit_use", pay: "pay_life_points", union: "union_equip", attach: "equip_this_card", battle_damage: "change_battle_damage", attack_cost: "attack_cost", retarget: "change_attack_target", attack_player: "make_attack_direct", send: "send_to_graveyard", to_hand: "return_to_hand", to_deck: "return_to_deck", summon: "special_summon", position: "change_position", face_down: "turn_face_down",
    face_up: "turn_face_up", control: "take_control", negate: "negate_activation", fusion: "fusion_summon", ritual: "ritual_summon", ritual_material: "ritual_material", name: "name", wake: "wake_gemini", block: "close_zones", one_kind: "one_kind", give: "give_effects", copy: "copy_effects", set_again: "set_again", throw: "only_throw", wear: "equip_itself", lay: "place_as_spell", rule: "rules", end_battle: "end_battle_phase",
    disable: "negate_effects", counter: "counters", look_hand: "look_at_hand", look_deck: "look_at_deck", order: "order_deck", swap: "exchange_control", life: "life_points", choose: "choose_cards", place: "place_on_field", move: "move_to_another_zone", swap_stats: "swap_atk_def", damage_rule: "change_damage", more_summons: "more_normal_summons" };
  var LUA_PICKS = { self: "this_card", culprit: "event_card", equipped: "equipped_monster", chosen: "chosen_cards", used: "used_cards", other: "other_card", each: "changed_monster", foe: "battling_monster", paid: "paid_cards", you: "self", opponent: "opponent", behind: "behind", ahead: "ahead", event: "event_points" };
  var LUA_STATS = { base_atk: "original_atk", base_def: "original_def" };
  function code(text) { return { code: text }; }
  function oneOrMore(list) { return list.length === 1 ? list[0] : list; }
  function luaZones(list) { return oneOrMore(list.map(function (z) { return z === "spell_trap" ? "spelltrap" : z; })); }
  function luaSide(side) { return side === "both" ? "any" : side; }
  /* A table in Lua: in one line when it is short. Fields without a value are left out. */
  function luaValue(v, indent) {
    if (v && v.code !== undefined) { return v.code; }
    if (typeof v !== "object") { return value(v); }
    var inner = indent + "    ", parts = Array.isArray(v) ? v.map(function (x) { return luaValue(x, inner); })
      : Object.keys(v).filter(function (k) { return v[k] !== undefined && v[k] !== false; }).map(function (k) { return k + " = " + luaValue(v[k], inner); });
    var line = "{ " + parts.join(", ") + " }";
    if (!parts.length) { return "{}"; }
    return line.length + indent.length <= 100 && line.indexOf("\n") < 0 ? line : "{\n" + inner + parts.join(",\n" + inner) + "\n" + indent + "}";
  }
  function luaFilter(f) {
    f = f || {};
    return { type: f.card, kinds: f.monster && oneOrMore(f.monster), icons: f.spell && oneOrMore(f.spell), race: f.race, attribute: f.attribute, level_min: f.level_min, level_max: f.level_max,
      atk_min: f.atk_min, atk_max: f.atk_max, def_min: f.def_min, def_max: f.def_max, archetype: f.archetype, named: f.named, original: f.original, cards: f.cards, face: f.face, position: f.position, other: f.other, used_as_fusion_material: f.material, happened: f.was, counter: f.counter, counters: f.counters, this_turn: f.this_turn, by_this_card: f.by_this, only: f.rank, different_names: f.different, compared: f.like && { with: { declared: "declared", shown: "revealed_cards", column: "column" }[f.like.card] || LUA_PICKS[f.like.card], revealed: f.like.shown, named: f.like.named && { by: "in_its_text", names: "names_it", either: "either" }[f.like.named], level: f.like.level, atk: f.like.atk, def: f.like.def, same: f.like.same && oneOrMore(f.like.same) } };
  }
  function luaOf(s) {
    var stat = s.of.stat ? LUA_STATS[s.of.stat] || s.of.stat : "life_points";
    if (s.of.card === "cards") { return { stat: stat, of: "cards", cards: Object.assign({ controller: luaSide(s.of.side), zone: luaZones(s.of.from) }, luaFilter(s.of.filter)), counter: s.of.counter, times: s.of.stat === "level" || s.of.stat === "counters" ? s.n : undefined, percent: s.of.stat === "level" || s.of.stat === "counters" || s.n === 100 ? undefined : s.n }; }
    return { stat: stat, of: LUA_PICKS[s.of.card], which: s.of.filter && luaFilter(s.of.filter), counter: s.of.counter, times: s.of.stat === "level" || s.of.stat === "counters" ? s.n : undefined, percent: s.of.stat === "level" || s.of.stat === "counters" || s.n === 100 ? undefined : s.n };
  }
  function luaAbout(c) { var t = { card: c.card === "each" ? "equipped_monster" : LUA_PICKS[c.card] }; t[c.not ? "is_not" : "is"] = luaFilter(c.filter); t.role = c.role; return t; }
  function luaAction(s, indent, asked) {
    var v = VERBS[s.verb], t = {}, cards = s.pick === "choose" || s.pick === "all" || s.pick === "random";
    if (v.who) { t.player = s.side; }
    if (cards) {
      t.cards = Object.assign({ controller: luaSide(s.side), zone: luaZones(s.from), choose: s.pick === "choose" && !s.up_to ? s.count : undefined, up_to: s.up_to ? s.count : undefined, random: s.pick === "random" ? s.count : undefined,
        all: s.pick === "all", chosen_by: s.verb === "discard" ? (s.side === "opponent" && s.pick === "choose" && !s.by ? "opponent" : undefined) : s.by, no_target: s.no_target, top: s.top }, luaFilter(s.filter));
    } else if (LUA_PICKS[s.pick] && s.verb !== "perish" && !v.monster) { t.cards = LUA_PICKS[s.pick]; }
    t.link = s.link;
    if (s.verb === "token" || s.verb === "become_monster") {
      Object.assign(t, { token: s.token, original: s.original, race: s.race, attribute: s.attribute, level: s.level, atk: s.level && s.n, def: s.level && s.def, amount: s.count });
    } else {
      t[s.mode === "until" ? "until_hand_has" : s.mode === "fewer" ? "fewer" : s.mode === "set" && s.verb !== "tributes" ? "set" : "amount"] = s.mode === "double" || s.mode === "half" ? undefined : s.of ? luaOf(s) : s.n;
      t.double = s.mode === "double"; t.half = s.mode === "half";
      t.attribute = s.attribute; t.race = s.race;
    }
    if (s.per && s.per.used) { t.per = s.per.filter ? { used_cards: luaFilter(s.per.filter) } : "used_cards"; }
    else if (s.per) { t.per = s.per.counters ? (s.per.counter ? { counters: s.per.counter } : "counters") : s.per.paid ? "paid_cards" : s.per.chosen ? "chosen_cards" : s.per.die ? "die" : s.per.link ? "chain_link" : Object.assign({ controller: luaSide(s.per.side), zone: luaZones(s.per.from) }, luaFilter(s.per.filter)); }
    if (s.number) {
      var many = s.number.paid ? "paid_cards" : s.number.chosen ? "chosen_cards" : s.number.die ? "die" : s.number.used ? "used_cards" : Object.assign({ controller: luaSide(s.number.side), zone: luaZones(s.number.from) }, luaFilter(s.number.filter));
      if (t.cards) { t.cards.for_each = many; } else { t.for_each = many; }
    }
    if (s.against) { t.against = Object.assign({ controller: luaSide(s.against.side) }, s.except ? {} : luaFilter(s.against.filter)); if (s.except) { t.except = luaFilter(s.against.filter); } }
    if (s.verb === "name") { t.name = s.as ? "chosen_cards" : s.fits.named || s.fits.original; t.where = s.where && oneOrMore(s.where); }
    if (s.verb === "ritual_material") { t.monsters = s.fits && luaFilter(s.fits); t.from_graveyard = s.way === "graveyard" || undefined; }
    if (s.verb === "fusion" || s.verb === "ritual") {
      t.materials = s.fits && luaFilter(s.fits); t.both_fields = s.both; t.with_this_card = s.itself; t.any_fusion = s.without_spell; t.from = s.where && luaZones(s.where); t.exact = s.exact;
      t.materials_from = s.from && luaZones(s.from); t.consume = { banish: "banish", deck: "shuffle_into_deck" }[s.consume];
      t.which = s.filter && luaFilter(s.filter);
    }
    t.no_normal_summon = s.uses ? undefined : s.alone; if (s.verb === "block") { t.zone = s.zone ? "spelltrap" : undefined; } t.to_chosen = s.onto;
    if (s.verb === "declare" || s.verb === "one_kind") { t.what = s.what; }
    if (s.verb === "excavate" && s.stop) { t.which = luaFilter(s.filter); }
    if (s.verb === "place") { t.face = s.face_up ? "up" : undefined; }
    t.ignore_conditions = s.ignore;
    if (s.rules) { t.rules = oneOrMore(s.rules); }
    if (s.forbid) { t.what = oneOrMore(s.forbid); t[s.except ? "except" : "which"] = s.filter && luaFilter(s.filter); }
    if (s.verb === "tributes") { t.tributes = s.fits && luaFilter(s.fits); t.instead = s.instead; t.no_set = s.no_set; t.text = stepQuestion(s); }
    if (s.uses) { t.uses = oneOrMore(s.uses.map(function (k) { return LUA_USES[k]; })); t.which = s.fits && luaFilter(s.fits); t.never = s.never; t.nothing_else = s.alone; }
    if (s.verb === "two_tributes") { t.monsters = s.fits && luaFilter(s.fits); }
    if (s.summons) { t.summons = oneOrMore(s.summons); }
    if (s.verb === "more_summons") { t.which = s.filter && luaFilter(s.filter); }
    t.keep = s.keep; t.to = s.dest; t.position = s.position || s.place;
    t.lasts = s.until === "field" ? "while_on_field" : s.until;
    t.if_did = s.if_did; t.if_possible = s.maybe; t.results = s.on && oneOrMore(s.on); t.later = s.later;
    t.counter = s.counter; t.all = s.all;
    if (s.all) { t.amount = undefined; }
    t.damage = s.damage; t.change = s.change; t.whose = s.whose; t.tribute = s.pay === "tribute";
    if (s.only) { t.only_if = luaAbout(s.only); }
    if (asked) { t.text = stepQuestion(s, asked === true ? "" : asked); }
    return code("Action." + (LUA_ACTIONS[s.verb] || s.verb) + " " + luaValue(t, indent));
  }
  /* One thing alone, or a list with "or" between those that are enough. */
  function luaList(list, one) { return list.length === 1 ? one(list[0]) : list.reduce(function (out, x) { return out.concat(x.join === "or" ? ["or"] : [], [one(x)]); }, []); }
  function luaOn(x) { return x && { self: "your_field", opponent: "their_field", both: "field" }[x]; }
  function luaCost(c) {
    var t = {};
    if (c.kind === "move") { t = { move: c.n, controller: luaSide(c.side), from: luaZones(c.from), to: c.to }; }
    else if (c.kind === "tribute_self") { t.this_card = true; } else if (c.kind === "half_life") { t.half_life_points = true; } else { t[LUA_COSTS[c.kind]] = COST_KINDS[c.kind].self ? true : c.n; }
    if (c.up_to) { t.up_to = true; }
    if (c.kind === "counters") { t.counter = c.counter; t.on = luaOn(c.on); }
    if (c.filter && Object.keys(c.filter).length) { t.which = luaFilter(c.filter); }
    return t;
  }
  function luaIf(i) {
    var t = {}, which = i.filter && Object.keys(i.filter).length ? luaFilter(i.filter) : undefined;
    if (i.kind === "card") { return luaAbout(i); }
    if (i.kind === "phase") { return { phase: oneOrMore(i.phases), turn: luaSide(i.side) }; }
    if (i.kind === "compare") { return i.of === "life" ? { compare: "life_points", you_have: i.cmp } : { compare: "cards", you_have: i.cmp, zone: luaZones(i.from), which: which }; }
    if (i.kind === "did") { t = { happened: i.what, who: i.who === "this" ? "this_card" : luaSide(i.who), during: { turn: "this_turn", last_turn: "last_turn", duel: "duel", summoned: "since_summoned" }[i.when], which: which, cause: luaCause(i.cause) }; }
    else if (i.kind === "count") { t.cards = Object.assign({ controller: luaSide(i.side), zone: luaZones(i.from) }, luaFilter(i.filter)); }
    else if (i.kind === "life") { t.life_points = i.side; }
    else if (i.kind === "battle") { return { battling: i.who === "this" ? "this_card" : luaSide(i.who), role: i.role, which: which }; }
    else if (i.kind === "chain") { t.chain_link = true; }
    else if (i.kind === "thrown") { t.last_throw = true; }
    else if (i.kind === "used") { t.used_cards = i.filter ? luaFilter(i.filter) : {}; }
    else { t.counters = true; t.counter = i.counter; t.on = luaOn(i.on); }
    t[i.cmp] = i.n;
    return t;
  }
  function luaCause(c) {
    return c && { by: c.by === "this" ? "this_card" : c.by, why: c.why && oneOrMore(c.why), from: c.from && luaZones(c.from), how: c.how && oneOrMore(c.how), to: c.to && luaZones(c.to), card: c.card && luaFilter(c.card), used: c.used && luaFilter(c.used) };
  }
  function programLua(r) {
    var t = { given: r.given, when: r.timing === "other_destroyed" ? "another_would_be_destroyed" : r.timing, from: r.waits, turn: r.turn, role: r.role, does: r.does && oneOrMore(r.does), targets: r.aims && (r.aims.card === "this" ? "this_card" : r.aims.card === "player" ? "player" : Object.assign({ controller: ATTACK_TIMINGS.indexOf(r.timing) >= 0 ? undefined : r.aims.card === "yours" ? "self" : "any" }, luaFilter(r.aims.filter))), which: r.which && Object.keys(r.which).length ? luaFilter(r.which) : undefined, by: r.by, limit: r.limit && { name: "once_per_turn_by_name", duel: "once_per_duel" }[r.limit], group: r.group, group_take: r.group_more && "one_or_more", optional: r.optional, never_misses: r.in_time };
    if (r.cause) { t.cause = luaCause(r.cause); }
    if (r.if) { t.condition = luaList(ifsOf(r), luaIf); }
    if (r.cost) {
      var ways = waysOf(costsOf(r));
      t.cost = luaList(costsOf(r), function (c) {
        var one = luaCost(c), way = ways.length > 1 && ways.filter(function (w) { return w[0] === c; })[0];
        if (way) { one.text = wayQuestion(way, r); }
        return one;
      });
    }
    if (r.chance) { t.luck = r.chance.each ? (r.chance.kind === "coin" ? { coins: r.chance.coins } : { each_result: true }) : r.chance.kind === "coin" ? "coin" : { die: r.chance.min }; }
    t.choose_one = r.one_of; t.chooser = r.chooser;
    if (["always", "equipped"].indexOf(r.timing) < 0) { t.text = effectQuestion(r); }
    t.actions = r.do.map(function (s) { return luaAction(s, "        ", r.one_of && (r.chooser || true)); });
    var keys = Object.keys(t).filter(function (k) { return t[k] !== undefined && t[k] !== false; });
    return "return Effect.game {\n" + keys.map(function (k) {
      return "    " + k + " = " + (k === "actions" ? "{\n        " + t[k].map(function (a) { return a.code; }).join(",\n        ") + "\n    }" : luaValue(t[k], "    "));
    }).join(",\n") + "\n}\n";
  }
  function buildProgram(r) { return MARK + JSON.stringify(r) + "\n-- " + describe(r).replace(/[\r\n]+/g, " ") + "\n" + programLua(r); }

  // ---------------------------------------------------------------- the filters of the deck editor (CARD_Genre.bin of the game)
  /* They change no rule: the deck editor filters by them and the card's page shows their icons. The order is the one of the game, from 1. */
  var GENRES = [["banish", "Banish"], ["destroy_spell_trap", "Destroy Spell/Trap"], ["destroy_monster", "Destroy monster"], ["deck_destruction", "Deck destruction"], ["hand_destruction", "Hand destruction"], ["lv", "LV"], ["toon", "Toon"], ["spirit", "Spirit"], ["union", "Union"], ["fusion_material", "Fusion material"], ["token", "Token"], ["flip", "Flip"], ["position", "Position change"], ["control", "Control change"], ["negate", "Negate effect"], ["attribute", "Attribute"], ["type", "Type"], ["return", "Return"], ["draw", "Draw"], ["search", "Search"], ["recover", "Recover from Graveyard"], ["stat_change", "ATK/DEF change"], ["piercing", "Piercing"], ["indestructible", "Destruction resistance"], ["attack_restriction", "Attack restriction"], ["direct_attack", "Direct attack"], ["multiple_attacks", "Multiple attacks"], ["damage", "Damage"], ["lp_recovery", "LP recovery"], ["spell_counter", "Spell Counter"], ["chance", "Chance"], ["special_summon", "Special Summon"], ["summon_restriction", "Normal Summon restriction"], ["original", "Game original"]].map(function (g) { return { key: g[0], label: g[1] }; });
  /* What the effects, the rules and the materials of a card say it is about. */
  function suggestFilters(card, programs, rules, materials) {
    var found = {}, add = function (k) { found[k] = true; };
    (rules || []).forEach(function (k) {
      if (k === "piercing") { add("piercing"); }
      if (k === "direct_attack") { add("direct_attack"); }
      if (k === "two_attacks") { add("multiple_attacks"); }
      if (/^not_destroyed_/.test(k) || k === "counter_instead") { add("indestructible"); }
      if (k === "cannot_attack") { add("attack_restriction"); }
    });
    (programs || []).forEach(function (p) {
      if (p.timing === "flipped") { add("flip"); }
      (p.do || []).forEach(function (s) {
        var from = s.from || [], field = from.indexOf("monster") >= 0 || from.indexOf("spell_trap") >= 0;
        var monsters = from.indexOf("monster") >= 0 || s.pick === "culprit";
        if (s.verb === "damage") { add("damage"); }
        if (s.verb === "gain_lp" || (s.verb === "life" && s.mode === "double")) { add("lp_recovery"); }
        if (s.verb === "draw") { add("draw"); }
        if (s.verb === "mill") { add("deck_destruction"); }
        if (s.verb === "destroy") { if (monsters) { add("destroy_monster"); } if (from.indexOf("spell_trap") >= 0) { add("destroy_spell_trap"); } }
        if (s.verb === "banish") { add("banish"); }
        if (s.verb === "send" && from.indexOf("hand") >= 0 && s.side !== "self") { add("hand_destruction"); }
        if (s.verb === "send" && from.indexOf("deck") >= 0) { add("deck_destruction"); }
        if (s.verb === "to_hand") { if (from.indexOf("deck") >= 0) { add("search"); } if (from.indexOf("graveyard") >= 0) { add("recover"); } if (field) { add("return"); } }
        if (s.verb === "to_deck") { add("return"); }
        if (s.verb === "summon") { add("special_summon"); if (from.indexOf("graveyard") >= 0) { add("recover"); } }
        if (s.verb === "atk" || s.verb === "def") { add("stat_change"); }
        if (s.verb === "position" || s.verb === "face_down" || s.verb === "face_up") { add("position"); }
        if (s.verb === "control") { add("control"); }
        if (s.verb === "negate") { add("negate"); }
        if (s.verb === "negate_summon" || s.verb === "disable") { add("negate"); }
        if (s.verb === "negate_attack" || s.verb === "end_battle" || (s.verb === "forbid" && s.forbid.some(function (k) { return k === "attack" || k === "battle_phase"; }))) { add("attack_restriction"); }
        if (s.verb === "forbid" && s.forbid.some(function (k) { return k === "special_summon" || k === "normal_summon" || k === "tribute_summon"; })) { add("summon_restriction"); }
        if (s.verb === "attribute") { add("attribute"); }
        if (s.verb === "race") { add("type"); }
        if (s.verb === "token") { add("token"); add("special_summon"); }
        if (s.verb === "counter") { add("spell_counter"); }
        if (s.verb === "swap") { add("control"); }
        if (p.chance) { add("chance"); }
        if (s.verb === "rule") { Object.keys(suggestFilters(card, [], s.rules).reduce(function (o, k) { o[k] = 1; return o; }, {})).forEach(add); }
      });
    });
    if (card && card.summon && card.summon.normal === false) { add("summon_restriction"); }
    ["toon", "lv"].forEach(function (k) { if (card && (card.archetypes || []).indexOf(k) >= 0) { add(k); } });
    return GENRES.map(function (g) { return g.key; }).filter(function (k) { return found[k]; });
  }

  // ---------------------------------------------------------------- Lua

  var SUMMONS = { special: { label: "From the hand, as a Special Summon", file: "summon-special.lua" }, fusion: { label: "Fusion Summon", file: "summon-fusion.lua" },
    contact: { label: "From the extra deck, without a Fusion card", file: "summon-contact.lua" } };
  var MATERIAL_ZONES = { graveyard: "Your Graveyard", monster: "Your field", hand: "Your hand" };
  var CONSUMES = { banish: "They are banished", send_to_graveyard: "They go to the Graveyard", shuffle_into_deck: "They go back to the deck" };
  var SUMMON_WHENS = { toon_world: "Only if you control Toon World", no_own_monsters: "Only if you control no monster", only_opponent_monsters: "Only if your opponent controls a monster and you do not" };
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

  function archetypesOf(r) {
    if (!r) { return []; }
    var filters = (r.do || []).reduce(function (all, x) { return all.concat(r.which, x.against && x.against.filter, x.only && x.only.filter, x.filter, x.per && x.per.filter); }, []);
    var causes = [r].concat(r.program ? ifsOf(r) : []).reduce(function (all, x) { return all.concat(x.cause && x.cause.card, x.cause && x.cause.used); }, []);
    return [r, r.cost && r.cost.filter, r.if && r.if.filter].concat(causes, filters, r.materials || []).reduce(function (all, x) { return all.concat(x ? listOf(x.archetype) : []); }, []);
  }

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
        else if (/^\d+$/.test(m.original) && m.original >= 4000 && m.original <= 6957) { one.original = Number(m.original); }
        else {
          [["archetype", archetype], ["attribute", keyword], ["race", keyword]].forEach(function (k) { var v = several(m[k[0]], k[1]); if (v) { one[k[0]] = v; } });
          if (Number(m.level_min) > 1) { one.level_min = Math.min(12, Math.round(Number(m.level_min))); }
        }
        out.materials.push(one);
      });
    }
    if (way === "fusion" && r.substitutes) { out.substitutes = true; }
    if (way === "contact" || (way === "special" && out.materials.length)) { out.consume = CONSUMES[r.consume] ? r.consume : way === "contact" ? "shuffle_into_deck" : "banish"; }
    return out;
  }

  /* The same way as one with costs of any kind. */
  function costsOfSummon(r) {
    var costs = (r.materials || []).map(function (m) {
      var from = m.zone ? [m.zone] : ["monster", "hand", "graveyard"], to = { banish: "banished", send_to_graveyard: "graveyard", shuffle_into_deck: "deck" }[r.consume] || "banished";
      return { kind: "move", join: "and", side: "self", from: from.filter(function (z) { return z !== to; }), to: to, n: m.count || 1,
        filter: { card: "monster", named: m.named, original: m.original, archetype: m.archetype, attribute: m.attribute, race: m.race, level_min: m.level_min } };
    });
    var ifs = { toon_world: [{ kind: "count", side: "self", from: ["spell_trap"], n: 1, filter: { original: 4798, face: "up" } }], no_own_monsters: [{ kind: "count", side: "self", from: ["monster"], cmp: "at_most", n: 0 }],
      only_opponent_monsters: [{ kind: "count", side: "self", from: ["monster"], cmp: "at_most", n: 0 }, { kind: "count", side: "opponent", from: ["monster"], n: 1, join: "and" }] }[r.when] || [];
    return { program: 1, timing: "own_summon", cost: costs[0], costs: costs.slice(1), if: ifs[0], ifs: ifs.slice(1) };
  }

  function buildSummon(r) {
    var fields = [];
    if (r.summon === "special") { fields.push('from = "hand"'); }
    if (r.when) { fields.push("when = " + value(r.when)); }
    if (r.materials && r.materials.length) {
      fields.push("materials = {\n        " + r.materials.map(function (m) {
        var keys = ["count", "archetype", "attribute", "race", "level_min", "named", "original", "zone"].filter(function (k) { return m[k] !== undefined; });
        return "Material {" + (keys.length ? " " + keys.map(function (k) { return k + " = " + luaValue(m[k], "            "); }).join(", ") + " " : "") + "}";
      }).join(",\n        ") + "\n    }");
    }
    if (r.substitutes) { fields.push("substitutes = true"); }
    if (r.summon === "contact") { fields.push('recipe = "fusion"', 'counts_as = "special"'); }
    if (r.consume) { fields.push("consume = " + value(r.consume)); }
    return MARK + JSON.stringify(r) + "\nreturn Summon." + (r.summon === "contact" ? "contact_fusion" : r.summon) + " {\n    " + fields.join(",\n    ") + "\n}\n";
  }

  function build(r) {
    if (r.summon) { return buildSummon(r); }
    if (r.program) { return buildProgram(r); }
    if (r.rules && r.rules.every(function (k) { return RULES.some(function (x) { return x.key === k && x.group === "activation"; }); })) {
      return MARK + JSON.stringify(r) + "\n-- How this card can be activated.\nreturn Effect.game {}\n";
    }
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
      var line = text.slice(MARK.length, text.indexOf("\n")), r, old = / level_line = /.test(text);
      if (old) {                                           // 24 December 2026: a filter only for LV monsters
        line = line.replace(/"line":\{"of":"(\w+)"(?:,"to":"(up|down)")?\}/g, function (_all, card, to) {
          return JSON.stringify({ like: { card: card, named: to ? "either" : "by", level: to && (to === "up" ? "higher" : "lower") } }).slice(1, -1); });
      }
      r = JSON.parse(line);
      if (old) { return r; }
      // before 23 December 2026 such an effect was only its first line, a sentence and an empty table
      return build(r) === text || (r.program && /^[^\n]*\n-- [^\n]*\nreturn Effect\.game \{\}\n$/.test(text)) ? r : null;
    } catch (e) { return null; }                          // not ours, or changed by hand: it is shown as a script
  }

  var api = { GROUPS: GROUPS, GROUPS_MAX: GROUPS_MAX, canGroup: canGroup, USES: USES, NAME_PLACES: NAME_PLACES, resultsOf: resultsOf, resultWords: resultWords, RITE_ZONES: RITE_ZONES, RITUAL_MATERIALS: RITUAL_MATERIALS, COUNTERS: COUNTERS, COUNTERS_ON: COUNTERS_ON, counterKind: counterKind, placeOfCost: placeOfCost, DECLARES: DECLARES, ONE_KINDS: ONE_KINDS, GIVEN_CARD: GIVEN_CARD, givenTimings: givenTimings, SUMMON_FORBIDS: SUMMON_FORBIDS, LINKS: LINKS, canLink: canLink, GOES: GOES, costsOfSummon: costsOfSummon, EFFECTS: EFFECTS, ATTACK_AIMS: ATTACK_AIMS, ATTACK_TIMINGS: ATTACK_TIMINGS, otherOf: otherOf, WAS: WAS, WAS_NOW: WAS_NOW, RANKS: RANKS, OF_LIFE: OF_LIFE, numbers: numbers, STANDING: STANDING, forbidsSome: forbidsSome, ANSWERS: ANSWERS, DOES: DOES, DOERS: DOERS, AIMS: AIMS, aimsOf: aimsOf, ROLES: ROLES, ROLE_TIMINGS: ROLE_TIMINGS, FOE_VERBS: FOE_VERBS, WHOSE_DAMAGE: WHOSE_DAMAGE, PAYS: PAYS, BYS: BYS, CAUSE_TO: CAUSE_TO, deedCauseOf: deedCauseOf, DEEDS: DEEDS, POINTS: POINTS, DEED_WHENS: DEED_WHENS, DEED_WHO: DEED_WHO, PHASES: PHASES, COMPARES: COMPARES, CLAUSES: CLAUSES, CARDS_MAX: CARDS_MAX, listOf: listOf, cardsOf: cardsOf, WAITS: WAITS, waitsIn: waitsIn, LIKE_CARDS: LIKE_CARDS, LIKE_NAMED: LIKE_NAMED, LIKE_STATS: LIKE_STATS, LIKE_SAME: LIKE_SAME, likesOf: likesOf, ifsOf: ifsOf, costsOf: costsOf, waysOf: waysOf, wayQuestion: wayQuestion, ifWords: ifWords, paysCards: paysCards, MOVES: MOVES, causeWords: causeWords, WHYS: WHYS, HOWS: HOWS, causeOf: causeOf, WHICH: WHICH, WATCHES: WATCHES, culpritName: culpritName, LATERS: LATERS, canWait: canWait, fusionBefore: fusionBefore, broughtBefore: broughtBefore, FUSION_FROM: FUSION_FROM, FUSION_ZONES: FUSION_ZONES, FUSED: FUSED, TURNS: TURNS, PLACES: PLACES, POSITIONS: POSITIONS, FORBIDS: FORBIDS, lasts: lasts, programCosts: programCosts, CLASSES: CLASSES, classOf: classOf, rulesFor: rulesFor, aboutCards: aboutCards, VERB_GROUPS: VERB_GROUPS, DAMAGE_CHANGES: DAMAGE_CHANGES, DAMAGE_RULES: DAMAGE_RULES, DAMAGE_KINDS: DAMAGE_KINDS, LIMITS: LIMITS, INSTEAD_BY: INSTEAD_BY, ofCards: ofCards, statsFor: statsFor, ofAmount: ofAmount, canTarget: canTarget, choosesCards: choosesCards, OF_CARDS: OF_CARDS, STATS: STATS, selfCost: selfCost, GAME_TOKENS: GAME_TOKENS, stepQuestion: stepQuestion, effectQuestion: effectQuestion, GENRES: GENRES, suggestFilters: suggestFilters, PROGRAM_STEPS: PROGRAM_STEPS, CHANCES: CHANCES, MODES: MODES, VERBS: VERBS, ZONES: ZONES, SIDES: SIDES, PICKS: PICKS, COST_KINDS: COST_KINDS, MONSTER_KINDS: MONSTER_KINDS, SPELL_KINDS: SPELL_KINDS,
    CARD_TYPES: CARD_TYPES, programVerbs: programVerbs, picksFor: picksFor, normalizeFilter: normalizeFilter, normalizeProgram: normalizeProgram, upgrade: upgrade, compact: compact, filterWords: filterWords, describe: describe, toToml: toToml, slug: slug, timings: timings, actions: actions, counts: counts, costs: costs, canBeOptional: canBeOptional,
    RULES: RULES, RULES_FILE: RULES_FILE, normalizeRules: normalizeRules, rulesOf: rulesOf, RARITIES: RARITIES, COPIES: COPIES, OBTAINS: OBTAINS, freePassword: freePassword, nameInk: nameInk,
    normalize: normalize, build: build, parse: parse, normalizeSummon: normalizeSummon, archetype: archetype, archetypeLabel: archetypeLabel, archetypesOf: archetypesOf, ARCHETYPES: ARCHETYPES, FAMILIES: FAMILIES.map(archetype), SUMMONS: SUMMONS, MATERIAL_ZONES: MATERIAL_ZONES, CONSUMES: CONSUMES, SUMMON_WHENS: SUMMON_WHENS, MATERIALS_MAX: MATERIALS_MAX };
  if (typeof module !== "undefined" && module.exports) { module.exports = api; }
  root.TFWriter = api;
})(typeof globalThis !== "undefined" ? globalThis : this);
