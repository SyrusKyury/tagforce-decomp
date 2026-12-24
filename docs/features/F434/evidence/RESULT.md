# F434: what was run together

Revision `d69072d` with the tests of F434-W03-D, on Linux x86-64, 2026-12-24. No disc was there.

## The whole way

`tests/game-packs/test_whole.py` links the port's `card_db.c`, `inv.c`, `src/libshop`, `src/libpassword`, `cards.c` and `packs.c` into one 32-bit program and gives it the files that the code of the page makes from a patch.

| Step | Seen |
|---|---|
| Card that has to be found | 0 copies; one from the start has 3 |
| Two packs of the player and one of the game bought | 500 points; the save is asked only about the game's 48 kinds |
| Opened and taken home | 3 cards from each own pack, its Rare card every time, 5 from the game's |
| Password | one copy each time up to the limit of the card, and the mark for the rental list |
| Password that the disc has | stays with the card of the disc |
| Patch taken away | no second page, the password is unknown, the save loads |
| Patch put back, with one more card | same slots, the copies found before are there |

Four versions with one wrong part are rejected by a wrong answer.

`tests/game-packs/page_check.py` does the same with the `.zip` that the editor in Chromium really makes: a card that has to be found, the password of the button *Suggest one*, a pack with it; bought, opened, typed.

## Suites of section 8

| Command | Result |
|---|---|
| `python3 -m unittest discover -s tests/game-packs` | 18 passed |
| `python3 -m unittest discover -s tests/game-cards` | 5 passed |
| `python3 -m unittest discover -s tests/game-duel` | 2 passed |
| `python3 tests/pointer/run.py --all` | 36 suites passed, 0 not run |
| `duel/content/pack`, `patch-js`, `compile-js`, `schema` | passed |
| `python3 tests/game-packs/page_check.py --native` | all passed |
| `python3 tools/port_guard.py` | the original compiler reads the same text |

## Not run

The game with a disc on any platform: that is F434-W04-A. Not seen by any test: how the shelf, the opening and the password scene look, the rental list, the memory stick's own save file (the test keeps the block of memory that the game saves). The records of the 48 packs are a stand-in, and so are texts, pictures, sounds and the button that is always pressed.
