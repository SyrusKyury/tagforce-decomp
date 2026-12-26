# F639: What a monster can be Tributed or used for

A card says for which cards a monster can be Tributed or used as a material. Three faults of custom cards found in play are corrected with it.

- Request: [#639](https://github.com/SyrusKyury/tagforce-decomp/issues/639). Design issue: [#640](https://github.com/SyrusKyury/tagforce-decomp/issues/640). Design lead: SyrusKyury, with an LLM.
- Tested revision: `3d1c1b4`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A monster that can be Tributed only for the Tribute Summon of a monster of one archetype, and for nothing else.
2. A monster with a Tribute as its cost, paid with the monster *Soul Exchange* has chosen.
3. A Continuous Trap with an effect "Once per turn, in your Main Phase", looked at in both turns.

**Non-goals:** Synchro Summons.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | A monster can be limited for each use: Tribute Summon, cost or effect, Ritual Summon, Fusion Summon | |
| R02 | Only for the cards that fit a filter, or not for them; also for nothing else | For a cost it is the card that asks |
| R03 | For the card itself, for monsters of the field that fit a filter, or for the equipped monster; with a condition | A face-down monster has no limit |
| R04 | The menu, the choice of the player and the choice of the computer agree | |
| R05 | A monster of the opponent that the game lets a player Tribute can pay the cost of a custom card, and be a material of its Ritual Summon | |
| R06 | An effect by hand of a face-up Spell or Trap that is not for both turns is only for the own Main Phase, without a chain | |
| R07 | The name of a Rare card has no outline | In the game and in the editor |
| R08 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** `duel_can_tribute` and `duel_tributable` answer for a player and a monster; they do not know what the Tribute is for. Most callers do: the monster is in the record of the Summon, or in the action.
- **[O]** *Soul Exchange* leaves an entry on the monster, which `duel_tributable` accepts for the other player. The costs of custom cards looked only at the own field.
- **[O]** For a face-up card the port left the timing of an effect by hand to the menu. The game offers face-up Traps in other phases and turns too.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Where the limit is | One more rule: all 32 are used, and a rule has no filter | A new action for what holds |
| What a Tribute is for | A new argument in the game's functions | A question of the port at the callers that know it; the last card that asked for the others |

## 5. Data model and compatibility

- **Recipe:** action `use_for` with `uses`, `fits`, `never`, `alone`. **Lua:** `Action.limit_use`.
- **`cards.bin`:** one new action. The version stays: the page and the game are built together.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_use_ok(q, z, use, id)` | The monster can be used for card id; id 0: for some card | D01 |
| `host_tribute_by(id)` | The card that asks for Tributes from now on | D01 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| Nothing is asked (no filter, not "never", not "nothing else") | The page adds "nothing else"; the game and the Lua refuse it |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01 to R06 | only the own field pays; any monster of the opponent pays; a Trap at any time; Rituals without Soul Exchange; nothing else, never and the filter each left out; the menu, the choice, costs, both kinds of Ritual Summon and Fusions each not asking |
| D02 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with this choice then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
