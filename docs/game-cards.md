# Cards of your own in the game

The browser and desktop port of the original game can add cards made with the [card editor](duel-engine/CARD-AUTHORING.md). Status: the
code is tested with the game's own sources on a synthetic disc. **It has not been seen running in the game yet.**

## Use

1. Build the game's page again (`python3 tools/wasm_link.py`, then `make wasm-serve`) and open it.
2. Start the game and take a copy of the saves: menu *Tools*, *Download my saves*. *Restore saves* puts it back.
3. Menu *Cards*, *Install card patch*: choose the `.zip` downloaded from the editor. The console says which cards enter and why others do not.
4. Reload the page and open the disc again. The cards are in the deck editor, three copies each, before the others in the order by name.

Take the cards out of the decks before removing a patch. A deck with a card that is no longer there is not valid until it is edited.

## What works

| | |
|---|---|
| Monsters of the main deck | yes, as Normal Monsters: name, text, type, attribute, level, ATK, DEF, picture |
| Effects | **no**: the text is shown, nothing happens |
| Spells, Traps, Fusion and Ritual Monsters, monsters that cannot be Normal Summoned | refused, with the reason |
| How many | 120, counting every card ever installed in that browser |
| Shops, passwords, trades, card album, opponents' decks | the cards do not appear there |
| Name and text | cut at 40 and 500 characters |

## How

- `platform/web/ui/lib/game_cards.js` reads the patches with the editor's code, draws the pictures in the game's formats and writes one
  file, `cards.bin`; its first comment is the format. `platform/web/pre.js` gives it to the game as `TAGFORCE_CARDS`.
- `platform/pc/cards.c` checks the file and extends the card tables when the game has loaded them (`card_db_load`). The pictures, the
  collection and the lists ask it through `include/host_cards.h`. All of it is outside of what the original compiler sees.
- A card gets a number the disc does not use and no rule mentions (`platform/pc/card_ids.h`). **The order of that table is part of the save
  format**; `python3 tools/free_card_ids.py` checks it when new code is decompiled.
- The browser remembers the place of each card by its `id`, so a save finds the same card after patches come and go. Clearing the site's
  data loses this list together with the saves. Another browser gives places in its own order: do not move a save with such decks.

## Tests

`python3 -m unittest discover -s tests/game-cards` compiles the game's card code for wasm32 and runs it (needs clang, wasm-ld, node).
`python3 tests/game-cards/page_check.py` uses the menu in Chromium. Both run in the workflow *Browser pages*.
