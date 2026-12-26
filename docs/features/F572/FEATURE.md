# F572: Counters with a name for custom cards

A custom card puts counters of a kind on cards, and its costs, conditions, filters and amounts ask for them.

- Request: [#572](https://github.com/SyrusKyury/tagforce-decomp/issues/572). Design issue: [#573](https://github.com/SyrusKyury/tagforce-decomp/issues/573). Design lead: SyrusKyury, with an LLM.
- Tested revision: `5d42e2c`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A Spell puts 1 Venom Counter on a monster; a Continuous Trap: monsters lose 500 ATK for each Venom Counter on them.
2. A monster comes from the hand by removing 3 Fog Counters from anywhere on the field.
3. A Spell removes all counters from a monster: 700 damage for each.

**Non-goals:** a picture on the card for the new kinds.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | Counters have a kind: Spell Counter, A-Counter, 16 names of real cards, three of the player's own | Kinds are counted apart |
| R02 | Counters are put, removed, or all removed | Spell Counters only on cards that can hold them; the others on any face-up card |
| R03 | A cost takes them from the card, a side or the field, also for a card in the hand and a Spell | Not possible with too few |
| R04 | A condition asks for them on the card, a side or the field | |
| R05 | A filter asks for cards with at least N of a kind, or of any | |
| R06 | An amount is for each counter on a card, also of those just removed and of a card that left the field | |
| R07 | A card that leaves the field loses them; face-down it has none | |
| R08 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** The game has two kinds: Spell Counters (`duel_slot_e68a0`, `duel_088CC284`) and A-Counters (`duel_slot_counter_1a90`, `duel_088CC594`).
- **[O]** Custom cards already put Spell Counters, and pay with those on themselves.
- **[O]** The details of a card have a line for A-Counters (`src/libduel_draw/dd_info.c`).
- **[O]** A place of the field is emptied before the effects that ask about the card that left are looked for.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Where the new kinds are kept | A field in the game's own duel state, which is copied, saved and compared | A table of the port, by card |
| The two kinds of the game | Copies in the same table | The game's own, so its cards see them |
| A kind written by the player | Free text, which two patches would write differently | A fixed list, with three kinds without a name |
| Which card pays | The player chooses each counter | First the card that has most |

## 5. Data model and compatibility

- **Recipe:** `counter` for the kind, `counters` in a filter for the number, `all`, `on` in a cost and a condition, `of: { stat: "counters" }`.
- **Lua:** the same names; `on = "this_card" | "your_field" | "their_field" | "field"`.
- **`cards.bin`:** the kind goes in bytes that were 0. The version stays: the page and the game are built together.
- **In a duel:** at most 160 pairs of a card and a kind at a time.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_counters_on(p, z, kind)` | How many are there; 0 face-down | D01 |
| `host_counters_put(p, z, kind, n)` | Puts, or removes and tells how many | D01 |
| `host_counters_side(p, side, kind, take)` | Counts, or pays | D02 |
| `host_counters_leave(uid, p, z)` | What it had is kept apart | D03 |
| `host_named_counters(p, z)` | Those the game does not know, for the details | D01 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| More are removed than there are | All there are |
| Two prices of the same kind | Together they need that many |
| More than 160 pairs | The oldest makes room |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01, R02, R07 | kinds are one; face-down keeps them; any forgets A-Counters; all is one; Spell Counters anywhere |
| D02 | R03, R04 | both sides pay; nothing is paid; one card pays all; a side is never asked |
| D03 | R05, R06 | forgotten, or kept, after leaving; removed ones not counted; the number of a filter is one |
| D04, D05 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
