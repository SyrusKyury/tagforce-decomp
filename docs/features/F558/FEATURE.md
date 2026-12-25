# F558: Cards linked to a card, activations of Continuous cards and Trap Monsters

A Continuous card has an effect at its activation, a card can be linked to others as long as it is there, and a Trap can become a monster.

- Request: [#558](https://github.com/SyrusKyury/tagforce-decomp/issues/558). Design issue: [#559](https://github.com/SyrusKyury/tagforce-decomp/issues/559). Design lead: SyrusKyury, with an LLM.
- Tested revision: `5b9b607`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A Continuous Trap: Special Summon a monster of the Graveyard; when one of the two leaves the field the other one is destroyed.
2. A Continuous Trap: a monster of the opponent cannot attack and loses 700 ATK as long as the Trap is there.
3. A Continuous Trap that becomes a monster with 1600 ATK.

**Non-goals:** links to banished cards that come back.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | Continuous and Field cards have an effect at their activation, Continuous Traps also in answer to an attack, a Summon or an activation; the card stays | |
| R02 | They have the moments of leaving the field, being destroyed and going to the Graveyard; every Spell and Trap has the last one | |
| R03 | An action links the cards it takes to this card | The link ends when one of them leaves its place; the same card that comes back is not linked |
| R04 | When this card leaves the field a linked card is destroyed, banished, goes to the hand, the Deck or the Graveyard, or control of it goes back; or nothing | Without a chain |
| R05 | A filter asks whether a card is linked to this card, for what holds, for conditions and for amounts | "None left" is true only after there was one |
| R06 | A Continuous Trap becomes an Effect Monster with a type, attribute, Level, ATK, DEF and position, and is still a Trap | Filters, attacks and other effects see a monster with these values |
| R07 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** `platform/pc/cards.c` accepts the moments of an activation for every Spell and Trap; only the page leaves them out for Continuous and Field cards.
- **[O]** `host_perishes` in `include/host_effects.h` is asked between two steps of the game and destroys cards by a rule, without a chain.
- **[O]** A filter has a number for what has happened to a card, 1 to 14 used, 15 free.
- **[O]** The game's Trap Monsters (0x1472, 0x1636, 0x172F, 0x1809) are cards of the Monster Zone with bit 9 of its flags and an entry with source 0x1472; their values are looked up by the number of the card in `field_props.c` and `field_bonus.c`.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| "That monster" | A pick of its own for each action | A filter: all that exists for "all monsters that..." works with it |
| "As long as this card is there" | A duration for each change | What holds, for linked monsters |
| The Trap that goes with the monster | An option of the link | *Destroys itself* with a condition, which exists |
| Trap Monsters | A Token with the picture of the Trap | The game's own mark |

## 5. Data model and compatibility

- **Recipe:** `link` of an action, `was: "linked"` of a filter, action `become_monster`.
- **Lua:** `link`, `happened = "linked"`, `Action.becomes_monster`.
- **`cards.bin`:** byte 94 of an action, value 15 of a filter, a new action. The version stays: the page and the game are built together.
- **In a duel:** at most 64 links at a time; they are forgotten when a duel starts.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_link_add(from, to, ends, fresh)` | Writes a link, once | D01 |
| `host_linked(from, to)`, `host_never_linked(uid)` | What the filter and a condition ask | D01, D02 |
| `host_links_leave(uid, player)` | The card leaves its place: its links end, and what follows is noted | D01, D03 |
| `host_link_ends()` | Carries out one of the notes; 1 when it did something | D03 |
| `host_trap_monster(id)` | The values of the monster Trap id becomes, or 0 | D04 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| A linked card cannot be destroyed | It stays, without a link |
| More than 64 links | The next ones are not written |
| No free Monster Zone for a Trap Monster | It cannot be activated |
| A file with the new values in another place | Refused, as for any wrong effect |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R03 | linked to all; only the first card; the link stays when the card goes |
| D02 | R05 | gone before it came |
| D03 | R04 | no ending; always destroyed; *nothing* destroys too; control stays |
| D04 | R06 | no values; not a monster for filters; no mark; the Level of a Trap; the wrong position |
| D05 | R01, R02 | |
| D06 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
