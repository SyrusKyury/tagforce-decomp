# Recipes for the characters

A deck of the player becomes a recipe that a character plays on some days of the story.

## Use

1. Build the deck in the game, also with your own cards, and save it.
2. While the game runs, open *Cards* in the page, *Recipes of the characters*.
3. Choose the deck, the character, a name, the parts of the story and the first and last day. *Give it to the character*.

The character plays it from the next day of the story that is one of those. On other days he plays his own decks, as when the recipe is switched off or removed.
With two recipes for the same day the one added last is played; the menu says so before.

The recipe is a copy: later changes of your deck do not change it. When some of its cards are not installed any more they are left out, and with fewer
than 40 in the main deck the character plays his own decks.

**Free Duel and the recipe viewer** show it with the others once it is unlocked: when you beat the character while he plays it, in the story. In a Tag Duel
that counts for both opponents. *Unlocked from the start* shows it at once. To play it yourself you need its cards, as for every recipe.

## Numbers

The recipes of the game are 1 to 350, and 351 to 354 have a meaning of their own. Those of the player are **355 to 383**, 29 in all: the save keeps
384 places for what is unlocked, so it does not change. A number belongs to its recipe for good. It is given to another one only when all 29 have been used,
and that one can then be unlocked already.

A character has 6 places for recipes in the save. When they are full, his recipes of the player are listed after them.

## How

- `platform/web/ui/lib/recipes.js` keeps the list in the browser (`recipes.json`) and makes `recipes.bin`; `ui/features/46-recipes.js` is the menu.
- `platform/pc/recipes.c` reads the file; its first comment is the format. Nothing in it is trusted: a wrong recipe is left out alone.
- `src/`: `recipe_load`, `recipe_get_name` and `recipe_get_id` know the new numbers; `st_chr_deck_find` asks for a recipe of today before it reads the
  table of the character, which has the same kind of dates; the lists of Free Duel and of the viewer go on to 383.

The three parts of the story begin on 1 May, 1 August and 3 August of the story's calendar (`scal_start`).

## Tests

`python3 -m unittest discover -s tests/game-recipes` runs the game's own code of the story, the saves and the lists with a file the page makes.
`python3 tests/game-recipes/page_check.py` uses the menu in Chromium with a stand-in for the game.
