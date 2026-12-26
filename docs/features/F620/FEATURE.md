# F620: Copies of other monsters for custom cards

A monster takes the name and the effects of another one for a time.

- Request: [#620](https://github.com/SyrusKyury/tagforce-decomp/issues/620). Design issue: [#621](https://github.com/SyrusKyury/tagforce-decomp/issues/621). Design lead: SyrusKyury, with an LLM.
- Tested revision: `02a38c7`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes this card and plays it in a duel:

1. A monster: once per turn banish 1 monster from your Graveyard and have its name and effects until the end of the turn. Once with a card of the player, once with a card of the game.

**Non-goals:** the picture, Type, attribute, Level, ATK and DEF of the other card; effects added to its own ones; Spells and Traps that copy others.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | A monster takes the name and the effects of a monster of the field, a Graveyard or the banished cards, or of the one chosen before | Its own effects do not work meanwhile |
| R02 | Until the end of the turn, of the next turn, or as long as it is on the field | Face-down, and when it has left, it is itself; what happens to it when it leaves is about itself |
| R03 | All kinds of effects are taken: by hand, moments, what holds, rules, *instead of being destroyed* | |
| R04 | The details of the card show the name of the other | |
| R05 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** `field_get_card` gives the number of the card a Monster Zone counts as. The game's own card 0x1A74 gives the one it copies there, and the rules, the menu and the names ask it.
- **[O]** The code of custom cards reads the number in the zone itself in about 15 places.
- **[I]** What works for the game's own copying card works for a custom one that gives the same number.
- **[U]** How each effect of the game's own cards does with it; their tables are on the disc.
- **[O]** `dd_info_stats` asks for what a card has declared with the number of the player, not of the card, so the details do not show it.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| How it is another card | To change the number in the zone: picture, Type and the piles would follow | `field_get_card`, as for the game's own card |
| How it is kept | An entry of the game, which the game ends in every End Phase | A table of the port, by card, with the last turn |

## 5. Data model and compatibility

- **Recipe:** action `copy` with the cards and `until`. **Lua:** `Action.copy_effects`.
- **`cards.bin`:** one new action. The version stays: the page and the game are built together.
- **In a duel:** at most 32 cards that copy others at a time; then the oldest one is itself again.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_copy_of(slot)` | The card a monster counts as, itself without a copy | D01 |
| `field_get_card(p, z)` | The same for the whole game | D01 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| No other monster, or the card is not face-up on the field | The effect cannot be used |
| The other monster is gone when it resolves | Nothing happens |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01 to R03 | the game not told; for ever; face-down too; remembered after it has left; always until the end of the turn; and its own effects for each kind of R03 |
| D02 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the journey of section 1, and R04.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with this choice then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
