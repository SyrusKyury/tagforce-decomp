# Writing a card

A card is a folder with a `card.toml` and, when it does something, one file per effect or summon. Nothing else has to be registered.
The folder [duel/catalog/fixtures/cards](../../duel/catalog/fixtures/cards) has a working example of every feature below.

```sh
python3 duel/catalog/check/check_cards.py MY_CARDS --duels 50 --output my.tfcards
```

This checks the folders, loads every script in the engine, plays random duels with the cards and writes the catalog file. It names the
file and the line of a mistake.

## In the browser

The page `demo/cards.html` of the project site is a card editor. It writes `card.toml` from fields and the scripts from choices (when,
what happens, cost), shows what the engine says about the card while you type, converts other pictures to PNG, and downloads the cards as
a `.zip` of ordinary card folders. A script made from choices begins with a line `-- editor:`; changing the script by hand turns it into
plain text in the editor, and everything on this page can be used.

It also takes the same folders as a patch, with nothing to install: a `.zip` of card folders, one
folder, or a `.tfcards` file. It lists what is wrong, shows the cards with their pictures, keeps the patch in that browser and plays test
duels between two computer players. A patch can be switched off or removed; when two have a card with the same `id`, the lower one in the
list wins. Adding a file with the name of an existing patch replaces it. The same
`.zip` can be installed in the original game's port: [Cards of your own in the game](../game-cards.md) says what works there.

## The picture

One file per card, `artwork.png` or `artwork.jpg` (lower case), next to `card.toml`. At most 8 MB and 8192 pixels per side; no GIF, WebP or
animated PNG. It is optional and never changes what the card does. Two `artwork` files make the whole card invalid. The `.tfcards` file
does not contain pictures: share the `.zip` when they matter.

## card.toml

`id`, `name`, `type` (`monster`, `spell`, `trap`) are required; `description` is display text. A monster also needs `race`, `attribute`,
`level`, `atk`, `def`. ATK or DEF may be `"?"` when an effect on `ThisCard` computes it. `abilities` with `"fusion"` puts a monster in the
extra deck, `"ritual"` makes it a ritual monster. `subtype` is `continuous`, `equip`, `field`, `quick-play`, `ritual` or `counter`.
`archetypes` are free names, at most 32 different ones in a catalog.

```toml
[summon]
normal = false          # no ordinary summon and no set
special = "restricted"  # effects may summon it only after a proper first summon
```

## Files

| File | Returns |
|---|---|
| `effect-KEY.lua` | one `Effect`. KEY starts with a lower case letter: `effect-1.lua` is ignored |
| `summon-KEY.lua` | one `Summon` |
| `artwork.png` or `artwork.jpg` | nothing: the picture, see above |

A card has at most 4 effects and 2 continuous effects.

## How a monster is Summoned

| Way | When | What it needs | In the card |
|---|---|---|---|
| Normal Summon | once per turn, own main phase, from the hand | level 1 to 4 nothing, 5 or 6 one Tribute, 7 and more two | nothing: every monster of the main deck |
| Set | instead of the Normal Summon, face-down in defense | the same Tributes | the same |
| Flip Summon | own main phase, not in the turn it was Set or changed position | a face-down monster | the same |
| Special Summon by an effect | when the effect says so; does not use up the Normal Summon | a free zone | the effect: `ctx:special_summon` |
| Its own way | own main phase, from the hand, any number of times | the materials of the card | `summon-KEY.lua` with `Summon.special` |
| Fusion Summon | when a card with `Effect.activate { summon = "fusion" }` resolves | the materials, from the hand or the own field; the monster waits in the extra deck | `abilities = ["fusion"]` and `Summon.fusion` |
| Contact fusion | own main phase, from the extra deck, without another card | the same materials, all on the own field | also `Summon.contact_fusion` |
| Ritual Summon | when a card with `Effect.activate { summon = "ritual" }` resolves | the monster in the hand; Tributes of the hand or the own field with at least its level in total | `abilities = ["ritual"]` |

With a full field at least one Tribute or material must come from the own field. The materials are chosen one by one, and only cards that
still lead to a complete set are offered.

What `[summon]` in `card.toml` takes away:

| | Normal Summon and Set | Special Summon by effects |
|---|---|---|
| nothing written | yes | yes |
| `normal = false` | no | yes |
| `special = "restricted"` | no | only after the monster has been Summoned properly once: in its own way, by Fusion or by Ritual |

A Fusion or Ritual Monster is always restricted.

```lua
-- summon-special.lua: from the hand, by banishing 1 FIRE and 1 EARTH monster of the own Graveyard
return Summon.special {
    from = "hand",                                     -- the only place supported
    materials = {
        Material { attribute = "fire", zone = "graveyard" },
        Material { attribute = "earth", zone = "graveyard" }
    },
    consume = "banish"
}

-- summon-fusion.lua
return Summon.fusion {
    materials = { Material.named("lab.sky-dragon"), Material { race = "dragon" } }
}

-- summon-contact.lua, beside summon-fusion.lua
return Summon.contact_fusion { recipe = "fusion", consume = "shuffle_into_deck", counts_as = "special" }
```

- `materials`: 1 to 5. A `Material` takes `count` (1 to 5, at most 5 cards in all), `archetype` (a name that at
  least one loaded card has in `archetypes`), `race`, `attribute`, `level`, `level_min`, `level_max`,
  `named` (the id of a card), `original` (the number of a card of the original game, 4000 to 6956; it works only in the
  [game](../game-cards.md), this engine has none of those cards) and, in `Summon.special` only, `zone`: `"hand"`, `"monster"` (the own field) or `"graveyard"`; without it any of the three.
