# F511: Effects about battles for custom cards

What a custom monster, or a card for monsters, does with a battle: before and after the damage, only while it is calculated, to the damage, to the attack itself.

- Request: [#511](https://github.com/SyrusKyury/tagforce-decomp/issues/511). Design issue: [#514](https://github.com/SyrusKyury/tagforce-decomp/issues/514). Design lead: SyrusKyury, with an LLM.
- Tested revision: `d666607`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. After damage calculation, when it battles a monster: banish both.
2. A Field Spell: if a Warrior attacks a monster with a higher ATK, it gains 1000 ATK during damage calculation only.
3. The opponent takes the battle damage you would take from the battles of this card.

**Non-goals:** more than two attacks on the same monster; an effect that is activated while the damage is calculated, from the field or the hand; a direct attack that only some monsters allow.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | Before the damage | The effect happens before a face-down target is turned; without its target the battle ends without damage |
| R02 | After the damage | It happens after the destroyed monsters have gone, also for a card that is in the Graveyard by then |
| R03 | Which battle | A filter for the other monster; only as attacker, only as target, or both. Not for a direct attack |
| R04 | Only in the calculation | ATK, DEF, rules and damage with *only if the monster it battles is* hold for the damage of that battle and at no other time. The other monster's ATK is the one before such changes, so two of them do not depend on each other |
| R05 | Damage of a monster | None, half, double, or for the other player; what it inflicts, or what its player takes from its battles |
| R06 | Cost of an attack | Life points add up, never the last ones; or one other monster. Who cannot pay cannot attack |
| R07 | The attack | Another monster of the attacked player becomes the target, or the attack becomes direct |
| R08 | Destroyed monsters | A rule: their effects are negated |
| R09 | Nothing else changes | Cards made before give the same `cards.bin` and the same battles |

## 3. Existing system and evidence

- **[O]** `duel_08839360` (`src/libduel_eng/ai_08839360.c`) is the start of the damage step: step 1 posts the effects of the game's cards before a target is turned, step 3 the changes of ATK for one battle; `duel_0883D798` is its end, after the destroyed cards have left. `duel_08837250` ends the battle when one of the two is gone.
- **[O]** `duel_088482F8` (`battle_calc.c`) compares the two and writes who takes how much from which monster; it already asks the cards of the player about protections and damage.
- **[O]** The game's own costs of an attack are in `duel_088385C8` (to pay) and `attack_check.c` (whether one can).
- **[O]** The commands `0x19` and `0x1A` begin an attack on a monster and on a player; the game's cards that change the target send them again.
- **[O]** The game marks a destroyed monster whose effect is negated in the field `w34` of the fighter.
- **[U]** How the numbers of ATK look in the finished game while they change.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Changes for one battle | An effect that starts and ends | What holds, with a condition about the other monster that is only true during the calculation. It works for the card, for all monsters and for an Equip Spell, and for rules and damage too |
| The other monster's ATK | The one of now: two such effects ask each other for ever | A copy from the moment before the calculation |
| After the battle | The step where the destroyed cards are kept outside of the zones | Its end: every action finds them where they are |
| Damage | A rule for each kind | One action with what changes and whose damage |
| One more rule | A place among the others | After the last one: the numbers of the older ones stay |

## 5. Data model and compatibility

- **Recipe:** moments `battles`, `battled`, `equipped_battled` with `role`; `only: { card: "foe", role, not, filter }`, where the filter can be compared with `each`, the monster that changes; actions `battle_damage { change, whose }`, `attack_cost { n or pay: "tribute" }`, `retarget`, `attack_player`; rule `negates_destroyed`.
- **Lua:** the same as `Action.change_battle_damage`, `attack_cost`, `change_attack_target`, `make_attack_direct`, `battling_monster`, `role`.
- **`cards.bin`:** moments 47 and 48, actions 54 to 57, one bit of the rules, byte 90 of an action. The version stays: the page and the game are built together.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_battle_begins(player)` | Tells attacker and target on the field, face-up | D01 |
| `host_battled(player)` | Tells both wherever they are, and the Equip Spells of those on the field; ends the calculation | D02, D08 |
| `host_calculated(on)` | Writes down the two monsters with their ATK and DEF; 0 ends it | D03 |
| `host_foe_fits(source, player, action, monster)` | 1 when this monster is in the battle with that part and the other one fits | D03, D07 |
| `host_monster_damage(player, zone, whose, points, back)` | The points after the changes of this monster | D04 |
| `host_attack_cost(player, zone, tribute)` | Life points, and whether a monster | D05 |
| `TFWriter` | Keeps the new fields only where they mean something; sentence and Lua | W01 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| The new target is gone or cannot be attacked | The game's own check: the attacker chooses again |
| A file with the new fields in another place | Refused, as for any wrong effect |
| A script by hand that breaks the rules | The console says why and the card is without that effect |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01, R03: attack and defense, face-down | told in every battle |
| D02 | R02, R03 with destroyed and surviving monsters | only on the field |
| D03 | R04: as attacker, as target, directly, before and after the battle | the ATK kept after it |
| D04 | R05, both kinds | the two mixed up |
| D05 | R06, for the card and for all, for both players | not asked before the attack |
| D06 | R07, by a Trap and by a monster | the old target attacked |
| D07 | R08 and protections against some monsters | |
| D08 | The Equip Spell | |
| D09 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
