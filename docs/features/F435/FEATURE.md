# F435: Change the decks of the characters

The player replaces or edits the decks the characters play, from the page, with cards of the game and cards of their own. The disc is never changed.

- Request: [#435](https://github.com/SyrusKyury/tagforce-decomp/issues/435). Design issue: [#436](https://github.com/SyrusKyury/tagforce-decomp/issues/436). Design lead: SyrusKyury, with an LLM.
- Tested revision: `b5b3dee`. The source was read. **The game was not run** for this design (no disc in the design environment).
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown. Section 4.5 says who resolves each [I] and [U].

## 1. Product intent

Today a character's deck can only be changed by taking its `.ydc` file out of the game, converting it with the [Tag Force Deck Converter](https://github.com/SyrusKyury/Yu-Gi-Oh-Tag-Force-Deck-Converter), editing the `.ydk`, converting it back and rebuilding the ISO.

### User journeys

1. **With EDOPro.** Open the *Decks* menu, search a character, *Export*. Edit the `.ydk` in EDOPro, *Replace* it in the page, reload. The character plays the new deck.
2. **In the page.** *Edit* on a deck: a list of its cards with − and +, and a search that adds a card by name, also one of the player's own. *Save*, reload.
3. **Sharing.** *Save my decks* writes one `.zip`. Someone else installs it with *Install decks*.
4. **Going back.** A switch on each changed deck plays the original again. *Restore* removes the change.

### Goals

- One change applies wherever the deck is played: story, free duel, partner.
- Custom cards can be used, also in decks that are shared.
- A deck the game could not play never reaches a duel.

### Non-goals

New characters, new deck names, the deck a new game starts with (recipe 0), the computer player's strategy, booster packs and passwords (F434), drawing the cards in the page's editor.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | One change, everywhere | A changed deck is used by the story, free duel, a partner, the recipe viewer and the recipe comparison alike |
| R02 | Nothing changes without a change | With no changed deck, `recipe_load` gives the same bytes as at the tested revision for every recipe |
| R03 | All or nothing | A deck with a card that is not there (a removed card patch, a damaged file) is not used at all: the original is played and the console says why |
| R04 | Valid decks only | Refused with the reason: Main Deck not 40 to 80, Fusion Deck over 30, Side Deck over 15, over 3 copies of a card, a Token, a card in the wrong section, an unknown card (all of them are named) |
| R05 | Formats | `.ydk` and `.ydc` are read, `.ydk` is written. Export followed by Replace gives the same cards |
| R06 | Own cards | A custom card can be in a changed deck, and keeps its identity when the deck is shared with someone who has the same card installed |
| R07 | Finding a deck | Decks are listed with their name, and with the characters who play them as soon as the game has told the page. Search works on both |
| R08 | Control | Each changed deck is marked, can be switched off and on, and restored |
| R09 | Sharing | All changed decks are saved to and installed from one `.zip`, and one bad deck does not stop the others |
| R10 | Editing in the page | Cards are removed, added by name and counted, with the limits of R04 shown while editing |
| R11 | Integrity | Saves, the disc, duel rules and the byte match of every module are unchanged. No deck, card name or card table of the game is committed |

## 3. Existing system and evidence

- **[O]** Decks are the files `RCP<nnn>.ydc` of a pack mounted at start (`pack_recipes`). `recipe_load(n, out)` in `src/BOOT/card_db.c` is the only function that reads them. Callers: story (`s_duel.c`), duel setup (`cfg.c`), free duel (`t_deckpick.c`), recipe viewer, `deck_equals_recipe`, and the new game (`save.c`, recipe 0).
- **[O]** File: 8 header bytes, then count and card numbers (u16, little endian) for the Main Deck, the **Fusion Deck** (at most 30), the **Side Deck** (at most 15). The decompiled names are misleading: the second section goes to `side_ids`, and `duel_deck_load` puts `side_ids` into the duel's Fusion Deck zone. The third goes to `extra_ids`, which holds 15. The converter reads the sections the same way.
- **[O]** The numbers 1 to 350 are used; those with `recipe_get_id(n) == 0` are empty places. `recipe_get_name(n)` gives the name in the game's language.
- **[O]** `recipe_get_id(n)` is the difficulty, which also sets the reward after a duel (`duel_finish.c`). It belongs to the number, so a changed deck keeps the difficulty of the original.
- **[O]** In the story a character picks a recipe from its table `Deck` by date, level and flags (`st_chr_deck_find`). `st_msg_load_all` (`s_msg.c`) hands the tables of all 150 characters to `st_scr_set_deck(i, table)` at once, when the story loads; rows are 8 u16, the last is the recipe, and 0 ends the table. The character's name is `chara_get_name(0, i + 2)`.
- **[O]** A story script can ask whether the player's deck equals recipe `n` (`op_if_c36e`).
- **[O]** A custom card has a slot, and `host_card_number(slot)` gives its number in this game, 0 when its patch is not there. The slot belongs to one browser; the card's id in its patch does not.
- **[O]** The converter's list has 2453 cards and 2450 different passwords: a few cards share one.
- **[O]** The port has no texture, file or save path that a changed deck would invalidate; saves store recipe numbers, never their cards.
- **[U]** How well the computer player uses a deck that was not made for it. **[I]** It plays custom cards that need no choice of materials; it Summons the others only when its deck has the materials (`docs/game-cards.md`).

## 4. Strategy and architectural decisions

### 4.1 Alternatives

| Alternative | Why not |
|---|---|
| Rebuild the ISO in the browser | The files are inside an encrypted executable; a 700 MB copy for a few bytes; the disc is the player's original |
| Replace the files in the mounted pack | A longer deck does not fit in its place, and custom numbers are only known after the cards are loaded |
| Change each caller | Many places that can disagree. One of them would be forgotten |
| **Ask the host inside `recipe_load`** | Chosen. One guarded line, the only reader |

### 4.2 Components

```
Decks menu (46-decks.js) -> GD (game_decks.js): formats, checks, storage -> decks.bin (OPFS)
                                                                              |  pre.js, at start
                       recipe_load -> host_deck(n) <- platform/pc/decks.c <- TAGFORCE_DECKS
Decks menu <- GD <- web_deck_* (catalogue: cards, decks, owners), read from the running game and kept in OPFS
```

### 4.3 Decisions

- **Owners are known after the story has been entered once** (section 3). Until then the list shows the deck's name alone. The page keeps the owners with the catalogue.
- **The page learns cards and decks from the running game**, not from tables in the repository (R11). The first time, the player starts the game once. The page then keeps the catalogue on the device, so the menu also works before the disc is opened. The converter's code logic is reused, its card list is not copied.
- **Recipe viewer and comparison use the changed deck too** (R01). The viewer shows what the character plays, and a script that compares the player's deck with a recipe agrees with what the viewer shows.
- **A change applies at the next start**, like cards and textures. The menu says so, in the words the *Cards* menu uses.
- **Limits are the page's and the host's.** The page explains, the host refuses again: a file is never trusted.
- **Forbidden cards are allowed**, with a note. The original game's limit list is a choice of the player, not a rule for the characters.
- **An editor in the page** (R10) goes beyond the text of the request, which left editing to EDOPro. EDOPro does not know the player's own cards **[I]**, so without it those could only be added by typing numbers into a file. It is one task (W02-C) that nothing else needs: the maintainer can drop it.

### 4.4 Numbers in a `.ydk`

| Card | Number written |
|---|---|
| Card of the game with a password | its password, as the converter does |
| Card of the game without a password | 200000000 + its number in the game |
| Card of the player | 210000000 + (CRC-32 of its id, as UTF-8, modulo 50000000) |

- Passwords have 8 digits, so the ranges cannot meet. All numbers stay below 2^28, the limit EDOPro uses for card codes **[I]**.
- The number of a custom card depends only on its id, so it means the same card in every browser (R06). Two installed cards with the same number are reported, and neither can be used in a deck until one is removed.
- When cards of the game share a password, reading takes the lowest number that is in the game. A `.ydk` exported by the page has a comment `#tf <number> <number> ...` per section, and Replace uses it for the entries that still have the same password. That makes the round trip exact (R05).
- When F434 gives custom cards a password, reading accepts it as well. Files written before stay valid.

### 4.5 Open questions

| Question | Resolved by |
|---|---|
| [U] Does the computer player handle a changed deck without getting stuck? | W03-A, with the game |
| [I] EDOPro keeps or drops numbers it does not know when it saves | W03-A tries it, and the documentation says what happens |

## 5. Data model and compatibility

### 5.1 `decks.bin`, version 1 (little endian)

| Offset | Content |
|---|---|
| 0 | `TFDK` |
| 4 | u32 version = 1 |
| 8 | u32 count, 0 to 350 |
| 12 | `count` records of 260 bytes: u16 recipe (1 to 350, rising, no repeats), u16 main, u16 fusion, u16 side, then 125 u16 cards in this order, unused ones 0, then u16 0 |

A card is 4000 to 6957 (a card of the game), or `0x8000 \| slot` (a card of the player, slot 0 to 119). The file size is exactly `12 + 260 * count`. Any other version or size refuses the whole file. One wrong record refuses only that deck.

`decks.bin` is made by the page from its own store whenever decks or cards change. It is never shared or edited.

### 5.2 Store on the device

OPFS folder `tagforce-decks`: `state.json` (version 1: per recipe `{ name, on, main, fusion, side }`, where a card is a game number or `"own:<card id>"`), `catalogue.json` (from the running game, with the disc's language) and `decks.bin`. A store that cannot be read is kept under another name and the menu says so. It is never overwritten silently.

### 5.3 Shared file

A `.zip` with one `RCP<nnn>.ydk` per changed deck. Single files may have any name when they are used on a deck. In a `.zip` the name says which deck.

Nothing is added to saves (R11). Limits: `.ydk` and `.ydc` up to 64 KB, `.zip` up to 4 MB and 350 decks.

## 6. Function and interface contracts

### 6.1 Host: `include/host_decks.h`, `platform/pc/decks.c`

| Function | Contract | Tests |
|---|---|---|
| `int host_deck(int n, RecipeData *out)` | Called by `recipe_load` after it has cleared `out` and found the recipe on the disc: an empty place stays empty. Returns 1 and fills `out` when recipe `n` has a usable changed deck, else 0 with `out` untouched. Second section to `side_ids`, third to `extra_ids`. Reads the file on the first call. Resolves the player's cards at each call, because they are installed after the packs. Game thread only, no allocation after the first call | D01 to D06 |
| `int host_deck_state(int n)` | 0 no change, 1 used, 2 refused | D05 |
| `void host_deck_owner(int chr, const unsigned short *table)` | Remembers which recipes the table of story character `chr` (0 to 149) names. Reads at most 64 rows, ignores numbers outside 1 to 350 and a null table. Never changes the table | D07 |

Changes in `src/`, inside `#ifndef __MWERKS__`: one `if (host_deck(n, out)) return;` in `recipe_load`, one call in `st_scr_set_deck`. The existing contracts of both stay: `out` is always complete, all zero when there is no deck.

### 6.2 Exports for the page: `platform/web/web_host.c`

| Function | Result |
|---|---|
| `web_deck_ready()` | 1 when the card tables are loaded |
| `web_card_info(id)` | u32: 0 when the card is not in the game; else bit 0 set, bit 1 belongs in the Fusion Deck, bit 2 Token |
| `web_card_password(id)` | The password, 0 for none |
| `web_deck_original(n)` | Pointer to a static `RecipeData` with the deck of the disc, also when it is changed; 0 for an empty place |
| `web_deck_name(n)`, `web_deck_owner(n, k)`, `web_chara_name(i)` | UTF-16 text; the `k`-th owner (a character number, -1 at the end); UTF-16 text |

All are called from the page's thread, only read, and touch no state the game writes after the tables are loaded. The page calls them only after `web_deck_ready()`, and copies what it gets.

### 6.3 Page: `platform/web/ui/lib/game_decks.js` (`GD`)

Pure functions, usable in Node: `parseYdk(text)`, `parseYdc(bytes)`, `writeYdk(deck, catalogue)`, `resolve(numbers, catalogue, ownCards)`, `check(deck, catalogue)` (a list of problems, empty = valid), `build(decks, slots)` (`decks.bin`). With storage: `state()`, `set(n, deck)`, `setOn(n, on)`, `restore(n)`, `installZip(file)`, `saveZip()`, `learn(module)`, `refresh()`. Each write is complete or has no effect. `refresh()` runs after every change of decks or cards.

`platform/web/pre.js` copies `decks.bin` to `/decks.bin` and sets `TAGFORCE_DECKS`, as it does for cards. The native build reads the same variable.

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| No file or empty file | No changed decks, no message |
| Wrong file | `decks: <reason>, no deck changed`, once |
| Wrong record or missing card | `decks: RCP<n>: <reason>, the original is played`, once per deck |
| Wrong `.ydk`, `.ydc` or `.zip` in the page | The reason, with the names or numbers of the cards. The store is unchanged |
| No catalogue yet | The menu asks to start the game once |

Messages have card and deck names only, never paths of the player's device.

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| D01 | Without a file every recipe is byte for byte the original, compared with `recipe_load` built without the hook | hook that clears, or that always answers 1 |
| D02 | A changed deck with all sections full (80, 30, 15) | second and third section swapped |
| D03 | A custom card gets the number it has now; a missing one gives the whole original deck | dropping only that card |
| D04 | Damaged files: every length cut, counts too large, wrong numbers, repeats | reading past the end (address sanitizer) |
| D05 | State and messages, once each | |
| D06 | Recipe 0, negative numbers, 351 and above are never changed | |
| D07 | Owner tables: no end, null, numbers out of range | |
| G01 | Read and write of `.ydk` and `.ydc`, with CRLF, comments, empty sections; exact round trip with shared passwords | taking any card with that password |
| G02 | Every rule of R04, each with a deck that just passes and one that just fails | |
| G03 | `decks.bin` from the page is read by the C code: both sides against each other | |
| G04 | Own cards: same number in two browsers with different slots; two cards with one number | number from the slot |
| G05 | Store: damaged state, interrupted write, `.zip` with one bad deck | |
| P01 | The menu in Chromium with a synthetic catalogue: search, export, replace, switch, restore, zip | |
| P02 | The editor in Chromium: remove, add, limits, own card, leaving without saving | |

Tests use synthetic cards and decks. Runner: `python3 -m unittest discover -s tests/game-decks`, in CI.

**With the game (W03-A):** a story duel against a changed deck with a custom card, the same character after *Restore*, a free duel, a partner, the recipe viewer. Each platform without a record is listed as not run.

## 9. Work packages

Seven tasks. Critical path: W01-A, W02-A, W02-B, W03-A. After W01-A, the tasks W01-B and W02-A can go in parallel; in `tests/game-decks/` each adds files of its own. `include/host_decks.h` and `platform/pc/decks.c` belong to W01-A; W01-B adds the owners after it. The menu file belongs to W02-B; W02-C adds its editor in a file of its own. First playable result: W02-B.

## 10. Delivery and rollback

Each task leaves a working game. Without a changed deck nothing behaves differently (D01). To go back, the player switches the decks off or restores them; for the project, reverting W02-B removes the menu, and without `decks.bin` the host does nothing. The maintainer accepts the feature with the record of W03-A.
