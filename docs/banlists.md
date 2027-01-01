# Banlists

Which cards are forbidden, limited and semi-limited in a deck. The game has two lists; the player can add his own, change those two, and choose the one the game begins with.

## Use

1. In the card editor, *Banlists*: a shelf with the two lists of the game and yours. *New banlist* begins an empty one, *Copy* one with the cards of another. A card goes into one of three rows.
   Each list has a name and a card on its cover.
2. Opening a list of the game and saving it makes yours take its place. *Back to the list of the game*, in its settings, undoes it.
3. Download the patch and install it in the game's page.
4. In the game's page, *Cards > Banlists*: the default. It is put into a new game, and once into a save that has another one, when it is loaded.
5. In the game, the menu of the Forbidden/Limited list has yours after the two of the game. What is chosen there stays: the default comes back only when another default is chosen.

*Default Settings*, the list of a new game, is only on the disc. The game's page needs nothing for it; the editor shows its cards with *Add your disc* (a disc given before this existed has to be given again).

```toml
id = "custom.casa"
name = "Casa"               # 1 to 31 characters
cover = 4007                # the number or the id of a card; without it the first forbidden one
replaces = "first"          # only for one that takes the place of a list of the game: "first" is that of a new game, "second" the other one

[[card]]
number = 4844               # a card of the game, or id = "custom.card" for one of a patch
limit = 0                   # 0 forbidden, 1 limited, 2 semi-limited; a card that is not here has three copies
```

In the zip it is `banlists/<name>/banlist.toml`.

## How it works

The game keeps the limit of every card in the save. `platform/web/ui/lib/banlists.js` makes `banlists.bin`, read by `platform/pc/banlists.c` (format in its first comment), and the game's own functions put a
list into the save. Which list is in use, and which default was taken last, is kept in the last words of `SysSave.player_name`, which has the name of the list and never reaches them: a list that its author changed
is put in again when the save is read. Without a list of the player and without a default there is no file, and the save is the same as always.

- A card of the player has the lower one of its own limit and the list's.
- A list that is not installed any more leaves the limits as they are.
- Only the player's decks are checked against the list, as in the original: those of the characters are not.
- In an online duel each player has his own list.
- Up to 62 lists of the player.

Tests: `tests/game-banlists/` (the game's code with the files of the page, the game's page, the editor).
