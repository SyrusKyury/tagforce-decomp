# Lua reference

<!-- Made by duel/lua/api/lua_api.py from lua_api.json. Do not edit by hand. -->

Every function a card script can use. New to it? Start with the [guide](LUA-GUIDE.md). Every example here is run by the tests.

## Effects

A file `effect-NAME.lua` returns one of these. The constructor says **when** the effect works; its fields say what it costs, what it acts on and what happens.

### `Effect.game`

An effect as a list of actions that the original game carries out. The card editor writes this.

```text
Effect.game { ... } -> Effect
```

| Field | Type | Default | |
|---|---|---|---|
| `when` | one of the values | **required** | When it works.<br>`"normal_summon"`: when it is Normal Summoned.<br>`"summon"`: when it is Summoned in any way.<br>`"flipped"`: when it is flipped face-up.<br>`"attacks"`: when it declares an attack.<br>`"destroyed_battle"`: when it is destroyed by battle.<br>`"to_graveyard"`: when it is sent to the Graveyard.<br>`"standby"`: in each of your Standby Phases. With `from`, also from the hand or the Graveyard, as the other phases.<br>`"battle_end"`: at the end of the Battle Phase, once in a turn.<br>`"draw_phase"`: instead of your normal draw, if you want: you do not draw then.<br>`"ignition"`: once per turn, in your Main Phase.<br>`"quick"`: once per turn, in either player's turn.<br>`"always"`: as long as it is face-up.<br>`"discarded"`: when it is discarded from the hand.<br>`"milled"`: when it is sent from the Deck to the Graveyard.<br>`"destroyed"`: when it is destroyed, by battle or by an effect.<br>`"destroyed_effect"`: when it is destroyed by a card effect.<br>`"end_phase"`: in the End Phase.<br>`"leaves_field"`: when it leaves the field.<br>`"banished"`: when it is banished.<br>`"battle_damage"`: when it inflicts battle damage to the opponent.<br>`"destroys"`: when it destroys a monster by battle.<br>`"any_summon"`: when another monster is Summoned.<br>`"spell"`: when a Spell resolves.<br>`"targeted"`: when a card effect targets it.<br>`"would_be_destroyed"`: it is not destroyed, and this happens instead. Only when it can happen, once per turn.<br>`"another_would_be_destroyed"`: the same for another monster, the one `which` describes.<br>`"another_destroyed"`: when another card is destroyed. `turn`: whose card.<br>`"another_sent_to_graveyard"`: when another card is sent to the Graveyard.<br>`"another_banished"`: when another card is banished.<br>`"another_returned_to_hand"`: when another card returns to the hand.<br>`"another_returned_to_deck"`: when another card returns to the Deck.<br>`"added_to_hand"`: when it is added or returned to the hand, not drawn.<br>`"returned_to_deck"`: when it is returned to the Deck.<br>`"control_changed"`: when the other player takes control of it.<br>`"position_changed"`: when its battle position changes.<br>`"negated"`: when its effect or activation is negated.<br>`"another_attacks"`: when another monster attacks. `targets`: only when a monster that fits is attacked, or `"player"` directly.<br>`"another_battles"`: when a monster battles, while the damage is calculated, also in a direct attack. `turn`: whose monster.<br>`"on_battle"`: a Trap or Quick-Play Spell: the same moment.<br>`"another_position_changed"`: when the battle position of another monster changes.<br>`"own_summon"`: no moment: the way to Special Summon the card itself, from the hand or, a Fusion Monster, from the extra deck, in your Main Phase and without a chain. `condition`: when. `cost`: what it costs. Its only action is `Action.comes`.<br>`"chain_over"`: after a chain of 2 or more links. `condition = { chain_link = true, at_least = 3 }` asks for longer ones.<br>`"player_draws"`: when a player draws. `turn`: which player.<br>`"player_gains_lp"`: when a player gains life points.<br>`"player_damaged"`: when a player takes damage.<br>`"attacked"`: when it is the target of an attack.<br>`"battles"`: when it battles a monster, before the damage is calculated. `role`: only when it attacks, or is attacked.<br>`"battled"`: when it has battled a monster, after the damage. It can be in the Graveyard by then. `role` as above.<br>`"equipped_battled"`: when the monster this Equip Spell is on has battled a monster, after the damage. `role` as above.<br>`"drawn"`: when it is drawn.<br>`"on_destroyed"`: a Trap or Quick-Play Spell is activated when a card is destroyed.<br>`"on_sent_to_graveyard"`: the same, when a card is sent to the Graveyard. Not for a Spell or Trap that has just been used.<br>`"on_banished"`: the same, when a card is banished.<br>`"on_returned_to_hand"`: the same, when a card returns to the hand.<br>`"on_draw"`: the same, when a player draws.<br>`"on_gain_lp"`: the same, when a player gains life points.<br>`"on_damage"`: the same, when a player takes damage.<br>`"set_destroyed"`: when this Spell or Trap is destroyed while it is Set.<br>`"quick_activation"`: a face-up monster answers when a player activates a card, in either player's turn, as often as it can. The computer player once per turn.<br>`"from_hand_activation"`: the same, from the hand.<br>`"from_hand"`: once per turn, in your Main Phase, from your hand.<br>`"from_hand_quick"`: once per turn, in either player's turn, from your hand.<br>`"from_graveyard"`: once per turn, in your Main Phase, from your Graveyard.<br>`"activate"`: you activate it: a Spell or Trap.<br>`"equipped"`: to the monster it is equipped to.<br>`"equipped_attacks"`: when the monster this Equip Spell is on declares an attack.<br>`"equipped_battle_damage"`: when the monster this Equip Spell is on inflicts battle damage to the opponent.<br>`"equipped_destroys"`: when the monster this Equip Spell is on destroys a monster by battle.<br>`"on_attack"`: when your opponent attacks.<br>`"on_summon"`: when your opponent Summons.<br>`"on_activation"`: when your opponent activates a card.<br>`"on_summon_try"`: when the opponent would Summon a monster.<br>`"ritual"`: a Ritual Spell is activated. |
| `actions` | list of Action | **required** | 1 to 5 of `Action`, in this order. |
| `from` | one of the values |  | The card waits there, not on the field. For `any_summon`, `spell`, what happens to another card, and `player_...`. `"graveyard"`, `"banished"`.<br>`"hand"`: only monsters. |
| `turn` | one of the values | `"self"` | Whose Standby or End Phase, Summon or Spell; whose card or which player for what happens to them; whose monster would be destroyed. For `on_attack`, `on_summon`, `on_activation` and the two in answer to an activation: who does it, and there the default is `"opponent"`.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `targets` | table |  | For `on_activation`, `quick_activation` and `from_hand_activation`: only an activation that targets such a card. `"this_card"` alone, for `quick_activation`, is the card itself. For `on_attack` and `another_attacks`: which monster is attacked, or `"player"` for a direct attack. |
| `does` | one of the values |  | For the answers to an activation: only one that does this, or one of a list.<br>`"destroy_monster"`: destroys a monster.<br>`"destroy_spell_trap"`: destroys a Spell or Trap.<br>`"damage"`: inflicts damage to a player.<br>`"damage_you"`: inflicts damage to you.<br>`"discard_you"`: makes you discard.<br>`"special_summon"`: special Summons.<br>`"draw"`: draws cards.<br>`"graveyard"`: takes or targets cards in a Graveyard. |
| `role` | one of the values |  | For `battles`, `battled` and `equipped_battled`: only in this part.<br>`"attacker"`: it attacks.<br>`"target"`: it is attacked. |
| `optional` | boolean | `false` | The player may refuse. For what happens by itself, such as `"summon"`. |
| `never_misses` | boolean | `false` | With `optional`: the effect can be used even when something else has happened since ("If ... you can"). Without it, it misses its timing then, as in the game. |
| `group` | integer, 1 to 7 |  | Effects of the card with the same number are one choice: the player says which one to use, and when one has been used all of them have, for this turn and for `limit`. Each keeps its own cost and targets. Give them the same `when`. |
| `group_take` | one of the values | `one` | How many effects of the group can be used in one activation. Each is paid for and has its targets; they happen in the order in which they were chosen.<br>`"one"`: only one.<br>`"one_or_more"`: one, or more of them. |
| `condition` | table |  | One condition, or a list of up to 5: all of them have to be true, and `"or"` between two begins another group that is enough by itself. |
| `cost` | table |  | One cost, or a list of up to 5: all of them are paid, and `"or"` between two begins another way to pay, which the player can choose. |
| `luck` | table, or one of the values |  | The effect needs a throw. Without it, none.<br>`"coin"`: tossed: only on heads. |
| `choose_one` | boolean | `false` | The player chooses one of the actions instead of doing all. |
| `given` | boolean | `false` | Not an effect of this card: `Action.give_effects` gives it to monsters, and `this_card` is that monster. For `always`, battles, phases, `any_summon`, `spell`, `targeted` and what happens to other cards. |
| `chooser` | one of the values | `"self"` | With `choose_one`: who chooses. `"self"`, `"opponent"`. |
| `text` | text |  | The question of the game when the card has more effects to choose from. |
| `limit` | one of the values |  | For all copies of the card together. Without it an effect by hand is once per turn for each copy, the others every time.<br>`"once_per_turn_by_name"`: once in each turn.<br>`"once_per_duel"`: once in the duel. |
| `by` | one of the values |  | For `would_be_destroyed` and `another_would_be_destroyed`: only from this. Without it, from both.<br>`"battle"`: a battle.<br>`"effects"`: an effect. |
| `which` | table |  | The other card it is about: what would be destroyed, was destroyed, Summoned, activated, attacks. Without it, any. |
| `cause` | table |  | Where the event comes from. Which fields there are depends on `when`: `how` and `used` are for Summons, `to` for a card that leaves the field. |

- The original game carries it out, also in the card editor's test duels; the new engine checks it and skips it.
- `always` and `equipped` have only `Action.atk`, `Action.def`, `Action.rules`, `Action.change_damage`, `Action.more_normal_summons`, `Action.hand_limit`, `Action.reveal_hand`, `Action.draw_more`, `Action.banish_instead`, `Action.destroy_itself`, `Action.change_tributes`, `Action.two_tributes`, `Action.limit_use`, `Action.ritual_material`, `Action.name`, `Action.summon_only_if`, `Action.immune`, `Action.negate_effects`, `Action.level`, `Action.attribute`, `Action.race`, `Action.change_battle_damage`, `Action.attack_cost` and `Action.forbid`, without cost and luck.
- Once per turn for the effects by hand.
- An effect with several actions can be used only when all of them are possible, each with cards of its own. Not counted: an action with `if_did`, `only_if`, `later` or `if_possible`, one that takes `all`, and one whose cards an action before it can bring.
- In a filter `archetype`, `named` and `token` must be written as text, not put together.

```lua
-- As long as it is face-up, if a "Fox Call" has Special Summoned it: 500 more ATK.
return Effect.game {
    when = "always",
    condition = {
        happened = "special_summoned", who = "this_card", during = "since_summoned",
        cause = { card = { named = "demo.fox-call" } }
    },
    actions = { Action.atk { cards = "this_card", amount = 500 } }
}
```

```lua
-- In the End Phase, if it destroyed a monster by battle this turn: send it to the Graveyard; Special Summon the monster of a higher Level it names.
return Effect.game {
    when = "end_phase",
    turn = "both",
    optional = true,
    condition = { happened = "destroyed_monster", who = "this_card" },
    cost = { send_this_card = true },
    actions = {
        Action.special_summon {
            cards = { controller = "self", zone = { "hand", "deck" }, compared = { with = "this_card", named = "in_its_text", level = "higher" } },
            ignore_conditions = true
        }
    }
}
```

```lua
-- Pay 500 life points and discard up to 3 cards, or Tribute 1 other monster: 300 damage for each card that paid.
return Effect.game {
    when = "ignition",
    condition = { { compare = "life_points", you_have = "fewer" }, "or", { happened = "took_damage", who = "self", at_least = 1000 } },
    cost = {
        { life_points = 500, text = "Pay 500 life points and discard?" },
        { discard = 3, up_to = true },
        "or",
        { tribute = 1, text = "Tribute 1 monster?" }
    },
    actions = { Action.damage { amount = 300, per = "paid_cards" } }
}
```

```lua
-- When a card effect of your opponent destroys it: destroy the card that did it, and Special Summon this card in the End Phase.
return Effect.game {
    when = "destroyed_effect",
    cause = { by = "opponent" },
    actions = {
        Action.destroy { cards = "event_card" },
        Action.special_summon { cards = "this_card", later = "end_phase" }
    }
}
```

