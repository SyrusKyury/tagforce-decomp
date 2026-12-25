# F564: Declarations and revealed cards for custom cards

A player declares something, cards are revealed, and the other actions and effects of the card ask for them.

- Request: [#564](https://github.com/SyrusKyury/tagforce-decomp/issues/564). Design issue: [#565](https://github.com/SyrusKyury/tagforce-decomp/issues/565). Design lead: SyrusKyury, with an LLM.
- Tested revision: `dddef4f`. The source was read and a prototype was run in the game's duel code (`tests/game-duel`). **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journeys.** In the card editor the player makes these cards and plays them in a duel:

1. A Continuous Trap: declare a Type; all monsters become it as long as the Trap is there.
2. A monster: once per turn reveal the top 3 cards of the Deck, add 1 to the hand, put the others on the bottom.
3. A Spell: declare a card name; the opponent discards all copies in the hand.

**Non-goals:** showing only the cards a player draws.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | A player declares a Type, an attribute, a Level, a kind of card or a name; the other player reads it | |
| R02 | A filter asks whether a card is what was declared, in the same effect and in the other effects of the card | Kept as long as the card is on the field; an effect that declares again starts anew |
| R03 | The computer declares too | What most cards of the other player have, first the monsters on the field |
| R04 | The top cards of a Deck are revealed, a number of them or until some fit a filter | They stay in place until an action takes them |
| R05 | Cards of a hand, a Deck, an extra deck, and Set cards are revealed | A Deck that was looked through is shuffled |
| R06 | A filter asks whether this effect has revealed a card | |
| R07 | The type or attribute of a card becomes the declared one | |
| R08 | A hand stays revealed as long as a card is there | |
| R09 | Nothing else changes | Cards made before give the same `cards.bin` |

## 3. Existing system and evidence

- **[O]** The game has a question for each of these: a type (`duel_0884AF34`), attributes (`duel_0884AF48`), a number (`duel_0884AFD8`), monster, Spell or Trap (`duel_0884ADAC`), a name (`duel_0884C588` with kind 0x4B). `duel_08832960` and `duel_08832974` tell the other player.
- **[O]** The list of names is made from all the cards of the game, those of the player included (`src/libduel_draw/dd_card_declare.c`).
- **[O]** The comparison with another card in a filter has a number of 3 bits, and 5 and 6 are free.
- **[O]** `duel_hand_revealed` asks for four cards of the game by number.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| What was declared | An action for each thing that can follow | A value kept for the card, and a filter: every action works with it |
| Excavated cards | One action with "how many you take, and where the others go" | A mark on the cards that were shown, and a filter; the actions that move cards exist |
| Revealing from a hand, a Deck, Set cards | An action for each | One, with zones |

## 5. Data model and compatibility

- **Recipe:** actions `declare`, `excavate`, `open_hand`; `like: { card: "declared" | "shown" }` in a filter; `attribute` and `race` can be `declared`.
- **Lua:** `Action.declare`, `reveal_top_cards`, `reveal_hand`; `compared = { with = "declared" | "revealed_cards" }`.
- **`cards.bin`:** three new actions, two values of the comparison, value 31 for an attribute and a type. The version stays: the page and the game are built together.
- **In a duel:** at most 64 declarations at a time.

## 6. Function and interface contracts

| Function | Contract | Tests |
|---|---|---|
| `host_declare(uid, kind, value)`, `host_undeclare(uid)` | Keep and forget | D01 |
| `host_declared_fits(uid, card)` | Of each kind declared one value fits; false without one | D01 |
| `host_computer_declares(p, kind, bits)` | The answer of the computer, without those in `bits` | D02 |
| `host_is_shown(uid)` | This effect has shown the card | D03 |
| `host_hand_open(p)` | The hand of p is revealed by a card of the player | D04 |

## 7. Error handling and logging

| Case | Behavior |
|---|---|
| Nothing was declared yet | No card fits |
| The Deck is empty | An effect that begins with its top cards cannot be activated |
| No card fits before the Deck ends | All were shown, none is chosen |
| More than 64 declarations | The last one is replaced |

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| W01 | Recipes, words and Lua of every choice; the Lua gives the program of the page | |
| D01 | R01, R02, R07 | one kind is enough; nothing declared fits; the old one stays; every one clears; a wrong kind of card |
| D02 | R03 | it looks at its own cards |
| D03 | R04 to R06 | everything is shown; one card too many; until does not count; the Deck is shuffled, or not; a Set card stays unknown |
| D04 | R08 | the wrong hand |
| D05 | Random duels with cards of every choice, the same with their Lua | |
| E01 | The editor | |

**With the game (W02-A):** the three journeys of section 1.

## 9. Work packages

One task: the file format, the game and the editor have to agree. Then the record.

## 10. Delivery and rollback

The project reverts W01-A. A card with these choices then shows as written by hand. The maintainer accepts the feature with the record of W02-A.
