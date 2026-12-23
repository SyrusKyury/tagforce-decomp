# Lua reference

<!-- Made by duel/lua/api/lua_api.py from lua_api.json. Do not edit by hand. -->

Every function a card script can use. New to it? Start with the [guide](LUA-GUIDE.md). Every example here is run by the tests.

## Effects

A file `effect-NAME.lua` returns one of these. The constructor says **when** the effect works; its fields say what it costs, what it acts on and what happens.

### `Effect.game`

An effect of the card editor that only the game runs.

```text
Effect.game() -> Effect
```

```lua
return Effect.game {}
```

### `Effect.activate`

What a Spell or Trap card does when it is activated. When it can be activated follows from its type and subtype in card.toml.

```text
Effect.activate { ... } -> Effect
```

| Field | Type | Default | |
|---|---|---|---|
| `resolve` | function(ctx, event, targets, picks) |  | What happens. It calls the actions of `ctx`. |
| `when` | one of the values | `"any"` | Only in answer to this. Quick-Play Spells and Traps only.<br>`"any"`: no condition.<br>`"opponent_attacks"`: an attack was declared, damage is not calculated yet.<br>`"opponent_summons"`: a monster was Summoned.<br>`"opponent_activates"`: the newest link of the chain is the opponent's. Needed for `ctx:negate`. |
| `summon` | one of the values |  | A Fusion or Ritual Summon. It takes the place of `target`, `pick` and `resolve`.<br>`"fusion"`: the player chooses a Fusion Monster of the extra deck whose materials are in the hand or on the field.<br>`"ritual"`: the player chooses a Ritual Monster of the hand, then Tributes with at least its level in total. |
| `cost` | Cost |  | What the player pays to activate. Without it, nothing. |
| `limit` | Limit |  | `Limit.once_per_turn()`: this copy, once per turn. Without it, no limit. |
| `target` | Target |  | Cards chosen at activation. The function gets them as `targets`. |
| `pick` | Target |  | Cards chosen at resolution. The function gets them as `picks`. The only way to use the hand and the deck. |
| `condition` | function(ctx, event) |  | Returns `true` when the effect can be used, `false` otherwise. It can read, not act. |

- Normal, Ritual, Continuous, Equip and Field Spells: your Main Phase, from the hand or Set.
- Quick-Play Spells: in your turn from the hand, in any turn when Set in an earlier one.
- Traps: when Set in an earlier turn. Only a Counter Trap can answer a Counter Trap.
- `resolve` or `summon` is needed, except on cards that stay on the field.
- Continuous, Equip and Field cards that only have an `Effect.continuous` need no `Effect.activate`. An Equip card then asks for a face-up monster by itself. With an `Effect.activate` of its own it needs a `target` of 1 monster.
- A card that goes to the Graveyard after use has this effect only.

```lua
-- Draw 2 cards.
return Effect.activate {
    resolve = function(ctx)
        ctx:draw(ctx.controller, 2)
    end
}
```

```lua
-- When your opponent attacks: destroy the attacking monster.
return Effect.activate {
    when = "opponent_attacks",
    target = Target.attacker(),
    resolve = function(ctx, event, targets)
        ctx:destroy(targets)
    end
}
```

```lua
-- Fusion Summon 1 Fusion Monster with materials from your hand or field.
return Effect.activate { summon = "fusion" }
```

### `Effect.ignition`

An effect the player uses by hand in their Main Phase.

```text
Effect.ignition { ... } -> Effect
```

| Field | Type | Default | |
|---|---|---|---|
| `resolve` | function(ctx, event, targets, picks) | **required** | What happens. It calls the actions of `ctx`. |
| `zone` | one of the values | `"field"` | Where this card must be.<br>`"field"`: face-up on your field.<br>`"hand"`: in your hand.<br>`"graveyard"`: in your Graveyard. |
| `cost` | Cost |  | What the player pays to activate. Without it, nothing. |
| `limit` | Limit |  | `Limit.once_per_turn()`: this copy, once per turn. Without it, no limit. |
| `target` | Target |  | Cards chosen at activation. The function gets them as `targets`. |
| `pick` | Target |  | Cards chosen at resolution. The function gets them as `picks`. The only way to use the hand and the deck. |
| `condition` | function(ctx, event) |  | Returns `true` when the effect can be used, `false` otherwise. It can read, not act. |

- For monsters, and for Spells and Traps that stay on the field.
- Without a `limit` or a cost it can be used any number of times in a turn.

```lua
-- Once per turn: pay 500 LP; destroy 1 monster your opponent controls.
return Effect.ignition {
    limit = Limit.once_per_turn(),
    cost = Cost.life_points(500),
    target = Target.select { controller = "opponent", zone = "monster" },
    resolve = function(ctx, event, targets)
        ctx:destroy(targets)
    end
}
```

```lua
-- From the Graveyard: banish this card; draw 1 card.
return Effect.ignition {
    zone = "graveyard",
    cost = Cost.this_card(),
    resolve = function(ctx)
        ctx:draw(ctx.controller, 1)
    end
}
```

### `Effect.quick`

A monster effect that can be used in both players' turns, also in answer to something.

```text
Effect.quick { ... } -> Effect
```

