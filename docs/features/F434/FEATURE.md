# F434: Custom booster packs in the shop and passwords for custom cards

The player makes booster packs in the card editor, buys them in the game's shop, and can give a card a password for the password machine.

- Request: [#434](https://github.com/SyrusKyury/tagforce-decomp/issues/434). Design issue: [#437](https://github.com/SyrusKyury/tagforce-decomp/issues/437). Design lead: SyrusKyury, with an LLM.
- Tested revision: `b5b3dee`. The source was read. **The game was not run** for this design (no disc in the design environment).
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown. Section 4.4 says who resolves each [I] and [U].

## 1. Product intent

Custom cards can be installed, but the only way to have them is that three copies are always there. This feature lets the player earn them, as in the game.

### User journeys

1. **Making a pack.** In the card editor: *New pack*. Name, price, cards per pack, a line for the clerk, the look. Then pick the cards, each with its rarity: own cards from a list, cards of the game by number or name. Download the `.zip` and install it from the *Cards* menu, as today.
2. **Buying.** In the shop, a shoulder button or a click turns the shelf to its second page, with the player's packs. Buying and opening work like the game's packs.
3. **Password.** In the editor a card gets a password of 8 digits. Typed in the machine, it finds the card.
4. **Owned or found.** Each card says whether the player starts with three copies, as today, or has to find it.

### Goals

- The game's 48 packs, their odds, their saves and their order stay as they are.
- Removing a patch never damages a save.
- A pack that could not be opened is never sold.

### Non-goals

Changing the game's own packs, unlock conditions for custom packs, trades, the card album, the conversion machine, character decks (F435).

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | Second page | With at least one custom pack the shelf has two pages of 12 x 4 places. L and R turn the page, and so does a click on the page mark. Without custom packs nothing is different |
| R02 | Shop as usual | A custom pack shows name, clerk's line, price, cards per pack and completion. It is bought with the duel points, and the bought list, its sort keys and the opening scene work with it |
| R03 | Opening | One card of the pack is drawn by the pack's odds, the others are Common. With the default odds: 14 of 20 Rare, 4 Super Rare, 2 Ultra Rare. No card twice in one pack |
| R04 | Collection | Each card that comes out adds one copy, for own cards and cards of the game |
| R05 | Owned or found | A card marked *has to be found* starts with 0 copies. One marked *start with 3 copies* behaves as today. Cards made before this feature start with 3 |
| R06 | Password | The password of a custom card finds it in the machine. It adds one copy each time, up to the number of copies a deck can have, and marks the card for the rental list as for the game's cards. Passwords of the game's cards work as before |
| R07 | Password checks | 8 digits, not `00000000`. The editor refuses one used by another card of the player. When the game loads its cards, one that the disc uses is dropped, and the console names the card |
| R08 | Valid packs only | Refused with the reason: no name, price outside 0 to 65535, cards per pack outside 1 to 10, fewer different cards than cards per pack, no Common card with more than one card per pack, a rarity with odds but without cards, a Token, more than 48 packs |
| R09 | Missing cards | A card that is not there any more leaves the pack. A pack that is then not valid is not on the shelf, and the console says why |
| R10 | Saves | The save layout does not change. A save made with packs loads without them and the other way round |
| R11 | Look | A pack uses the box of one of the game's 48 packs, chosen in the editor |
| R12 | Own picture | A pack can have a picture of the player's own on the shelf and on the box |
| R13 | Integrity | The byte match of every module is unchanged. No picture, name or number list of the game is committed |

## 3. Existing system and evidence

**Shop**
- **[O]** 48 kinds in `shop_pack_defs`, a shelf of 12 x 4 with all places used. Four arrays have 48 entries: `shop.bought`, `shop.stock`, `shop_box_tex` and the definitions. `shop.pack` is one byte. Loops up to 48 are in `shop_packs.c`, `shop_open.c` and `shop_state.c`; the arrow keys count modulo 48.
- **[O]** The save has 48 records with the state, the stock and the position in a cycle of 20 packs that decides the rarity of the best card. `sysstate_set_byte_3e38` marks each kind that was ever bought.
- **[O]** `shop_pack_open` repeats the draw until it has enough different cards. With too few cards it would never end.
- **[O]** Name and clerk's line come from `pack_str_<l>.bin`; the small icons are tiles of 20 x 40 in `s_pack.gim`; the box and the pack model use three pictures, `box_tex<nn>`, `box_side<nn>` and `pack_tex<nn>`.
- **[U]** Size and layout of those three pictures: they are on the disc only.
- **[O]** L and R are read in the bought list and the sort window, and holding R makes the clerk's text fast after one unlock. They do nothing else on the shelf.

**Password**
- **[O]** `card_id_from_password` searches the numbers 4007 to 6957. Custom cards use free numbers in that range, so they are searched too, but `platform/pc/cards.c` leaves their password 0.
- **[O]** A password found in the machine calls only `inv_set_bit0`. That puts the card in the list of cards that can be rented (`sc_list_build_rental`). It does not add a copy.

**Cards**
- **[O]** `inv_get_count` answers at least 3 for a custom card. The real count is in the save, in the row of the card's slot, and the slot is never reused. So counts survive when a patch is removed and installed again.
- **[O]** A card can already name a pack and a rarity (`[[distribution]]` in `card.toml`), and `duel/content/pack/pack_schema.py` checks a `pack.toml` with id, name, price, slots and rarity weights. No part of the game port uses them.
- **Reported by the maintainer (2026-12-24):** he tried a couple of custom cards in the game and they work. Which kinds of card and which effects were not recorded; problems found later are fixed as maintenance.

## 4. Strategy and architectural decisions

### 4.1 Alternatives

| Question | Rejected | Chosen |
|---|---|---|
| Where the packs go | Replacing game packs: the player loses them. A longer shelf: the background and the icons are one drawn picture | A second page of the same shelf |
| Stock and cycle of a custom pack | In the 48 records: no room. A file beside the save: can disagree with it | Not stored. The stock is full at every visit, and each pack draws its rarity with the same odds |
| Where packs are described | A new format | `pack.toml` and `[[distribution]]`, which exist and have a checker |
| What a password gives | Only the rental mark, as in the game: a card with no other way would never be owned | One copy as well (R06), confirmed by the maintainer |

### 4.2 Components

```
editor: pack.toml, card.toml -> .zip -> Cards menu -> cards.bin (password, owned or found), packs.bin
                                                          | pre.js, at start
libshop  -> host_pack_* <- platform/pc/packs.c <- TAGFORCE_PACKS
password -> card_db     <- platform/pc/cards.c <- TAGFORCE_CARDS
```

### 4.3 Decisions

- **Custom kinds are 48 to 95.** In the port the arrays of the shop have 96 entries. Under `__MWERKS__` they keep 48 and their size checks. Functions of the save are never called with a kind of 48 or more.
- **One place per question.** `shop_packs.c` answers for both sorts of pack (name, line, price, state, completion, opening), so the callers do not change. The shelf's page is `shop.pack / 48`.
- **The draw for custom packs is the host's own function**, which always ends: the pack is checked before, and it draws from what is left.
- **Look first, own picture later.** R11 needs nothing from the disc's layout. R12 waits for a measurement (section 4.4) and is a task of its own that the rest does not need.
- **A card that becomes *has to be found*** can make a deck with it invalid until it is edited or the card is found. The editor and the installation say so.

### 4.4 Open questions

| Question | Resolved by |
|---|---|
| [U] Size and layout of the three box pictures | W03-B: the maintainer runs *Extract all game images* and reports sizes and layout in words and numbers. No picture leaves his computer |
| [I] A custom card in the rental list and in the opening scene is drawn like any other | W04-A |

## 5. Data model and compatibility

### 5.1 In the `.zip`

`card.toml` gets two optional fields: `password = "12345678"` (text, so that a leading 0 stays) and `obtain = "start"` (default) or `"found"`.

`packs/<folder>/pack.toml`, schema 1 with these additions:

| Field | Meaning |
|---|---|
| `id`, `name`, `price`, `slots`, `[[rarity]]` | As today. In the game: name up to 40 characters, price up to 65535, slots 1 to 10, rarities `common`, `rare`, `super-rare`, `ultra-rare` |
| `[[rarity]] weight` | Odds of the best card of the pack. Default rare 14, super-rare 4, ultra-rare 2 |
| `message` | The clerk's line, up to 120 characters |
| `look` | 1 to 48, the game's pack whose box is used, counted on the shelf from the top left. Default 1 |
| `[[game_card]] number, rarity` | A card of the game in the pack |
| `picture` (file `picture.png`, `.jpg` or `.webp`) | R12 |

Own cards name the pack in their `[[distribution]]`. Old files stay valid. A `.zip` can have packs without cards.

### 5.2 `cards.bin`, version 27

A record grows from 128 to 136 bytes: at 128 the password (u32, 0 = none), at 132 flags (u32, bit 0 = has to be found). The page writes the file again when the version differs, as it does today.

### 5.3 `packs.bin`, version 1 (little endian)

`TFPK`, u32 version, u32 count (0 to 48), then per pack 32 bytes: u32 offsets of name and message (UTF-16, ended by 0), of the cards, and of the pictures (0 = none); u16 price, u8 cards per pack, u8 look (0 to 47); four u16 numbers of cards by rarity; four u8 weights. The cards are u16 in the order of the rarities: a number from 4007 to 6957, or `0x8000 | slot`. Packs are in the order of installation, then by id. A wrong file adds no pack; a wrong pack is left out alone.

Limits: 1000 cards per pack, file up to 4 MB.

## 6. Function and interface contracts

### 6.1 Host: `include/host_packs.h`, `platform/pc/packs.c`

| Function | Contract | Tests |
|---|---|---|
| `int host_packs(void)` | Number of packs that can be sold now. Reads the file at the first call, finds the numbers of the player's cards and checks every pack again. Called when the shop opens | K01 to K04 |
| `const unsigned short *host_pack_name(int i)`, `host_pack_message(int i)` | UTF-16 text, valid while the game runs; 0 outside the range | K01 |
| `int host_pack_price(int i)`, `host_pack_size(int i)`, `host_pack_look(int i)` | Values of the pack; 0 outside the range | K01 |
| `int host_pack_complete(int i, int (*count)(unsigned short id))` | Percent of its cards with a count above 0 | K05 |
| `int host_pack_open(int i, unsigned short *out, unsigned int (*rnd)(void))` | Writes `host_pack_size(i)` different card numbers, the best one last, and returns how many. Uses the given random numbers only, at most two per card. Always ends | K06, K07 |
| `void *host_pack_picture(int i, int which)` | A picture in the game's format, or 0 = use the look (W03-B) | K08 |

Game thread only. No function changes the save.

### 6.2 Changes in `src/`, inside `#ifndef __MWERKS__`

| File | Change |
|---|---|
| `include/libshop.h`, `shop_packs.c`, `shop_open.c`, `shop_state.c`, `shop_shelf.c`, `shop_main.c` | 96 kinds; the functions of `shop_packs.c` answer for custom kinds; page turning; the icons, box and pack pictures of the look |
| `src/BOOT/inv.c` | `inv_get_count`: at least 3 only when the card is not *has to be found* |
| `src/libpassword/states.c` | After `inv_set_bit0`: one copy for a custom card, up to `host_card_copies` |

`platform/pc/cards.c` fills the password of its rows and drops one that a card of the disc has. New: `int host_card_found(int id)`, 1 for a card that has to be found.

### 6.3 Page and editor

`GC` in `game_cards.js` writes both files. `packs(cards)` returns the packs with their problems, and the *Cards* menu says which packs entered and why others did not. The editor gets a section *Packs* beside *Cards*, and the two fields on a card. A pack can be edited again after importing its `.zip`.

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| No file | No second page, no message |
| Wrong file or pack | `packs: <name>: <reason>`, once |
| Password already used by the disc | `cards: <name>: its password belongs to a card of the game and does not work` |
| Not enough points | The clerk's usual answer |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| K01 | A file with 1 and with 48 packs, all values | |
| K02 | Damaged files: every length cut, offsets outside, counts too large | reading past the end (address sanitizer) |
| K03 | A card that is not there leaves the pack; the pack goes when it is no longer valid | selling it anyway |
| K04 | Each rule of R08, one that just passes and one that just fails | |
| K05 | Completion with own and game cards, none, some, all | |
| K06 | 100,000 openings: odds within 1 point, never a card twice, the best card last | odds of the wrong rarity |
| K07 | The smallest valid pack always ends | the game's own loop |
| K08 | Pictures: sizes and offsets | |
| S01 | Shop code with 0 custom packs: the same calls and drawing as at the tested revision | |
| S02 | Pages with L, R and the mouse, arrows inside a page, empty places | a page turn that leaves the page |
| S03 | Buy one custom and one game pack, open both, list and collection | writing a kind of 48 or more to the save |
| W01 | Password: own card, leading 0, a password of the disc, none; copies up to the limit | adding without limit |
| W02 | Found or start: counts, deck check, a card without the field | |
| E01 | Editor to `.zip` to `packs.bin` to C: the same pack at the end | |
| E02 | Editor in Chromium: make, change, delete, import again, every refusal | |

Existing suites that must pass: `tests/game-cards`, `tests/pointer` (shop, integration), `duel/content`. `python3 tools/port_guard.py` stands in for the byte match.

**With the game (W04-A):** make a pack with an own card and a game card, buy it, open it, see the card in the collection and in a deck; type a password; save, load, remove the patch, load again. Platforms without a record are listed as not run.

## 9. Work packages

Nine tasks. Critical path: W01-A, W02-A, W03-A, W04-A. The password (W01-B) needs no other task and is useful alone. `include/host_packs.h` and `platform/pc/packs.c` belong to W01-A, the card files to W01-B, `game_cards.js` first to W01-B and then to W01-C. First playable result: W02-A with a `pack.toml` written by hand.

## 10. Delivery and rollback

Without packs, passwords and *has to be found*, the game behaves as before (S01, W02). To go back, the player removes the patch: the packs leave the shop, copies already found stay in the save. For the project, each task can be reverted alone in the reverse order. The maintainer accepts the feature with the record of W04-A.
