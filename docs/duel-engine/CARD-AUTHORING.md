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
`level`, `atk`, `def`. ATK or DEF may be `"?"` when an effect on `ThisCard` computes it, or an `Effect.game` with `when = "always"` changes it. `abilities` with `"fusion"` puts a monster in the
extra deck, `"ritual"` makes it a ritual monster. `subtype` is `continuous`, `equip`, `field`, `quick-play`, `ritual` or `counter`.
`archetypes` are free names, at most 32 different ones in a catalog.
`token = true` makes a monster a Token: it is never in a deck, an effect puts it on the field ([how](../game-cards.md#tokens)).

`rarity` is `common`, `rare`, `super` or `ultra`, the four of the game, or `ultimate`, `secret` or `ghost`. It only colors the name: silver for rare, gold for ultra. The last three have their look in
the editor; the game keeps them and shows them as common cards for now.

`copies` is how many a deck can have, as in the list of forbidden and limited cards: `0` forbidden, `1` limited, `2` semi-limited. Without it, 3.
The deck editor of the game uses it; the test duels of the page put a forbidden card in the deck once.

`password` is the card's password for the password machine of the game: 8 digits as text, so that a leading 0 stays, and not `"00000000"`. `obtain = "found"` says that the
player has to find the card, in a booster pack or by password; without it he starts with 3 copies. A Token has neither.

`names` are the cards the text of the card names, at most eight: the `id` of a card, or the number of one of the game as text. Effects can look for them
([how](../related-cards.md#your-own-cards)).

```toml
[summon]
normal = false          # no ordinary summon and no set
special = "restricted"  # effects may summon it only after a proper first summon
```

## Booster packs

A pack for the shop of the [game](../game-cards.md#booster-packs-and-passwords) is `packs/FOLDER/pack.toml` in the same `.zip`. The duel engine here does not use it. The editor writes it: *New booster pack*.

```toml
id = "me.forest"
name = "Forest"
price = 150             # duel points, 0 to 65535
slots = 2               # cards in a pack, 1 to 10
message = "Smells of resin."
look = 17               # the pack of the game it looks like, 1 to 48

[[rarity]]              # odds of the best card of a pack; the others are common
name = "rare"
weight = 14

[[game_card]]           # a card of the game, by its number
number = 4010
rarity = "common"
```

Rarities are `common`, `rare`, `super-rare` and `ultra-rare`. A card of yours names the pack in its own `card.toml`:

```toml
[[distribution]]
pack = "me.forest"
rarity = "rare"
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

- `materials`: 1 to 5. A `Material` takes `count` (1 to 5, at most 5 cards in all), `archetype` (a name; the cards
  with it in `archetypes` fit, none if no loaded card has it), `race`, `attribute`, `level`, `level_min`, `level_max`,
  `named` (the id of a card), `original` (the number of a card of the original game, 4000 to 6956; it works only in the
  [game](../game-cards.md), this engine has none of those cards) and, in `Summon.special` only, `zone`: `"hand"`, `"monster"` (the own field) or `"graveyard"`; without it any of the three.
- `consume`: `"send_to_graveyard"`, `"banish"`, `"shuffle_into_deck"`. Fusion materials always go to the Graveyard.
- One recipe per card: a card has `Summon.special` or `Summon.fusion`, not both.
- `when`, in `Summon.special` only: `"no_own_monsters"` (you control none) or `"only_opponent_monsters"` (your opponent has one and you
  have none). With it `materials` may be left out: `return Summon.special { when = "only_opponent_monsters" }`.
- `[summon] special = "exclusive"` in `card.toml`, for a Fusion Monster only: no effect can Special Summon it, not even after a Fusion Summon. Its `Summon.contact_fusion` still works,
  and so do effects that ignore the Summoning conditions.
- Not possible yet: a way that costs life points, from the Graveyard or the deck, `special = "forbidden"` of the [specification](TF1-Duel-Engine-Specification.md) §7.3.

The numbers of Tributes are those of the original game's code (`duel_08827DA4`). In the editor all this is the section *How it is Summoned*.

The editor shows the card as it will look, with the frames and icons of the game (`duel/release/browser-solo/card_sheet.png`, © Konami,
ripped by Phongpon). Where the game has no icon for a choice it is one of [game-icons.net](https://game-icons.net) (CC BY 3.0): `choice_icons.json` there says which, and
`tools/choice_icons.py` draws them.

## Effects

What an effect does is a Lua script. The [guide](LUA-GUIDE.md) begins with the first script and has recipes; the [reference](LUA-REFERENCE.md) has every
function, its fields and values. Both are also one [page with search](https://syruskyury.github.io/tagforce-decomp/lua/).

The reference, the page and the suggestions of the editor are made from `duel/lua/api/lua_api.json`. A function or a value that is added to the
engine needs its entry there: `duel/lua/api/test_lua_api.py` compares the two and runs every example. Then `python3 duel/lua/api/lua_api.py md`
writes the reference again.

## Not possible yet

Unions, spirit, toon and gemini monsters; copying names or effects; negating a summon; changing or redirecting battle damage; must-attack and
attack target filters; statuses that last longer than the turn; random effects such as a coin toss; `ai.lua`.
