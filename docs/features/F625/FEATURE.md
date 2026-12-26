# F625: Remembered throws and cards that are Set again for custom cards

A card remembers its last throw, a Spell or Trap is Set again after its effect, and life points gained can be changed like damage.

- Request: [#625](https://github.com/SyrusKyury/tagforce-decomp/issues/625). Design issue: [#626](https://github.com/SyrusKyury/tagforce-decomp/issues/626). Design lead: SyrusKyury, with an LLM.
- Tested revision: `4289d2a`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A monster: when it is Summoned toss a coin; heads, it gains 500 ATK, tails, it loses 300, as long as it is there.
2. A Trap: when the opponent attacks negate the attack, then Set this card again.
3. A monster: life points the opponent would gain are damage instead.

**Non-goals:** effects that change a remembered throw; Continuous, Field and Equip Spells that are Set again.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | A card on the field remembers the last throw of its effects; a condition asks for it | Without a throw the condition is not met; it is forgotten when the card leaves |
| R02 | An effect can be only a throw | |
| R03 | A Normal or Quick-Play Spell, or a Normal or Counter Trap, can be Set again when it has resolved | It is not in the Graveyard and cannot be activated in that turn |
| R04 | The rules for damage a player takes can be about life points gained, and can turn one into the other | Points are turned round once; rules for damage do not change gains, nor the other way |
| R05 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** The result of a throw is kept only while the effect resolves.
- **[O]** `duel_place_st` marks a card that comes face-down as Set in this turn, and clears what was on the zone.
- **[O]** All gains by effects go through `duel_088C5424`; damage by effects through `duel_088C4730`, battle damage through the battle calculation.
- **[I]** The end of a chain leaves a face-down card in its zone.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| How a throw is asked for | A bit for each result | At least or at most a number: heads is 1, tails 0, a die its number |
| Setting again | From the Graveyard, which other cards would see | In its zone, while the effect resolves |
| Rules that turn points both ways | To go on until nothing changes | Once |

## 5. Data model and compatibility

- **Recipe:** condition `thrown`, actions `throw` and `set_again`, `damage: "gained"` and `change: "turn"` of `damage_rule`.
- **Lua:** `last_throw`, `Action.only_throw`, `Action.set_again`, `Action.change_damage`.
- **`cards.bin`:** two new actions, one condition, two values. The version stays: the page and the game are built together.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_gain(p, n, back)` | How many points player p gains, and whether they are damage or for the other player | D03 |
| `host_points_turned` | Set while turned points are given: no rule changes them | D03 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| The Spell or Trap has left its zone when it would be Set | Nothing happens |
| A throw of a card that is not on the field | It is not remembered |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01 and R02 | not kept; tails without a throw; kept after it has left |
| D02 | R03 | |
| D03 | R04 | gains not asked; rules for one reach the other, both ways; turned for ever; battle damage lost |
| D04 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
