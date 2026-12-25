# F552: Summons of its own with any cost, also to the opponent's field

A monster's own way of being Special Summoned has the costs and conditions of effects, and it can come to the opponent's field.

- Request: [#552](https://github.com/SyrusKyury/tagforce-decomp/issues/552). Design issue: [#553](https://github.com/SyrusKyury/tagforce-decomp/issues/553). Design lead: SyrusKyury, with an LLM.
- Tested revision: `13bf6f0`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A monster that is Special Summoned by banishing 1 face-up Spell you control.
2. A monster that is Special Summoned by returning 2 cards you control to the hand, with a full field.
3. A monster that comes to the opponent's field by Tributing 2 of his monsters, without a Normal Summon in that turn.

**Non-goals:** a way of its own from the Graveyard.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | The way has a list of costs, all of them or one or the other, from those of effects | A card is never used for two of them; the monster does not pay with itself |
| R02 | A cost "move cards": 1 to 5 cards that fit a filter, of either player, from any zones, to the Graveyard, the hand, the Deck, banished, or Tributed; for effects too | |
| R03 | Conditions and limits as for effects | |
| R04 | The monster comes to the field of its player or of the opponent | |
| R05 | With no free zone on that field a card of the cost has to leave one | The first choice offers only such cards; without one the way is closed |
| R06 | "You cannot Normal Summon or Set in that turn", both ways round | |
| R07 | The cards that paid count as used for the Summon | An effect can ask for them |
| R08 | The computer uses the way | |
| R09 | A card with the earlier list of materials works as before; the editor can turn it into costs | |
| R10 | "Cannot Normal Summon or Set" also forbids to Set | Today a monster can still be Set |

## 3. Existing system and evidence

- **[O]** `host_way_step` in `include/host_effects.h` takes up to 5 monsters that fit materials of 8 bytes, and one byte says where all of them go.
- **[O]** The costs of effects (`host_pay_costs`) have lists, "or", filters for any card and a matching that never uses a card twice. They know only the cards of the player, and each kind has one origin and one destination.
- **[O]** The game brings card 0x1578 (Lava Golem) to the other field in `duel_summon_run` and in the step that puts the monster down (`src/libduel_eng/ai_08820618.c`), by its number.
- **[O]** `duel_can_activate` decides whether a monster can be Set; the prohibition of custom cards is asked in the two other checks only.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| How the way is written | Materials with more fields | An effect without a moment, with the costs and conditions of the others |
| New combinations of zones | One kind of cost for each | One cost with origin, side and destination |
| A full field | Any cost that takes a monster is enough | The matching has a unit of its own for the card that makes room |
| Earlier cards | Converted silently | Kept; a button converts them |

## 5. Data model and compatibility

- **Recipe:** moment `own_summon`, action `own_summon` with `dest` and `alone`, cost `move` with `side`, `from`, `to`.
- **Lua:** `when = "own_summon"`, `Action.comes`, cost `move`, `controller`, `from`, `to`.
- **`cards.bin`:** a new value for the moment, the action and the cost; three free bytes of a cost in a list. The version stays: the page and the game are built together.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_cost_cards(act, player, cost, seen, room)` | The cards that can pay; with room only those that free a zone of that field | D01, D02 |
| `host_cost_goes`, `host_cost_go` | A card can go there; it goes | D01 |
| `host_own_ready(act, player, program)` | The way is open now | D03, D04 |
| `host_own_step()` | One step of paying; 0 goes on, 1 the monster can come, -1 not | D01 to D06 |
| `host_way_theirs(uid)` | The Summon that was just paid goes to the other field | D05 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| A card with both a list of materials and such an effect | The effect; the editor says that only one works |
| A cost that can no longer be paid when it is its turn | It is skipped, as for effects |
| A file with the new values in another place | Refused, as for any wrong effect |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01, R02 | the filter is not asked; only the own cards; only the first way; the wrong pile |
| D02 | R05 | no room is looked for; the wrong field; the first choice offers all; always free |
| D03 | R03 | no condition; any number of times |
| D04 | A Fusion Monster from the extra deck | |
| D05 | R04, R06, R10 | the own field; a Normal Summon after it; Set after it; Tribute only of own monsters |
| D06 | R07, R08 | not used for the Summon |
| D07 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor; a card with materials | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
