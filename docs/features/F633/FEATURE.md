# F633: Effects given to monsters for custom cards

A card gives effects of its own to monsters of the field, which keep them when the card is gone.

- Request: [#633](https://github.com/SyrusKyury/tagforce-decomp/issues/633). Design issue: [#634](https://github.com/SyrusKyury/tagforce-decomp/issues/634). Design lead: SyrusKyury, with an LLM.
- Tested revision: `fabbca2`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A Normal Spell: Special Summon 1 monster from your Graveyard; as long as your LP are 2000 or less it gains 500 ATK.
2. A Normal Spell: 1 of your monsters gets "when it destroys a monster by battle, gain 700 LP". Once on a monster of the player, once on one of the game.

**Non-goals:** effects by hand, and those for the moment the monster leaves the field; effects given to Spells and Traps.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | An effect of a card can be for monsters it is given to; the card itself does not have it | |
| R02 | An action gives those effects to monsters of the field until the end of the turn, of the next turn, or as long as they are there | Also when the giving card has left the field; gone when the monster leaves |
| R03 | A given effect works for what holds, with its condition, for battles, phases, Summons, Spells and what happens to other cards | "This card" is the monster; while its effects are negated the given ones are too |
| R04 | It works on monsters of the game, besides their own effects | |
| R05 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** An effect that happens carries the number of a card and the instance of one, separately; custom cards look the program up by the number.
- **[O]** What custom cards do as long as they are there is looked up by the zone, in five places that leave out monsters of the game.
- **[O]** After an effect the game marks the card in the zone as used when the number is that of a Spell (`duel_0884FBB0`).

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| How an effect is given | An entry of the game, which holds 16 bits | A table of the port: instance, giving card, last turn |
| How many | Any number, asked for each monster all the time | Those of the last 2 cards |
| Effects by hand | The game's menu knows one card for each zone | Left out |

## 5. Data model and compatibility

- **Recipe:** `given: true` of an effect, action `give` with the cards and `until`. **Lua:** `given = true`, `Action.give_effects`.
- **`cards.bin`:** one new action, and the value 2 in byte 94 of an effect. The version stays: the page and the game are built together.
- **In a duel:** at most 64 gifts at a time; then the oldest one ends.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_card_given_at(id, i)` | Effect i of the card when it is one to give, otherwise nothing; `host_card_program_at` the other way | D01 |
| `host_slot_program(q, i, e, id)` | The effects of a card of the field, its own and the given ones | D01 |
| `host_given_phase(p, z)` | The given effects of a Standby or End Phase happen | D01 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| A card that gives and has no effect to give | Nothing happens |
| The same card gives twice | Once, for the longer time |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01 to R04 | the giver has them too; for ever; kept after it has left; not on monsters of the game; the monster goes to the Graveyard; not when it attacks; not in battle; nothing of other cards; twice; always until the end of the turn |
| D02 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the two journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