| Field | Type | Default | |
|---|---|---|---|
| `resolve` | function(ctx, event, targets, picks) | **required** | What happens. It calls the actions of `ctx`. |
| `zone` | one of the values | `"field"` | Where this card must be.<br>`"field"`: face-up on your field.<br>`"hand"`: in your hand.<br>`"graveyard"`: in your Graveyard. |
| `when` | one of the values | `"any"` | Only in answer to this.<br>`"any"`: no condition.<br>`"opponent_attacks"`: an attack was declared, damage is not calculated yet.<br>`"opponent_summons"`: a monster was Summoned.<br>`"opponent_activates"`: the newest link of the chain is the opponent's. Needed for `ctx:negate`. |
| `cost` | Cost |  | What the player pays to activate. Without it, nothing. |
| `limit` | Limit |  | `Limit.once_per_turn()`: this copy, once per turn. Without it, no limit. |
| `target` | Target |  | Cards chosen at activation. The function gets them as `targets`. |
| `pick` | Target |  | Cards chosen at resolution. The function gets them as `picks`. The only way to use the hand and the deck. |
| `condition` | function(ctx, event) |  | Returns `true` when the effect can be used, `false` otherwise. It can read, not act. |

- Only for monsters.
- It has the speed of a Trap: it can answer everything but a Counter Trap.

```lua
-- During either turn: discard this card; 1 monster you control gains 500 DEF until the end of the turn.
return Effect.quick {
    zone = "hand",
    cost = Cost.this_card(),
    target = Target.select { controller = "self", zone = "monster", face = "up" },
    resolve = function(ctx, event, targets)
        ctx:apply(targets, Status.def(500), { duration = Duration.end_of_turn() })
    end
}
```

### `Effect.trigger`

An effect that answers something that happened: a Summon, a destruction, the start of a phase.

```text
Effect.trigger { ... } -> Effect
```

| Field | Type | Default | |
|---|---|---|---|
| `on` | one of the values | **required** | What it answers. `Event.destroyed` and `"destroyed"` are the same. `"normal_summon"`, `"flip_summon"`, `"destroyed"`, `"attack_declared"`.<br>`"summon"`: a monster was Summoned in any way.<br>`"special_summon"`: in any way: an effect, its own way, Fusion, Ritual.<br>`"flipped"`: turned face-up: Flip Summon, attack or effect.<br>`"discarded"`: sent from the hand to the Graveyard by a discard.<br>`"sent_to_graveyard"`: from anywhere, for any reason.<br>`"phase_start"`: a phase began. It has no `event.card`. |
| `resolve` | function(ctx, event, targets, picks) | **required** | What happens. It calls the actions of `ctx`. |
| `observe` | one of the values | `"self"` | Whose event it is.<br>`"self"`: this very card.<br>`"other"`: any other card, also a copy of this one.<br>`"any"`: both. |
| `by` | one of the values |  | Only when this was the cause. `"battle"`, `"effect"`, `"cost"`. |
| `optional` | boolean | `false` | `true`: the player may refuse. |
| `zone` | one of the values | `"field"` | Where this card must be to see the event. An event about the card itself is seen from wherever it ended.<br>`"field"`: face-up on your field.<br>`"hand"`: in your hand.<br>`"graveyard"`: in your Graveyard. |
| `phase` | one of the values |  | With `phase_start`: only this phase. `"draw"`, `"standby"`, `"main1"`, `"battle"`, `"main2"`, `"end"`. |
| `turn` | one of the values | `"any"` | With `phase_start`: only in this player's turn. `"any"`, `"own"`, `"opponent"`. |
| `cost` | Cost |  | What the player pays to activate. Without it, nothing. |
| `limit` | Limit |  | `Limit.once_per_turn()`: this copy, once per turn. Without it, no limit. |
| `target` | Target |  | Cards chosen at activation. The function gets them as `targets`. |
| `pick` | Target |  | Cards chosen at resolution. The function gets them as `picks`. The only way to use the hand and the deck. |
| `condition` | function(ctx, event) |  | Returns `true` when the effect can be used, `false` otherwise. It can read, not act. |

- `phase` and `turn` go with `on = "phase_start"` only, and `observe` with every other event.
- It answers once for things that happen at the same moment.
- `condition` is asked when the event happens. Hidden from the event: cards in the deck, in the extra deck and banished ones.

```lua
-- When this card is destroyed by battle: you can draw 1 card.
return Effect.trigger {
    on = "destroyed",
    by = "battle",
    optional = true,
    resolve = function(ctx)
        ctx:draw(ctx.controller, 1)
    end
}
```

```lua
-- When you Normal Summon another monster: gain 300 LP.
return Effect.trigger {
    on = "normal_summon",
    observe = "other",
    condition = function(ctx, event)
        return event.controller == ctx.controller
    end,
    resolve = function(ctx)
        ctx:gain_lp(ctx.controller, 300)
    end
}
```

```lua
-- During each of your Standby Phases: inflict 200 damage.
return Effect.trigger {
    on = "phase_start",
    phase = "standby",
    turn = "own",
    resolve = function(ctx)
        ctx:damage(ctx.opponent, 200)
    end
}
```

### `Effect.continuous`

A change that holds while this card is face-up on the field. It is not activated, so nothing can answer it.

```text
Effect.continuous { ... } -> Effect
```

| Field | Type | Default | |
|---|---|---|---|
| `apply` | Status | **required** | One `Status`, or a list of them. |
| `target` | reach | `ThisCard` | `ThisCard`, `EquippedCard` or `Target.all { ... }`. |
| `zone` | one of the values | `"field"` | Only the field is possible. `"field"`. |

- At most 2 on a card.
- `ThisCard` is for monsters, `EquippedCard` for Equip Spells.
- It reaches face-up monsters only. The filters of `Target.all` look at printed values here.
- The functions of `Status.atk` and `Status.def` read `base_atk`, never `atk`.

```lua
-- Gains 300 ATK for each Dragon in your Graveyard. It deals piercing damage.
return Effect.continuous {
    apply = {
        Status.atk(function(ctx)
            return 300 * ctx:count { owner = "self", zone = "graveyard", race = "dragon" }
        end),
        Status.rule("piercing")
    }
}
```

