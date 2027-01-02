# What the player wears

In the game: the PDA, *Style*. **Whole outfit** is a picture worn as it is: the original one, or that of a character of the first two pages of the duelists. **Your own** is a head with its hair and clothes; all heads go with all clothes. The hair has the ten palettes of the game and 15 colours more, the skin 8, the clothes 13; *As drawn* is that of the game. Colours need not be unlocked, and a whole outfit keeps its own. It is seen on the map, in events and as his portrait in a duel.

His picture shows the outfit that is looked at. What is locked can be looked at too, in grey, with what it needs. Once unlocked it stays so. The save keeps it, and what he wears.

| | At the beginning |
|---|---|
| The original, Boy 1, Girl 1, Slifer Red | everybody has them |
| the other heads | 1000 DP in the card shop; who wore one before keeps it |
| Ra Yellow | 10 duels won against Ra Yellow |
| Obelisk Blue, also that of the girls | Ra Yellow, and 20 duels won against Obelisk Blue |
| the characters of page 1 | the highest friendship with him |
| the characters of page 2 | 10 duels won against him |

Below the rows, beside his picture, are three places for a whole look with its colours: *Keep as 1* keeps what he wears there, *Wear 1* puts it on again.

An event can give something (`kind = "style"`, docs/events.md), and characters can say a phrase only while it is worn (`worn`, docs/characters.md). Both count as conditions too.

## The card shop

Beside the packs: *Triangle: Styles* under the DP, or a click on it. The page lists what has a price, with the picture of the player as he would look, the price, and *Yours* for what he has. What still needs something is grey, and the line below says what. Buying asks first; then the piece is in the PDA at once. Three things the girl says are of this page, and a fourth when something is special that day.

## Changing it

*Styles* in the editor has all of them, with the author's disc as they look. Each can be open from the start, have conditions of its own, be sold, or be sold once its conditions hold; *As the game has it* takes the changes back. In a patch:

```toml
id = "game.ra-yellow"        # styles/ra-yellow/style.toml; the ids are those of platform/web/ui/lib/styles.js
name = "Ra Yellow"           # only when it changes, up to 23 characters
open = false                 # true: everybody has it from the start
any = true                   # one of the conditions is enough
hint = "Win 3 duels"         # what the PDA and the shop say while it is locked, up to 63 characters
price = 1000                 # he buys it, once the conditions hold; without conditions right away
sale_from = "12-24"          # the first and the last day, each year, on which it is special
sale_to = "12-26"
sale_price = 400             # what it costs then
sale_only = true             # only then it is in the shop; with it sale_price can be left out

[[condition]]                # those of events (docs/events.md), without chance
is = "rank-won"
rank = "yellow"              # red, yellow, blue or teacher
least = 3
```

## Pieces and outfits of your own

*New piece or outfit* in the editor: what it is, a name, a picture, and how he gets it, as for the others. In a patch it is a `style.toml` whose id does not begin with `game.`, with a `name` and a `kind`, and `outfit.png` beside it. Events can give it and conditions can ask for it. There is room for 100.

| `kind` | Size of the picture in pixels | |
|---|---|---|
| `full`, or left out | 357 x 336, best 1428 x 1344 | a whole outfit, worn as it is: a sheet as `map.png` of a character ([characters](characters.md)) |
| `clothes` | the same | the same sheet without the head, for every head |
| `head` | 204 x 84, best 816 x 336 | four cells of 51 x 84: he looks down left, up left, up right, down right. For all clothes; the game moves it while he walks, as its own |
| `hair` | the same | for every head, in place of its own hair. In the PDA it stands in the row *Hair*, behind the colours |

With the first two cells, or the first two rows of a sheet, the others are seen in a mirror. A head or hair can also be a whole sheet of 357 x 336, with a cell for each step. *Template* has the size and shows where the piece goes; *Example from your disc* is that of the game.
The colours of the skin, the hair and the clothes are only for the pieces of the game: what you draw keeps its own. His portrait in duels is made from the first cell.

What the girl of the shop says is a style of its own, with the id `game.shop` and up to 127 characters each: `enter`, `bought`, `poor` (too few DP) and `sale` (he comes and something is special). What is left out stays as it is.

With two changes to one style the patch installed last holds. When a condition asks for something that is not installed the style stays locked, and the console says why.

## How

- `platform/web/ui/lib/styles.js` has the list and writes `styles.bin`; `platform/pc/styles.c` reads it, its first comment is the format. Without a patch the game uses `platform/pc/styles_default.h`, the same list: after a change run `node tests/game-styles/make.js`.
- `include/host_style_field.h`, a part of `f_player.c`, reads the sheets from the disc for the player alone: one sheet for a whole outfit, the shared heads and bodies of the students for the pieces. It also makes the portrait, which `dd_face` draws in a duel. `charmap_lookup2` gives the pieces to the code that draws students.
- The colours are `tints` in `styles.c`, and are painted into the palettes of the sheets. What a palette entry is of is told from the palettes: hair is what differs between those of the heads, skin is what looks like skin in all of them, clothes are what is left and not grey. So white, grey and black parts of the clothes stay.
- A character of the first two pages has pictures for four directions, the player of the game for eight: with such an outfit the nearest one is seen.
- `include/host_style_pda.h` is the page of the PDA, `include/host_style_shop.h` that of the shop, a part of `src/libshop/shop_state.c`.
- **The save** does not change: the record of each opponent (`DuelOppRec`) ends with two bytes that the game never uses. Style number n has those of opponent n: its lowest bit says that what it needs was done, the next one that it is his: bought, or worn before it had a price. The upper bytes of the first seven are what he wears, those of the next 21 the three looks he keeps. The numbers of `styles.js` must not change.
- With a piece of the author `style_mix` puts clothes, head and hair together in a sheet of its own, cell by cell, and he is drawn as with a whole outfit (`HOST_STYLE_OWN`). The hair of a head is what `style_paint` finds as such: under hair of the author it gets no colour. The save keeps such hair as a colour of the hair from `HOST_STYLE_WIG` on.

## Tests

`python3 tests/game-styles/test_game_styles.py`; the page of the PDA is in `tests/pointer/field-menus`, that of the shop in `tests/pointer/shop`, the editor in `tests/deck-builder/page_check.py`.
