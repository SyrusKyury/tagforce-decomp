# Recipes for the characters

A deck of the player becomes a recipe that a character plays on some days of the story.

## Use

A deck can travel in the .zip of the card editor, with the cards and booster packs it goes with: whoever installs the patch meets the character with it.

1. In the editor, *New deck of a character*: the deck builder. *Choose who plays it* has the character, the days and the parts; the deck takes 40 to 80 cards of the game and of yours.
2. Download the patch. In the zip it is `decks/<name>/deck.toml`.
3. *Install card patch* in the game's page. The list of installed cards names the deck. It goes with its patch.

```toml
id = "custom.storm"
name = "Storm"              # 1 to 31 characters
character = 9               # 2 to 151, or the id of a character of a patch (docs/characters.md)
character_name = "Bruno"    # only for people
parts = [1, 2]
from = "05-02"              # month and day of the story, "05-01" to "12-31"
to = "05-20"
unlocked = false            # its recipe is there from the start
cover = 4007                # the card on its box in the editor, a number or an id; without it the monster with the most ATK

[[card]]
number = 4007               # a card of the game, or id = "custom.card" for one of a patch
count = 3
```

**The deck builder** has the card in front, the deck and the search side by side. A card is put in or taken out with two clicks, the right button, by dragging it, or with + and Delete.
The pictures of the game's cards come from [YGO Resources](https://github.com/yugioh-artworks/artworks-index), which offers them to web apps like deck viewers (`web_art.js`): a card has the
same number there and in the game. Their texts, values and passwords come from the database of [YGOPRODeck](https://ygoprodeck.com/api-guide/) (`card_facts.js`), asked for once in 30 days and
kept by the browser: they are those of today, and the game's can differ. The search looks in names and effects. When the sites cannot be reached there are names. No disc is needed, and those sites see
who asks. *Add your disc* on the first page is optional: it takes the `.iso` of your game, or a `.zip` of its files with a `USRDIR` folder (a `.pspstudio` project is one), and reads from it the texts, values, passwords and small pictures of the cards, and the big figures of the characters (`disc.js`). The texts and values
replace those of the site; the pictures, which are small, are used when the other site has none or cannot be reached. They stay in this browser; *Forget the disc* removes them. *Import* takes a `.ydk` of other programs or a text with
`3 Name` in each line; *Export* writes them. The Side Deck of a `.ydk` is left out: characters have none. *Copy* in the list gives the same cards to another character.

A Fusion Monster goes to the Extra Deck by itself, 30 at most. The names of the characters and the numbers of the Fusion Monsters are in
`duel/release/browser-solo/game_lists.txt`, given by the maintainer from his disc.
A deck keeps its number while its patch is there, and gets it again when the patch comes back, as long as no other recipe needed it.

The character plays it on those days, from the next duel on. At each duel of the story with a character that has one, the console names the deck he brings, and for each of yours its days and the cards that are not in the game. On other days he plays his own decks, as when the patch is switched off or removed.
With two decks for the same day the one added last is played. When some of its cards are not installed they are left out, and with fewer than 40 in the main deck
the character plays his own decks.

**Free Duel and the recipe viewer** show it with the others once it is unlocked: when you beat the character while he plays it, in the story. In a Tag Duel
that counts for both opponents. *Unlocked from the start* shows it at once. To play it yourself you need its cards, as for every recipe.

**His decks in the game.** With the author's disc the box of the character lists the decks he plays in the story, with their days; *Use its cards* puts one in the builder with its days, to be changed. `TFDisc.readDecks` takes them
from the program (`PSP_GAME/SYSDIR/BOOT.BIN`), which holds `RCP%03d.ydc` and their names, and who plays which from `Scr%03dDeck.bin` of the story's scripts. A `.zip` of a project has them only if it has `SYSDIR/BOOT.BIN` too.
A disc added before this was there has to be added again. They stay in the browser like the rest of the disc.

## The Extra Deck

The decompiled names are the other way round. A deck of the disc (`RCP%03d.ydc`) is 8 bytes the game does not read, then three lists, each with its number of cards:
the main deck, the **Extra Deck** (up to 30, `side_ids` of `RecipeData`) and the **Side Deck** (up to 15, `extra_ids`). All 416 Fusion Monsters of the 351 decks are in the second
list. The [converter](https://github.com/SyrusKyury/Yu-Gi-Oh-Tag-Force-Deck-Converter) reads them the same way.

## Numbers

The recipes of the game are 1 to 350, and 351 to 354 have a meaning of their own. Those of the player are **355 to 383**, 29 in all: the save keeps
384 places for what is unlocked, so it does not change. A number belongs to its recipe for good. It is given to another one only when all 29 have been used,
and that one can then be unlocked already.

A character has 6 places for recipes in the save. When they are full, his recipes of the player are listed after them.

## How

- `platform/web/ui/lib/recipes.js` keeps the list in the browser (`recipes.json`) and makes `recipes.bin`; `lib/game_cards.js` asks for it when patches change.
- `platform/pc/recipes.c` reads the file; its first comment is the format. Nothing in it is trusted: a wrong recipe is left out alone.
- `src/`: `recipe_load`, `recipe_get_name` and `recipe_get_id` know the new numbers; `st_chr_deck_find` asks for a recipe of today before it reads the
  table of the character, which has the same kind of dates; the lists of Free Duel and of the viewer go on to 383.

The three parts of the story begin on 1 May, 1 August and 3 August of the story's calendar (`scal_start`).

## Tests

`python3 -m unittest discover -s tests/game-recipes` runs the game's own code of the story, the saves and the lists with a file the page makes.
`python3 tests/game-recipes/page_check.py` installs a patch in the page in Chromium.
