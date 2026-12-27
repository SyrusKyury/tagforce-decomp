# F680: a deck builder for the decks of characters

The form for the deck of a character becomes a deck builder, like the programs people know.

- Request: [#680](https://github.com/SyrusKyury/tagforce-decomp/issues/680). Design issue: [#681](https://github.com/SyrusKyury/tagforce-decomp/issues/681). Design lead: SyrusKyury, with an LLM.
- Tested revision: `c8135b3`. The source was read and a prototype was run in Chromium with an invented disc. **No real disc was read** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journey.** An author opens *New deck of a character* and chooses his `.iso` once. He searches a card, reads it, puts it in the deck with two clicks, filters the Dark monsters of Level 4 or lower, imports a `.ydk`, looks at a test hand, chooses who plays the deck and saves.

**Non-goals:** a Side Deck; booster packs; the decks of the game.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | The card in front, the deck and the search are in view together; on a phone the deck and the search take turns | |
| R02 | The pictures of the game's cards come from YGO Resources, as the maintainer asked; those of the disc stand in when it cannot be reached | One picture at a time, by the paths of its index |
| R09 | Names, texts, values, passwords and pictures come from the owner's `.iso`, chosen once | Nothing is sent; a wrong file is named as such |
| R03 | Without a disc it works with names and the pictures of that site | |
| R04 | Search by name and text; filters by kind, attribute, type, Level, ATK, DEF; orders | |
| R05 | Two clicks, the right button, dragging and the keyboard move a card; at most 3 copies, 80 and 30 cards; undo | |
| R06 | A `.ydk` or a list of names comes in and goes out; what is not in the game is named | |
| R07 | A deck can be copied for another character | |
| R08 | `deck.toml` stays as it is | Decks made before open |

## 3. Existing system and evidence

- **[O]** `cardinfo_<language>.ehp` has the tables `card_db.c` reads: names, texts, 8 bytes of values, passwords.
- **[O]** `cardm_*.cip` has a card of 64 x 64, `cardh_*.cip` the picture of 78 x 78 in three pieces; both are found by the number of the card (`cip.c`).
- **[O]** `card_face.js` draws a card with the frames of the game.
- **[O]** A card has the same number in the game and in Konami's database, which YGO Resources uses: compared for 4041, 4837 and 6126.
- **[I]** That site lets other pages draw its pictures: it is served by GitHub Pages and offers itself to deck viewers.
- **[U]** Whether every card of the disc has both pictures.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Pictures of the game's cards | In the repository: they are not ours. YGOPRODeck: it forbids links to its images and blocks who makes them | [YGO Resources](https://github.com/yugioh-artworks/artworks-index), then the owner's disc |
| What is kept | The whole disc | The tables and the two files of pictures, about 15 MB, in a database of the page |
| Order of the deck | By hand | It keeps itself in order: monsters, Spells, Traps |

## 5. Data model and compatibility

`deck.toml` does not change. The database `tagforce-disc` has one record with a version; another version is read again from the disc.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `TFDisc.read(file)` | What is kept of a disc, or an error that says what is wrong | P01 |
| `TFDisc.open(kept)` | The cards, as the page decodes its own, and their pictures | P01 |
| `TFArt.ready()`, `TFArt.image(number)` | The picture of a card, null without one or without the site | P02 |
| `TFDeckEditor.open(start, host)` | As before; `own()` gives the decoded card and its picture too | P02 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| Not an `.iso`, a `.cso`, another game, a cut file | A sentence for each; what was there stays |
| The browser does not keep the cards | They work until the page is closed, and it says so |
| YGO Resources cannot be reached | The pictures of the disc, or names |
| A card has no picture | Its name on the color of its kind |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| P01 | R09 without a browser, with an invented disc | Six: readings in names, colors, lists of pictures, cards that are not in the game, "?", a missing piece |
| P02 | R01 to R09 in Chromium, with an invented site | |

**With a disc (W02-A):** the journey of section 1.

## 9. Work packages

One task, then the record.

## 10. Delivery and rollback

The project reverts W01-A; the decks stay. The maintainer accepts the feature with the record of W02-A.