- `consume`: `"send_to_graveyard"`, `"banish"`, `"shuffle_into_deck"`. Fusion materials always go to the Graveyard.
- One recipe per card: a card has `Summon.special` or `Summon.fusion`, not both.
- `when`, in `Summon.special` only: `"no_own_monsters"` (you control none) or `"only_opponent_monsters"` (your opponent has one and you
  have none). With it `materials` may be left out: `return Summon.special { when = "only_opponent_monsters" }`.
- Not possible yet: a way that costs life points, from the Graveyard or the deck,
  `special = "exclusive"` and `"forbidden"` of the [specification](TF1-Duel-Engine-Specification.md) §7.3.

The numbers of Tributes are those of the original game's code (`duel_08827DA4`). In the editor all this is the section *How it is Summoned*.

The editor shows the card as it will look, with frames and icons of our own. *Frames and icons of your game* takes a PNG of the game's card
frames (1017 × 303) that you have: it is used in your browser only and is never part of this project.

## Effects

| Constructor | Use | Own fields |
|---|---|---|
| `Effect.activate` | what a Spell or Trap card does; its timing follows from `type` and `subtype` | `when`, `summon` |
| `Effect.ignition` | in the own main phase | `zone` |
| `Effect.quick` | monster effect at any time | `zone`, `when` |
| `Effect.trigger` | after an event | `on`, `observe`, `by`, `optional`, `zone`, `phase`, `turn` |
| `Effect.continuous` | while the card is face up on the field | `target`, `apply` |
| `Effect.replacement` | cards go elsewhere | `controller`, `from`, `to` |

The first four also take `cost`, `limit`, `target`, `pick`, `condition` and `resolve`.

- `zone`: `"field"` (default), `"hand"`, `"graveyard"`. `when`: `"opponent_attacks"`, `"opponent_summons"`, `"opponent_activates"`.
- `on`: `summon`, `normal_summon`, `flip_summon`, `special_summon`, `flipped`, `destroyed`, `discarded`, `sent_to_graveyard`,
  `attack_declared`, `phase_start`. `observe`: `"self"` (default), `"other"`, `"any"`. `by`: `"battle"`, `"effect"`, `"cost"`.
  `phase_start` takes `phase` (`draw`, `standby`, `main1`, `battle`, `main2`, `end`) and `turn` (`own`, `opponent`, `any`).
  A trigger is mandatory unless `optional = true`. It answers once per window, whatever happened at the same time.
- `cost`: `Cost.life_points(n)`, `Cost.discard(n)`, `Cost.tribute(n)`, `Cost.this_card()`, `Cost.all { ... }`. The last life point is never paid.
- `limit = Limit.once_per_turn()`.
- `target` is chosen at activation, `pick` when the effect resolves. Both are `Target.select { controller, zone, count, ... }`; `target` also
  accepts `Target.attacker()` and `Target.summoned()`. Hands and decks can only be picked from. `keep = "remaining"` lets the effect go on
  with the targets that are left. A card meant for `ctx:special_summon` needs `summonable = true`.
- Filters, also for `Target.all` and `ctx:count`: `type`, `race`, `attribute`, `level`, `level_min`, `level_max`, `atk_min`, `atk_max`,
  `archetype`, `named`, `face`, `position`, `other`.
- `summon = "fusion"` or `"ritual"` replaces `target`, `pick` and `resolve`: the player chooses the monster and its materials.

`apply` of a continuous effect is one or more of `Status.atk(n)`, `Status.def(n)`, `Status.rule(name)`; `n` may be a function of `ctx`.
Its `target` is `ThisCard` (default), `EquippedCard` or `Target.all { controller = "self" }`. Rules: `cannot_attack`, `cannot_change_position`,
`not_targeted`, `not_destroyed_by_battle`, `not_destroyed_by_effects`, `unaffected_by_spells`, `unaffected_by_traps`, `direct_attack`,
`two_attacks`, `piercing`, `no_battle_damage`.

## Functions

`condition(ctx, event)` returns true or false. `resolve(ctx, event, targets, picks)` calls operations of `ctx`:

`gain_lp(side, n)`, `lose_lp(side, n)`, `damage(side, n)`, `draw(side, n)`, `destroy(cards)`, `banish(cards)`, `send_to_graveyard(cards)`,
`discard(cards)`, `return_to_hand(cards)`, `return_to_deck(cards)`, `special_summon(cards)`, `change_position(cards)`,
`destroy_monsters([side])`, `destroy_spells_and_traps([side])`, `negate()`,
`apply(cards, { Status.atk(n) }, { duration = Duration.end_of_turn() })`.

They read `ctx.controller`, `ctx.opponent`, `ctx.card`, `ctx.turn`, `ctx.turn_player`, `ctx:life_points(side)`, `ctx:count { owner, zone, ... }`,
`event.card`, `event.controller`. A set of cards has `first()`, `count()`, `#set` and `set[i]`. A card has `atk`, `def`, `base_atk`, `base_def`,
`level`, `race`, `attribute`, `zone`, `controller`, `position`, `face_up`, `is_monster`.

The operations are proposals: they run after the function has ended, in order, and all or none of them. A script that fails does nothing.
Scripts have no globals, no memory between calls, no random numbers and no clock. A function of a continuous effect reads `base_atk`, not
`atk`, and hidden cards can be counted but not looked at.

## Not possible yet

Unions, spirit, toon and gemini monsters; copying names or effects; negating a summon; changing or redirecting battle damage; must-attack and
attack target filters; statuses that last longer than the turn; random effects such as a coin toss; `ai.lua`.