```lua
-- Once per turn, if your opponent controls 2 or more monsters: discard 1 Spell; destroy 1 of them, then draw 1 card.
return Effect.game {
    when = "ignition",
    condition = { cards = { controller = "opponent", zone = "monster" }, at_least = 2 },
    cost = { discard = 1, which = { type = "spell" } },
    actions = {
        Action.destroy { cards = { controller = "opponent", zone = "monster", choose = 1 } },
        Action.draw { amount = 1, if_did = true }
    }
}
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

## Actions of the game

What `Effect.game` does. They are descriptions, not functions that run: the game carries them out in order, each one after the choices of the one before. The card editor writes them.

### Cards

What `cards` takes. Exactly one of `choose`, `random` and `all`. `per` takes the same without them.

| Field | Type | Default | |
|---|---|---|---|
| `controller` | one of the values | `"any"` | Whose cards. `"opponent"`.<br>`"self"`: the player of this card.<br>`"any"`: both. |
| `zone` | one of the values | **required** | Where: one zone, or a list. `"monster"`, `"spelltrap"`, `"hand"`, `"deck"`, `"graveyard"`, `"banished"`.<br>`"extra"`: the Extra Deck. |
| `choose` | integer, 1 to 5 | `1` | The player chooses this many. |
| `up_to` | integer, 1 to 5 |  | The player chooses one card, and can go on up to this many. |
| `random` | integer, 1 to 5 |  | This many at random. |
| `all` | boolean | `false` | All that fit. |
| `chosen_by` | one of the values | `"self"` | Who chooses. `"self"`, `"opponent"`. |
| `no_target` | boolean | `false` | `true`: the card is chosen when the effect resolves. Without it, the cards of the field, of a Graveyard and the banished ones that the first action chooses are targets: `choose = 2` needs two of them. |
| `top` | integer, 1 to 20 |  | Only among the first cards of the Deck. |
| `for_each` | table, or one of the values |  | So many for each card this counts, a table or one of the words: `choose = 1` is as many as there are.<br>`"counters"`: the counters on this card; `{ counters = "venom" }` for another kind.<br>`"paid_cards"`: the cards that paid the cost.<br>`"chosen_cards"`: the cards the actions before took.<br>`"die"`: the result of `luck = { die = N }`.<br>`"chain_link"`: the number of its link in the chain.<br>`"used_cards"`: the cards used for the Summon of this card. Only some: `{ used_cards = { race = "dragon" } }`. |
| `type` | one of the values |  | Kind of card. `"monster"`, `"spell"`, `"trap"`. |
| `race` | one of the values |  | Type of the monster: one, or a list of which one is enough. `"dragon"`, `"zombie"`, `"fiend"`, `"pyro"`, `"sea-serpent"`, `"rock"`, `"machine"`, `"fish"`, `"dinosaur"`, `"insect"`, `"beast"`, `"beast-warrior"`, `"plant"`, `"aqua"`, `"warrior"`, `"winged-beast"`, `"fairy"`, `"spellcaster"`, `"thunder"`, `"reptile"`.<br>`"divine-beast"`: the one of the Egyptian Gods. |
| `attribute` | one of the values |  | Attribute of the monster: one, or a list of which one is enough. `"light"`, `"dark"`, `"water"`, `"fire"`, `"earth"`, `"wind"`, `"divine"`. |
| `level` | integer, 1 to 12 |  | Exactly this level. |
| `level_min` | integer, 1 to 12 |  | This level or higher. |
| `level_max` | integer, 1 to 12 |  | This level or lower. |
| `atk_min` | integer, 0 to 10000 |  | At least this ATK. On the field the ATK it has now, elsewhere the printed one. |
| `atk_max` | integer, 0 to 10000 |  | At most this ATK. |
| `archetype` | archetype |  | Belongs to this archetype: one, or a list of which one is enough. If no loaded card does, nothing fits. |
| `named` | card id |  | This card, by the `id` of its card.toml. |
| `cards` | table |  | One of these cards: at most 8, each the `id` of a card.toml or a number of the original game. |
| `face` | one of the values |  | Face-up or face-down. `"up"`, `"down"`. |
| `position` | one of the values |  | Battle position. `"attack"`, `"defense"`. |
| `other` | boolean | `false` | `true`: not this card itself. |
| `compared` | table |  | What it is compared with another card the effect knows. |
| `used_as_fusion_material` | boolean | `false` | Only cards in the Graveyard or banished that went there for a Fusion Summon. |
| `happened` | one of the values |  | Only cards this has happened to, since they came where they are.<br>`"destroyed_battle"`: destroyed by battle.<br>`"destroyed_effect"`: destroyed by an effect.<br>`"destroyed"`: destroyed.<br>`"sent"`: sent to the Graveyard.<br>`"special"`: special Summoned.<br>`"normal"`: normal Summoned.<br>`"tribute"`: tribute Summoned.<br>`"flipped"`: flip Summoned.<br>`"attacked"`: it has attacked.<br>`"banished"`: banished.<br>`"tributed"`: tributed.<br>`"discarded"`: discarded.<br>`"equipped"`: it has an Equip Card now.<br>`"counters"`: it has counters now.<br>`"linked"`: the card that asks is linked to it: `link` of an action. |
| `counter` | one of the values | `"spell"` | With `happened = "counters"`: only these.<br>`"spell"`: spell Counter, of the game: only on cards that can hold them.<br>`"a"`: a-Counter, of the game.<br>`"venom"`: venom Counter.<br>`"fog"`: fog Counter.<br>`"ice"`: ice Counter.<br>`"clock"`: clock Counter.<br>`"wedge"`: wedge Counter.<br>`"bushido"`: bushido Counter.<br>`"psychic"`: psychic Counter.<br>`"shine"`: shine Counter.<br>`"worm"`: worm Counter.<br>`"plant"`: plant Counter.<br>`"thunder"`: thunder Counter.<br>`"dragon"`: dragon Counter.<br>`"gem"`: gem Counter.<br>`"feather"`: feather Counter.<br>`"time"`: time Counter.<br>`"deck"`: deck Counter.<br>`"one"`: counter of your own 1.<br>`"two"`: counter of your own 2.<br>`"three"`: counter of your own 3.<br>`"any"`: any of them. Not to put one. |
| `counters` | integer, 1 to 16 | `1` | With `happened = "counters"`: at least so many. Elsewhere than on the field, those it had when it left. |
| `this_turn` | boolean | `false` | With `happened`: in this turn. |
| `by_this_card` | boolean | `false` | With `happened`: by the card whose effect this is. |
| `only` | one of the values |  | For the cards an action chooses or takes: of those that fit only these. The player chooses between equal ones.<br>`"high_atk"`: the highest ATK.<br>`"low_atk"`: the lowest ATK.<br>`"high_def"`: the highest DEF.<br>`"low_def"`: the lowest DEF.<br>`"high_level"`: the highest Level.<br>`"low_level"`: the lowest Level. |
| `different_names` | boolean | `false` | For cards an action takes, or that are counted: each name once. |
| `def_min` | integer, 0 to 10000 |  | At least this DEF. |
| `def_max` | integer, 0 to 10000 |  | At most this DEF. |
| `kinds` | one of the values |  | Only these kinds of monster: one, or a list. `"normal"`, `"effect"`, `"fusion"`, `"ritual"`.<br>`"flip"`: with an effect for when it is flipped face-up. |
| `icons` | one of the values |  | Only Spells and Traps with this icon: one, or a list. `"normal"`, `"continuous"`, `"equip"`, `"field"`, `"quick-play"`, `"ritual"`, `"counter"`. |
| `original` | integer, 4000 to 6957 |  | A card of the original game, by its number. |

### Condition

What `condition` takes.

| Field | Type | Default | |
|---|---|---|---|
| `happened` | one of the values |  | Something has happened. With `who`, `during`, `which` and `at_least` or `at_most`; `at_most = 0` is never.<br>`"attacked"`: attacked.<br>`"was_attacked"`: was attacked.<br>`"destroyed_monster"`: destroyed a monster by battle.<br>`"battle_damage"`: inflicted battle damage.<br>`"normal_summoned"`: was Normal Summoned.<br>`"flip_summoned"`: was Flip Summoned.<br>`"special_summoned"`: was Special Summoned.<br>`"activated"`: was activated, or its effect.<br>`"targeted"`: was targeted.<br>`"was_destroyed"`: was destroyed.<br>`"sent_to_graveyard"`: was sent to the Graveyard.<br>`"was_banished"`: was banished.<br>`"discarded"`: was discarded.<br>`"tributed"`: was Tributed.<br>`"left_field"`: left the field.<br>`"returned_to_hand"`: returned to the hand.<br>`"drawn"`: was drawn.<br>`"returned_to_deck"`: returned to the Deck.<br>`"control_changed"`: was taken by the other player.<br>`"position_changed"`: changed its battle position.<br>`"negated"`: was negated.<br>`"gained_lp"`: gained life points.<br>`"took_damage"`: took damage.<br>`"took_battle_damage"`: took battle damage.<br>`"took_effect_damage"`: took effect damage.<br>`"paid_lp"`: paid life points. |
| `who` | one of the values |  | For `happened`: who did it.<br>`"this_card"`: the card itself.<br>`"self"`: your cards, or you.<br>`"opponent"`: the cards of your opponent, or your opponent.<br>`"any"`: any. |
| `during` | one of the values | `"this_turn"` | For `happened`. `"this_turn"`, `"last_turn"`.<br>`"duel"`: since the duel began.<br>`"since_summoned"`: since this card came to the field. Only for `this_card`. |
| `which` | table |  | For `happened` and `compare`: only these cards. |
| `cause` | table |  | For `happened`: where that came from, in the same words as the `cause` of a moment. |
| `compare` | one of the values |  | You against your opponent, with `you_have`. `"cards"`, `"life_points"`. |
| `you_have` | one of the values |  | For `compare`. `"more"`, `"fewer"`, `"equal"`. |
| `zone` | one of the values |  | For `compare = "cards"`: in one zone, or a list. `"monster"`, `"spelltrap"`, `"hand"`, `"deck"`, `"graveyard"`, `"banished"`.<br>`"extra"`: the Extra Deck. |
| `phase` | one of the values |  | It is this phase: one, or a list.<br>`"draw"`: draw Phase.<br>`"standby"`: standby Phase.<br>`"main_1"`: main Phase 1.<br>`"battle"`: battle Phase.<br>`"main_2"`: main Phase 2.<br>`"end"`: end Phase. |
| `turn` | one of the values | `"any"` | For `phase`: of whose turn. `"opponent"`.<br>`"self"`: the player of this card.<br>`"any"`: both. |
| `card` | one of the values |  | Asks about this card, with `is` or `is_not`: `this_card`, `event_card` or `equipped_monster`.<br>`"this_card"`: the card itself.<br>`"chosen_cards"`: the cards chosen by an action before.<br>`"event_card"`: the attacking monster, the Summoned one, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this card is equipped to. For `when = "equipped"` and the other moments of an Equip Spell on the field.<br>`"battling_monster"`: the monster it battles: the action holds only while that damage is calculated. For `Action.atk`, `def`, `rules` and `change_battle_damage` with `when = "always"` or `"equipped"`, only in `only_if`. |
| `is` | table |  | The card fits this filter. |
| `is_not` | table |  | The card does not fit this filter. |
| `cards` | table |  | Counts these cards. |
| `life_points` | one of the values |  | Looks at the life points of this player.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `counters` | boolean | `false` | Counts counters: those of `counter`, where `on` says. |
| `counter` | one of the values | `"spell"` | With `counters`.<br>`"spell"`: spell Counter, of the game: only on cards that can hold them.<br>`"a"`: a-Counter, of the game.<br>`"venom"`: venom Counter.<br>`"fog"`: fog Counter.<br>`"ice"`: ice Counter.<br>`"clock"`: clock Counter.<br>`"wedge"`: wedge Counter.<br>`"bushido"`: bushido Counter.<br>`"psychic"`: psychic Counter.<br>`"shine"`: shine Counter.<br>`"worm"`: worm Counter.<br>`"plant"`: plant Counter.<br>`"thunder"`: thunder Counter.<br>`"dragon"`: dragon Counter.<br>`"gem"`: gem Counter.<br>`"feather"`: feather Counter.<br>`"time"`: time Counter.<br>`"deck"`: deck Counter.<br>`"one"`: counter of your own 1.<br>`"two"`: counter of your own 2.<br>`"three"`: counter of your own 3.<br>`"any"`: any of them. Not to put one. |
| `on` | one of the values | `"this_card"` | With `counters`. `"this_card"`, `"your_field"`, `"their_field"`.<br>`"field"`: both fields. |
| `used_cards` | table |  | Counts the cards used for the Summon of this card that fit the filter; `{}` for all. |
| `chain_link` | boolean | `false` | Looks at the number of its link in the chain; for `chain_over` at how many links it had. |
| `last_throw` | boolean | `false` | Looks at the last throw of this card since it is on the field: how many heads, or the number of the die. Without a throw it is not met. |
| `battling` | one of the values |  | This card, or a monster of this side, battles now: from the declaration of the attack to the end of the damage step. With `role` and `which`. With `always`: "while it attacks".<br>`"this_card"`: the card itself, or the monster this Equip Spell is on.<br>`"self"`: a monster of yours.<br>`"opponent"`: a monster of your opponent.<br>`"any"`: any monster. |
| `role` | one of the values |  | For `battling`: only in this part.<br>`"attacker"`: it attacks.<br>`"target"`: it is attacked. |
| `at_least` | integer, 0 to 60000 |  | True from this number on. |
| `at_most` | integer, 0 to 60000 |  | True up to this number. |

### Cost

What `cost` takes. `which` has the fields of [cards](#cards) from `type` on.

| Field | Type | Default | |
|---|---|---|---|
| `half_life_points` | boolean | `false` | Pay half your life points. |
| `life_points` | integer, 1 to 10000 |  | Pay life points. |
| `discard` | integer, 1 to 5 |  | Discard cards of the hand. |
| `tribute` | integer, 1 to 3 |  | Tribute monsters. |
| `banish_from_graveyard` | integer, 1 to 5 |  | Banish cards of your Graveyard. |
| `return_to_hand` | integer, 1 to 3 |  | Return your cards from the field to the hand. |
| `return_to_deck` | integer, 1 to 5 |  | Return cards of the hand to the Deck. |
| `reveal` | integer, 1 to 5 |  | Reveal cards of the hand. |
| `banish_from_hand` | integer, 1 to 5 |  | Banish cards of the hand. |
| `banish_from_field` | integer, 1 to 3 |  | Banish your cards from the field. |
| `send_from_field` | integer, 1 to 3 |  | Send your cards from the field to the Graveyard. |
| `counters` | integer, 1 to 99 |  | Remove counters: those of `counter`, from where `on` says; first from the card that has most. |
| `counter` | one of the values | `"spell"` | With `counters`.<br>`"spell"`: spell Counter, of the game: only on cards that can hold them.<br>`"a"`: a-Counter, of the game.<br>`"venom"`: venom Counter.<br>`"fog"`: fog Counter.<br>`"ice"`: ice Counter.<br>`"clock"`: clock Counter.<br>`"wedge"`: wedge Counter.<br>`"bushido"`: bushido Counter.<br>`"psychic"`: psychic Counter.<br>`"shine"`: shine Counter.<br>`"worm"`: worm Counter.<br>`"plant"`: plant Counter.<br>`"thunder"`: thunder Counter.<br>`"dragon"`: dragon Counter.<br>`"gem"`: gem Counter.<br>`"feather"`: feather Counter.<br>`"time"`: time Counter.<br>`"deck"`: deck Counter.<br>`"one"`: counter of your own 1.<br>`"two"`: counter of your own 2.<br>`"three"`: counter of your own 3.<br>`"any"`: any of them. Not to put one. |
| `on` | one of the values | `"this_card"` | With `counters`. `"this_card"`, `"your_field"`, `"their_field"`.<br>`"field"`: both fields. |
| `this_card` | boolean | `false` | This card pays with itself: Tributed, discarded from the hand, banished from the Graveyard. |
| `return_from_graveyard_to_deck` | integer, 1 to 5 |  | Return cards of your Graveyard to the Deck. |
| `send_from_deck` | integer, 1 to 5 |  | Send cards you choose from your Deck to the Graveyard. |
| `mill` | integer, 1 to 10 |  | Send the top cards of your Deck to the Graveyard. |
| `send_this_card` | boolean | `false` | Send this card from the field to the Graveyard. |
| `banish_this_card` | boolean | `false` | Banish this card from the field. |
| `return_this_card` | boolean | `false` | Return this card from the field to the hand. |
| `up_to` | boolean | `false` | The player pays with 1 card, and can go on up to the number. |
| `move` | integer, 1 to 5 |  | So many cards go from one place to another: with `from`, `to`, `controller` and `which`. For everything the other fields do not say. |
| `from` | one of the values |  | For `move`: in one zone, or a list. `"monster"`, `"spelltrap"`, `"hand"`, `"deck"`, `"graveyard"`, `"banished"`.<br>`"extra"`: the Extra Deck. |
| `to` | one of the values | `"graveyard"` | For `move`. `"tribute"` is for monsters of the field.<br>`"graveyard"`: to the Graveyard; from the hand they are discarded.<br>`"banished"`: banished.<br>`"hand"`: to the hand of their owner.<br>`"deck"`: to the Deck of their owner.<br>`"tribute"`: tributed. |
| `controller` | one of the values | `"self"` | For `move`: whose cards. `"opponent"`.<br>`"self"`: the player of this card.<br>`"any"`: both. |
| `text` | text |  | In a list with `"or"`, on the first cost of each way to pay: the question of the game. |
| `which` | table |  | Which cards can pay. |

### Amount from a card

What `amount` and `set` take instead of a number.

| Field | Type | Default | |
|---|---|---|---|
| `of` | one of the values | **required** | Whose number.<br>`"this_card"`: the card itself.<br>`"changed_monster"`: the monster this action changes, each its own.<br>`"chosen_cards"`: the cards chosen by an action before, together.<br>`"event_card"`: the attacking monster, the Summoned one, the other card something happened to; for what happened to this card: the card that did it.<br>`"paid_cards"`: the cards that paid the cost, together, as they were.<br>`"other_card"`: the other card of an event, as for `cards`.<br>`"used_cards"`: the cards used for the Summon of this card, together, as they were.<br>`"cards"`: those that `cards` describes, together.<br>`"behind"`: the life points your opponent has more than you, for life_points.<br>`"ahead"`: the life points you have more than your opponent, for life_points.<br>`"event_points"`: the damage or life points the event is about, for life_points: `player_damaged`, `player_gains_lp`, `battle_damage` and their Traps.<br>`"self"`: you, for life_points.<br>`"opponent"`: your opponent, for life_points. |
| `stat` | one of the values | **required** | Which number. With `when = "always"` or `"equipped"` only `original_atk`, `original_def`, `level` and `life_points`.<br>`"atk"`: the ATK it has now; when it has left the field, the last one.<br>`"def"`: the same for DEF.<br>`"original_atk"`: the original ATK.<br>`"original_def"`: the original DEF.<br>`"level"`: its Level, with `times`.<br>`"life_points"`: the life points of `self` or `opponent`.<br>`"counters"`: its counters, those of `counter`. With `times`. |
| `percent` | integer, -1000 to 1000 | `100` | How much of it: 50 is half, 200 is double. Negative to take. |
| `times` | integer, -5000 to 5000 | `100` | Only for `level` and `counters`: the points for each of them. |
| `counter` | one of the values | `"spell"` | With `stat = "counters"`.<br>`"spell"`: spell Counter, of the game: only on cards that can hold them.<br>`"a"`: a-Counter, of the game.<br>`"venom"`: venom Counter.<br>`"fog"`: fog Counter.<br>`"ice"`: ice Counter.<br>`"clock"`: clock Counter.<br>`"wedge"`: wedge Counter.<br>`"bushido"`: bushido Counter.<br>`"psychic"`: psychic Counter.<br>`"shine"`: shine Counter.<br>`"worm"`: worm Counter.<br>`"plant"`: plant Counter.<br>`"thunder"`: thunder Counter.<br>`"dragon"`: dragon Counter.<br>`"gem"`: gem Counter.<br>`"feather"`: feather Counter.<br>`"time"`: time Counter.<br>`"deck"`: deck Counter.<br>`"one"`: counter of your own 1.<br>`"two"`: counter of your own 2.<br>`"three"`: counter of your own 3.<br>`"any"`: any of them. Not to put one. |
| `which` | table |  | Only for `used_cards`: those that fit. |
| `cards` | table |  | Only for `of = "cards"`, and needed there: which cards. |

### Only if

What `only_if` takes. Exactly one of `is` and `is_not`.

| Field | Type | Default | |
|---|---|---|---|
| `card` | one of the values | **required** | Which card. Of `chosen_cards` all have to fit.<br>`"this_card"`: the card itself.<br>`"chosen_cards"`: the cards chosen by an action before.<br>`"event_card"`: the attacking monster, the Summoned one, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this card is equipped to. For `when = "equipped"` and the other moments of an Equip Spell on the field.<br>`"battling_monster"`: the monster it battles: the action holds only while that damage is calculated. For `Action.atk`, `def`, `rules` and `change_battle_damage` with `when = "always"` or `"equipped"`, only in `only_if`. |
| `is` | table |  | It fits this filter. |
| `is_not` | table |  | It does not fit this filter. |
| `role` | one of the values |  | For `battling_monster`: only when the monster of the action has this part.<br>`"attacker"`: it attacks.<br>`"target"`: it is attacked.<br>`"direct"`: it attacks the player: there is no other monster. |

### Luck

What `luck` takes, beside `"coin"`.

| Field | Type | Default | |
|---|---|---|---|
| `die` | integer, 1 to 6 |  | A die is rolled: only on this result or higher. 1 is always; `per = "die"` multiplies by the result. |
| `coins` | integer, 1 to 3 |  | Coins are tossed, and each action says with how many heads it happens: `results`. `per = "die"` multiplies by the heads. |
| `each_result` | boolean | `false` | A die is rolled, and each action says with which results it happens: `results`. |

### `Action.damage`

Damage to the life points of a player.

```text
Action.damage { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"opponent"` | Whose.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `amount` | integer, 1 to 10000 | `500` | Points. Or a table with `of` and `stat`: a number of a card, or life points. |
| `per` | table, or one of the values |  | The amount counts once for each of these cards: a table with `controller`, `zone` and filters.<br>`"counters"`: the counters on this card; `{ counters = "venom" }` for another kind.<br>`"paid_cards"`: the cards that paid the cost.<br>`"chosen_cards"`: the cards the actions before took.<br>`"die"`: the result of `luck = { die = N }`.<br>`"chain_link"`: the number of its link in the chain.<br>`"used_cards"`: the cards used for the Summon of this card. Only some: `{ used_cards = { race = "dragon" } }`. |
| `later` | one of the values |  | Not now: by itself, without a chain, in a later phase. For a card the effect knows already (`this_card`, `event_card`, `chosen_cards`), or a player.<br>`"end_phase"`: in the next End Phase.<br>`"standby"`: in your next Standby Phase. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: 300 damage for each monster your opponent controls.
return Effect.game {
    when = "ignition",
    actions = {
        Action.damage { amount = 300, per = { controller = "opponent", zone = "monster" } }
    }
}
```

### `Action.gain_lp`

A player gains life points.

```text
Action.gain_lp { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Whose.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `amount` | integer, 1 to 10000 | `500` | Points. Or a table with `of` and `stat`: a number of a card, or life points. |
| `per` | table, or one of the values |  | The amount counts once for each of these cards: a table with `controller`, `zone` and filters.<br>`"counters"`: the counters on this card; `{ counters = "venom" }` for another kind.<br>`"paid_cards"`: the cards that paid the cost.<br>`"chosen_cards"`: the cards the actions before took.<br>`"die"`: the result of `luck = { die = N }`.<br>`"chain_link"`: the number of its link in the chain.<br>`"used_cards"`: the cards used for the Summon of this card. Only some: `{ used_cards = { race = "dragon" } }`. |
| `later` | one of the values |  | Not now: by itself, without a chain, in a later phase. For a card the effect knows already (`this_card`, `event_card`, `chosen_cards`), or a player.<br>`"end_phase"`: in the next End Phase.<br>`"standby"`: in your next Standby Phase. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When it is destroyed by battle: gain 1000 LP.
return Effect.game {
    when = "destroyed_battle",
    actions = {
        Action.gain_lp { amount = 1000 }
    }
}
```

### `Action.draw`

A player draws cards.

```text
Action.draw { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Whose.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `amount` | integer, 1 to 5 | `1` | Cards. |
| `per` | table, or one of the values |  | The amount counts once for each of these cards: a table with `controller`, `zone` and filters.<br>`"counters"`: the counters on this card; `{ counters = "venom" }` for another kind.<br>`"paid_cards"`: the cards that paid the cost.<br>`"chosen_cards"`: the cards the actions before took.<br>`"die"`: the result of `luck = { die = N }`.<br>`"chain_link"`: the number of its link in the chain.<br>`"used_cards"`: the cards used for the Summon of this card. Only some: `{ used_cards = { race = "dragon" } }`. |
| `later` | one of the values |  | Not now: by itself, without a chain, in a later phase. For a card the effect knows already (`this_card`, `event_card`, `chosen_cards`), or a player.<br>`"end_phase"`: in the next End Phase.<br>`"standby"`: in your next Standby Phase. |
| `until_hand_has` | integer, 1 to 10 |  | Instead of `amount`: until the hand has this many cards. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When it is Normal Summoned: draw 2 cards.
return Effect.game {
    when = "normal_summon",
    actions = {
        Action.draw { amount = 2 }
    }
}
```

### `Action.mill`

Cards from the top of a Deck go to the Graveyard.

```text
Action.mill { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Whose.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `amount` | integer, 1 to 10 | `1` | Cards. |
| `per` | table, or one of the values |  | The amount counts once for each of these cards: a table with `controller`, `zone` and filters.<br>`"counters"`: the counters on this card; `{ counters = "venom" }` for another kind.<br>`"paid_cards"`: the cards that paid the cost.<br>`"chosen_cards"`: the cards the actions before took.<br>`"die"`: the result of `luck = { die = N }`.<br>`"chain_link"`: the number of its link in the chain.<br>`"used_cards"`: the cards used for the Summon of this card. Only some: `{ used_cards = { race = "dragon" } }`. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When it inflicts battle damage: send the top 3 cards of your opponent's Deck to the Graveyard.
return Effect.game {
    when = "battle_damage",
    actions = {
        Action.mill { player = "opponent", amount = 3 }
    }
}
```

### `Action.move`

Moves cards from a zone to another.

```text
Action.move { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `to` | one of the values | **required** | Where they go.<br>`"graveyard"`: to the Graveyard; from the hand they are discarded.<br>`"banished"`: banished.<br>`"hand"`: to the hand of their owner.<br>`"deck"`: to the Deck of their owner.<br>`"tribute"`: tributed. |
| `later` | one of the values |  | Not now: by itself, without a chain, in a later phase. For a card the effect knows already (`this_card`, `event_card`, `chosen_cards`), or a player.<br>`"end_phase"`: in the next End Phase.<br>`"standby"`: in your next Standby Phase. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- `cards.zone` says from where: one zone, or a list.
- It is another way to write `return_to_hand`, `return_to_deck`, `send_to_graveyard`, `banish`, `special_summon`, `place_on_field` and `move_to_another_zone`, and takes their fields too.

```lua
-- Add 1 Dragon from your Deck to your hand.
return Effect.game {
    when = "activate",
    actions = {
        Action.move { cards = { controller = "self", zone = "deck", choose = 1, race = "dragon" }, to = "hand" }
    }
}
```

### `Action.destroy`

Destroys cards.

```text
Action.destroy { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `later` | one of the values |  | Not now: by itself, without a chain, in a later phase. For a card the effect knows already (`this_card`, `event_card`, `chosen_cards`), or a player.<br>`"end_phase"`: in the next End Phase.<br>`"standby"`: in your next Standby Phase. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: destroy 1 card your opponent controls.
return Effect.game {
    when = "ignition",
    actions = {
        Action.destroy { cards = { controller = "opponent", zone = { "monster", "spelltrap" }, choose = 1 } }
    }
}
```

### `Action.banish`

Banishes cards.

```text
Action.banish { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `later` | one of the values |  | Not now: by itself, without a chain, in a later phase. For a card the effect knows already (`this_card`, `event_card`, `chosen_cards`), or a player.<br>`"end_phase"`: in the next End Phase.<br>`"standby"`: in your next Standby Phase. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: banish 2 cards from the Graveyards.
return Effect.game {
    when = "ignition",
    actions = {
        Action.banish { cards = { controller = "any", zone = "graveyard", choose = 2 } }
    }
}
```

### `Action.send_to_graveyard`

Sends cards to the Graveyard. From the hand that is a discard.

```text
Action.send_to_graveyard { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `later` | one of the values |  | Not now: by itself, without a chain, in a later phase. For a card the effect knows already (`this_card`, `event_card`, `chosen_cards`), or a player.<br>`"end_phase"`: in the next End Phase.<br>`"standby"`: in your next Standby Phase. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- In your End Phase: discard 1 card or destroy this card.
return Effect.game {
    when = "end_phase",
    choose_one = true,
    actions = {
        Action.send_to_graveyard { cards = { controller = "self", zone = "hand", choose = 1 }, text = "Discard 1 card?" },
        Action.destroy { cards = "this_card", text = "Destroy this card?" }
    }
}
```

### `Action.return_to_hand`

Cards return, or are added, to the hand.

```text
Action.return_to_hand { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `later` | one of the values |  | Not now: by itself, without a chain, in a later phase. For a card the effect knows already (`this_card`, `event_card`, `chosen_cards`), or a player.<br>`"end_phase"`: in the next End Phase.<br>`"standby"`: in your next Standby Phase. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When it is Summoned: add 1 level 4 or lower monster from your Deck to your hand.
return Effect.game {
    when = "summon",
    actions = {
        Action.return_to_hand { cards = { controller = "self", zone = "deck", choose = 1, type = "monster", level_max = 4 } }
    }
}
```

### `Action.return_to_deck`

Cards return to the Deck.

```text
Action.return_to_deck { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `position` | one of the values |  | Where. Without it the Deck is shuffled. `"top"`, `"bottom"`.<br>`"shuffle"`: the Deck is shuffled, as without `position`. |
| `later` | one of the values |  | Not now: by itself, without a chain, in a later phase. For a card the effect knows already (`this_card`, `event_card`, `chosen_cards`), or a player.<br>`"end_phase"`: in the next End Phase.<br>`"standby"`: in your next Standby Phase. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: put 1 card of your Graveyard on top of your Deck.
return Effect.game {
    when = "ignition",
    actions = {
        Action.return_to_deck { cards = { controller = "self", zone = "graveyard", choose = 1 }, position = "top" }
    }
}
```

### `Action.special_summon`

Special Summons monsters.

```text
Action.special_summon { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `to` | one of the values | `"self"` | On whose field.<br>`"self"`: your field.<br>`"opponent"`: your opponent's field. |
| `position` | one of the values |  | Without it the player chooses.<br>`"defense"`: face-up Defense Position.<br>`"face_down"`: face-down Defense Position. |
| `ignore_conditions` | boolean | `false` | Any monster, also one that can only be Summoned in another way. It does not count as properly Summoned: after it has left the field it cannot come back without this. |
| `later` | one of the values |  | Not now: by itself, without a chain, in a later phase. For a card the effect knows already (`this_card`, `event_card`, `chosen_cards`), or a player.<br>`"end_phase"`: in the next End Phase.<br>`"standby"`: in your next Standby Phase. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: Special Summon 1 Dragon from your Graveyard.
return Effect.game {
    when = "ignition",
    actions = {
        Action.special_summon { cards = { controller = "self", zone = "graveyard", choose = 1, race = "dragon" } }
    }
}
```

### `Action.atk`

Changes the ATK of monsters.

```text
Action.atk { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `amount` | integer, -10000 to 10000 |  | Points to add; negative to take. Or a table with `of` and `stat`: a number of a card, or life points. |
| `set` | integer, 0 to 10000 |  | Becomes this value instead. Or a table with `of` and `stat`: a number of a card, or life points. |
| `double` | boolean | `false` | Doubled instead. |
| `half` | boolean | `false` | Halved instead. |
| `per` | table, or one of the values |  | The amount counts once for each of these cards: a table with `controller`, `zone` and filters.<br>`"counters"`: the counters on this card; `{ counters = "venom" }` for another kind.<br>`"paid_cards"`: the cards that paid the cost.<br>`"chosen_cards"`: the cards the actions before took.<br>`"die"`: the result of `luck = { die = N }`.<br>`"chain_link"`: the number of its link in the chain.<br>`"used_cards"`: the cards used for the Summon of this card. Only some: `{ used_cards = { race = "dragon" } }`. |
| `lasts` | one of the values |  | How long. Without it, until the end of the turn.<br>`"damage_step"`: until the end of the next Damage Step, at the latest until the end of the turn.<br>`"next_turn"`: until the end of the next turn.<br>`"while_on_field"`: as long as the monster is on the field. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Exactly one of `amount`, `set`, `double` and `half`.
- With `when = "always"` or `"equipped"` it holds as long as the card is face-up; then only `amount` works.

```lua
-- Once per turn: its ATK is doubled until the end of the turn.
return Effect.game {
    when = "ignition",
    actions = {
        Action.atk { cards = "this_card", double = true }
    }
}
```

### `Action.def`

Changes the DEF of monsters.

```text
Action.def { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `amount` | integer, -10000 to 10000 |  | Points to add; negative to take. Or a table with `of` and `stat`: a number of a card, or life points. |
| `set` | integer, 0 to 10000 |  | Becomes this value instead. Or a table with `of` and `stat`: a number of a card, or life points. |
| `double` | boolean | `false` | Doubled instead. |
| `half` | boolean | `false` | Halved instead. |
| `per` | table, or one of the values |  | The amount counts once for each of these cards: a table with `controller`, `zone` and filters.<br>`"counters"`: the counters on this card; `{ counters = "venom" }` for another kind.<br>`"paid_cards"`: the cards that paid the cost.<br>`"chosen_cards"`: the cards the actions before took.<br>`"die"`: the result of `luck = { die = N }`.<br>`"chain_link"`: the number of its link in the chain.<br>`"used_cards"`: the cards used for the Summon of this card. Only some: `{ used_cards = { race = "dragon" } }`. |
| `lasts` | one of the values |  | How long. Without it, until the end of the turn.<br>`"damage_step"`: until the end of the next Damage Step, at the latest until the end of the turn.<br>`"next_turn"`: until the end of the next turn.<br>`"while_on_field"`: as long as the monster is on the field. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Your monsters gain 400 DEF.
return Effect.game {
    when = "always",
    actions = {
        Action.def { cards = { controller = "self", zone = "monster", all = true }, amount = 400 }
    }
}
```

### `Action.change_position`

Changes the battle position of monsters.

```text
Action.change_position { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: change the battle position of 1 monster.
return Effect.game {
    when = "ignition",
    actions = {
        Action.change_position { cards = { controller = "opponent", zone = "monster", choose = 1 } }
    }
}
```

### `Action.turn_face_down`

Turns monsters face-down.

```text
Action.turn_face_down { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: turn 1 monster face-down.
return Effect.game {
    when = "ignition",
    actions = {
        Action.turn_face_down { cards = { controller = "opponent", zone = "monster", choose = 1 } }
    }
}
```

### `Action.turn_face_up`

Turns monsters face-up.

```text
Action.turn_face_up { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: turn all monsters of your opponent face-up.
return Effect.game {
    when = "ignition",
    actions = {
        Action.turn_face_up { cards = { controller = "opponent", zone = "monster", all = true } }
    }
}
```

### `Action.take_control`

You take control of monsters.

```text
Action.take_control { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `lasts` | one of the values |  | How long. Without it, until the end of the turn.<br>`"while_on_field"`: as long as the monster is on the field. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When it is Normal Summoned: control 1 monster until the end of the turn.
return Effect.game {
    when = "normal_summon",
    actions = {
        Action.take_control { cards = { controller = "opponent", zone = "monster", choose = 1 } }
    }
}
```

### `Action.negate_activation`

Negates the activation this card answers, and destroys that card.

```text
Action.negate_activation { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `keep` | boolean | `false` | The card is not destroyed. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- For `on_activation`, `quick_activation` and `from_hand_activation`.

```lua
-- Negate the activation of a card.
return Effect.game {
    when = "on_activation",
    actions = {
        Action.negate_activation {}
    }
}
```

```lua
-- In answer, when your opponent activates a Spell: pay 1000 LP; negate that activation, and if you do, destroy that card.
return Effect.game {
    when = "quick_activation",
    which = { type = "spell" },
    cost = { life_points = 1000 },
    actions = {
        Action.negate_activation {}
    }
}
```

### `Action.fusion_summon`

Fusion Summons 1 monster of the Extra Deck. The next actions can use it as `chosen_cards`.

```text
Action.fusion_summon { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `materials_from` | one of the values | `{ "monster", "hand" }` | Where the materials are: one zone, or a list. Those of the Graveyard are banished, unless they go to the Deck. `"hand"`, `"deck"`, `"graveyard"`, `"banished"`.<br>`"monster"`: your Monster Zones. |
| `consume` | one of the values | `"send_to_graveyard"` | What happens to the materials. `"send_to_graveyard"`, `"banish"`, `"shuffle_into_deck"`. |
| `which` | table |  | Which monsters it can bring. |
| `materials` | table |  | Which materials: all of them have to fit. |
| `both_fields` | boolean | `false` | Also face-up monsters of the opponent's field. |
| `with_this_card` | boolean | `false` | This card, on the field, has to be one of the materials. |
| `any_fusion` | boolean | `false` | Also the Fusion Monsters of the game that no Fusion Spell can bring, such as XYZ-Dragon Cannon, VWXYZ-Dragon Catapult Cannon and Elemental Hero Aqua Neos. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Fusion Summon 1 Dragon with materials of the Deck or the Graveyard; it gains 500 ATK.
return Effect.game {
    when = "activate",
    actions = {
        Action.fusion_summon { materials_from = { "deck", "graveyard" }, which = { race = "dragon" } },
        Action.atk { cards = "chosen_cards", amount = 500, lasts = "while_on_field" }
    }
}
```

```lua
-- Fusion Summon 1 monster.
return Effect.game {
    when = "activate",
    actions = {
        Action.fusion_summon {}
    }
}
```

### `Action.name`

Monsters have the name of another card, and its archetypes. With `when = "always"` a card says it of itself.

```text
Action.name { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values |  | Which monsters: a table with the fields of [cards](#cards), or a card the effect knows already. Not with `where`.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `name` | text | **required** | Whose name: the id of a card of yours, the number of a card of the game, or `chosen_cards` for the card an earlier action has chosen. |
| `where` | one of the values |  | Only with `when = "always"`, and needed there: where the card has the name, one place or a list. `"field"`, `"graveyard"`. |
| `lasts` | one of the values |  | How long. Without it, until the end of the turn.<br>`"next_turn"`: until the end of the next turn.<br>`"while_on_field"`: as long as the monster is on the field. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Its name is that of card 4041 on the field and in the Graveyard.
return Effect.game {
    when = "always",
    actions = { Action.name { name = 4041, where = { "field", "graveyard" } } }
}
```

```lua
-- Once per turn: until the end of the turn it has the name of a monster of your Graveyard.
return Effect.game {
    when = "ignition",
    actions = {
        Action.choose_cards { cards = { controller = "self", zone = "graveyard", choose = 1, type = "monster" } },
        Action.name { cards = "this_card", name = "chosen_cards" }
    }
}
```

### `Action.ritual_material`

The card is worth more as a material of a Ritual Summon: it is enough alone, or it can be banished from the Graveyard for it.

```text
Action.ritual_material { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `monsters` | table |  | Only for the Ritual Summon of these monsters. |
| `from_graveyard` | boolean | `false` | It can be banished from the Graveyard as one of the materials. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only for `when = "always"`. It works in the hand and in the Graveyard too. From the Graveyard it works for the Ritual Spells of custom cards, not for those of the game.

```lua
-- It is enough alone for a DARK Ritual Monster.
return Effect.game {
    when = "always",
    actions = { Action.ritual_material { monsters = { attribute = "dark" } } }
}
```

### `Action.ritual_summon`

Ritual Summons 1 monster. The next actions can use it as `chosen_cards`.

```text
Action.ritual_summon { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `materials_from` | one of the values | `{ "monster", "hand" }` | Where the materials are: one zone, or a list. Those of the Graveyard are banished, unless they go to the Deck. Needed when `when` is not `ritual`. `"hand"`, `"deck"`, `"graveyard"`, `"banished"`.<br>`"monster"`: your Monster Zones. |
| `consume` | one of the values | `"send_to_graveyard"` | What happens to the materials. The usual one Tributes those of the hand and the field. `"send_to_graveyard"`, `"banish"`, `"shuffle_into_deck"`. |
| `which` | table |  | Which monsters it can bring. |
| `from` | one of the values | `"hand"` | Where the Ritual Monster is: one zone, or a list. `"hand"`, `"deck"`, `"graveyard"`, `"banished"`. |
| `exact` | boolean | `false` | The Levels of the materials are just the Level of the monster, not more. |
| `materials` | table |  | Which materials: all of them have to fit. |
| `both_fields` | boolean | `false` | Also face-up monsters of the opponent's field. |
| `with_this_card` | boolean | `false` | This card, on the field, has to be one of the materials. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: Ritual Summon 1 Fairy of the hand with Normal Monsters of the Deck.
return Effect.game {
    when = "ignition",
    actions = {
        Action.ritual_summon { materials_from = "deck", materials = { type = "monster", kinds = "normal" }, exact = true, which = { race = "fairy" } }
    }
}
```

```lua
-- Ritual Summon 1 monster.
return Effect.game {
    when = "ritual",
    actions = {
        Action.ritual_summon {}
    }
}
```

### `Action.rules`

Gives rules to monsters.

```text
Action.rules { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `rules` | one of the values | **required** | One rule, or a list. `"cannot_attack"`, `"cannot_change_position"`, `"not_destroyed_by_battle"`, `"not_destroyed_by_effects"`, `"unaffected_by_spells"`, `"unaffected_by_traps"`.<br>`"not_targeted"`: by effects of the opponent. A `pick` still reaches it.<br>`"direct_attack"`: it can attack past monsters.<br>`"two_attacks"`: in each Battle Phase.<br>`"piercing"`: damage through a monster in Defense Position.<br>`"no_battle_damage"`: you take none from its battles.<br>`"not_tributed_for_summon"`: for the Tribute Summon of another monster.<br>`"not_tributed"`: neither for a Tribute Summon, nor for a Ritual Summon, nor as a cost. An effect that costs this card cannot be used.<br>`"not_banished"`: from the field.<br>`"cannot_change_control"`: in the game itself: in this engine nothing changes control yet.<br>`"not_destroyed_by_battle_once"`: the first time in each turn. In the original game only.<br>`"not_destroyed_by_effects_once"`: the first time in each turn. In the original game only.<br>`"not_destroyed_once"`: the first time in each turn, by a battle or an effect. In the original game only.<br>`"counter_instead"`: as long as it has counters. In the original game only.<br>`"not_attacked"`: when all your monsters have it the opponent attacks directly. In the original game only.<br>`"attacked_first"`: monsters the opponent's attacks have to go to. In the original game only.<br>`"two_tributes"`: for the Tribute Summon of any monster. In the original game only.<br>`"attacks_all"`: every monster of the opponent once in each Battle Phase. In the original game only.<br>`"attacks_in_defense"`: with its ATK. In the original game only.<br>`"must_attack"`: the Battle Phase does not end while it can. In the original game only.<br>`"unaffected_by_monsters"`: by the effects of other monsters, those that are activated and those that hold all the time. In the original game only.<br>`"unaffected_by_opponent"`: by the effects of the opponent's cards, those that are activated and those that hold all the time. In the original game only.<br>`"banished_when_leaves"`: instead of going to the Graveyard, the hand or the Deck. In the original game only.<br>`"negates_destroyed"`: the effects of the monsters it destroys by battle are negated. In the original game only.<br>`"summon_unanswered"`: no other card can be activated when it is Summoned, and nothing negates the Summon. In the original game only. |
| `lasts` | one of the values |  | How long. Without it, until the end of the turn.<br>`"damage_step"`: until the end of the next Damage Step, at the latest until the end of the turn.<br>`"next_turn"`: until the end of the next turn.<br>`"while_on_field"`: as long as the monster is on the field. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- With `when = "always"` or `"equipped"`: as long as the card is face-up. Otherwise until the end of the turn, or as `lasts` says.

```lua
-- Your Sky monsters deal piercing damage and cannot be targeted.
return Effect.game {
    when = "always",
    actions = {
        Action.rules { cards = { controller = "self", zone = "monster", all = true, archetype = "sky" }, rules = { "piercing", "not_targeted" } }
    }
}
```

### `Action.negate_attack`

Negates the attack.

```text
Action.negate_attack { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When your opponent attacks: negate the attack.
return Effect.game {
    when = "on_attack",
    actions = {
        Action.negate_attack {}
    }
}
```

### `Action.end_battle_phase`

Ends the Battle Phase.

```text
Action.end_battle_phase { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When your opponent attacks: end the Battle Phase.
return Effect.game {
    when = "on_attack",
    actions = {
        Action.end_battle_phase {}
    }
}
```

### `Action.negate_summon`

Negates the Summon and destroys the monster.

```text
Action.negate_summon { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When your opponent would Summon: negate it.
return Effect.game {
    when = "on_summon_try",
    actions = {
        Action.negate_summon {}
    }
}
```

### `Action.negate_effects`

Negates the effects of cards.

```text
Action.negate_effects { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `lasts` | one of the values |  | How long. Without it, until the end of the turn.<br>`"damage_step"`: until the end of the next Damage Step, at the latest until the end of the turn.<br>`"next_turn"`: until the end of the next turn.<br>`"while_on_field"`: as long as the monster is on the field. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: negate the effects of 1 monster until the end of the turn.
return Effect.game {
    when = "ignition",
    actions = {
        Action.negate_effects { cards = { controller = "opponent", zone = "monster", choose = 1 } }
    }
}
```

### `Action.level`

Changes the Level of monsters.

```text
Action.level { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `amount` | integer, -12 to 12 |  | Levels to add; negative to take. |
| `set` | integer, 1 to 12 |  | Becomes this Level instead. |
| `lasts` | one of the values |  | How long. Without it, until the end of the turn.<br>`"damage_step"`: until the end of the next Damage Step, at the latest until the end of the turn.<br>`"next_turn"`: until the end of the next turn.<br>`"while_on_field"`: as long as the monster is on the field. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: it becomes Level 8 until the end of the turn.
return Effect.game {
    when = "ignition",
    actions = {
        Action.level { cards = "this_card", set = 8 }
    }
}
```

### `Action.attribute`

Changes the attribute of monsters.

```text
Action.attribute { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `attribute` | one of the values | **required** | The new one. Also `"declared"`: what `Action.declare` of this card has declared. `"light"`, `"dark"`, `"water"`, `"fire"`, `"earth"`, `"wind"`, `"divine"`. |
| `lasts` | one of the values |  | How long. Without it, until the end of the turn.<br>`"damage_step"`: until the end of the next Damage Step, at the latest until the end of the turn.<br>`"next_turn"`: until the end of the next turn.<br>`"while_on_field"`: as long as the monster is on the field. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: it becomes FIRE.
return Effect.game {
    when = "ignition",
    actions = {
        Action.attribute { cards = "this_card", attribute = "fire" }
    }
}
```

### `Action.race`

Changes the Type of monsters.

```text
Action.race { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `race` | one of the values | **required** | The new one. Also `"declared"`: what `Action.declare` of this card has declared. `"dragon"`, `"zombie"`, `"fiend"`, `"pyro"`, `"sea-serpent"`, `"rock"`, `"machine"`, `"fish"`, `"dinosaur"`, `"insect"`, `"beast"`, `"beast-warrior"`, `"plant"`, `"aqua"`, `"warrior"`, `"winged-beast"`, `"fairy"`, `"spellcaster"`, `"thunder"`, `"reptile"`.<br>`"divine-beast"`: the one of the Egyptian Gods. |
| `lasts` | one of the values |  | How long. Without it, until the end of the turn.<br>`"damage_step"`: until the end of the next Damage Step, at the latest until the end of the turn.<br>`"next_turn"`: until the end of the next turn.<br>`"while_on_field"`: as long as the monster is on the field. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: it becomes a Dragon.
return Effect.game {
    when = "ignition",
    actions = {
        Action.race { cards = "this_card", race = "dragon" }
    }
}
```

### `Action.token`

Special Summons Tokens.

```text
Action.token { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `token` | card id |  | A Token card of yours, by the `id` of its card.toml. |
| `original` | integer, 4000 to 6957 |  | A Token of the original game, by its number: 5369 is a Sheep Token. |
| `race` | one of the values | `"fiend"` | Of a plain Token. `"dragon"`, `"zombie"`, `"fiend"`, `"pyro"`, `"sea-serpent"`, `"rock"`, `"machine"`, `"fish"`, `"dinosaur"`, `"insect"`, `"beast"`, `"beast-warrior"`, `"plant"`, `"aqua"`, `"warrior"`, `"winged-beast"`, `"fairy"`, `"spellcaster"`, `"thunder"`, `"reptile"`.<br>`"divine-beast"`: the one of the Egyptian Gods. |
| `attribute` | one of the values | `"dark"` | Of a plain Token. `"light"`, `"dark"`, `"water"`, `"fire"`, `"earth"`, `"wind"`, `"divine"`. |
| `level` | integer, 1 to 12 | `1` | Of a plain Token. |
| `atk` | integer, 0 to 10000 | `0` | Of a plain Token. |
| `def` | integer, 0 to 10000 | `0` | Of a plain Token. |
| `amount` | integer, 1 to 5 | `1` | How many. |
| `to` | one of the values | `"self"` | On whose field.<br>`"self"`: your field.<br>`"opponent"`: your opponent's field. |
| `position` | one of the values |  | Without it, Attack Position.<br>`"defense"`: face-up Defense Position. |
| `for_each` | table, or one of the values |  | So many for each card this counts.<br>`"counters"`: the counters on this card; `{ counters = "venom" }` for another kind.<br>`"paid_cards"`: the cards that paid the cost.<br>`"chosen_cards"`: the cards the actions before took.<br>`"die"`: the result of `luck = { die = N }`.<br>`"chain_link"`: the number of its link in the chain.<br>`"used_cards"`: the cards used for the Summon of this card. Only some: `{ used_cards = { race = "dragon" } }`. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When it is Normal Summoned: Special Summon 2 Tokens.
return Effect.game {
    when = "normal_summon",
    actions = {
        Action.token { race = "beast", attribute = "earth", level = 1, atk = 500, def = 500, amount = 2 }
    }
}
```

### `Action.counters`

Puts counters on cards, or removes them.

```text
Action.counters { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `amount` | integer, -99 to 99 | `1` | How many; negative to remove. Or a table with `of`, `stat = "counters"` and `times` from -9 to 9: as many as on another card. |
| `counter` | one of the values | `"spell"` | Which.<br>`"spell"`: spell Counter, of the game: only on cards that can hold them.<br>`"a"`: a-Counter, of the game.<br>`"venom"`: venom Counter.<br>`"fog"`: fog Counter.<br>`"ice"`: ice Counter.<br>`"clock"`: clock Counter.<br>`"wedge"`: wedge Counter.<br>`"bushido"`: bushido Counter.<br>`"psychic"`: psychic Counter.<br>`"shine"`: shine Counter.<br>`"worm"`: worm Counter.<br>`"plant"`: plant Counter.<br>`"thunder"`: thunder Counter.<br>`"dragon"`: dragon Counter.<br>`"gem"`: gem Counter.<br>`"feather"`: feather Counter.<br>`"time"`: time Counter.<br>`"deck"`: deck Counter.<br>`"one"`: counter of your own 1.<br>`"two"`: counter of your own 2.<br>`"three"`: counter of your own 3.<br>`"any"`: any of them. Not to put one. |
| `all` | boolean | `false` | All of them are removed. |
| `per` | table, or one of the values |  | The amount is for each of these.<br>`"counters"`: the counters on this card; `{ counters = "venom" }` for another kind.<br>`"paid_cards"`: the cards that paid the cost.<br>`"chosen_cards"`: the cards the actions before took.<br>`"die"`: the result of `luck = { die = N }`.<br>`"chain_link"`: the number of its link in the chain.<br>`"used_cards"`: the cards used for the Summon of this card. Only some: `{ used_cards = { race = "dragon" } }`. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When you activate a Spell: put 1 counter on this card.
return Effect.game {
    when = "spell",
    actions = {
        Action.counters { cards = "this_card", amount = 1 }
    }
}
```

### `Action.forbid`

A player cannot do something in this turn.

```text
Action.forbid { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"opponent"` | Whose.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `what` | one of the values | **required** | One thing, or a list.<br>`"attack"`: declare attacks.<br>`"battle_phase"`: begin the Battle Phase.<br>`"spell_trap"`: activate Spells and Traps.<br>`"special_summon"`: special Summon.<br>`"normal_summon"`: normal Summon or Set monsters.<br>`"draw"`: draw in the next Draw Phase.<br>`"battle_damage"`: take battle damage.<br>`"monster_effects"`: activate the effects of monsters.<br>`"next_turn"`: take the next turn.<br>`"standby"`: have a Standby Phase.<br>`"main_1"`: have a Main Phase 1.<br>`"main_2"`: have a Main Phase 2.<br>`"spells"`: activate Spells.<br>`"traps"`: activate Traps.<br>`"deck_to_hand"`: add cards from the Deck to the hand, except by drawing them. Only for `always`.<br>`"banish"`: banish cards. Only for `always`.<br>`"tribute_summon"`: tribute Summon monsters; they can be Set. Only for `always`. |
| `lasts` | one of the values |  | How long. Without it, this turn.<br>`"damage_step"`: until the end of the next Damage Step, at the latest until the end of the turn.<br>`"next_turn"`: also in the next turn. |
| `which` | table |  | Only these cards, as long as the card is there (`always`): for `special_summon`, `normal_summon` and `tribute_summon`, or for `spell_trap`, `spells`, `traps` and `monster_effects`. |
| `except` | table |  | The same for all but these. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When it is Normal Summoned: your opponent cannot use Spells and Traps or Special Summon until the end of the next turn.
return Effect.game {
    when = "normal_summon",
    actions = {
        Action.forbid { player = "opponent", what = { "spell_trap", "special_summon" }, lasts = "next_turn" }
    }
}
```

### `Action.look_at_hand`

Shows a hand to you.

```text
Action.look_at_hand { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"opponent"` | Whose: not `"both"`.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When it is Normal Summoned: look at your opponent's hand.
return Effect.game {
    when = "normal_summon",
    actions = {
        Action.look_at_hand {}
    }
}
```

### `Action.look_at_deck`

Shows the top cards of a Deck to you.

```text
Action.look_at_deck { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Whose: not `"both"`.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `amount` | integer, 1 to 10 | `3` | Cards. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: look at the top 2 cards of your opponent's Deck.
return Effect.game {
    when = "ignition",
    actions = {
        Action.look_at_deck { player = "opponent", amount = 2 }
    }
}
```

### `Action.order_deck`

You put the top cards of a Deck in any order.

```text
Action.order_deck { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Whose: not `"both"`.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `amount` | integer, 2 to 10 | `3` | Cards. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: put the top 3 cards of your Deck in any order.
return Effect.game {
    when = "ignition",
    actions = {
        Action.order_deck { amount = 3 }
    }
}
```

### `Action.one_kind`

As long as the card is face-up, a player can have monsters of only one type or attribute. The others go to the Graveyard, and no other one can be Summoned.

```text
Action.one_kind { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"both"` | Whose monsters.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `what` | one of the values | `"race"` | One type or one attribute.<br>`"race"`: the type.<br>`"attribute"`: the attribute. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only for `always`.
- Of face-up monsters the kind stays that the player has most of, then that of the highest ATK. Set monsters do not count.

```lua
return Effect.game {
    when = "always",
    actions = { Action.one_kind { player = "both", what = "attribute" } }
}
```

### `Action.close_zones`

Free zones of a player cannot be used as long as this card is face-up on the field, first the outer ones.

```text
Action.close_zones { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"opponent"` | Whose zones.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `amount` | integer, 1 to 5 | `1` | How many. |
| `zone` | one of the values | `"monster"` | Which ones.<br>`"monster"`: monster Zones.<br>`"spelltrap"`: spell & Trap Zones. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When it is Summoned: 2 Monster Zones of the opponent cannot be used.
return Effect.game {
    when = "summon",
    actions = { Action.close_zones { amount = 2 } }
}
```

### `Action.set_again`

The Spell or Trap is Set again when it has resolved, instead of going to the Graveyard.

```text
Action.set_again { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only for the activation of a Spell or Trap that would go to the Graveyard. It cannot be activated in the turn it is Set.

```lua
-- When your opponent attacks: negate the attack, and Set this card again.
return Effect.game {
    when = "on_attack",
    actions = { Action.negate_attack {}, Action.set_again {} }
}
```

### `Action.only_throw`

Nothing but the throw of `luck`. The card remembers the result as long as it is on the field: `condition = { last_throw = true, at_least = 1 }`.

```text
Action.only_throw { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Needs `luck = { coins = N }` or `luck = { each_result = true }`.

```lua
-- When it is Summoned: toss a coin. Other effects ask for the result.
return Effect.game {
    when = "summon",
    luck = { coins = 1 },
    actions = { Action.only_throw {} }
}
```

### `Action.give_effects`

Monsters of the field get the effects of this card that have `given = true`, besides their own, also when this card is gone.

```text
Action.give_effects { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which monsters: a table with the fields of [cards](#cards), or cards the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `lasts` | one of the values |  | How long. Without it, until the end of the turn.<br>`"next_turn"`: until the end of the next turn.<br>`"while_on_field"`: as long as the monster is on the field. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- A monster keeps the given effects of the last 2 cards. They are gone when it leaves the field; while its effects are negated they do not work.

```lua
-- 1 of your monsters gets the effect of another file of this card, one with given = true.
return Effect.game {
    when = "activate",
    actions = {
        Action.give_effects { cards = { controller = "self", zone = "monster", choose = 1 }, lasts = "while_on_field" }
    }
}
```

### `Action.copy_effects`

This card takes the name and the effects of another monster, instead of its own. The rest of the card does not change.

```text
Action.copy_effects { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | The other monster: a table with the fields of [cards](#cards), or `chosen_cards`.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `lasts` | one of the values |  | How long. Without it, until the end of the turn.<br>`"next_turn"`: until the end of the next turn.<br>`"while_on_field"`: as long as the monster is on the field. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only for monsters. The card has to be face-up in the Monster Zone.

```lua
-- Once per turn: banish 1 monster of your Graveyard and have its name and effects in this turn.
return Effect.game {
    when = "ignition",
    actions = {
        Action.banish { cards = { controller = "self", zone = "graveyard", choose = 1, type = "monster" } },
        Action.copy_effects { cards = "chosen_cards" }
    }
}
```

### `Action.wake_gemini`

Gemini monsters become Effect Monsters until they leave the field. The card itself: by the Normal Summon of its player.

```text
Action.wake_gemini { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which monster: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- For `cards = "this_card"` the card has the ability `gemini` and this is the only action, with `when = "ignition"`.

```lua
-- Normal Summon it again: it becomes an Effect Monster.
return Effect.game {
    when = "ignition",
    actions = { Action.wake_gemini { cards = "this_card" } }
}
```

### `Action.equip_itself`

This card, from wherever it is, becomes an Equip Card of a monster.

```text
Action.equip_itself { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which monster: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- What it gives is another effect of the card, with `when = "equipped"`.

```lua
-- Equip this card to 1 monster of the opponent.
return Effect.game {
    when = "activate",
    actions = { Action.equip_itself { cards = { controller = "opponent", zone = "monster", choose = 1 } } }
}
```

### `Action.place_as_spell`

Monsters go face-up to your Spell & Trap Zone, as Continuous Spells.

```text
Action.place_as_spell { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which monsters: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- There they have no effects of monsters. `Action.special_summon` with `zone = "spelltrap"` takes them back.

```lua
-- Once per turn: place 1 monster of your Graveyard there.
return Effect.game {
    when = "ignition",
    actions = { Action.place_as_spell { cards = { controller = "self", zone = "graveyard", choose = 1 } } }
}
```

### `Action.equip`

Equips monsters to this one, and gives it ATK.

```text
Action.equip { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `amount` | integer, 0 to 10000 | `500` | ATK that this monster gains. Or a table with `of` and `stat`: a number of a card, or life points. |
| `to_chosen` | boolean | `false` | To the monster an earlier action has chosen, not to this one. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: equip 1 monster of your opponent to this one, which gains 500 ATK.
return Effect.game {
    when = "ignition",
    actions = {
        Action.equip { cards = { controller = "opponent", zone = "monster", choose = 1 }, amount = 500 }
    }
}
```

### `Action.exchange_control`

This monster and the chosen one change sides.

```text
Action.exchange_control { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: exchange control of this monster and 1 of your opponent.
return Effect.game {
    when = "ignition",
    actions = {
        Action.exchange_control { cards = { controller = "opponent", zone = "monster", choose = 1 } }
    }
}
```

### `Action.choose_cards`

Chooses cards and does nothing with them: the actions after it use them, as `cards = "chosen_cards"` or for an amount.

```text
Action.choose_cards { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards).<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `link` | one of the values |  | The cards it takes are linked to this card, until one of them leaves the field. What happens to them when this card leaves it.<br>`"keep"`: nothing.<br>`"destroy"`: it is destroyed.<br>`"banish"`: it is banished.<br>`"hand"`: it returns to the hand.<br>`"deck"`: it returns to the Deck.<br>`"graveyard"`: it goes to the Graveyard.<br>`"control"`: control of it goes back. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: target 1 monster of your opponent. If it is DARK, destroy it; otherwise take control of it.
return Effect.game {
    when = "ignition",
    actions = {
        Action.choose_cards { cards = { controller = "opponent", zone = "monster", face = "up" } },
        Action.destroy { cards = "chosen_cards", only_if = { card = "chosen_cards", is = { attribute = "dark" } } },
        Action.take_control { cards = "chosen_cards", only_if = { card = "chosen_cards", is_not = { attribute = "dark" } } }
    }
}
```

```lua
-- Once per turn: target 1 monster of your opponent; this card gains half its ATK, and that monster loses all of it.
return Effect.game {
    when = "ignition",
    actions = {
        Action.choose_cards { cards = { controller = "opponent", zone = "monster", face = "up" } },
        Action.atk { cards = "this_card", amount = { of = "chosen_cards", stat = "atk", percent = 50 } },
        Action.atk { cards = "chosen_cards", set = 0 }
    }
}
```

### `Action.life_points`

Sets, doubles or halves the life points of a player. It is neither damage nor a gain.

```text
Action.life_points { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Whose.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `set` | integer, 0 to 10000 |  | They become this. Or a table with `of` and `stat`. |
| `double` | boolean | `false` | Doubled. |
| `half` | boolean | `false` | Halved, rounded up. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Exactly one of `set`, `double` and `half`. A result of 0 changes nothing.

```lua
-- When it is Normal Summoned: your opponent's life points are halved.
return Effect.game {
    when = "normal_summon",
    actions = {
        Action.life_points { player = "opponent", half = true }
    }
}
```

### `Action.change_damage`

Changes the damage a player takes: as long as the card is face-up, or until the end of the turn.

```text
Action.change_damage { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Whose.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `change` | one of the values | **required** | What becomes of it.<br>`"none"`: there is none.<br>`"half"`: half of it, rounded up.<br>`"double"`: twice as much.<br>`"reflect"`: the other player takes it.<br>`"turn"`: damage is gained as life points, and a gain is damage. Not for `change_battle_damage`. |
| `damage` | one of the values |  | Which damage. Without it, all.<br>`"battle"`: battle damage.<br>`"effects"`: effect damage.<br>`"gained"`: not damage: the life points the player gains. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- As long as it is face-up: you take half the effect damage.
return Effect.game {
    when = "always",
    actions = {
        Action.change_damage { damage = "effects", change = "half" }
    }
}
```

### `Action.more_normal_summons`

A player can Normal Summon or Set more often: in each turn, or in this one.

```text
Action.more_normal_summons { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Whose.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `amount` | integer, 1 to 5 | `1` | How many times more. |
| `which` | table |  | Only for these monsters. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When it is Summoned: you can Normal Summon 1 more time this turn.
return Effect.game {
    when = "summon",
    actions = {
        Action.more_normal_summons { amount = 1 }
    }
}
```

### `Action.hand_limit`

How many cards a player keeps at the end of the turn, as long as the card is face-up.

```text
Action.hand_limit { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Whose.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `amount` | integer, 0 to 60 | `7` | Cards. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only with `when = "always"`.

```lua
-- As long as it is face-up: you can keep 10 cards.
return Effect.game {
    when = "always",
    actions = {
        Action.hand_limit { amount = 10 }
    }
}
```

### `Action.draw_more`

A player draws more cards in the Draw Phase, as long as the card is face-up.

```text
Action.draw_more { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Whose.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `amount` | integer, 1 to 5 | `1` | Cards more. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only with `when = "always"`.

```lua
-- As long as it is face-up: you draw 2 cards in your Draw Phase.
return Effect.game {
    when = "always",
    actions = {
        Action.draw_more { amount = 1 }
    }
}
```

### `Action.win`

A player wins the duel.

```text
Action.win { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Whose.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- When it is Summoned, if it has 3000 or more ATK: you win the duel.
return Effect.game {
    when = "summon",
    condition = { card = "this_card", is = { atk_min = 3000 } },
    actions = {
        Action.win {}
    }
}
```

### `Action.union_equip`

Equips this Union monster to a monster, or Special Summons it if it is equipped.

```text
Action.union_equip { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- For a monster with the ability `union` in its `card.toml`, with `when = "ignition"`, as the only action.
- While it is equipped its effects with `when = "equipped"` work on that monster, and it is destroyed in battle instead of it.

```lua
-- Once per turn: equip this card to one of your monsters, or Special Summon it if it is equipped.
return Effect.game {
    when = "ignition",
    actions = {
        Action.union_equip { cards = { controller = "self", zone = "monster", choose = 1 } }
    }
}
```

### `Action.equip_this_card`

Equips this Equip Spell to a monster of the field, or to one it Special Summons from the Graveyard.

```text
Action.equip_this_card { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which monster: a table with the fields of [cards](#cards). `zone` is `monster` or `graveyard`.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `position` | one of the values |  | How the monster of the Graveyard comes. Without it the player chooses.<br>`"defense"`: face-up Defense Position.<br>`"face_down"`: face-down Defense Position. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- For an Equip Spell with `when = "activate"`, as the first action. Without such an effect it can be equipped to any face-up monster.
- When there is no monster for it any more, the card goes to the Graveyard and the next actions do not happen.

```lua
-- When you activate it: pay 800 LP; Special Summon 1 monster from your Graveyard and equip it with this card.
return Effect.game {
    when = "activate",
    cost = { life_points = 800 },
    actions = {
        Action.equip_this_card { cards = { controller = "self", zone = "graveyard", choose = 1, type = "monster" } }
    }
}
```

### `Action.change_battle_damage`

Changes the battle damage of a monster.

```text
Action.change_battle_damage { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `change` | one of the values | **required** | What becomes of it.<br>`"none"`: there is none.<br>`"half"`: half of it, rounded up.<br>`"double"`: twice as much.<br>`"reflect"`: the other player takes it.<br>`"turn"`: damage is gained as life points, and a gain is damage. Not for `change_battle_damage`. |
| `whose` | one of the values | `"inflicts"` | Which damage.<br>`"inflicts"`: what the monster inflicts.<br>`"takes"`: what its controller takes from its battles. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- With `when = "always"` or `"equipped"`.

```lua
-- As long as it is face-up: the opponent takes the battle damage you would take from the battles of this card.
return Effect.game {
    when = "always",
    actions = {
        Action.change_battle_damage { cards = "this_card", whose = "takes", change = "reflect" }
    }
}
```

### `Action.attack_cost`

The controller of a monster has to pay to attack with it.

```text
Action.attack_cost { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `amount` | integer, 1 to 10000 | `500` | Life points. |
| `tribute` | boolean | `false` | Another monster is Tributed instead of paying life points. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- With `when = "always"` or `"equipped"`.
- Who cannot pay cannot attack with it. More of them add up; one monster is Tributed at most.

```lua
-- As long as it is face-up: to attack with this card you have to pay 1000 LP.
return Effect.game {
    when = "always",
    actions = {
        Action.attack_cost { cards = "this_card", amount = 1000 }
    }
}
```

### `Action.limit_use`

What a monster can be Tributed or used for.

```text
Action.limit_use { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `uses` | one of the values | **required** | One use, or a list.<br>`"tribute_summon"`: a Tribute for a Tribute Summon.<br>`"cost"`: a Tribute for a cost or an effect.<br>`"ritual_summon"`: a material of a Ritual Summon.<br>`"fusion_summon"`: a material of a Fusion Summon. |
| `which` | table |  | The cards it can be used for: the monster that is Summoned, and for `cost` the card whose cost or effect asks for a Tribute. Without it, any card. |
| `never` | boolean | `false` | It cannot be used for them, instead of only for them. |
| `nothing_else` | boolean | `false` | It cannot be used for the uses that are not in the list. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- With `when = "always"` or `"equipped"`.
- It needs `which`, `never` or `nothing_else`; `never` and `nothing_else` do not go together.
- Only a face-up monster has it: a face-down one can be used for anything.

```lua
-- It can be Tributed only for the Tribute Summon of a Dragon.
return Effect.game {
    when = "always",
    actions = {
        Action.limit_use { cards = "this_card", uses = "tribute_summon", which = { race = "dragon" }, nothing_else = true }
    }
}
```

### `Action.change_attack_target`

The attack goes on against another monster of the same player.

```text
Action.change_attack_target { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- For `on_attack`, `another_attacks` and `attacked`.

```lua
-- When another monster attacks: it attacks 1 of your monsters of your choice instead.
return Effect.game {
    when = "another_attacks",
    turn = "opponent",
    actions = {
        Action.change_attack_target { cards = { controller = "self", zone = "monster", choose = 1 } }
    }
}
```

### `Action.make_attack_direct`

The attack becomes a direct attack.

```text
Action.make_attack_direct { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- For `on_attack`, `another_attacks` and `attacked`.

```lua
-- When it is attacked: the attack becomes a direct attack.
return Effect.game {
    when = "attacked",
    actions = {
        Action.make_attack_direct {}
    }
}
```

### `Action.immune`

Cards are unaffected by the effects of some cards.

```text
Action.immune { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `against` | table |  | By which cards. Without it, by all. |
| `except` | table |  | By all cards but these: then `against` has only `controller`. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- With `when = "always"` or `"equipped"`.

```lua
-- As long as it is face-up: this card is unaffected by the Traps of your opponent.
return Effect.game {
    when = "always",
    actions = {
        Action.immune { cards = "this_card", against = { controller = "opponent", type = "trap" } }
    }
}
```

### `Action.banish_instead`

The cards a player owns are banished instead of going to the Graveyard.

```text
Action.banish_instead { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Whose.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only with `when = "always"`.

```lua
-- The cards of your opponent are banished instead of going to the Graveyard.
return Effect.game {
    when = "always",
    actions = {
        Action.banish_instead { player = "opponent" }
    }
}
```

### `Action.discard`

Discards cards of the hand when the effect resolves.

```text
Action.discard { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- You choose, also from the hand of the opponent, unless `chosen_by` says `"opponent"`.
- To pay with cards of the hand use `cost`.

```lua
-- Draw 2 cards, then discard 1.
return Effect.game {
    when = "activate",
    actions = {
        Action.draw { amount = 2 },
        Action.discard { cards = { controller = "self", zone = "hand", choose = 1 } }
    }
}
```

### `Action.destroy_itself`

This card is destroyed as soon as the condition of the effect is met.

```text
Action.destroy_itself { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only for `when = "always"`.
- Of several cards that cannot be there together the one that came last goes first.
- It does not start a Chain, and it waits while the damage of a battle is calculated.

```lua
-- As long as it is there, if there is no Field Spell: this card is destroyed.
return Effect.game {
    when = "always",
    condition = { cards = { controller = "any", zone = "spelltrap", type = "spell", icons = "field", face = "up" }, at_most = 0 },
    actions = { Action.destroy_itself {} }
}
```

### `Action.pay_life_points`

You pay life points as a part of the effect, not as its cost.

```text
Action.pay_life_points { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `amount` | integer, 1 to 10000 | `500` | How many. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- It can happen only while you have more life points than that. What follows can have `if_did`.
- To pay for the activation use `cost`.

```lua
-- In your Standby Phase: pay 500 life points or destroy this card.
return Effect.game {
    when = "standby",
    choose_one = true,
    actions = {
        Action.pay_life_points { amount = 500 },
        Action.destroy { cards = "this_card" }
    }
}
```

### `Action.reveal`

Shows cards to both players: of a hand, a Deck or an extra deck, or Set ones on the field.

```text
Action.reveal { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- The cards stay where they are; a Deck is shuffled at the end, if no action before has put its cards elsewhere. The actions after this one know them as `"chosen_cards"`, and find them with `compared = { with = "revealed_cards" }`.

```lua
-- Reveal 1 random card of your opponent's hand; if it is a monster, 900 damage.
return Effect.game {
    when = "activate",
    actions = {
        Action.reveal { cards = { controller = "opponent", zone = "hand", random = 1 } },
        Action.damage { player = "opponent", amount = 900, only_if = { card = "chosen_cards", is = { type = "monster" } } }
    }
}
```

### `Action.declare`

A player declares something. Other actions and effects of the card ask for it.

```text
Action.declare { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Who.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `what` | one of the values | **required** | What.<br>`"race"`: a Type.<br>`"attribute"`: an attribute.<br>`"level"`: a Level.<br>`"kind"`: monster, Spell or Trap.<br>`"name"`: the name of a card. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- A filter finds cards that are what was declared with `compared = { with = "declared" }`.
- It is kept while the card is on the field; an effect that declares again starts anew. Two declarations of the same kind in one effect: a card needs one of them. Of different kinds: all of them.
- The computer declares what most cards of its opponent have, first the monsters on the field.

```lua
-- Declare a Type at the activation. A second effect of the card gives it to all monsters.
return Effect.game {
    when = "activate",
    actions = { Action.declare { what = "race" } }
}
```

### `Action.reveal_top_cards`

Shows the top cards of a Deck to both players.

```text
Action.reveal_top_cards { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"self"` | Whose Deck.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `amount` | integer, 1 to 60 | `1` | How many. With `which`, how many that fit. |
| `per` | table, or one of the values |  | The amount is for each of these.<br>`"counters"`: the counters on this card; `{ counters = "venom" }` for another kind.<br>`"paid_cards"`: the cards that paid the cost.<br>`"chosen_cards"`: the cards the actions before took.<br>`"die"`: the result of `luck = { die = N }`.<br>`"chain_link"`: the number of its link in the chain.<br>`"used_cards"`: the cards used for the Summon of this card. Only some: `{ used_cards = { race = "dragon" } }`. |
| `which` | table |  | One card after the other, until so many fit. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- The cards stay on top of the Deck until an action takes them. `"chosen_cards"` are those that fit.

```lua
-- Reveal cards until there is a monster; Special Summon it, the others go to the Graveyard.
local shown = { with = "revealed_cards" }
return Effect.game {
    when = "activate",
    actions = {
        Action.reveal_top_cards { which = { type = "monster" } },
        Action.special_summon { cards = { controller = "self", zone = "deck", all = true, type = "monster", compared = shown } },
        Action.send_to_graveyard { cards = { controller = "self", zone = "deck", all = true, compared = shown } }
    }
}
```

### `Action.reveal_hand`

As long as the card is face-up, a player plays with the hand revealed.

```text
Action.reveal_hand { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `player` | one of the values | `"opponent"` | Whose hand.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only for `always`.

```lua
return Effect.game {
    when = "always",
    actions = { Action.reveal_hand { player = "opponent" } }
}
```

### `Action.change_tributes`

A monster can be Normal Summoned with other Tributes.

```text
Action.change_tributes { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table |  | Monsters of a hand, with `all = true`. Without it, the card itself while it is in the hand. |
| `amount` | integer, 0 to 3 |  | How many Tributes. |
| `fewer` | integer, 1 to 3 |  | Instead of `amount`: so many fewer than its Level asks for. |
| `tributes` | table |  | Only these monsters as Tributes. |
| `instead` | boolean | `false` | Only in this way, not with the usual Tributes. |
| `no_set` | boolean | `false` | Not to Set it. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only for `when = "always"`. For the card itself the condition of the effect is asked while it is in the hand.
- With several ways the game asks which one, with `text` as the question.

```lua
-- You can Normal Summon it with 1 Tribute if that is a Beast-Warrior.
return Effect.game {
    when = "always",
    actions = { Action.change_tributes { amount = 1, tributes = { race = "beast-warrior" } } }
}
```

### `Action.two_tributes`

The monster counts as 2 Tributes.

```text
Action.two_tributes { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `monsters` | table |  | Only for the Tribute Summon of these monsters. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only for `when = "always"`. For any monster there is the rule `"two_tributes"` too.

```lua
-- It counts as 2 Tributes for a Dragon.
return Effect.game {
    when = "always",
    actions = { Action.two_tributes { monsters = { race = "dragon" } } }
}
```

### `Action.becomes_monster`

This Continuous Trap is Special Summoned as an Effect Monster with these values. It is still a Trap.

```text
Action.becomes_monster { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `race` | one of the values | `"fiend"` | Its type. `"dragon"`, `"zombie"`, `"fiend"`, `"pyro"`, `"sea-serpent"`, `"rock"`, `"machine"`, `"fish"`, `"dinosaur"`, `"insect"`, `"beast"`, `"beast-warrior"`, `"plant"`, `"aqua"`, `"warrior"`, `"winged-beast"`, `"fairy"`, `"spellcaster"`, `"thunder"`, `"reptile"`.<br>`"divine-beast"`: the one of the Egyptian Gods. |
| `attribute` | one of the values | `"dark"` | Its attribute. `"light"`, `"dark"`, `"water"`, `"fire"`, `"earth"`, `"wind"`, `"divine"`. |
| `level` | integer, 1 to 12 | `1` | Its Level. |
| `atk` | integer, 0 to 10000 | `0` | Its ATK. |
| `def` | integer, 0 to 10000 | `0` | Its DEF. |
| `position` | one of the values |  | Without it, Attack Position.<br>`"defense"`: face-up Defense Position. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only for a Continuous Trap.

```lua
return Effect.game {
    when = "activate",
    actions = { Action.becomes_monster { race = "rock", attribute = "earth", level = 4, atk = 0, def = 2000, position = "defense" } }
}
```

### `Action.comes`

The card is Special Summoned by its own way.

```text
Action.comes { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `to` | one of the values | `"self"` | Whose field it comes to.<br>`"self"`: you.<br>`"opponent"`: your opponent.<br>`"both"`: each player. |
| `no_normal_summon` | boolean | `false` | You cannot do it after a Normal Summon or Set, and there is none in the rest of the turn. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only for `own_summon`, and alone there.

```lua
-- Its own way: banish a face-up Spell you control. It comes to your opponent's field.
return Effect.game {
    when = "own_summon",
    cost = { move = 1, controller = "self", from = "spelltrap", to = "banished", which = { type = "spell", face = "up" } },
    actions = {
        Action.comes { to = "opponent" }
    }
}
```

### `Action.summon_only_if`

The card can be Summoned only when the condition of the effect is met.

```text
Action.summon_only_if { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `summons` | one of the values |  | Which Summons: one, or a list. Without it, both.<br>`"normal_summon"`: normal Summon, or Set.<br>`"special_summon"`: special Summon. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- Only for `when = "always"`. It holds wherever the card is.

```lua
-- It can be Summoned only while you control a LIGHT monster.
return Effect.game {
    when = "always",
    condition = { cards = { controller = "self", zone = "monster", attribute = "light", face = "up" }, at_least = 1 },
    actions = { Action.summon_only_if {} }
}
```

### `Action.place_on_field`

Puts Spells and Traps on your field without activating them.

```text
Action.place_on_field { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `face` | one of the values | `"down"` | `"up"` is only for Continuous and Field cards. `"up"`, `"down"`. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- A Trap that is Set cannot be activated in the same turn.

```lua
-- Set 1 Trap from your Deck.
return Effect.game {
    when = "activate",
    actions = {
        Action.place_on_field { cards = { controller = "self", zone = "deck", choose = 1, type = "trap" } }
    }
}
```

### `Action.attack_again`

A monster that has attacked can attack once more in this turn.

```text
Action.attack_again { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- It only reaches a monster that has attacked.

```lua
-- When it destroys a monster by battle: it can attack once more, once per turn.
return Effect.game {
    when = "destroys",
    condition = { happened = "attacked", who = "this_card", at_most = 1 },
    actions = { Action.attack_again { cards = "this_card" } }
}
```

### `Action.swap_atk_def`

Exchanges the ATK and DEF of a monster, as they are now.

```text
Action.swap_atk_def { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `lasts` | one of the values |  | Without it, until the end of the turn.<br>`"next_turn"`: until the end of the next turn.<br>`"while_on_field"`: as long as the monster is on the field. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- Once per turn: exchange the ATK and DEF of 1 monster.
return Effect.game {
    when = "ignition",
    actions = { Action.swap_atk_def { cards = { zone = "monster", face = "up" } } }
}
```

### `Action.move_to_another_zone`

Moves a card to the next free zone of the same field.

```text
Action.move_to_another_zone { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `cards` | table, or one of the values | **required** | Which cards: a table with the fields of [cards](#cards), or a card the effect knows already.<br>`"this_card"`: the card itself.<br>`"event_card"`: the attacking monster, the Summoned one, the Spell that resolved, the other card something happened to; for what happened to this card: the card that did it.<br>`"equipped_monster"`: the monster this Equip Spell is on, or was on until it left the field.<br>`"other_card"`: the other card of an event: the monster that is attacked, the one it battles, the card that did it to the one that is gone.<br>`"used_cards"`: the cards used for its Summon, where they are now: for `return_to_hand`, `return_to_deck`, `special_summon`, `banish`.<br>`"chosen_cards"`: the cards the last action before that chose cards has taken. |
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

- One card for each action.

```lua
-- Move 1 monster of your opponent.
return Effect.game {
    when = "activate",
    actions = {
        Action.move_to_another_zone { cards = { controller = "opponent", zone = "monster", choose = 1 } }
    }
}
```

### `Action.nothing`

The effect is only its cost.

```text
Action.nothing { ... } -> Action
```

| Field | Type | Default | |
|---|---|---|---|
| `if_did` | boolean | `false` | Only if the action before this one did something. |
| `if_possible` | boolean | `false` | The effect can be used when this action is not possible. |
| `results` | integer, 0 to 6 |  | With `luck = { coins = N }` or `luck = { each_result = true }`: only with this result, or a list of them. Of coins it is the number of heads, from 0. Without it, always. |
| `only_if` | table |  | Only if a card is, or is not, something. |
| `text` | text |  | The question of the game when `choose_one` offers this action. |

```lua
-- In your End Phase: discard 1 card.
return Effect.game {
    when = "end_phase",
    cost = { discard = 1 },
    actions = {
        Action.nothing {}
    }
}
```

## Choosing cards

Which cards an effect acts on. A `target` is chosen when the effect is activated and the opponent can answer knowing it; a `pick` is chosen when the effect resolves.

### Filters

`Target.select`, `Target.all`, `Material` and `ctx:count` take these fields. A card fits when all the written ones hold.

| Field | Type | Default | |
|---|---|---|---|
| `type` | one of the values |  | Kind of card. `"monster"`, `"spell"`, `"trap"`. |
| `race` | one of the values |  | Type of the monster. `"dragon"`, `"zombie"`, `"fiend"`, `"pyro"`, `"sea-serpent"`, `"rock"`, `"machine"`, `"fish"`, `"dinosaur"`, `"insect"`, `"beast"`, `"beast-warrior"`, `"plant"`, `"aqua"`, `"warrior"`, `"winged-beast"`, `"fairy"`, `"spellcaster"`, `"thunder"`, `"reptile"`.<br>`"divine-beast"`: the one of the Egyptian Gods. |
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
| `name` | one of the values | **required** | Which rule. `"cannot_attack"`, `"cannot_change_position"`, `"not_destroyed_by_battle"`, `"not_destroyed_by_effects"`, `"unaffected_by_spells"`, `"unaffected_by_traps"`.<br>`"not_targeted"`: by effects of the opponent. A `pick` still reaches it.<br>`"direct_attack"`: it can attack past monsters.<br>`"two_attacks"`: in each Battle Phase.<br>`"piercing"`: damage through a monster in Defense Position.<br>`"no_battle_damage"`: you take none from its battles.<br>`"not_tributed_for_summon"`: for the Tribute Summon of another monster.<br>`"not_tributed"`: neither for a Tribute Summon, nor for a Ritual Summon, nor as a cost. An effect that costs this card cannot be used.<br>`"not_banished"`: from the field.<br>`"cannot_change_control"`: in the game itself: in this engine nothing changes control yet.<br>`"not_destroyed_by_battle_once"`: the first time in each turn. In the original game only.<br>`"not_destroyed_by_effects_once"`: the first time in each turn. In the original game only.<br>`"not_destroyed_once"`: the first time in each turn, by a battle or an effect. In the original game only.<br>`"counter_instead"`: as long as it has counters. In the original game only.<br>`"not_attacked"`: when all your monsters have it the opponent attacks directly. In the original game only.<br>`"attacked_first"`: monsters the opponent's attacks have to go to. In the original game only.<br>`"two_tributes"`: for the Tribute Summon of any monster. In the original game only.<br>`"attacks_all"`: every monster of the opponent once in each Battle Phase. In the original game only.<br>`"attacks_in_defense"`: with its ATK. In the original game only.<br>`"must_attack"`: the Battle Phase does not end while it can. In the original game only.<br>`"unaffected_by_monsters"`: by the effects of other monsters, those that are activated and those that hold all the time. In the original game only.<br>`"unaffected_by_opponent"`: by the effects of the opponent's cards, those that are activated and those that hold all the time. In the original game only.<br>`"banished_when_leaves"`: instead of going to the Graveyard, the hand or the Deck. In the original game only.<br>`"negates_destroyed"`: the effects of the monsters it destroys by battle are negated. In the original game only.<br>`"summon_unanswered"`: no other card can be activated when it is Summoned, and nothing negates the Summon. In the original game only. |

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
| `when` | one of the values |  | Only under this condition.<br>`"no_own_monsters"`: you control none.<br>`"only_opponent_monsters"`: the opponent has one and you have none.<br>`"toon_world"`: you control Toon World. Only in the game itself. |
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
| `substitutes` | boolean | `false` | A monster of the game that can stand for a Fusion Material, as King of the Swamp, can take the place of one material that is named (`named` or `original`). The others have to be the right ones. |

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

One material, or several of the same kind. Its type, attribute and archetype can each be a list, of which one is enough.

```text
Material { ... } -> Material
```

| Field | Type | Default | |
|---|---|---|---|
| `count` | integer, 1 to 5 | `1` | How many of them. |
| `zone` | one of the values |  | `Summon.special` only: where it comes from. Without it, any of the three. `"hand"`, `"graveyard"`.<br>`"monster"`: your field. |
| `original` | integer, 4000 to 6957 |  | A card of the original game, by its number. It works in the game only; in this engine nothing fits. |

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