```lua
-- The equipped monster gains 500 ATK. Traps do not affect it.
return Effect.continuous {
    target = EquippedCard,
    apply = { Status.atk(500), Status.rule("unaffected_by_traps") }
}
```

```lua
-- All Dragons gain 300 ATK.
return Effect.continuous {
    target = Target.all { controller = "any", race = "dragon" },
    apply = Status.atk(300)
}
```

### `Effect.replacement`

Cards that would go to one place go to another, while this card is face-up on the field.

```text
Effect.replacement { ... } -> Effect
```

| Field | Type | Default | |
|---|---|---|---|
| `from` | one of the values | **required** | Where they would go. `"hand"`, `"deck"`, `"graveyard"`, `"banished"`. |
| `to` | one of the values | **required** | Where they go instead. `"hand"`, `"deck"`, `"graveyard"`, `"banished"`. |
| `controller` | one of the values | `"any"` | Whose cards. `"opponent"`.<br>`"self"`: the player of this card.<br>`"any"`: both. |

- At most 1 on a card.
- It does not hold for this card itself.

```lua
-- Cards that would go to your opponent's Graveyard are banished.
return Effect.replacement { controller = "opponent", from = "graveyard", to = "banished" }
```

### `Event`

The names a trigger can answer, as `Event.destroyed`. A plain text such as `"destroyed"` does the same.

`Event.summon`, `Event.normal_summon`, `Event.flip_summon`, `Event.special_summon`, `Event.flipped`, `Event.destroyed`, `Event.discarded`, `Event.sent_to_graveyard`, `Event.attack_declared`, `Event.phase_start`.

## Choosing cards

Which cards an effect acts on. A `target` is chosen when the effect is activated and the opponent can answer knowing it; a `pick` is chosen when the effect resolves.

### Filters

`Target.select`, `Target.all`, `Material` and `ctx:count` take these fields. A card fits when all the written ones hold.

| Field | Type | Default | |
|---|---|---|---|
| `type` | one of the values |  | Kind of card. `"monster"`, `"spell"`, `"trap"`. |
| `race` | one of the values |  | Type of the monster. `"dragon"`, `"zombie"`, `"fiend"`, `"pyro"`, `"sea-serpent"`, `"rock"`, `"machine"`, `"fish"`, `"dinosaur"`, `"insect"`, `"beast"`, `"beast-warrior"`, `"plant"`, `"aqua"`, `"warrior"`, `"winged-beast"`, `"fairy"`, `"spellcaster"`, `"thunder"`, `"reptile"`. |
| `attribute` | one of the values |  | Attribute of the monster. `"light"`, `"dark"`, `"water"`, `"fire"`, `"earth"`, `"wind"`, `"divine"`. |
| `level` | integer, 1 to 12 |  | Exactly this level. |
| `level_min` | integer, 1 to 12 |  | This level or higher. |
| `level_max` | integer, 1 to 12 |  | This level or lower. |
| `atk_min` | integer, 0 to 1000000 |  | At least this ATK. On the field the ATK it has now, elsewhere the printed one. |
| `atk_max` | integer, 0 to 1000000 |  | At most this ATK. |
| `archetype` | archetype |  | Belongs to this archetype. If no loaded card does, nothing fits. |
| `named` | card id |  | This card, by the `id` of its card.toml. A card with this id must be loaded. |
| `face` | one of the values |  | Face-up or face-down. `"up"`, `"down"`. |
| `position` | one of the values |  | Battle position. `"attack"`, `"defense"`. |
| `other` | boolean | `false` | `true`: not this card itself. |

### `Target.select`

The player chooses cards that fit. Used for `target` and for `pick`.

```text
Target.select { ... } -> Target
```

| Field | Type | Default | |
|---|---|---|---|
| `zone` | one of the values | **required** | Where they are. `"graveyard"`.<br>`"monster"`: monsters on the field.<br>`"spelltrap"`: spells and Traps on the field, Field Spells included.<br>`"banished"`: only your own.<br>`"hand"`: only your own, only with `pick`.<br>`"deck"`: only your own, only with `pick`; it is shuffled afterwards. |
| `controller` | one of the values | `"any"` | Whose cards. `"opponent"`.<br>`"self"`: the player of this card.<br>`"any"`: both. |
| `count` | integer, 1 to 3 | `1` | How many. Always exactly this number. |
| `keep` | one of the values | `"all"` | When some of the targets are gone at resolution.<br>`"all"`: the effect does nothing.<br>`"remaining"`: it goes on with the others. |
| `summonable` | boolean | `false` | `true`: only cards that may be Special Summoned. Use it with `ctx:special_summon`. |

