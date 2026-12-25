# F533: Normal Summons with other Tributes, and the cards used for a Summon

Custom monsters have Normal Summons with fewer, more or certain Tributes, extra Normal Summons for certain monsters, conditions to be Summoned at all, and effects that know the cards used for their Summon.

- Request: [#533](https://github.com/SyrusKyury/tagforce-decomp/issues/533). Design issue: [#534](https://github.com/SyrusKyury/tagforce-decomp/issues/534). Design lead: SyrusKyury, with an LLM.
- Tested revision: `eafbfc5`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A Level 7 monster that can be Normal Summoned with 1 Tribute, if that is a Beast-Warrior.
2. A monster: once per turn, 1 more Normal Summon of a WATER monster.
3. A monster that gains the original ATK of the monsters Tributed for it.

**Non-goals:** Synchro Summons; Tributes from the hand; a Normal Summon made at once by an effect while it resolves.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | A monster has another number of Tributes for its Normal Summon, 0 to 3, with a condition, only some monsters as Tributes; beside the usual one or instead of it; also not to Set it | The menu offers it only when it is possible; with more ways the game asks |
| R02 | A card on the field does the same, or "so many fewer", for the monsters of a hand that fit a filter | Other monsters keep their Tributes |
| R03 | A monster counts as two Tributes only for some monsters | |
| R04 | A monster can be Normal or Special Summoned only under a condition | Wherever it is |
| R05 | An extra Normal Summon only for some monsters, as long as a card is there or for this turn | Each is used once; other monsters are not offered |
| R06 | The cards used for the last Summon of a card: how many, the sum of a number of theirs as they were, and the cards themselves for an action; each with a filter | Tributes, Fusion Materials and what a Summon of its own took |
| R07 | The computer player uses these ways | With the fewest Tributes |
| R08 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** `duel_08827DA4` says which Normal Summons a card of the hand can have; cards of the game with other Tributes are cases of it.
- **[O]** `duel_summon_run` runs the steps of a Summon, one function for each kind of card; the usual one is `duel_summon_tributes`, which asks and lets the player choose with `duel_0882926C`.
- **[O]** `duel_double_tribute` is asked wherever Tributes are counted or chosen.
- **[O]** The Normal Summon of the turn is a flag of the player; an extra one of a custom card clears it (`host_more_summons`).
- **[O]** The cards used for a Summon are kept for the causes of events (`host_used` in `include/host_causes.h`), without their numbers.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Where the author says it | A new kind of Summon in the card's file | Effects that hold, so that conditions, filters and Lua are those that exist |
| The steps | A change of the game's steps | Steps of their own, in the place where the game chooses between its own |
| Extra Normal Summon for some | A second flag | The flag that exists, and the hand asked for monsters that fit while the usual Summon is used |
| Numbers of the cards used | Asked when the effect needs them | Kept when the card is given up: later it is somewhere else |

## 5. Data model and compatibility

- **Recipe:** verbs `tributes` (`n`, `mode`, `fits`, `instead`, `no_set`), `two_tributes` (`fits`), `summon_if` (`summons`); `filter` of `more_summons`; `used` as an amount, a multiplier, a condition and a choice of cards.
- **Lua:** the same, as `Action.change_tributes`, `two_tributes`, `summon_only_if`, `which` of `more_normal_summons`, and `used_cards`.
- **`cards.bin`:** three actions, one condition, one choice of cards, one source of an amount and one multiplier. The version stays: the page and the game are built together.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_tribute_rules(player, uid)` | 1 when the monster has a way that is not the usual one now | D01 |
| `host_tribute_can(player, uid, mode, tribute, sum, set)` | The answer of `duel_08827DA4` for such a monster | D01 |
| `host_tribute_step()` | One step of the Summon: which way, the Tributes; -1 called off, 1 done | D01, D06 |
| `host_two_tributes(player, id, owner, zone)` | 1 when that monster counts as two for monster id | D02 |
| `host_forbids_summon(player, id, what)` | Also 1 when the monster's own condition is not met | D03 |
| `host_summon_refused`, `host_summon_used` | The Normal Summon is one for some monsters only: this is none of them; it is used | D04 |
| `host_used_sum`, `host_used_uids` | How many cards were used, or the sum of a number of theirs; the cards | D05 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| The player says no to every way, or chooses no Tribute | The Summon is called off, nothing is given up |
| More than eight ways | The first ones |
| Used cards that are not in the Graveyard, hand, Deck or banished cards | Left out |
| A file with the new bytes in another place | Refused, as for any wrong effect |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01, R02 | any Tribute; no condition; beside instead of "only"; Set; not fewer; every monster |
| D02 | R03 | for all |
| D03 | R04 | Summoned anyway |
| D04 | R05 | for all monsters; again and again |
| D05 | R06 | all cards instead of those that fit; cards of another Summon; numbers forgotten |
| D06 | R07 | |
| D07 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
