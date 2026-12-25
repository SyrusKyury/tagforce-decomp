# F504: Several values in one filter

A filter of a custom card can name several archetypes, attributes, types or cards. A card fits when it has one of them.

- Request: [#504](https://github.com/SyrusKyury/tagforce-decomp/issues/504). Design issue: [#505](https://github.com/SyrusKyury/tagforce-decomp/issues/505). Design lead: SyrusKyury, with an LLM.
- Tested revision: `0f26506`. The source was read. **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journey.** In the card editor the player makes a Spell with the cost *Return 3 cards of your Graveyard to the Deck*, adds the filter *Archetype* and writes *Ojama, Armed Dragon*. In a duel the cost is paid with any three of them, also mixed.

**Goals:** one way for every filter of the editor; cards already made stay the same, to the byte.

**Non-goals:** "or" between different kinds of filter (an archetype or a type), the comparison with another card, functions written by hand in Lua (`Target.select`, `ctx:count`).

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | One of several | A card fits a filter with several archetypes, attributes, types or cards when it has at least one of them |
| R02 | Together with others | Different filters still have to fit all: archetype A or B, and Level 4 or lower |
| R03 | Everywhere | Targets, costs, conditions, "for each", causes, protections and what an effect brings use the same filter |
| R04 | Materials | A material of a Summon takes several archetypes, attributes and types |
| R05 | Editor | Archetype is a list with commas and suggestions, attribute and type are boxes, more cards can be added. The words of the effect say them with "or" |
| R06 | Nothing else changes | A card without several values gives the same Lua, the same program and the same `cards.bin` as before |

## 3. Existing system and evidence

- **[O]** A filter of a program has 20 bytes, all in use: attribute, type and archetype have one byte each, "one card" two (`platform/web/ui/lib/game_cards.js`, `include/host_cards.h`).
- **[O]** A material has 8 bytes with the same three bytes.
- **[O]** `host_filter` (`include/host_effects.h`) and `host_material_fits` (`platform/pc/cards.c`) are the only places that compare those bytes with a card. The others ask only whether they are 0.
- **[O]** The highest values are 7 for attributes, 24 for types, 32 for archetypes; a card is up to 120, a number of the game from 4000 to 6957, or 0xFFFF.
- **[O]** The editor's Lua (`Effect.game`) builds the same program inside the game (`duel/lua/effects/lua_game_effect.inc`, `platform/pc/card_script.c`); `tests/game-cards/script_test.py` compares the two.
- **[O]** The project's own duel engine reads only the materials (`SlotConstraint`). Archetypes are bits there already and one in common is enough.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Room in a filter | Longer filters: every offset of a program changes | A value of 0x80 or more in the same byte means a set |
| Attributes | A table | The seven bits are in the byte itself |
| Types and archetypes | A set in each filter | A table of at most 127 masks for the whole file; equal sets share a place |
| Cards | Four bytes for two cards | 0x8000 + n: a list of at most 8 in a table of 64 |
| Old files | A new version for all | Version 28 only for a file that has sets; without them version 27, byte for byte |

## 5. Data model and compatibility

- **Recipe of the editor:** `archetype`, `attribute` and `race` are a text, or a list when there are at least two; `cards` is a list of at least two cards, instead of `named` or `original`.
- **Lua:** the same in `Effect.game` (`archetype = { "ojama", "armed-dragon" }`, `cards = { "me.a", 4041 }`) and in `Material` (without `cards`).
- **`cards.bin`, version 28:** after the 32 offsets of the archetypes, 128 masks (u32, bit = value - 1; the first is unused) and 64 lists of 8 numbers (u16).
- An older page does not know the lists: it shows the effect as written by hand and says why it cannot run. Nothing is stored in a save.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `TFWriter.normalizeFilter`, `normalizeSummon` | One value stays a text; several, without repetitions, are a list | F01 |
| `encode(..., sets)` in `game_cards.js` | Puts sets in the tables of the file; an error when they are full | F02 |
| `host_in_set(value, set)`, `host_card_in_list(card, n)` | 1 when the value or the card is among them. They also take a plain value | D01 |
| `host_set_add(mask)`, `host_list_add(cards, n)` | For Lua: the number of a set, an equal one when there is one, 0 when the table is full | F03 |
| `SlotConstraint.races`, `.attributes` | Masks; 0 any | M01 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| More than 127 sets or 64 lists in all installed cards | The page says so, as for too many archetypes |
| A set that is empty or has unknown bits in a damaged file | The file is refused, as for any wrong filter |
| A card of a list that is not installed | It does not count; with none of them nothing fits |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| F01 | Recipes, words and Lua of each list; one value as before | a list of one; the order of the words |
| F02 | `cards.bin` without sets is the one of the tested revision; with sets every filter and material; damaged ones | another version; an empty set accepted |
| F03 | The Lua of each case gives the program of the page | |
| D01 | In the game's duel code: a cost of 3 with a mix, "for each", targets, conditions, a continuous effect, each kind of list, together with a Level | all instead of one; only the first |
| M01 | A Fusion and a Summon from the hand with materials of several values, in the game's duel code and in the own engine | only the first |
| E01 | The editor: list with commas, boxes, more cards; saved and opened again | |

**With the game (W02-A):** the journey of section 1, with a mix.

## 9. Work packages

One task for all of it: the format, both engines and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with several values then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
