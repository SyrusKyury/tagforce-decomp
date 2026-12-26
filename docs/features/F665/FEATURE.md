# F665: the computer player tries its moves

Before a move in its Main Phases the computer plays it out of sight, judges the result and makes the best one.

- Request: [#665](https://github.com/SyrusKyury/tagforce-decomp/issues/665). Design issue: [#666](https://github.com/SyrusKyury/tagforce-decomp/issues/666). Design lead: SyrusKyury, with an LLM.
- Tested revision: `ad64cf5`. The source was read and a prototype played duels in the game's own code (`tests/game-duel/arena.c`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journey.** The player meets a character with Rescue Cat in his deck. The character Summons it in attack position, uses it and attacks with what it brings.

**Non-goals:** answers in the opponent's turn; attacks; a trained model; levels of difficulty.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | A monster with low ATK and a strong effect is Summoned face-up and used, when that can be paid | |
| R02 | It wins more than the computer of before with the same deck | |
| R03 | A trial leaves nothing behind | The same duel, event for event |
| R04 | It does not use what a player could not know | |
| R05 | A move takes at most about a second | |
| R06 | For the cards of the game and of the player; not in duels over the network | |

## 3. Existing system and evidence

- **[O]** The position of a monster comes from its ATK and DEF against the opponent's best ATK, at least 1500 (`duel_088055A0`), with a list of exceptions.
- **[O]** The game already tries attacks: it saves the monsters, plays the attacks and puts them back (`ai_0880B448.c`).
- **[O]** What the duel changes is in the data of its module; the presentation is behind one callback (`duel_host_cb_set`).
- **[O]** The same data is put back when the module is loaded (`platform/pc/module.c`), so the host knows where it is.
- **[I]** The page's build gives that for the C files too; the desktop link does not.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| How it learns what a card is worth | A role written for each card | Its own code runs in a trial |
| A model of others | Models for other engines: one deck, or a fixed list of cards | None |
| When it is judged | At the end of its turn | After the opponent's turn too, for 60 of 100 |
| Hidden cards | As they are | Shuffled, emptied or replaced |

## 5. Data model and compatibility

No file, no save. The copy is in memory outside of the module.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_computer_plans(p)` | 1 when it has made a move of its own; 0: the game goes on as before | G01 G02 |
| `host_duel_memory(i, at, size)` | Part i of the duel's memory; 0 after the last, or when the host cannot say | G03 |
| `host_duel_copy(i, size)` | Room for a copy; 0 without memory | |
| `host_duel_clock()` | Milliseconds | |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| The host cannot copy the duel | The computer of before |
| A trial that does not end | Given up after 3000 steps; the move is not made |
| No time left | The best move so far |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| G01 | R01 in whole duels with two such cards | The computer of before |
| G02 | R02 with a fixed set of duels, on either side; duels with cards made by chance come to an end | |
| G03 | R03: trials that are thrown away against none | |

**With the game (W02-A):** the journey of section 1, and how long a move takes.

## 9. Work packages

One task, then the record.

## 10. Delivery and rollback

`host_computer_thinks = 0`, or revert W01-A. The maintainer accepts the feature with the record of W02-A.
