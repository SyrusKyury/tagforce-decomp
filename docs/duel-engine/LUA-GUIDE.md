# Lua for cards

A script says what one effect of a card does. You write *when* it works, *what it costs*, *which cards* it acts on and *what happens*; the engine
does the rest: asking the player, the chain, the rules. This guide is the way in. The [reference](LUA-REFERENCE.md) has every function.

## Before you start

> A script written by hand works in the **new duel engine** (the test duels of the card editor and `check_cards.py`) and in the **original game**,
> with [a few limits](../custom-card-primitives.md#scripts-written-by-hand-p22). *Try* in the card editor plays it in the engine of the original game. Nobody has played one in the finished game yet: if a card does
> nothing there, the browser's console says why.

| | Choices in the editor | Script written by hand |
|---|---|---|
| Test duels of the editor | yes | yes |
| The original game, in the browser or on the desktop | yes | yes, with limits |

You do not need to know Lua. Ten lines are enough for most cards, and every example here can be copied as it is.

## Your first script

1. Open the [card editor](https://syruskyury.github.io/tagforce-decomp/demo/cards.html), choose *New card* and give it a name.
2. Under *Effects* choose *Add an effect*, then *Edit the script*.
3. Replace the text with this:

<!-- card: monster -->
```lua
return Effect.trigger {
    on = "normal_summon",
    resolve = function(ctx)
        ctx:draw(ctx.controller, 1)
    end
}
```

It reads: *when this card is Normal Summoned, its player draws 1 card*. Under the preview you see *Ready*, or the line with a mistake.
Save the card and run the *Test duels*: they report every script that fails while it is played.

Now change something. Write a comma after `"normal_summon"` and start a new line: the editor suggests what can go there. Rest the pointer on a word to
read what it does. Ctrl+Space opens the suggestions at any time.

## What a script is made of

Each file returns **one** thing, and a card can have several files.

| The card says | You write |
|---|---|
| a Spell or Trap that does something when activated | [`Effect.activate`](#effectactivate) |
| "Once per turn: you can..." | [`Effect.ignition`](#effectignition) |
| "During either player's turn: ..." (monster) | [`Effect.quick`](#effectquick) |
| "When / each time ... happens: ..." | [`Effect.trigger`](#effecttrigger) |
| "Gains 500 ATK", "cannot be destroyed", "all Dragons..." | [`Effect.continuous`](#effectcontinuous) |
| Tokens, counters, a choice between actions | [`Effect.game`](#effectgame) |
| "Cards sent to the Graveyard are banished instead" | [`Effect.replacement`](#effectreplacement) |
| "You can Special Summon this card by..." | [`Summon.special`](#summonspecial) |
| "Monster A + monster B" | [`Summon.fusion`](#summonfusion) |

At most 4 effects and 2 `Effect.continuous` on a card. Files are called `effect-NAME.lua` and `summon-NAME.lua`, the name in small letters; the editor
does it for you.

## The effects of the editor

What you choose in the form becomes Lua too: open *Lua of this effect*, or *Edit the script* to change it. It is one [`Effect.game`](#effectgame), a list of
[actions](#actions-of-the-game) without functions:

<!-- card: monster -->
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

It can do things the functions of `ctx` cannot, such as Tokens, counters, changing a Level or negating an attack, and each action asks for its cards after the one
before has happened. The original game carries it out, and so do the test duels with its engine; those with the new engine only check that it is written well. Use `resolve` and `ctx` when the effect has to decide
something by itself.

## What happens when

| Moment | What runs | What it can do |
|---|---|---|
| the card is loaded | the whole file | say what the effect is. There is no duel yet |
| the player could use the effect | `condition(ctx, event)` | read, and return `true` or `false` |
| the effect is activated | nothing of yours | the player chooses the `target` and pays the `cost` |
| the effect resolves | the player chooses the `pick`, then `resolve(ctx, event, targets, picks)` | read, and act |
| at any time, for a continuous effect | the function in `Status.atk` or `Status.def` | read, and return a number |

Four rules follow from it, and explain most surprises:

- **Actions come after the function.** `ctx:destroy(targets)` puts the operation in a list. The next line still sees the monster on the field.
- **All or nothing.** If the script fails, none of its operations happens.
- **You act only on cards you were given**: `targets`, `picks` and `ctx.card`. `event.card` can be read, not changed.
- **A script remembers nothing.** There are no global variables, and no random numbers. Use `local`.

## Target or pick?

| | `target` | `pick` |
|---|---|---|
| chosen | when the effect is activated | when it resolves |
| the opponent can answer knowing the card | yes | no |
| a monster that is `not_targeted` | cannot be chosen | can be chosen |
| your hand and deck | not possible | possible |
| if the card is gone in the meantime | `keep` decides | it cannot happen |

On a real card "target 1 monster" is `target`; "add 1 monster from your deck" is `pick`.

## Recipes

### Search the deck when Summoned

<!-- card: monster -->
```lua
return Effect.trigger {
    on = "normal_summon",
    optional = true,
    pick = Target.select { controller = "self", zone = "deck", type = "monster", level_max = 4 },
    resolve = function(ctx, event, targets, picks)
        ctx:return_to_hand(picks)
    end
}
```

### Choose 2 cards, use what is left of them

<!-- card: spell normal -->
```lua
return Effect.activate {
    target = Target.select { controller = "opponent", zone = "spelltrap", count = 2, keep = "remaining" },
    resolve = function(ctx, event, targets)
        ctx:destroy(targets)
    end
}
```

### Stronger while you are behind

A function for a continuous effect may return 0.

<!-- card: monster -->
```lua
return Effect.continuous {
    apply = Status.atk(function(ctx)
        local mine = ctx:count { owner = "self", zone = "monster" }
        local theirs = ctx:count { owner = "opponent", zone = "monster" }
        if theirs > mine then
            return 800
        end
        return 0
    end)
}
```

### Something different in each case

<!-- card: spell normal -->
```lua
return Effect.activate {
    resolve = function(ctx)
        if ctx:life_points(ctx.controller) <= 2000 then
            ctx:gain_lp(ctx.controller, 2000)
        else
            ctx:damage(ctx.opponent, 800)
        end
    end
}
```

### Add up a value of several cards

<!-- card: spell normal -->
```lua
return Effect.activate {
    target = Target.select { controller = "self", zone = "graveyard", type = "monster", count = 3 },
    resolve = function(ctx, event, targets)
        local levels = 0
        for i = 1, #targets do
            levels = levels + targets[i].level
        end
        ctx:return_to_deck(targets)
        ctx:gain_lp(ctx.controller, 200 * levels)
    end
}
```

### Negate from the hand

<!-- card: monster -->
```lua
return Effect.quick {
    zone = "hand",
    when = "opponent_activates",
    cost = Cost.this_card(),
    resolve = function(ctx)
        ctx:negate()
    end
}
```

### A Continuous Spell that acts every turn

The card needs no `Effect.activate`: it is activated, stays, and this works while it is face-up.

<!-- card: spell continuous -->
```lua
return Effect.trigger {
    on = "phase_start",
    phase = "standby",
    turn = "own",
    resolve = function(ctx)
        ctx:gain_lp(ctx.controller, 500)
    end
}
```

### When something is sent to the Graveyard by an effect

<!-- card: monster -->
```lua
return Effect.trigger {
    on = "sent_to_graveyard",
    by = "effect",
    resolve = function(ctx)
        ctx:special_summon(ctx.card)
    end
}
```

### A price paid when the effect resolves

A `cost` is paid at activation, also if the effect is negated. For "then lose LP" act in `resolve`.

<!-- card: spell normal -->
```lua
return Effect.activate {
    target = Target.select { controller = "self", zone = "graveyard", type = "monster", summonable = true },
    resolve = function(ctx, event, targets)
        ctx:special_summon(targets)
        ctx:lose_lp(ctx.controller, 800)
    end
}
```

## When it does not work

The message begins with the file and the line: `effect-e1.lua:6:` is line 6.

| Message | Why | What to do |
|---|---|---|
| `'}' expected near ...` | a comma is missing at the end of the line before | every field but the last ends with a comma |
| `'end' expected` | a `function`, `if` or `for` is not closed | each needs its own `end` |
| `unknown field ...` | the name is not one of this function, or has a typo | see its table in the reference |
| `bad zone (one of: ...)` | the value is not one of the list | take one of those in the message |
| `needs a file with Effect.activate` | a Spell or Trap that leaves the field has no activation | return an `Effect.activate` |
| `the parts of the effect do not fit together` | for example `Target.attacker()` without `when = "opponent_attacks"`, a `target` in the hand, or `when` in a normal Spell | see the rules of the constructor and of `Target.select` |
| `no card has the id ...` | the card in `named` is not loaded | turn on its patch, check the `id` |
| `is allowed in resolve only` | an action in `condition` or in a continuous effect | move it to `resolve` |
| `scripts have no globals: use local ...` | a variable without `local` | write `local x = 1` |
| `a continuous effect reads base_atk` | `atk` depends on continuous effects, also on this one | use `base_atk` |
| `those cards are hidden` | a filter on a deck, or on the opponent's hand | count without a filter |
| the effect resolves and nothing happens | an action on `event.card` or on a card that was not chosen | choose it with `target` or `pick` |
| `budget` | a loop that never ends | check its condition |

If the effect is never offered: is there a card that fits `target` and `pick`? Can the cost be paid? Is a Trap Set since an earlier turn?

## Without the editor

A card is a folder with `card.toml` and its scripts: [Writing a card](CARD-AUTHORING.md) describes the folder. This checks all of them and plays with them:

```sh
python3 duel/catalog/check/check_cards.py MY_CARDS --duels 50
```
