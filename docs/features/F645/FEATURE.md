# F645: The computer player uses custom cards well

The computer weighs each effect of a custom card, what it gains less what it costs, and plays as well as it can.

- Request: [#645](https://github.com/SyrusKyury/tagforce-decomp/issues/645). Design issue: [#646](https://github.com/SyrusKyury/tagforce-decomp/issues/646). Design lead: SyrusKyury, with an LLM.
- Tested revision: `4064cd0`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** A computer player has a deck with custom cards:

1. It uses their Spells and effects by hand in its turn, and keeps those that would harm it.
2. It keeps its Traps until they are worth it.

**Non-goals:** levels of difficulty; combinations of cards; how it uses the cards of the game; decks for the characters.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | In its Main Phases the computer uses the effect by hand or Spell of a custom card that gains most, as long as one gains something | |
| R02 | What wins comes first, what would lose is never done | |
| R03 | It answers, says yes to "you can", chooses actions, targets, cards and what it pays with by the same weights | |
| R04 | It does not use what it cannot see: face-down cards of the opponent, his hand | |
| R05 | Its turn always ends | At most 4 uses of a card and 24 in all in a turn; the plan of its attacks has an end |
| R06 | It plays much better than before with the same deck | It wins at least 9 of 10 duels against the computer without weights |

## 3. Existing system and evidence

- **[O]** The computer goes through lists of cards with a condition each (`duel_ai_cards` and seven more). Custom cards are only in the answers, where the condition is always true.
- **[O]** `duel_0880E690` plans the attacks of a turn until no monster can attack. A custom monster that attacks every monster, against one it does not destroy, can always attack: the loop does not end.
- **[O]** A whole duel of two computers runs in the test duels once the handlers of its turn are filled in. Their order in the original is data of the disc; the order used there is **[I]** from their code.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| How to judge an effect | Trying it on a copy of the duel: slow, and it would see what is hidden | Weights for each kind of action, with the cards it would take now |
| Weights of the author | Needed for every card | None now; a hint of the author can come later |
| Where in the turn | Between the game's lists | Before each step of the computer's turn, in both Main Phases |

## 5. Data model and compatibility

No change of `cards.bin`, recipes, Lua or saves.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_computer_acts(p)` | Uses the best effect of player p in his Main Phase; 0 when none gains anything | D01 D02 |
| `host_computer_wants(act, link)` | The computer answers with this card now | D02 |
| `host_computer_target(act)` | The next target, -1 no good one, -2 not one of these cards | D01 |
| `host_computer_agrees(act)` | "You can": 1 yes, 0 no, -1 not one of these cards | D01 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| A kind of action without a weight of its own | Counts as a small gain |
| A link of a card of the game | Counts as 1200: nobody has weighed it |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| D01 | R01 to R05, one choice at a time | everything is good; own losses are nothing; winning is only damage; the last card can be drawn; it knows what is face-down; costs are nothing; any target; the first action; always yes; Traps in the Main Phase; the plan never ends |
| D02 | R06: 60 duels on each side with the same deck | |
| D03 | R05: duels of two computers with cards made by chance | |

**With the game (W02-A):** the two journeys of section 1.

## 9. Work packages

One task, then the record.

## 10. Delivery and rollback

The project reverts W01-A. The maintainer accepts the feature with the record of W02-A.
