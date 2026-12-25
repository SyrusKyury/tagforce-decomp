# F546: Answers to some attacks and effects, damage calculation and chains

Which attacks and which effects a custom card answers, effects during damage calculation, the number in the chain and what holds while a monster battles.

- Request: [#546](https://github.com/SyrusKyury/tagforce-decomp/issues/546). Design issue: [#547](https://github.com/SyrusKyury/tagforce-decomp/issues/547). Design lead: SyrusKyury, with an LLM.
- Tested revision: `43d1bf6`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A monster in the hand: when a LIGHT monster you control battles, send this card to the Graveyard; it gains the ATK of the other monster.
2. A Counter Trap: when an effect that Special Summons is activated, negate it.
3. A monster: while it attacks your opponent cannot activate Spells and Traps.

**Non-goals:** changing the target of another effect; seeing what a Set card is.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | An answer to an attack only for some targets, or only for direct attacks | Others do not offer the card |
| R02 | The other card of an event, for an action or an amount: what is attacked, what a monster battles, what did it to a card that is gone | |
| R03 | An answer to an activation only when that destroys a monster, a Spell or Trap, inflicts damage, or damage to you, makes you discard, Special Summons, draws, or uses a Graveyard | For cards of the game and of the player; one of the chosen things is enough |
| R04 | The game's own cards that ask what an effect does get the answer for custom cards | |
| R05 | A moment during damage calculation, for the field, the hand, the Graveyard and Traps, also in a direct attack | What it changes counts in this battle |
| R06 | Moments for the battle position of another monster and for the end of a chain of 2 or more | Effects that wait for the end of a chain do not go on for ever |
| R07 | The number in the chain, as a condition and as a factor | |
| R08 | A condition "a monster battles now", also for what holds as long as a card is there | From the declaration of the attack to the end of the damage step |
| R09 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** `src/libduel_eng/effect_live.c` has lists of the game's cards that destroy monsters (`duel_act_e30c0`), Spells and Traps (`duel_act_e3920`), make a player discard (`duel_act_e403c`), inflict damage (`duel_act_e4168`) or use the Graveyard (`duel_act_e50ec`). None knows a custom card.
- **[O]** There is no such list for Special Summons and draws. The cards that do it are known by their text.
- **[O]** `duel_08839360` opens the game's own window for damage calculation (kind 20) at its step 3; the damage is calculated afterwards from the numbers of then.
- **[O]** `duel_08850F44` comes to step 102 when the last link has resolved; `duel_chain.n_cleanup` is the number of links that were announced, 0 for a single one.
- **[O]** `duel.mode` bits 0 and 1 say that an attack or a damage step is going on.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| What an activation does | A guess from the category of the card | The game's lists, two lists by card text, and the program of a custom card |
| Damage calculation | A new kind of trigger | The kind for things that happen to other cards, with a flag: windows and piles already work with it |
| Effects after a chain | Told after each chain | Told unless all links were such effects |
| "While it attacks" | A prohibition with a new duration | A condition: it also serves ATK and rules |

## 5. Data model and compatibility

- **Recipe:** `aims` of an attack, `does`, pick and amount `other`, `per` link, conditions `chain` and `battle`, moments `another_battles`, `on_battle`, `another_position_changed`, `chain_over`.
- **Lua:** `targets`, `does`, `other_card`, `chain_link`, `battling` with `role`.
- **`cards.bin`:** byte 95 of a program, new values of existing fields. The version stays: the page and the game are built together.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_does(act, player)` | What the activation does, as that player sees it | D03 |
| `host_act_does(act, what)` | The answer for a list of the game | D04 |
| `host_target_fits`, `host_other` | The target of the attack; the other card | D01, D02 |
| `host_battle_counts()`, `host_chain_over(n)` | Tell the cards that wait | D05, D06 |
| `host_link_number(act, program)`, `host_battle_is(...)` | The two conditions | D07, D08 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| The other card is gone | The action does nothing; an amount uses the last number it had |
| A file with the new values in another place | Refused, as for any wrong effect |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page; no card in the lists that is not on the disc | |
| D01 | R01 | any target; direct is any |
| D02 | R02 | the attacker; the card that is gone |
| D03 | R03 | anything; the game's cards do nothing; damage to anybody is to you; zones not looked at; no lists |
| D04 | R04 | |
| D05 | R05 | no moment; any side |
| D06 | R06 | a single link; its own chain goes on; tells the monster itself |
| D07 | R07 | always one |
| D08 | R08 | any role |
| D09 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
