# F614: Limits of players and choices of the opponent for custom cards

Prohibitions for some cards only, monsters of one type or attribute, and an opponent who chooses what happens.

- Request: [#614](https://github.com/SyrusKyury/tagforce-decomp/issues/614). Design issue: [#615](https://github.com/SyrusKyury/tagforce-decomp/issues/615). Design lead: SyrusKyury, with an LLM.
- Tested revision: `457a998`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A monster: as long as it is there the opponent cannot activate Quick-Play Spells.
2. A Continuous Spell: each player can have monsters of only 1 attribute.
3. A monster: once per turn the opponent chooses, 700 damage to them or 900 LP to you.

**Non-goals:** the player choosing which type or attribute stays; prohibitions with a filter that last until the end of a turn.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | As long as a card is there, activating Spells, Traps or effects of monsters can be forbidden for the cards a filter finds, or for all others | Not together with Summons in one action |
| R02 | Tribute Summons can be forbidden, with the same filters | The monster can still be Set |
| R03 | A player can have face-up monsters of only one type or attribute | The kind he has most of stays, then that of the highest ATK; others go to the Graveyard and cannot be Summoned; Set ones do not count |
| R04 | The opponent can be the one who chooses between the actions | A person is asked in words from their side; the computer takes any that is possible |
| R05 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** `host_forbids_summon` already asks a filter for Summons; `host_forbids_card` and the check for effects of monsters do not.
- **[O]** `duel_08827DA4` answers for a Normal Summon and for a Set with separate bits.
- **[O]** The mask of a prohibition has 16 bits, all used; the two bytes after it are free.
- **[O]** The question for the choice of an action is asked at the activation, and only the owner's kind of player is looked at.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Which kind stays | A question to the player, at a moment when the game asks none | The most, then the strongest |
| The question to the opponent | The same words | The words with the sides exchanged |

## 5. Data model and compatibility

- **Recipe:** `filter` and `except` of `forbid` for more prohibitions, `tribute_summon`; action `one_kind` with `side` and `what`; `chooser: "opponent"` of an effect.
- **Lua:** the same in `Action.forbid`, `Action.one_kind`, `chooser`.
- **`cards.bin`:** one new action, one more bit in a mask, the value 2 in a byte that had 0 or 1. The version stays: the page and the game are built together.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_forbids_effect(p, id)` | Player p cannot activate the effects of this monster | D01 |
| `host_forbids_face_up(p, id, tributes)` | The monster can only be Set | D01, D02 |
| `host_kind_kept(p, s, others)` | The kind that stays, and the zones of the others | D02 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| A monster of another kind that cannot be sent away | It stays; the duel goes on |
| Only one of the actions is possible | It happens without a question |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01 and R02 | no filter; no filter for monsters; a Set refused; without Tributes refused |
| D02 | R03 | Set ones count, or go; not the most; not the strongest; others can come; always the type |
| D03 | R04 | the owner is asked; the computer always takes the first |
| D04 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
