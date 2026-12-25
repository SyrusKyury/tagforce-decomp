# F510: Equip Spells with rules, costs and moments of their own

An Equip Spell of the player says which monsters can have it, what it costs, and what happens at more moments than "as long as it is there".

- Request: [#510](https://github.com/SyrusKyury/tagforce-decomp/issues/510). Design issue: [#515](https://github.com/SyrusKyury/tagforce-decomp/issues/515). Design lead: SyrusKyury, with an LLM.
- Tested revision: `3870749`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes three Equip Spells and plays them in a duel:

1. Equip only to a Warrior; 700 ATK; when it is sent to the Graveyard, 500 damage to the opponent.
2. Pay 800 LP: a monster of the Graveyard comes back and has the card; when the card is destroyed, so is the monster.
3. Control of the equipped monster, as long as it has the card.

**Goals:** these, and the moments and conditions they are made of; Equip Spells made before stay the same.

**Non-goals:** a Trap or a monster that becomes an Equip Card of another monster; moving an Equip Spell to another monster; amounts taken from the equipped monster outside of "as long as it is there".

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | Who can have it | The activation offers only the monsters that fit side and filter. Without one the card cannot be activated |
| R02 | Condition, cost, more actions | They work as for a Normal Spell. If its monster is gone when it resolves, the card goes to the Graveyard and the next actions do not happen |
| R03 | From the Graveyard | The chosen monster is Special Summoned and has the card |
| R04 | Moments of the card | Sent to the Graveyard, destroyed, destroyed by an effect, leaves the field, Standby and End Phase, by hand once per turn, by hand from the Graveyard |
| R05 | Moments of its monster | It declares an attack, inflicts battle damage, destroys a monster by battle; not for other monsters |
| R06 | "The equipped monster" | Actions and conditions can take it, also after the card has left while the monster is still there |
| R07 | Control | The monster is on the side of the card's player as long as it has the card, then it goes back |
| R08 | Nothing else changes | An Equip Spell without these choices goes on any face-up monster, and gives the same `cards.bin` as before |

## 3. Existing system and evidence

- **[O]** `host_effect_desc` (`include/host_effects.h`) gives every Equip Spell of the player one description: any face-up monster, no condition, no cost.
- **[O]** `program_good` (`platform/pc/cards.c`) refuses the moments of a monster for a Spell; `timings` (`card_writer.js`) offers an Equip Spell only what holds.
- **[O]** The game keeps the link as an entry of kind 10 on the monster. `duel_slot_e1854` gives the monster of a card, and still does while `duel_088CC8EC` handles the card that leaves.
- **[O]** The game sends an Equip Card away with its monster, through the same function.
- **[O]** `duel_field_controller` (`src/libduel_eng/control.c`) asks the entries of kind 10 for card 0x1322 and three others: the side of the card is the side of the monster.
- **[U]** How the card and the monster that changes sides look in the finished game.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Where the filter is | A field of the card | An action of its own, *equip this card to a monster*, first in an effect for the activation. Condition, cost and other actions then need nothing new |
| A monster of the Graveyard | Two actions, Summon and equip | The same action with another zone: the activation can check both at once |
| Moments of its monster | The names a monster's effects have | Names of their own (`equipped_attacks`...): the sentence of the effect does not depend on the card. In the file they are the same numbers |
| The monster after the card has left | The game's entry, which is gone | Its instance, written down when the card gets it and when it leaves |
| Control | An action that lasts until something ends it | What holds as long as the card is there, as for the game's own cards |

## 5. Data model and compatibility

- **Recipe:** `{ verb: "attach", side, from: ["monster"] or ["graveyard"], count: 1, filter, position }`, only first, only with `timing: "activate"` of an Equip Spell. `pick: "equipped"` in the other moments. `verb: "control"` with `timing: "equipped"`.
- **Lua:** `Action.equip_this_card { cards = { ... } }`, `equipped_monster`, `when = "equipped_attacks"`, `"equipped_battle_damage"`, `"equipped_destroys"`, `Action.take_control` with `when = "equipped"`.
- **`cards.bin`:** action 53; nothing else is new, the version stays. The page and the game are built together, so an older game never reads it.
- An older editor shows such an effect as written by hand. Nothing is stored in a save.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `TFWriter.normalizeProgram` | For the activation of an Equip Spell the first action is `attach`, no other one is; no luck and no choice between actions | W01 |
| `host_attach(act, monster)` | Links the card to the monster and writes the monster down | D01 to D03 |
| `host_wearer(card, out)` | The monster it is on; after it has left, the one it was on, if that is still in a Monster Zone; else 0 | D04 |
| `host_post_equips(player, zone, kind, when, event)` | Tells the Equip Spells on this monster, not the monsters used as equipment | D05 |
| `host_equip_controls(player, zone)` | 1 when this Spell takes control and its condition holds | D06 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| The monster is gone or face-down when the card resolves | R02 |
| `attach` in another place of a damaged file, or on another card | The file is refused, as for any wrong effect |
| A script by hand that breaks the rules of `equip_this_card` | The console says why and the card is without that effect |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; every combination read back; the Lua gives the program of the page | the action missing or twice |
| D01 | R01, R02 with the person and with the computer, in the game's duel code | the filter not asked; the next actions after a lost target |
| D02 | R03, and the monster destroyed with its card | the monster comes without the card |
| D03 | R08 | |
| D04 | R04, R06 | the monster forgotten when the card leaves; another monster taken |
| D05 | R05 in whole battles | told to every Equip Spell |
| D06 | R07, back after the card is gone | control kept |
| D07 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor: the action, its choices, the new moments | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
