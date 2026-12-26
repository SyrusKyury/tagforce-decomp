# F584: Cards that equip themselves, and monsters as Continuous Spells

A custom monster, Trap or Continuous Spell becomes an Equip Card of a monster, and monsters lie in the Spell and Trap Zone as Continuous Spells.

- Request: [#584](https://github.com/SyrusKyury/tagforce-decomp/issues/584). Design issue: [#585](https://github.com/SyrusKyury/tagforce-decomp/issues/585). Design lead: SyrusKyury, with an LLM.
- Tested revision: `e618c83`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A Trap: equip this card to 1 monster of the opponent; it loses 500 ATK and cannot attack.
2. A monster: when it is destroyed, place it in your Spell & Trap Zone as a Continuous Spell; a Spell Summons it from there.
3. A Trap: Special Summon a banished monster and equip it with this card; when this card leaves the field, destroy that monster.

**Non-goals:** effects of monsters that lie in the Spell & Trap Zone; the moments *When the equipped monster...* for monsters.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | A card equips itself to a monster, chosen, chosen before, or the one the effect is about | From the field, the hand, the Graveyard, or after a battle |
| R02 | It stays, gives what its effect for the equipped monster says, and leaves with the monster | |
| R03 | A monster that is an Equip Card comes back with a Special Summon of itself, and does nothing else by hand | |
| R04 | Monsters go to the Spell and Trap Zone, face-up, without effects; a Special Summon takes them from there | |
| R05 | A monster is equipped to a monster chosen before, also from the Deck and the banished cards | |
| R06 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** The game links a card of the Spell and Trap Zone to a monster (`duel_088C8B70`), for monsters too; the card leaves with it.
- **[O]** `duel_0884FBB0` sends a Spell or Trap to the Graveyard after its effect, but for some kinds and some cards by number.
- **[O]** A monster that comes from a pile as an equipment is face-down after command 0x3F, and what it gives as an effect does not count then; 0x41 has it face-up.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Union, which does a part of it | More kinds of Union | An action, for every card and moment |
| What the card gives | Fields of the action | The moment *To the monster it is equipped to*, which exists |
| A Trap that stays | Only Continuous Traps | A question in `duel_0884FBB0`: is it on a monster |

## 5. Data model and compatibility

- **Recipe:** actions `wear` and `lay`; `onto` for `equip`; the zone `spell_trap` for `summon`.
- **Lua:** `Action.equip_itself`, `Action.place_as_spell`; `to_chosen` for `Action.equip`.
- **`cards.bin`:** two new actions, one byte that was 0. The version stays: the page and the game are built together.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_wear_it(a, p, r)` | The card goes to monster r from wherever it is | D01 |
| `host_lay(p, r)` | Monster r goes to the zone of p | D02 |
| `host_stays_on(p, z, uid)` | A custom card that is on a monster now | D01 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| No free place, or no monster | The effect cannot be activated |
| The monster is gone when it resolves | A Trap goes to the Graveyard |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01 to R03, R05 | the Trap leaves; face-down; its place is needed in a battle; a Summon from its own zone; nothing by hand; to itself |
| D02 | R04 | nothing is placed; none can come from there |
| D03 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
