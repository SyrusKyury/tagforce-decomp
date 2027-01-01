# What the player wears

In the game: the PDA, *Style*. **Whole outfit** is a picture worn as it is: the original one, or that of a character of the first two pages of the duelists. **Your own** is a head with its hair and clothes; all heads go with all clothes. The hair has the ten palettes of the game and 15 colours more, the skin 8, the clothes 13; *As drawn* is that of the game. Colours need not be unlocked, and a whole outfit keeps its own. It is seen on the map, in events and as his portrait in a duel.

What is locked can be looked at there, with what it needs. Once unlocked it stays so. The save keeps it, and what he wears.

| | At the beginning |
|---|---|
| The original, all heads, Slifer Red | everybody has them |
| Ra Yellow | 10 duels won against Ra Yellow |
| Obelisk Blue, also that of the girls | Ra Yellow, and 20 duels won against Obelisk Blue |
| the characters of page 1 | the highest friendship with him |
| the characters of page 2 | 10 duels won against him |

## Changing it

*Styles* in the editor has all of them, with the author's disc as they look. Each can be open from the start, or have conditions of its own; *As the game has it* takes the changes back. In a patch:

```toml
id = "game.ra-yellow"        # styles/ra-yellow/style.toml; the ids are those of platform/web/ui/lib/styles.js
name = "Ra Yellow"           # only when it changes, up to 23 characters
open = false                 # true: everybody has it from the start
any = true                   # one of the conditions is enough
hint = "Win 3 duels"         # what the PDA says while it is locked, up to 63 characters

[[condition]]                # those of events (docs/events.md), without chance
is = "rank-won"
rank = "yellow"              # red, yellow, blue or teacher
least = 3
```

With two changes to one style the patch installed last holds. When a condition asks for something that is not installed the style stays locked, and the console says why.

## How

- `platform/web/ui/lib/styles.js` has the list and writes `styles.bin`; `platform/pc/styles.c` reads it, its first comment is the format. Without a patch the game uses `platform/pc/styles_default.h`, the same list: after a change run `node tests/game-styles/make.js`.
- `include/host_style_field.h`, a part of `f_player.c`, reads the sheets from the disc for the player alone: one sheet for a whole outfit, the shared heads and bodies of the students for the pieces. It also makes the portrait, which `dd_face` draws in a duel. `charmap_lookup2` gives the pieces to the code that draws students.
- The colours are `tints` in `styles.c`, and are painted into the palettes of the sheets. What a palette entry is of is told from the palettes: hair is what differs between those of the heads, skin is what looks like skin in all of them, clothes are what is left and not grey. So white, grey and black parts of the clothes stay.
- A character of the first two pages has pictures for four directions, the player of the game for eight: with such an outfit the nearest one is seen.
- `include/host_style_pda.h` is the page of the PDA.
- **The save** does not change: the record of each opponent (`DuelOppRec`) ends with two bytes that the game never uses. Style number n has those of opponent n: its lowest bit says that it is unlocked. The upper bytes of the first seven are what he wears. The numbers of `styles.js` must not change.

Not here yet: the shop, and pieces drawn by the author.

## Tests

`python3 tests/game-styles/test_game_styles.py`; the page of the PDA is in `tests/pointer/field-menus`, the editor in `tests/deck-builder/page_check.py`.