Also the [filters](#filters).

- The effect cannot be activated when too few cards fit.
- `hand` and `deck`: only with `pick` and `controller = "self"`. `banished` needs `controller = "self"` too.
- A filter on values such as `race` never fits a face-down card.
- When exactly as many cards fit as are needed, the game takes them without asking.

```lua
-- Special Summon 1 monster from your Graveyard.
return Effect.activate {
    target = Target.select { controller = "self", zone = "graveyard", type = "monster", summonable = true },
    resolve = function(ctx, event, targets)
        ctx:special_summon(targets)
    end
}
```

```lua
-- Add 1 level 4 or lower Warrior from your deck to your hand.
return Effect.activate {
    pick = Target.select { controller = "self", zone = "deck", race = "warrior", level_max = 4 },
    resolve = function(ctx, event, targets, picks)
        ctx:return_to_hand(picks)
    end
}
```

### `Target.all`

All monsters that fit, without a choice. Only as `target` of `Effect.continuous`.

```text
Target.all { ... } -> Target.all
```

| Field | Type | Default | |
|---|---|---|---|
| `controller` | one of the values | `"any"` | Whose monsters. `"opponent"`.<br>`"self"`: the player of this card.<br>`"any"`: both. |

Also the [filters](#filters).

```lua
-- Warriors you control gain 200 ATK and DEF.
return Effect.continuous {
    target = Target.all { controller = "self", race = "warrior" },
    apply = { Status.atk(200), Status.def(200) }
}
```

### `Target.attacker`

The attacking monster.

```text
Target.attacker() -> Target
```

- Only as `target`, with `when = "opponent_attacks"`.

```lua
-- When your opponent attacks: return the attacking monster to the hand.
return Effect.activate {
    when = "opponent_attacks",
    target = Target.attacker(),
    resolve = function(ctx, event, targets)
        ctx:return_to_hand(targets)
    end
}
```

### `Target.summoned`

The monster that was just Summoned.

```text
Target.summoned() -> Target
```

- Only as `target`, with `when = "opponent_summons"`.

```lua
-- When your opponent Summons a monster: banish it.
return Effect.activate {
    when = "opponent_summons",
    target = Target.summoned(),
    resolve = function(ctx, event, targets)
        ctx:banish(targets)
    end
}
```

### `ThisCard`

This card itself, as `target` of `Effect.continuous`. It is the default. In a function the card is `ctx.card`.

### `EquippedCard`

The monster this Equip Spell is attached to, as `target` of `Effect.continuous`.

## Costs and limits

What the player pays to activate, and how often.

### `Cost.life_points`

Pay `n` life points.

```text
Cost.life_points(n) -> Cost
```

| Argument | Type | Default | |
|---|---|---|---|
| `n` | integer, 1 to 1000000 | **required** | How many. |

- The last life point cannot be paid: with 500 LP or less a cost of 500 is impossible.

```lua
-- Discard 1 card and pay 500 LP; draw 2 cards.
return Effect.ignition {
    limit = Limit.once_per_turn(),
    cost = Cost.all { Cost.discard(1), Cost.life_points(500) },
    resolve = function(ctx)
        ctx:draw(ctx.controller, 2)
    end
}
```

### `Cost.discard`

Discard `n` cards of the hand, chosen by the player. Not this card.

```text
Cost.discard([n]) -> Cost
```

| Argument | Type | Default | |
|---|---|---|---|
| `n` | integer, 1 to 2 | `1` | How many. |

```lua
-- Discard 1 card; draw 2 cards.
return Effect.activate {
    cost = Cost.discard(1),
    resolve = function(ctx)
        ctx:draw(ctx.controller, 2)
    end
}
```

### `Cost.tribute`

Tribute `n` of your monsters, chosen by the player. Not this card.

```text
Cost.tribute([n]) -> Cost
```

| Argument | Type | Default | |
|---|---|---|---|
| `n` | integer, 1 to 2 | `1` | How many. |

```lua
-- Tribute 1 monster; inflict 800 damage.
return Effect.activate {
    cost = Cost.tribute(1),
    resolve = function(ctx)
        ctx:damage(ctx.opponent, 800)
    end
}
```

### `Cost.this_card`

This card pays with itself: from the field it goes to the Graveyard, from the hand it is discarded, from the Graveyard it is banished.

```text
Cost.this_card() -> Cost
```

- Not for `Effect.activate`.

```lua
-- Tribute this card; destroy 1 Spell or Trap.
return Effect.ignition {
    cost = Cost.this_card(),
    target = Target.select { zone = "spelltrap" },
    resolve = function(ctx, event, targets)
        ctx:destroy(targets)
    end
}
```

### `Cost.all`

Several costs together.

```text
Cost.all { a, b, ... } -> Cost
```

| Argument | Type | Default | |
|---|---|---|---|
| `costs` | list of Cost | **required** | Each kind at most once. |

```lua
-- Discard 1 card and pay 500 LP; draw 2 cards.
return Effect.ignition {
    limit = Limit.once_per_turn(),
    cost = Cost.all { Cost.discard(1), Cost.life_points(500) },
    resolve = function(ctx)
        ctx:draw(ctx.controller, 2)
    end
}
```

### `Limit.once_per_turn`

Each copy can use this effect once per turn.

```text
Limit.once_per_turn() -> Limit
```

- It counts from the activation, also when that was negated.
- A card that leaves the field and comes back can use it again.

```lua
-- Discard 1 card and pay 500 LP; draw 2 cards.
return Effect.ignition {
    limit = Limit.once_per_turn(),
    cost = Cost.all { Cost.discard(1), Cost.life_points(500) },
    resolve = function(ctx)
        ctx:draw(ctx.controller, 2)
    end
}
```

## Continuous changes

What `Effect.continuous` and `ctx:apply` give to a monster.

### `Duration.end_of_turn`

The change ends with the turn, or when the monster leaves the field.

```text
Duration.end_of_turn() -> Duration
```

```lua
-- 1 monster you control gains 700 ATK until the end of the turn.
return Effect.activate {
    target = Target.select { controller = "self", zone = "monster", face = "up" },
    resolve = function(ctx, event, targets)
        ctx:apply(targets, Status.atk(700), { duration = Duration.end_of_turn() })
    end
}
```

### `Status.atk`

ATK higher or lower by `n`.

```text
Status.atk(n) -> Status
```

| Argument | Type | Default | |
|---|---|---|---|
| `n` | integer or function | **required** | How much, negative to take away. In `Effect.continuous` it can be a function that gets `ctx` and returns an integer. |

- 0 is not allowed. ATK never goes below 0.
- Give a monster with `atk = "?"` in card.toml its ATK this way.

```lua
-- ATK is 200 times the number of monsters in both Graveyards.
return Effect.continuous {
    apply = Status.atk(function(ctx)
        return 200 * ctx:count { zone = "graveyard", type = "monster" }
    end)
}
```

```lua
-- 1 monster you control gains 700 ATK until the end of the turn.
return Effect.activate {
    target = Target.select { controller = "self", zone = "monster", face = "up" },
    resolve = function(ctx, event, targets)
        ctx:apply(targets, Status.atk(700), { duration = Duration.end_of_turn() })
    end
}
```

### `Status.def`

DEF higher or lower by `n`.

```text
Status.def(n) -> Status
```

| Argument | Type | Default | |
|---|---|---|---|
| `n` | integer or function | **required** | How much, negative to take away. In `Effect.continuous` it can be a function that gets `ctx` and returns an integer. |

- 0 is not allowed. DEF never goes below 0.

```lua
-- All monsters lose 400 DEF.
return Effect.continuous { target = Target.all {}, apply = Status.def(-400) }
```

### `Status.rule`

A rule the monster has while the effect holds.

```text
Status.rule(name) -> Status
```

| Argument | Type | Default | |
|---|---|---|---|
| `name` | one of the values | **required** | Which rule. `"cannot_attack"`, `"cannot_change_position"`, `"not_destroyed_by_battle"`, `"not_destroyed_by_effects"`, `"unaffected_by_spells"`, `"unaffected_by_traps"`.<br>`"not_targeted"`: by effects of the opponent. A `pick` still reaches it.<br>`"direct_attack"`: it can attack past monsters.<br>`"two_attacks"`: in each Battle Phase.<br>`"piercing"`: damage through a monster in Defense Position.<br>`"no_battle_damage"`: you take none from its battles.<br>`"not_tributed_for_summon"`: for the Tribute Summon of another monster.<br>`"not_tributed"`: neither for a Tribute Summon, nor for a Ritual Summon, nor as a cost. An effect that costs this card cannot be used.<br>`"not_banished"`: from the field.<br>`"cannot_change_control"`: in the game itself: in this engine nothing changes control yet. |

- Only in `Effect.continuous`.

```lua
-- Cannot be destroyed by battle. It attacks twice.
return Effect.continuous {
    apply = { Status.rule("not_destroyed_by_battle"), Status.rule("two_attacks") }
}
```

## Actions

What `resolve` can do. Each call adds an operation to a list: they happen after the function has ended, in the order of the calls. If the script fails, none of them happens.

### `ctx:draw`

A player draws `n` cards.

```text
ctx:draw(side, n)
```

| Argument | Type | Default | |
|---|---|---|---|
| `side` | side | **required** | `ctx.controller` or `ctx.opponent`. |
| `n` | integer, 1 to 10 | **required** | How many. |

- Drawing from an empty deck loses the duel. A `condition` with `ctx:count` avoids it.

```lua
-- Each player draws 1 card.
return Effect.activate {
    condition = function(ctx)
        return ctx:count { owner = "self", zone = "deck" } > 0
    end,
    resolve = function(ctx)
        ctx:draw(ctx.controller, 1)
        ctx:draw(ctx.opponent, 1)
    end
}
```

### `ctx:damage`

A player takes `n` damage.

```text
ctx:damage(side, n)
```

| Argument | Type | Default | |
|---|---|---|---|
| `side` | side | **required** | `ctx.controller` or `ctx.opponent`. |
| `n` | integer, 1 to 1000000 | **required** | How many. |

```lua
-- Inflict 1000 damage to your opponent.
return Effect.activate {
    resolve = function(ctx)
        ctx:damage(ctx.opponent, 1000)
    end
}
```

### `ctx:lose_lp`

A player loses `n` life points. The engine treats it like `ctx:damage`.

```text
ctx:lose_lp(side, n)
```

| Argument | Type | Default | |
|---|---|---|---|
| `side` | side | **required** | `ctx.controller` or `ctx.opponent`. |
| `n` | integer, 1 to 1000000 | **required** | How many. |

```lua
-- Both players lose 500 LP.
return Effect.activate {
    resolve = function(ctx)
        ctx:lose_lp(ctx.controller, 500)
        ctx:lose_lp(ctx.opponent, 500)
    end
}
```

### `ctx:gain_lp`

A player gains `n` life points.

```text
ctx:gain_lp(side, n)
```

| Argument | Type | Default | |
|---|---|---|---|
| `side` | side | **required** | `ctx.controller` or `ctx.opponent`. |
| `n` | integer, 1 to 1000000 | **required** | How many. |

```lua
-- Gain 200 LP for each card in your hand.
return Effect.activate {
    resolve = function(ctx)
        local n = ctx:count { owner = "self", zone = "hand" }
        if n > 0 then ctx:gain_lp(ctx.controller, 200 * n) end
    end
}
```

### `ctx:destroy`

Destroys cards on the field.

```text
ctx:destroy(cards)
```

| Argument | Type | Default | |
|---|---|---|---|
| `cards` | Card or Cards | **required** | `targets`, `picks`, one of their cards, or `ctx.card`. |

- A monster that is `not_destroyed_by_effects` stays.

```lua
-- Destroy 1 monster with 1500 or less ATK.
return Effect.activate {
    target = Target.select { zone = "monster", face = "up", atk_max = 1500 },
    resolve = function(ctx, event, targets)
        ctx:destroy(targets)
    end
}
```

### `ctx:banish`

Banishes cards, from any zone.

```text
ctx:banish(cards)
```

| Argument | Type | Default | |
|---|---|---|---|
| `cards` | Card or Cards | **required** | `targets`, `picks`, one of their cards, or `ctx.card`. |

```lua
-- Banish 1 card from either Graveyard.
return Effect.activate {
    target = Target.select { zone = "graveyard" },
    resolve = function(ctx, event, targets)
        ctx:banish(targets)
    end
}
```

### `ctx:send_to_graveyard`

Sends cards to the Graveyard without destroying them.

```text
ctx:send_to_graveyard(cards)
```

| Argument | Type | Default | |
|---|---|---|---|
| `cards` | Card or Cards | **required** | `targets`, `picks`, one of their cards, or `ctx.card`. |

```lua
-- Send 1 Dragon from your deck to the Graveyard.
return Effect.activate {
    pick = Target.select { controller = "self", zone = "deck", race = "dragon" },
    resolve = function(ctx, event, targets, picks)
        ctx:send_to_graveyard(picks)
    end
}
```

### `ctx:discard`

Discards cards of your hand.

```text
ctx:discard(cards)
```

| Argument | Type | Default | |
|---|---|---|---|
| `cards` | Card or Cards | **required** | `targets`, `picks`, one of their cards, or `ctx.card`. |

- As an effect. To discard as a cost use `Cost.discard`.

```lua
-- Choose 1 card of your hand; draw 2 cards, then discard the chosen one.
return Effect.activate {
    pick = Target.select { controller = "self", zone = "hand" },
    resolve = function(ctx, event, targets, picks)
        ctx:draw(ctx.controller, 2)
        ctx:discard(picks)
    end
}
```

### `ctx:return_to_hand`

Puts cards in their owner's hand: from the field, the Graveyard, or the deck (a search).

```text
ctx:return_to_hand(cards)
```

| Argument | Type | Default | |
|---|---|---|---|
| `cards` | Card or Cards | **required** | `targets`, `picks`, one of their cards, or `ctx.card`. |

- A Fusion Monster goes to the extra deck instead.

```lua
-- Return 1 monster to the hand.
return Effect.activate {
    target = Target.select { zone = "monster" },
    resolve = function(ctx, event, targets)
        ctx:return_to_hand(targets)
    end
}
```

### `ctx:return_to_deck`

Shuffles cards into their owner's deck.

```text
ctx:return_to_deck(cards)
```

| Argument | Type | Default | |
|---|---|---|---|
| `cards` | Card or Cards | **required** | `targets`, `picks`, one of their cards, or `ctx.card`. |

- A Fusion Monster goes to the extra deck instead.

```lua
-- Shuffle 2 monsters of your Graveyard into the deck.
return Effect.activate {
    target = Target.select { controller = "self", zone = "graveyard", type = "monster", count = 2 },
    resolve = function(ctx, event, targets)
        ctx:return_to_deck(targets)
    end
}
```

### `ctx:special_summon`

Special Summons monsters to your field, face-up in Attack Position.

```text
ctx:special_summon(cards)
```

| Argument | Type | Default | |
|---|---|---|---|
| `cards` | Card or Cards | **required** | `targets`, `picks`, one of their cards, or `ctx.card`. |

- Choose them with `summonable = true`. A card that may not be Special Summoned, or has no free zone, stays where it is.
- `ctx:special_summon(ctx.card)` brings back this card.

```lua
-- When this card is destroyed by battle: Special Summon 1 level 4 or lower monster from your deck.
return Effect.trigger {
    on = "destroyed",
    by = "battle",
    optional = true,
    pick = Target.select { controller = "self", zone = "deck", type = "monster", level_max = 4, summonable = true },
    resolve = function(ctx, event, targets, picks)
        ctx:special_summon(picks)
    end
}
```

### `ctx:change_position`

Attack Position becomes face-up Defense Position and the reverse. A face-down monster is turned face-up and stays in Defense Position.

```text
ctx:change_position(cards)
```

| Argument | Type | Default | |
|---|---|---|---|
| `cards` | Card or Cards | **required** | `targets`, `picks`, one of their cards, or `ctx.card`. |

```lua
-- Change the battle position of 1 monster.
return Effect.activate {
    target = Target.select { zone = "monster" },
    resolve = function(ctx, event, targets)
        ctx:change_position(targets)
    end
}
```

### `ctx:destroy_monsters`

Destroys all monsters of a player, or of both.

```text
ctx:destroy_monsters([side])
```

| Argument | Type | Default | |
|---|---|---|---|
| `side` | side |  | `ctx.controller` or `ctx.opponent`. Without it, both. |

- Never this card itself.

```lua
-- Destroy all monsters your opponent controls.
return Effect.activate {
    resolve = function(ctx)
        ctx:destroy_monsters(ctx.opponent)
    end
}
```

### `ctx:destroy_spells_and_traps`

Destroys all Spells and Traps of a player, or of both. Field Spells too.

```text
ctx:destroy_spells_and_traps([side])
```

| Argument | Type | Default | |
|---|---|---|---|
| `side` | side |  | `ctx.controller` or `ctx.opponent`. Without it, both. |

- Never this card itself.

```lua
-- Destroy all Spells and Traps on the field.
return Effect.activate {
    resolve = function(ctx)
        ctx:destroy_spells_and_traps()
    end
}
```

### `ctx:negate`

Negates the activation this effect answers. A negated Spell or Trap goes to the Graveyard.

```text
ctx:negate()
```

- Needs `when = "opponent_activates"`.
- It does not destroy: a monster stays on the field.

```lua
-- Pay 1000 LP; negate the activation your opponent just made.
return Effect.activate {
    when = "opponent_activates",
    cost = Cost.life_points(1000),
    resolve = function(ctx)
        ctx:negate()
    end
}
```

### `ctx:apply`

Changes ATK or DEF of monsters on the field until the end of the turn.

```text
ctx:apply(cards, changes, options)
```

| Argument | Type | Default | |
|---|---|---|---|
| `cards` | Card or Cards | **required** | `targets`, `picks`, one of their cards, or `ctx.card`. |
| `changes` | Status | **required** | `Status.atk(n)`, `Status.def(n)`, or a list of them. Numbers only, no `Status.rule`. |
| `options` | options | **required** | `{ duration = Duration.end_of_turn() }`, always needed. |

```lua
-- 1 monster you control gains 700 ATK until the end of the turn.
return Effect.activate {
    target = Target.select { controller = "self", zone = "monster", face = "up" },
    resolve = function(ctx, event, targets)
        ctx:apply(targets, Status.atk(700), { duration = Duration.end_of_turn() })
    end
}
```

## Reading the duel

What `ctx`, `event` and the cards know. Reading changes nothing and works in every function.

### `ctx.turn_player`

Whose turn it is: compare it with `ctx.controller`.

```lua
-- Only in your opponent's turn: inflict 500 damage.
return Effect.activate {
    condition = function(ctx)
        return ctx.turn_player == ctx.opponent
    end,
    resolve = function(ctx)
        ctx:damage(ctx.opponent, 500)
    end
}
```

### `ctx:life_points`

Life points of a player.

```text
ctx:life_points(side) -> integer
```

| Argument | Type | Default | |
|---|---|---|---|
| `side` | side | **required** | `ctx.controller` or `ctx.opponent`. |

```lua
-- If you have fewer LP than your opponent: gain 1000 LP.
return Effect.activate {
    condition = function(ctx)
        return ctx:life_points(ctx.controller) < ctx:life_points(ctx.opponent)
    end,
    resolve = function(ctx)
        ctx:gain_lp(ctx.controller, 1000)
    end
}
```

### `ctx:count`

How many cards are in a zone, of those that fit.

```text
ctx:count { ... } -> integer
```

| Field | Type | Default | |
|---|---|---|---|
| `zone` | one of the values | **required** | Where. `"monster"`, `"graveyard"`, `"banished"`.<br>`"spelltrap"`: without Field Spells.<br>`"field"`: the Field Spell zone only.<br>`"hand"`: the opponent's: only how many.<br>`"deck"`: only how many. |
| `owner` | one of the values | `"any"` | Whose. On the field: who controls them. `"opponent"`.<br>`"self"`: the player of this card.<br>`"any"`: both. |

Also the [filters](#filters).

- Decks and the opponent's hand can be counted, but not with a filter: their cards are hidden.

```lua
-- Inflict 300 damage for each monster your opponent controls.
return Effect.activate {
    condition = function(ctx)
        return ctx:count { owner = "opponent", zone = "monster" } > 0
    end,
    resolve = function(ctx)
        local n = ctx:count { owner = "opponent", zone = "monster" }
        if n > 0 then ctx:damage(ctx.opponent, 300 * n) end
    end
}
```

### `event.card`

The card the event is about. `nil` for the start of a phase, and in effects that are not triggers.

- It can be read, not changed: an action on it makes the script fail. To act on a card take it as `target` or `pick`.

```lua
-- When another Dragon is Summoned: gain 500 LP.
return Effect.trigger {
    on = "summon",
    observe = "other",
    condition = function(ctx, event)
        return event.card.race == "dragon"
    end,
    resolve = function(ctx)
        ctx:gain_lp(ctx.controller, 500)
    end
}
```

### `card.atk`

ATK it has now. `nil` if it is not a monster. Not in `Effect.continuous`: use `base_atk`.

```lua
-- Destroy 1 monster; gain LP equal to its ATK.
return Effect.activate {
    target = Target.select { zone = "monster", face = "up", atk_min = 100 },
    resolve = function(ctx, event, targets)
        local atk = targets[1].atk
        ctx:destroy(targets)
        ctx:gain_lp(ctx.controller, atk)
    end
}
```

### `cards.first`

The first card of the list, `nil` when it is empty. Called with a dot: `targets.first()`. `targets[1]` is the same.

```text
cards.first() -> Card
```

### `cards.count`

How many cards. Called with a dot: `targets.count()`. `#targets` is the same.

```text
cards.count() -> integer
```

### Properties of `ctx`

`ctx`, the first argument of every function: the duel as this effect sees it.

| Property | Type | |
|---|---|---|
| `ctx.controller` | side | The player of this effect. To give to actions, and to compare. |
| `ctx.opponent` | side | The other player. |
| `ctx.card` | Card | This card. |
| `ctx.turn` | integer | Number of the turn, from 1. |
| `ctx.turn_player` | side | Whose turn it is: compare it with `ctx.controller`. |

### Properties of `event`

`event`, the second argument of `condition` and `resolve`: what a trigger answers.

| Property | Type | |
|---|---|---|
| `event.card` | Card | The card the event is about. `nil` for the start of a phase, and in effects that are not triggers. |
| `event.controller` | side | The player the event is about: who Summoned, or whose card it is. |

### Properties of `card`

One card. It can only be read; the actions of `ctx` change it.

| Property | Type | |
|---|---|---|
| `card.atk` | integer | ATK it has now. `nil` if it is not a monster. Not in `Effect.continuous`: use `base_atk`. |
| `card.def` | integer | DEF it has now. `nil` if it is not a monster. Not in `Effect.continuous`: use `base_def`. |
| `card.base_atk` | integer | Printed ATK. |
| `card.base_def` | integer | Printed DEF. |
| `card.level` | integer | Printed level. |
| `card.race` | text | Type, such as `"dragon"`. |
| `card.attribute` | text | Attribute, such as `"dark"`. |
| `card.is_monster` | boolean | Whether it is a monster. |
| `card.zone` | text | Where it is: a value of the count zones, or `"none"` in the extra deck. |
| `card.controller` | side | The player whose zone it is in. |
| `card.position` | text | `"attack"`, `"defense"`, or `"none"` outside of the monster zones. |
| `card.face_up` | boolean | Whether it is face-up. |

## Summons

A file `summon-NAME.lua` returns one of these: how a monster gets to the field in its own way.

### `Summon.special`

Special Summon of this monster from the hand, in your Main Phase, by giving up materials or under a condition.

```text
Summon.special { ... } -> Summon
```

| Field | Type | Default | |
|---|---|---|---|
| `materials` | list of Material |  | 1 to 5 cards in all. Not needed with `when`. |
| `consume` | one of the values | `"send_to_graveyard"` | What happens to the materials. `"send_to_graveyard"`, `"banish"`, `"shuffle_into_deck"`. |
| `when` | one of the values |  | Only under this condition.<br>`"no_own_monsters"`: you control none.<br>`"only_opponent_monsters"`: the opponent has one and you have none. |
| `from` | one of the values | `"hand"` | Only the hand is possible. `"hand"`. |

- Any number of times in a turn; it does not use up the Normal Summon.
- With `normal = false` and `special = "restricted"` under `[summon]` in card.toml this is the only way to the field.

```lua
-- Banish 1 FIRE and 1 EARTH monster of your Graveyard.
return Summon.special {
    materials = {
        Material { attribute = "fire", zone = "graveyard" },
        Material { attribute = "earth", zone = "graveyard" }
    },
    consume = "banish"
}
```

```lua
-- If only your opponent controls a monster.
return Summon.special { when = "only_opponent_monsters" }
```

### `Summon.fusion`

The materials of a Fusion Monster.

```text
Summon.fusion { ... } -> Summon
```

| Field | Type | Default | |
|---|---|---|---|
| `materials` | list of Material | **required** | 1 to 5 cards in all. |

- Needed on every monster with `"fusion"` in `abilities`, only there.
- The monster is Summoned by a card with `Effect.activate { summon = "fusion" }`. The materials go to the Graveyard.

```lua
-- 1 Dragon and 1 Warrior.
return Summon.fusion {
    materials = { Material { race = "dragon" }, Material { race = "warrior" } }
}
```

### `Summon.contact_fusion`

A Fusion Monster comes to the field without a Fusion Spell, with its materials on your field.

```text
Summon.contact_fusion { ... } -> Summon
```

| Field | Type | Default | |
|---|---|---|---|
| `consume` | one of the values | `"shuffle_into_deck"` | What happens to the materials. `"send_to_graveyard"`, `"banish"`, `"shuffle_into_deck"`. |
| `recipe` | one of the values | `"fusion"` | Only `"fusion"`: the materials of `Summon.fusion`. `"fusion"`. |
| `counts_as` | one of the values | `"special"` | Only `"special"`. `"special"`. |

- In a file next to the one with `Summon.fusion`.

```lua
-- summon-fusion.lua
return Summon.fusion {
    materials = { Material { race = "dragon" }, Material { race = "warrior" } }
}
```

```lua
return Summon.contact_fusion { consume = "banish" }
```

### `Material`

One material, or several of the same kind.

```text
Material { ... } -> Material
```

| Field | Type | Default | |
|---|---|---|---|
| `count` | integer, 1 to 5 | `1` | How many of them. |
| `zone` | one of the values |  | `Summon.special` only: where it comes from. Without it, any of the three. `"hand"`, `"graveyard"`.<br>`"monster"`: your field. |
| `original` | integer, 4000 to 6956 |  | A card of the original game, by its number. It works in the game only; in this engine nothing fits. |

Also the [filters](#filters), without `atk_min`, `atk_max`, `face`, `position`, `other`.

- Only monsters are materials.
- The player chooses them; only cards that still lead to a complete set are offered.

```lua
-- Send 2 monsters of the Sky archetype from your hand or field to the Graveyard.
return Summon.special {
    materials = { Material { archetype = "sky", count = 2 } }
}
```

### `Material.named`

One particular monster, by its `id`.

```text
Material.named(id) -> Material
```

| Argument | Type | Default | |
|---|---|---|---|
| `id` | card id | **required** | The `id` of its card.toml. |

```lua
-- Sky Dragon and 1 Dragon.
return Summon.fusion {
    materials = { Material.named("lab.sky-dragon"), Material { race = "dragon" } }
}
```

## Lua itself

Scripts are written in Lua 5.4. These parts of its library are there; files, time, random numbers and `print` are not.

| Function | |
|---|---|
| `assert(value [, message])` | Fails with a message when the first value is false or nil. |
| `error(message)` | Stops the script with a message. |
| `for i, v in ipairs(list) do` | Goes through a list in order. |
| `for key, value in pairs(t) do` | Goes through a table, always in the same order: numbers, then names. |
| `select(n, ...)` | The arguments from the n-th on, or their number with "#". |
| `tonumber(text)` | A number from a text, or nil. |
| `tostring(value)` | The text of a number, text, boolean or nil. Not of a table. |
| `type(value)` | The type of a value, as a text. |
| `math.abs(x)` | Absolute value. |
| `math.ceil(x)` | Rounds up. |
| `math.floor(x)` | Rounds down. `a // b` divides and rounds down. |
| `math.max(a, b, ...)` | The highest. |
| `math.min(a, b, ...)` | The lowest. |
| `math.tointeger(x)` | An integer from a number without decimals, or nil. |
| `math.type(x)` | "integer", "float" or nil. |
| `table.insert(list, [position,] value)` | Adds a value to a list. |
| `table.remove(list [, position])` | Takes a value out of a list. |
| `table.concat(list [, separator])` | Joins texts and numbers. |
| `table.sort(list [, before])` | Sorts a list in place. |
| `table.unpack(list)` | The values of a list. |
| `string.format("%d cards", n)` | A text with values in it. |
| `string.len(s)` | Length of a text. |
| `string.sub(s, from [, to])` | A part of a text. |
| `string.upper(s)` | In capitals. |
| `string.lower(s)` | In small letters. |
| `string.find(s, pattern)` | Where a pattern is found. |
| `string.rep(s, n)` | A text several times. |
