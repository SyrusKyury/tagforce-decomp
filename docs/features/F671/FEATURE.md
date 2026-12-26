# F671: decks of characters in a patch

A deck that a character plays travels in the .zip of the card editor.

- Request: [#671](https://github.com/SyrusKyury/tagforce-decomp/issues/671). Design issue: [#672](https://github.com/SyrusKyury/tagforce-decomp/issues/672). Design lead: SyrusKyury, with an LLM.
- Tested revision: `fccf974`. The source was read and a prototype was run in Chromium and in the game's own code (`tests/game-recipes`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journey.** An author makes a deck with a card of his for a character, downloads the patch and gives it to a friend. The friend installs it, meets the character on one of the days, beats him and finds the recipe in Free Duel.

**Non-goals:** changing the decks of the game; an editor of decks in the game's page.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | A deck is made, edited and deleted in the card editor, as a part of a patch | A folder with `deck.toml` in the zip |
| R02 | Installing, switching off and removing the patch does the same to the deck | |
| R03 | A deck keeps its number, and what was unlocked, while it is there and when it comes back | Unless another recipe needed it |
| R04 | A deck that cannot be played says why, in the editor and when it is installed | |
| R05 | A Fusion Monster goes to the Extra Deck by itself | |
| R06 | The names of the characters come from the disc of the author | A file saved by the game's page |
| R07 | Recipes given by hand and patches made before stay as they are | |

## 3. Existing system and evidence

- **[O]** `recipes.json` and `recipes.bin` hold up to 29 recipes with numbers 355 to 383 (F652). The game reads them by itself.
- **[O]** A booster pack is a folder with `pack.toml` in the patch (F434); the installer rebuilds its files from all patches that are on.
- **[O]** The kind of a card of the game, and the names of the characters, are only on the disc.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Where the deck is | A file of its own | In the patch, with the cards it needs |
| Fusion Monsters of the game | A choice for each card | The game's own database, when the deck is read |
| Names of characters | A list in the repository | A file from the author's disc, asked for once |

## 5. Data model and compatibility

`deck.toml`, version 1, in `docs/recipes.md`. A page from before ignores the file; a patch with nothing else is refused there. `recipes.json` gets `key` for these recipes and `keys` for their numbers.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `TFPatch.deckProblems(deck)` | What is wrong with the table, empty when valid | P01 |
| `TFRecipes.ofPatch(deck, slots, extra)` | The recipe, and the cards that are not installed | P01 |
| `TFRecipes.sync(state, made)` | The list holds these recipes of patches and no others | P01 |
| `GC.lists(...)` | The lines of the file with characters and Fusion Monsters | |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| A wrong `deck.toml` | Left out alone, with the reason |
| Too few cards | Saved in the editor as not played; not installed, with the reason |
| All 29 numbers in use | The same |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| P01 | R03, R04 and R07 without a browser | |
| P02 | R01 and R06 in the editor, in Chromium | |
| P03 | R02 in the game's page, in Chromium | |
| G01 | R05 in the game's own code | Fusion Monsters stay in the main deck; a deck with too few other cards |

**With the game (W02-A):** the journey of section 1.

## 9. Work packages

One task, then the record.

## 10. Delivery and rollback

The project reverts W01-A; the page of before ignores the decks. The maintainer accepts the feature with the record of W02-A.
