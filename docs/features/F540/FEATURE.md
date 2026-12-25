# F540: More filters and numbers for custom cards

Filters for the highest or lowest number, for what has happened to a card and for different names; actions that take as many cards as others; amounts from life points, events and several cards; ATK and DEF "?"; a Summon nobody can answer.

- Request: [#540](https://github.com/SyrusKyury/tagforce-decomp/issues/540). Design issue: [#541](https://github.com/SyrusKyury/tagforce-decomp/issues/541). Design lead: SyrusKyury, with an LLM.
- Tested revision: `a69b994`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A monster with ATK and DEF ?: 1000 for each card in your hand; nobody can answer its Summon.
2. A Spell: destroy the monster your opponent controls with the highest ATK.
3. A monster: discard any number of cards; return as many cards of your opponent to the hand.

**Non-goals:** cards whose Levels or ATK together make an exact number; a filter that compares with the damage that was taken.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | Of the cards an action can take only those with the highest or lowest ATK, DEF or Level | Between equal ones the player chooses; "all" takes the equal ones and no more; a face-down card is not compared |
| R02 | Only cards something has happened to: destroyed, by battle or by an effect, sent to the Graveyard, banished, Summoned in a certain way, attacked, Tributed, discarded; in this turn, or by this card; with an Equip Card or counters now | What happened before a card moved on does not count |
| R03 | Different names, for the cards an action takes and for cards that are counted | |
| R04 | An action takes as many cards as others: those that paid, those chosen before, cards in some zones, those used for the Summon, the die | With 0 it cannot happen |
| R05 | An amount is the difference of the life points, the points the event is about, or a number of several cards together; a Level becomes that of another card; draw until the hand has so many | |
| R06 | ATK and DEF can be ?, worth 0 until an effect says how much; the editor offers one | A card with ? and no such effect is refused with the reason |
| R07 | A rule: when the monster is Summoned no other card or effect starts because of it, and nothing negates the Summon | Other Summons are answered as before |
| R08 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** A filter has 20 bytes; the high halves of the Level bytes and three bits of the byte for face and position are free.
- **[O]** What happens to cards is written down for conditions (`include/host_history.h`), with its cause and turn.
- **[O]** The game's card data has a value for ? (0x1FF): `card_get_atk` gives 0, `card_get_atk_q` 0xFFFF, which the screens show as ?. The page writes it already; `duel/catalog` refused such a card when only an effect of the original game computes it.
- **[O]** A Summon opens a window before it (`duel_ai_atk_08821C80`) and one after it (`src/libduel_eng/ai_08820618.c`); effects that wait for it start with `duel_0884F30C` in between.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| The highest ATK | A part of the filter, asked card by card | The list of what can be chosen is reduced afterwards |
| Several names on the field | Targets one by one by the game | Such a choice does not target |
| As many as were paid | The number at the activation | Not a target: it is chosen when the cost is paid |
| ? | A new field | The value the game has, with an effect that holds |
| Unanswered Summon | A Chain limit for both windows | The windows do not open |

## 5. Data model and compatibility

- **Recipe:** `rank`, `was`, `this_turn`, `by_this`, `different` of a filter; `number` of an action; amounts `behind`, `ahead`, `event`, `cards`; mode `until` of `draw`; `of` for `level`; rule `summon_unanswered`.
- **Lua:** the same, as `only`, `happened`, `this_turn`, `by_this_card`, `different_names`, `for_each`, `until_hand_has`.
- **`cards.bin`:** the free bits of a filter, byte 93 of an action, four sources of an amount, the last bit of the rules. The version stays: the page and the game are built together.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_keep(filter, list, n, chosen)` | Leaves the best ones, and one of each name | D01, D03 |
| `host_was(filter, card)` | 1 when that has happened to the card since it came where it is | D02 |
| `host_step_count(action, player, step)` | How many cards the step takes | D04 |
| `host_event_points(player, program)` | The points of the event | D05 |
| `host_summon_quiet(player, zone)`, `host_quiet(uid)` | The Summon of that monster has no window; no effect of this card starts now | D07 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| More than 60 cards for one action | 60 |
| A file with the new bits in another place | Refused, as for any wrong effect |
| A script by hand that breaks the rules | The console says why and the card is without that effect |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01 | no rank; the lowest is the highest; more than the equal ones; face-down compared |
| D02 | R02 | any turn; any cause; any card; any Summon; any Equip Card |
| D03 | R03 | counted twice; chosen twice |
| D04 | R04 | always one |
| D05 | R05 | the other difference; a fixed amount; draws anyway; its own Level |
| D06 | R06 | |
| D07 | R07 | a window after it; negated; effects of monsters; quiet for ever |
| D08 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
