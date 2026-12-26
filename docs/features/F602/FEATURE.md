# F602: Gemini monsters for custom cards

A custom monster is a Normal Monster until its player Normal Summons it again, or an effect wakes it.

- Request: [#602](https://github.com/SyrusKyury/tagforce-decomp/issues/602). Design issue: [#603](https://github.com/SyrusKyury/tagforce-decomp/issues/603). Design lead: SyrusKyury, with an LLM.
- Tested revision: `82ca024`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A Gemini that gains 700 ATK: it is Summoned, in the next turn Summoned again, and has its effect.
2. A Spell that makes a Gemini an Effect Monster, without a Normal Summon.
3. A Gemini with an effect when it is destroyed: only if it was awake.

**Non-goals:** the menu for Summons; cards of the game that ask for Normal Monsters.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | Until it is awake its effects and rules do nothing | |
| R02 | Its player wakes it by the Normal Summon of the turn, once | Not possible when that is used or forbidden |
| R03 | An effect of another card wakes it without a Normal Summon | Only a Gemini that is not awake can be chosen |
| R04 | It sleeps again when it leaves the field or is turned face-down | What happens because it left still happens, if it was awake |
| R05 | Asleep on the field, and in the Graveyard, it is a Normal Monster for the filters of custom cards | |
| R06 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** The game has no Gemini: its frames are Toon, Spirit and Union.
- **[O]** The negated state of a monster, which the port can add, stops its lasting effects and rules.
- **[O]** The Normal Summon of the turn is a flag of the player (bit 17), and `duel_can_special_summon` in the source asks whether a Normal Summon is possible.
- **[O]** `card.toml` already allows the ability `gemini`.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| The second Summon | The game's menu and Tribute code for a monster that is on the field | An effect by hand that uses the Normal Summon, as Union has one |
| Asleep | Two versions of the card | One card with a state, by its number in the duel |

## 5. Data model and compatibility

- **Recipe:** ability `gemini`; action `wake`, with `pick: "self"` for the second Summon.
- **Lua:** `Action.wake_gemini`.
- **`cards.bin`:** class 4 and one new action. The version stays: the page and the game are built together.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_gemini_asleep(p, z)` | A face-up Gemini that is a Normal Monster now | D01 |
| `host_gemini_can(a, g)` | An effect of the card itself can happen | D01 |
| `host_wake(a, p, s, r)` | It is an Effect Monster from now on | D01 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| The Normal Summon is used before the effect resolves | It stays a Normal Monster |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01 to R05 | always awake; effects too early, or from the Graveyard; nothing after it left; the Normal Summon not asked for or not used; awake after coming back or face-down; no Normal Monster; any monster wakes |
| D02 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
