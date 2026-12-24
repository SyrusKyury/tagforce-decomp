# F457: Custom Fusion Monsters that can only be Fusion Summoned

A custom Fusion Monster can have the rule of Elemental Hero Flame Wingman: no effect can Special Summon it, not even after it has been Fusion Summoned once.

- Request: [#457](https://github.com/SyrusKyury/tagforce-decomp/issues/457). Design issue: [#460](https://github.com/SyrusKyury/tagforce-decomp/issues/460). Design lead: SyrusKyury, with an LLM.
- Tested revision: `1e60402`. The source was read. **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journey.** In the card editor the player makes an Elemental Hero of the Fusion kind, ticks *Can only be Fusion Summoned* and installs it. In a duel it is Fusion Summoned as usual. When it is destroyed, Monster Reborn cannot choose it.

**Goals:** the same rule as the game's own cards, for own and game effects and for the computer player; cards already made do not change.

**Non-goals:** Ritual Monsters and monsters of the main deck, changing the game's own cards, forbidding every Summon (`special = "forbidden"`).

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | The rule | With it, no effect can Special Summon the monster from the hand, the deck, the extra deck, the Graveyard or the banished cards, before or after a Fusion Summon |
| R02 | Fusion Summon | A Fusion Spell of the game, one of the player's own and an own effect that Fusion Summons work as today |
| R03 | Its own way | If the card also has *Also without a Fusion Spell*, that way keeps working: it belongs to the card, it is not an effect of another one |
| R04 | The exception | An own effect with *Ignore the Summoning conditions* can still Summon it |
| R05 | Editor | A checkbox in the *Summon* section, for Fusion Monsters only, off by default; saved, imported again and explained in the line of help above |
| R06 | Format | `special = "exclusive"` under `[summon]`. Refused with a reason on a card that is not a Fusion Monster |
| R07 | Nothing else changes | A Fusion Monster without the rule behaves as at the tested revision. The byte match of every module is unchanged |

## 3. Existing system and evidence

- **[O]** `card_is_in_group_1a58` (`src/BOOT/card_groups.c`) answers 0 for the monsters no effect may Special Summon. Its list has Flame Wingman (0x18C8) and Thunder Giant (0x18C9).
- **[O]** It is asked first by `duel_grave_card_usable` and `duel_zone_f_card_usable` (`src/libduel_eng/hand.c`) and by `duel_card_dfac8` (`rules_check.c`), and directly by the effects that take a monster from the extra deck (`effects_088B3360.c`, `effects_088B4560.c`, `effects_088B7D94.c`, `effects_088B9CC8.c`), by `effects_b.c` and `ai_0882FF4C.c`.
- **[O]** An added card is not in the list. A Fusion Monster of the player's own is accepted from the Graveyard when bit 14 of the card says that it was properly Summoned. The game sets that bit at a Fusion Summon, and `tests/game-duel` checks it.
- **[O]** An own effect that Special Summons asks the same functions (`host_verb_can` in `include/host_effects.h`). With *Ignore the Summoning conditions* it asks only whether the card is a monster.
- **[O]** An own effect that Fusion Summons (`host_fuse_ready`) and the card's own way (`HOST_WAY_EXTRA`) are separate paths.
- **[I]** Those two paths do not ask the list. Tests D02 and D03 decide.
- **[O]** The limits of a card are in byte 58 of its record in `cards.bin`: 1 no Normal Summon, 2 restricted, 4 Token. In the catalog they are two flags, and the catalog reader refuses others.
- **[O]** The project's own duel engine lets a restricted monster come back after a proper Summon (`board_may_be_special_summoned`).
- **[O]** The specification foresees `special = "exclusive"` for "explicitly admitted routes" (section 7.3), and `CARD-AUTHORING.md` lists it as not possible yet.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Where the game learns the rule | A check in each effect: many places, and one would be forgotten | One question in `card_is_in_group_1a58`, which all of them already ask |
| Name in the card's file | A new entry among the *Rules* (`effect-rules.lua`): those are about a monster on the field | `special = "exclusive"`, already in the specification |
| Card with the rule and with its own way | Refuse it: the Neos fusions need both | The own way stays (R03) |

There is no open question for the maintainer beyond this table. R01 to R04 are checked with the game's own compiled duel code; the game itself is W02-A.

## 5. Data model and compatibility

- **`card.toml`:** `[summon] special = "exclusive"`, only with the ability `fusion`.
- **Catalog:** flag 4 of a card. An older reader refuses a catalog that has it, with its usual message.
- **`cards.bin`:** `HOST_EXCLUSIVE` = 8 in byte 58, valid only for a Fusion Monster. The version stays 27, because every file written before means the same.
- **Saves:** nothing is stored.
- A patch with the rule needs a page made after this feature. An older page refuses the card and says which field it does not know. Older patches work as before.

## 6. Function and interface contracts

| Place | Contract | Tests |
|---|---|---|
| `card_is_in_group_1a58(int id)` | Under `#ifndef __MWERKS__`: also 0 when `host_card_limits(id) & HOST_EXCLUSIVE`. No other answer changes, and the original text stays | D01 to D05 |
| `host_card_limits(int id)` | Can also have `HOST_EXCLUSIVE` (8). `summoning_ok` in `platform/pc/cards.c` refuses it on any other kind of card | C01 |
| `putSummoning` in `game_cards.js` | Writes the limit from the catalog's flag | C02 |
| Schema and compilers, Python and JavaScript | Accept R06 and write the same bytes | F01 |
| `CardFacts.exclusive`, `board_may_be_special_summoned` | The own engine answers 0 for it, also after a proper Summon | B01 |

No state, no memory and no thread is added.

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| `exclusive` on a card that is not a Fusion Monster | The compiler: `summon.special: "exclusive" is only for a Fusion Monster` |
| The same in a damaged `cards.bin` | The card is refused as any wrong record |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| D01 | Fusion Summoned, destroyed, then a game and an own effect of the Graveyard: with the rule it cannot be chosen, without it can. The same from the banished cards | the check only before the first Summon; the rule on every Fusion Monster |
| D02 | Fusion Summon with a game Spell, an own Spell and an own effect | a rule that also stops the Fusion |
| D03 | Its own way from the extra deck | a rule that also stops it |
| D04 | *Ignore the Summoning conditions* from the Graveyard and the extra deck | |
| D05 | An effect of the game that takes a monster from the extra deck | |
| C01 | Records with the limit on each kind of card, alone and with the other limits | accepting it on another kind |
| C02 | From `card.toml` to the record | |
| F01 | Good and refused files; Python and JavaScript give the same bytes | |
| B01 | The own engine: never, also after a proper Summon | |
| E01 | Editor in Chromium: tick, save, import again, change the kind of card and back; an old card keeps its file unchanged | the rule left on a card that is not a Fusion Monster |

Existing suites that must pass: `tests/game-duel`, `tests/game-cards`, `duel/content`, `duel/catalog`, `duel/core/board`, and `python3 tools/port_guard.py`.

**With the game (W02-A):** the journey of section 1, with the rule and without it. Platforms without a record are listed as not run.

## 9. Work packages

Three tasks in a row: the rule (W01-A), the editor and the documentation (W01-B), the record with the game (W02-A). W01-A already works with a `card.toml` written by hand. F434-W03-B also changes `game_cards.js` and the editor: whoever comes second merges `main` first.

## 10. Delivery and rollback

Without the checkbox nothing changes. To go back, the player unticks it and installs the patch again; the project reverts W01-B, then W01-A. The maintainer accepts the feature with the record of W02-A.
