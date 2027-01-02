# The rarities of a card

A card of the game or of the player can look common or as one of six rarities: Rare, Super, Ultra, Ultimate, Secret, Ghost. This is only in the port. The code calls such a look a skin; the player never reads that word.

## For the player

- A card that comes out of a pack as Ultra gives the card and its Ultra look, for good. The same card can have several rarities.
- The card does not put it on by itself. On the page of the card (from the deck editor, the shop, the recipes) L and R go through the rarities you have; which one it is stands at the right of the title (*Rarity: Ultra*). It counts for every copy. In a duel it cannot be changed.
- A pack is at 100% when every card was found in every rarity it has there. Cards that you had before this came have none yet.
- `Options > Unlock all cards…` gives all rarities too. `Options > Shiny cards` shows every card as a common one and back.
- In a duel the cards of the opponent have the look of the rarity that is written on them.

## For the author

A pack can have the same card in several rarities (the pack editor: the buttons of the card in front, or the keys 1 to 7). Each has its own odds. In one pack that is opened a card never comes twice, not even in two rarities. In `card.toml` that is one `[[distribution]]` for each rarity, in `pack.toml` one `[[game_card]]` for each.

## In the code

| What | Where |
|---|---|
| The skins found and the one worn | `InvRec.pad2` and `pad3` (`include/game.h`), 14 bits of each card that the game leaves 0, so they are in its own save; functions in `src/BOOT/inv.c`, `include/host_skins.h` |
| Found in a pack | `shop_open_next` in `src/libshop/shop_open.c`; the rarity of each card from `platform/pc/packs.c` or, for the packs of the game, the list it was drawn from |
| The page of a card | `src/BOOT/cardinfo.c` |
| The looks | `platform/pc/foils.c`, `include/host_foils.h`. From the 128x64 picture it makes up to three textures, kept for ten cards, and the colored triangles of each frame. The medium pictures get the same looks, made at the size of the big one, and their own sharpness back. A Secret glitters as a printed one: beads of light on slanted lines, lit in strokes, all over the picture, the figure too, and on the frame. The letters of a name have a dark rim, so they can be read on every frame |
| Where they are drawn | the big card in `src/BOOT/cardlist.c`, the medium pictures (the duel field, the album) in `src/BOOT/cip.c`, colors over the illustration of the small ones in the lists |
| The same looks in the editor | `duel/release/browser-solo/card_face.js`, `creator.css` |

`tests/game-cards/foils` draws every skin with a small GE of its own. `foils_test show PICTURE FRAME` writes them as raw images to look at.
