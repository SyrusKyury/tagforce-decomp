# F659: Fusion substitutes for custom Fusion Monsters

The author of a Fusion Monster chooses whether the game's substitutes can stand for a named material.

- Request: [#659](https://github.com/SyrusKyury/tagforce-decomp/issues/659). Design issue: [#660](https://github.com/SyrusKyury/tagforce-decomp/issues/660). Design lead: SyrusKyury, with an LLM.
- Tested revision: `b09be20`. The source was read and a prototype was run in the game's own duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journey.** The player makes a Fusion Monster of two named monsters, ticks the choice, and Summons it with one of them and King of the Swamp. Without the tick he cannot.

**Non-goals:** cards of the player that are substitutes; contact fusions with substitutes.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | A choice of the recipe, off unless ticked | Cards made before give the same file |
| R02 | With it a substitute of the game takes the place of a material that names a monster | Not of one asked for by Type, Attribute or archetype |
| R03 | One substitute for a Fusion Summon, no more | It can still be a material as itself |
| R04 | On the field one whose effects are negated stands for nothing | |
| R05 | A number of counters, or another multiplier without zones, can be chosen for every timing | The ticks of the zones go away |

## 3. Existing system and evidence

- **[O]** Eight monsters stand for a Fusion Material (`card_is_in_group_1872`). The game takes one for a Fusion, for a named material, on the field only if bit 5 of its flags is off (`duel_088A6464`, `duel_088A65EC`).
- **[O]** Fusion Monsters of the player leave these functions before that rule, so no substitute was taken.
- **[O]** `compact()` of the card editor reads the zones of a multiplier that has none: the page fails in the middle of the choice.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| The choice when nothing is said | On, as the game's own | Off: cards made before stay as they are |
| Which material | Any | One that names a monster, as in the game |

## 5. Data model and compatibility

Bit 16 of the limits of a record, only for a Fusion Monster. The version of the file stays; an older game refuses a card that has the bit.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_card_substitutes(id)` | A bit for each material one can stand for, 0 without the choice | G02 |
| `host_fusion_material(…, stands)` | Whether a card can be the next material; with `stands` also as a substitute | G01 |
| `Summon.fusion { substitutes = true }` | The choice in Lua, `true` or `false` | P01 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| The bit on a monster that is no Fusion Monster | The record is refused |
| The choice with no named material | The editor says it has no effect yet |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| G01 | R02 to R04 in the game's own duel code, from a recipe and from Lua | never; always; for any material; as many as wanted; negated ones too; not from the hand; no longer as itself |
| G02 | The record | |
| P01 | R01 and R05: every multiplier with every timing; the multiplier in Chromium | The error of before |

**With the game (W02-A):** the journey of section 1.

## 9. Work packages

One task, then the record.

## 10. Delivery and rollback

The project reverts W01-A; a card with the choice has to be saved again without it. The maintainer accepts the feature with the record of W02-A.
