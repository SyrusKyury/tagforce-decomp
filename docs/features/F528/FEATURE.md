# F528: Longer effects, more phases and conditions to stay for custom cards

Effects at the end of the Battle Phase, from the Graveyard in the Standby and End Phase, and instead of the draw; changes that last until the next turn; cards that leave when a condition is met; payments as actions; Summons forbidden only for some monsters.

- Request: [#528](https://github.com/SyrusKyury/tagforce-decomp/issues/528). Design issue: [#529](https://github.com/SyrusKyury/tagforce-decomp/issues/529). Design lead: SyrusKyury, with an LLM.
- Tested revision: `88a4910`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A monster: at the end of the Battle Phase, if it attacked, it goes back to the Deck and another monster comes from the Deck.
2. A monster: if there is no Field Spell, it is destroyed.
3. A monster: neither player can Special Summon monsters, except DARK monsters.

**Non-goals:** Synchro Summons; the start of the Battle Phase and of the Main Phases as moments; a prohibition for some monsters that lasts for a turn without a card on the field.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | An effect at the end of the Battle Phase, in your turn, the opponent's or both | Once in each turn |
| R02 | The Standby and End Phase also for a card in the Graveyard or a monster in the hand | On the field such an effect does nothing; an effect of the field stays as it was |
| R03 | An effect instead of the normal draw | The game asks; with a yes there is no draw, with a no there is; one effect in a turn |
| R04 | A change or a rule lasts until the end of the next turn; a rule also while the monster stays | Without the choice it ends with the turn, as before |
| R05 | As long as a card is there, it is destroyed as soon as a condition is met | Of two cards that exclude each other the last one goes |
| R06 | Paying life points and revealing cards of a hand are actions; revealing is a cost too | The last life points are never paid |
| R07 | As long as a card is there: no Normal or Special Summon of some monsters, or of all but some; no cards from the Deck to the hand but by drawing; no banishing | Other monsters can be Summoned |
| R08 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** The Standby Phase and the End Phase ask the player's cards on the field one after the other (`src/libduel_eng/ai_088451E8.c`, `ai_088420F4.c`).
- **[O]** The end of the Battle Phase starts in `duel_0883E63C`, step 0 (`ai_08839360.c`); the draw is steps 4 to 6 of `duel_0883F3A0` (`ai_0883F0DC.c`), which cards of the game skip by adding 3 to the step.
- **[O]** The timed entries of a monster have a number of turns in the high half of their kind, which `duel_effects_tick` counts down; the player's rules (kind 4) ended with the turn in any case.
- **[O]** Between two steps the game runs its checks (`duel_088C3F80`), some of them not while damage is calculated; there its own cards destroy themselves.
- **[O]** A prohibition is asked for a player, not for a monster (`host_forbidden`).

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Phases from the Graveyard | More loops in each phase | The events that other cards already wait for, told once per phase |
| Self-destruction | A trigger with a Chain | One of the checks between two steps, as for the game's cards |
| "Pay or destroy" | A special action | Two actions, *Pay* and *Destroy*, in the choice that exists |
| Prohibition for some monsters | An action of its own | The filter of the prohibition that exists |

## 5. Data model and compatibility

- **Recipe:** moments `battle_end` and `draw_phase`; `waits` for the phases; `until: "next_turn"` for changes and rules, `"field"` for rules; verbs `perish`, `pay`, `reveal`; cost `reveal`; `filter` and `except` of `forbid`; prohibitions `deck_to_hand` and `banish`.
- **Lua:** the same, as `Action.destroy_itself`, `pay_life_points`, `reveal`, `which` and `except`.
- **`cards.bin`:** bytes 91 and 92 of an action, the last two bits of the prohibitions, two moments, three actions, one cost. The version stays: the page and the game are built together.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_phase(phase)` | Tells the cards that wait, once in a turn; 1 when it has just done it | D01, D02 |
| `host_no_draw(player)` | 1 when an effect took the place of the draw of this turn | D03 |
| `duel_effects_tick` | Counts down the player's rules too; 15 turns mean "while it stays" | D04 |
| `host_perishes()` | Destroys one card whose condition says so; 1 when it did | D05 |
| `host_forbids_summon(player, id, what)` | 1 when a card forbids this Summon of this monster | D07 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| A card that cannot be destroyed has to go | It stays, and the check goes on with the others: no endless loop |
| *This card is destroyed* without a condition | The editor gives it one |
| A file with the new bytes in another place | Refused, as for any wrong effect |
| A script by hand that breaks the rules | The console says why and the card is without that effect |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01 | told again and again |
| D02 | R02 | any phase; twice on the field |
| D03 | R03 | draws anyway; a second effect |
| D04 | R04 | one turn only; a lasting rule ends |
| D05 | R05 | face-down; without the condition; the first one goes |
| D06 | R06 | pays the last points; no payment; other cards revealed |
| D07 | R07 | `except` ignored; everything forbidden; one kind of Summon not asked; a search or a banishment goes on |
| D08 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
