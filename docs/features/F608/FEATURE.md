# F608: Closed zones and columns for custom cards

A custom card closes free zones as long as it is on the field, and finds the cards in its own column.

- Request: [#608](https://github.com/SyrusKyury/tagforce-decomp/issues/608). Design issue: [#609](https://github.com/SyrusKyury/tagforce-decomp/issues/609). Design lead: SyrusKyury, with an LLM.
- Tested revision: `d9eb478`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A monster: when it is Summoned, 2 Monster Zones of the opponent cannot be used; they are free again when it leaves.
2. A monster: once per turn destroy the cards in its column.

**Non-goals:** to choose the zones; to choose where a monster moves.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | An effect closes 1 to 5 free Monster Zones, or Spell and Trap Zones, of a player or of both | Zones with a card are not among them |
| R02 | They are closed as long as the card is face-up on the field with its effects | A card that comes back starts anew |
| R03 | The game does not use a closed zone, for a person and for the computer | |
| R04 | A filter asks for the cards in the column of the card, on both sides, also Set ones | |
| R05 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** Two cards of the game close zones; `duel_zone_usable` asks for them, and all the counts and choices of free zones ask it.
- **[O]** The opponent looks at the field from the other side: zone 0 of one player is in front of zone 4 of the other.
- **[O]** In a filter the comparison with *revealed cards* goes alone, and bit 5 of its byte is not used.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Which zones | A choice with the game's cursor, which only knows cards | The outer free zones |
| How they are kept | An entry of the game, which names the card by number | A table of the port, by card, asked in `duel_zone_usable` |

## 5. Data model and compatibility

- **Recipe:** action `block` with `side`, `n`, `zone`; `like: { card: "column" }` in a filter.
- **Lua:** `Action.close_zones`, `compared = { with = "column" }`.
- **`cards.bin`:** one new action and one bit that was 0. The version stays: the page and the game are built together.
- **In a duel:** at most 16 effects that close zones at a time.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_zone_blocked(p, z)` | A custom card closes this zone now | D01 |
| `host_same_column(r, of)` | The two zones are one above the other | D02 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| No free zone | The effect cannot be used |
| Fewer free zones than asked for | All of them are closed |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01 to R03 | not asked; never open again; face-down; one zone; zones with a card; the wrong kind; the wrong player |
| D02 | R04 | both players from the same side; two columns; itself; no Set cards |
| D03 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the two journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
