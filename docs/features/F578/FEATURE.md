# F578: Ritual and Fusion Summons in other ways for custom cards

A custom card says where the monster and the materials of a Ritual or Fusion Summon come from, which ones, and what becomes of them.

- Request: [#578](https://github.com/SyrusKyury/tagforce-decomp/issues/578). Design issue: [#579](https://github.com/SyrusKyury/tagforce-decomp/issues/579). Design lead: SyrusKyury, with an LLM.
- Tested revision: `3968830`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A Spell: Ritual Summon 1 monster of the hand with Normal Monsters of the Deck whose Levels equal its Level.
2. A Spell: Fusion Summon with monsters of both fields.
3. A monster that is the whole requirement of the Ritual Summon of a DARK monster, used with a Ritual Spell of the game.

**Non-goals:** the Ritual Spells of the game do not take cards of the Graveyard.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | A card of any kind Ritual Summons, at any moment an effect can start | A Ritual Spell without choices stays the game's own |
| R02 | The Ritual Monster comes from the hand, the Deck, the Graveyard or the banished cards, and fits a filter | |
| R03 | The materials come from chosen places and fit a filter; their Levels are enough, or exactly the Level | No material more than needed; not possible when nothing completes the total |
| R04 | The materials are Tributed, banished or shuffled into the Deck | Those of the Graveyard are banished |
| R05 | Monsters of the opponent, and the card itself as a material that is needed, for both Summons | |
| R06 | A Fusion Summon takes banished materials, and only those that fit a filter | |
| R07 | A card is enough alone for a Ritual Summon, or is banished from the Graveyard for it, for the monsters a filter describes | The first also with Ritual Spells of the game |
| R08 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** The game keeps a table of Ritual Monsters and Spells; `duel_088B2460` takes monsters of the hand and the field, one after the other, and refuses one that is more than needed (`duel_088B1EAC`).
- **[O]** A Ritual Spell of the player already uses that code, for any Ritual Monster of the hand.
- **[O]** `host_fuse_do` is a Fusion Summon of the port with places, a filter for the monster and three ways to use the materials.
- **[O]** The byte 13 and the second filter of both actions are not used.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Other Rituals | Changes in the game's Ritual code for each place | A Ritual Summon of the port, next to its Fusion Summon; the game's own stays for the plain one |
| Which material can be chosen | Any, and a check at the end | Only one with which others can complete the total: nobody gets stuck |
| "Enough alone" | A rule of the monster; all 32 are used | An action that holds, like *Counts as 2 Tributes* |

## 5. Data model and compatibility

- **Recipe:** `ritual` with `from`, `where`, `exact`, `consume`, `filter`, `fits`, `both`, `itself`; `fusion` with `fits`, `both`, `itself`; `ritual_material`.
- **Lua:** `Action.ritual_summon`, `Action.fusion_summon`, `Action.ritual_material`.
- **`cards.bin`:** one new action, and bytes that were 0. The version stays: the page and the game are built together.
- **In a duel:** at most 16 materials.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_rite_sum(of, top, left, least, exact)` | Some of the levels complete the total, none more than needed | D01 |
| `host_rite_offer` | The cards that can be the next material | D01 |
| `host_rite_plain` | The game's own code does it | D01, D03 |
| `host_ritual_whole(p, card, uid, id)` | The card is enough alone for monster id | D03 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| No monster or not enough Levels | The effect cannot be activated |
| The materials are gone when it resolves | Nothing is given up, no Summon |
| The Monster Zones are full | The first material has to leave one |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01 to R05 | exact is more; too many cards; any monster, material or place; not itself; never the opponent; Tributed twice; levels do not count |
| D02 | R05, R06 | one field; not itself; any material; banished ones stay |
| D03 | R07 | for all monsters; one kind for the other; the plain Spell does not see it |
| D04 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
