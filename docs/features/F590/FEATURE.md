# F590: A coin or a die with an action for each result

An effect of a custom card throws up to 3 coins or a die, and each of its actions says with which results it happens.

- Request: [#590](https://github.com/SyrusKyury/tagforce-decomp/issues/590). Design issue: [#591](https://github.com/SyrusKyury/tagforce-decomp/issues/591). Design lead: SyrusKyury, with an LLM.
- Tested revision: `900736e`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A Spell: toss a coin; heads, draw 2 cards; tails, the opponent draws 2 cards.
2. A monster: toss a coin 3 times; 3 heads destroy all monsters of the opponent, 2 heads take a card from his hand.
3. A Spell: choose 1 card of the opponent, roll a die; on 2 to 5 destroy it.

**Non-goals:** effects that last and depend on an earlier throw; throwing again.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | 1 to 3 coins or a die are thrown once, and the game shows it | |
| R02 | An action happens only with its results; one without them always | Never two actions for results that exclude each other |
| R03 | The effect can be used when an action that always happens can, or else when one of the others can | |
| R04 | Targets are chosen before the throw only by an action that always happens | |
| R05 | An amount is multiplied by the number of heads, or of the die | |
| R06 | "If you do" is about the last action that was tried | |
| R07 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** An effect has a coin (heads) or a die (a lowest result) that decides whether all of it happens.
- **[O]** Command 0x5C shows more than one coin: the game's own code gives it a count and a bit for each (`src/libduel_eng/ai_08830E94.c`).
- **[O]** The byte 14 of a program and the bits 1 to 7 of byte 85 of an action are 0.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Different results | Two lists of actions, for yes and no | Results on each action: also for 3 heads or a number of the die |
| The older luck | One way for both | It stays as it is: simpler, and cards have it |

## 5. Data model and compatibility

- **Recipe:** `chance: { kind, each: true, coins }`, `on: [results]` in an action.
- **Lua:** `luck = { coins = N }` or `{ each_result = true }`, `results` in every action.
- **`cards.bin`:** bytes that were 0. The version stays: the page and the game are built together.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `HOST_STEP_RESULTS(s)` | A bit for each result, 0 for always | D01 |
| `resultsOf(chance)` | What the throw can give | W01 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| All results, or none, are ticked | The action always happens |
| Results without such a throw, in Lua or in the file | Refused |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01 to R06, until every result has happened | every action happens; one coin; tails ends it; heads not counted; used when nothing or only the first can happen; the target before the throw; a skipped action did nothing |
| D02 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
