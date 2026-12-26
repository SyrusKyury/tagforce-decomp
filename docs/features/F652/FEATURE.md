# F652: Recipes of the player for the characters

A deck of the player becomes a recipe that a character plays on some days of the story.

- Request: [#652](https://github.com/SyrusKyury/tagforce-decomp/issues/652). Design issue: [#653](https://github.com/SyrusKyury/tagforce-decomp/issues/653). Design lead: SyrusKyury, with an LLM.
- Tested revision: `1d929df`. The source was read and a prototype was run in the game's own code (`tests/game-recipes`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journey.** The player builds a deck with a custom card, gives it to a character for a week of part 1, meets him in that week and after it, beats him in the week, and finds the recipe in Free Duel and in the recipe viewer.

**Non-goals:** changing the decks of the game; an editor of decks in the page.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | A deck of the save is given to a character with a name, parts of the story, a first and a last day | |
| R02 | The character plays it on those days, his own decks on the others; of two the one added last | The menu says when two meet |
| R03 | Beating the character while he plays it unlocks it, both opponents of a Tag Duel; or it is unlocked from the start | Meeting him does not |
| R04 | Unlocked, it is in Free Duel, also under a character whose six places are full, and in the recipe viewer | |
| R05 | New numbers after those of the game; a number is not given to another recipe while there is an unused one | 355 to 383 |
| R06 | A recipe that is gone, or without its cards, leaves the character his own decks, also in an older save | |
| R07 | Nothing else changes | The format of the save, the recipes of the game |

## 3. Existing system and evidence

- **[O]** Each character has a table of decks with first and last day, level and flags; the first entry that holds is played (`st_chr_deck_find`).
- **[O]** The save keeps 384 places for unlocked recipes; the game has 350 numbers, and 351 to 354 have a meaning of their own.
- **[O]** The story starts on 1 May in part 1, 1 August in part 2, 3 August in part 3 (`scal_start`); the end of a part opens the next one.
- **[O]** After a duel the story reads who has won; the setup of the duel is still there.
- **[I]** The day of the change is the next time the story looks at its characters: at the latest the next day.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Where the deck comes from | EDOPro, an editor in the page | The decks of the save, built in the game |
| Numbers | Those of the game's recipes | New ones after them, as many as the save has places for: 29 |
| Unlocking | The scripts of the story, which do not know them | Winning the duel |

## 5. Data model and compatibility

`recipes.json` in the browser; `recipes.bin` for the game (first comment of `platform/pc/recipes.c`), version 1. The save keeps its format; without the file the places after 354 stay unused.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_recipe_today(type, part, month, day)` | The recipe a character plays, 0 none | G01 |
| `host_recipe_deck(id, out)` | Its cards that are there | G01 |
| `host_recipes_beaten(setup)` | Unlocks those of the opponents | G01 |
| `host_deck_card(i, which, n)` | A card of a deck of the save | G01 P02 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| A damaged file | No recipe; one line in the console |
| A damaged recipe | Left out alone, with the reason |
| All 29 numbers in use | The menu says to remove one |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| G01 | R02 to R07 in the game's own code, with a file the page makes | the first of two; every part; the last day; a deck without its cards; the file not read again; all open; the second opponent; unlocked by meeting; an old save; Free Duel; the list; a full character; the viewer |
| P01 | What the page keeps: refusals, days that meet, numbers | |
| P02 | R01 in Chromium, with a stand-in for the game | |

**With the game (W02-A):** the journey of section 1.

## 9. Work packages

One task, then the record.

## 10. Delivery and rollback

The project reverts W01-A; characters play their own decks again, also in saves from before. The maintainer accepts the feature with the record of W02-A.
