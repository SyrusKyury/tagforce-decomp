# F596: Cards with the name of another card

A custom card has the name of another card in some places, or an effect gives a monster a name for a time.

- Request: [#596](https://github.com/SyrusKyury/tagforce-decomp/issues/596). Design issue: [#597](https://github.com/SyrusKyury/tagforce-decomp/issues/597). Design lead: SyrusKyury, with an LLM.
- Tested revision: `39d03a1`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A monster whose name is that of a card of the game on the field and in the Graveyard; it is used for a Fusion Summon that names that card.
2. A monster: choose 1 monster in the Graveyard; this card has its name until the end of the turn.
3. A Spell: a monster has the name of a card as long as it is on the field.

**Non-goals:** to take the effects of another card; two names at the same time.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | A card says its name for the field, the Graveyard or both, with a condition | Face-down, or with its effects negated, it has its own |
| R02 | An effect gives monsters a name until the end of a turn or as long as they are on the field | One that comes back has its own |
| R03 | The name is that of a written card, or of the card chosen before | |
| R04 | Filters, comparisons, "different names" and the archetypes follow the name | |
| R05 | Fusion Materials follow it, on the field and in the Graveyard | |
| R06 | The game's questions for a name on the field or in the Graveyard follow it | |
| R07 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** `card_same_name` compares two numbers and knows no places; `duel_field_same_name` and `duel_grave_find_name` ask about a card in a place.
- **[O]** `field_get_card` gives one card of the game the number of another; its effects follow, because the engine asks it for both.
- **[O]** Some effects of the game compare the numbers of cards in a pile themselves.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Where the name changes | `field_get_card`: the effects of the other card would come too | Only the questions about names |
| How it is kept | An effect entry of the game: it has room for 8 bits | A table of the port, by card, cleared when the card leaves |

## 5. Data model and compatibility

- **Recipe:** action `name` with `fits` (one card) or `as: "chosen"`, `where`, `until`.
- **Lua:** `Action.name`.
- **`cards.bin`:** one new action. The version stays: the page and the game are built together.
- **In a duel:** at most 64 given names at a time.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_field_name(p, z, id)` | The card whose name the card there has; id without a change | D01 |
| `host_grave_name(p, i)` | The same in the Graveyard | D01 |
| `host_call(uid, id, until)`, `host_uncall(uid)` | A name is given, and forgotten | D02 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| The named card is not in the game or the patch | The card keeps its own name |
| More than 64 given names | The oldest one goes |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01, R04 to R06 | everywhere; no condition; face-down; filters, the game, Fusions or counts ask for the old name |
| D02 | R02, R03 | forever; never; after leaving; nobody's name |
| D03 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
