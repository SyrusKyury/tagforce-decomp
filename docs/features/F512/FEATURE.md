# F512: Custom cards that answer and negate

Monsters and Quick-Play Spells answer an activation; Traps and Quick-Play Spells answer what happens to cards and players; Spells and Traps can be forbidden one without the other.

- Request: [#512](https://github.com/SyrusKyury/tagforce-decomp/issues/512). Design issue: [#513](https://github.com/SyrusKyury/tagforce-decomp/issues/513). Design lead: SyrusKyury, with an LLM.
- Tested revision: `faa39f7`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A monster: when a Spell is activated, negate it.
2. A Trap: when a monster you control is destroyed by battle, Special Summon 1 monster from your Deck.
3. A monster: no Traps can be activated.

**Non-goals:** changing the target of an effect; answering an effect because of what it would do ("that would destroy a card"); negating your own Summons.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | A face-up monster, or one in the hand, answers an activation and can negate it, as often as it can | Two Spells in one turn are negated; a card outside of the filter is not |
| R02 | Whose activation, attack or Summon: the opponent's, yours, both | An answer without the choice stays for the opponent |
| R03 | Only an activation that targets this card, or a card of yours that fits a filter | One without targets, or with another target, is not answered |
| R04 | A Trap or Quick-Play Spell is activated when a card is destroyed, sent to the Graveyard, banished or returned to the hand, or a player draws, gains life points or takes damage, with the filters and causes those events have for other cards | Also after a battle, in the damage step |
| R05 | A Spell or Trap that is destroyed while it is Set has an effect | Not when it was face-up |
| R06 | Spells and Traps are forbidden one without the other | "Spells and Traps" stays both |
| R07 | The computer player uses these answers, not against itself | |
| R08 | Nothing else changes | Cards made before give the same `cards.bin`; without such a card no window opens that did not open before |

## 3. Existing system and evidence

- **[O]** An event of the duel is written with `duel_088AFD5C` (`src/libduel_eng/effects_088AFD5C.c`), which opens a window in which both players can activate a card; `duel_08869ACC` tests a Set card against each event of the window.
- **[O]** Outside of a group of events that function keeps only the last one, so an added event could replace one of the game.
- **[O]** The events of other cards and of players already exist for cards on the field (`host_tell` in `include/host_causes.h`), with causes and filters.
- **[O]** A link of the chain has its targets (`duel_act_target2`).
- **[O]** In the damage step only the cards in `duel_card_zone_ok` can be activated.
- **[O]** The computer answers with the cards of two tables of the game (`src/libduel_eng/ai_cond6.c`), which do not have the player's cards.
- **[I]** A Spell or Trap that has been used goes to the Graveyard while the game accepts no events: it opens no window, for the game's cards either.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Events for Traps | The game's own events, each with its other layout | The same events the cards on the field have, as two more kinds of the window, written only when a card in a hand or Set waits for them |
| An added event outside of a group | It replaces the event of the game | It is put beside it |
| Monsters that negate | A new kind of effect | The effect for both players' turns, which waits for one thing; without the limit of once per turn |
| Computer | Entries in the game's tables | After the tables: the player's cards that wait for something, when they can |
| Prohibition | A change of the old one | Two more; the old one stays both |

## 5. Data model and compatibility

- **Recipe:** moments `quick_activation`, `from_hand_activation`, `on_destroyed`, `on_sent_to_graveyard`, `on_banished`, `on_returned_to_hand`, `on_draw`, `on_gain_lp`, `on_damage`, `set_destroyed`; `aims { card, filter }`; `turn` also for `on_attack`, `on_summon` and `on_activation`; prohibitions `spells` and `traps`.
- **Lua:** the same, with `targets`.
- **`cards.bin`:** a bit in byte 1 of a program, bytes 15, 60, 93 and 94, the filter at 116, two bits of the prohibitions. The version stays: the page and the game are built together.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_window(kind, ev)` | Writes the event for the window when a card in a hand or Set waits for it | D03, D05 |
| `host_card_answers(id, kind)` | 1 for a Trap or Quick-Play Spell that waits for such an event | D03 |
| `host_answers_now(id, kind, link)` | 1 when the card can answer in the damage step too | D03 |
| `host_answer_ok(action, link, player, program, when)` | The attack, Summon or activation is of the right player | D01, D04 |
| `host_aims_fit(action, link, program, player)` | One of the targets of the link is what the program says | D02 |
| `host_forbids_card(player, id)` | 1 when the player cannot activate this Spell or Trap | D07 |
| `host_computer_answers(player, link)` | The computer activates one of the player's cards that can answer | D06 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| The window is full | The added event is left out, never one of the game |
| A file with the new bytes in another place | Refused, as for any wrong effect |
| A script by hand that breaks the rules | The console says why and the card is without that effect |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01, R02 | once per turn; the own Spell negated |
| D02 | R03 | targets not looked at |
| D03 | R04, each event | no window; not in the damage step; cause ignored |
| D04 | R02 for a Summon | |
| D05 | R05 | also when face-up |
| D06 | R07 | against itself |
| D07 | R06 | both forbidden |
| D08 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
