# F482: A faster speed for the animations of a duel: Extreme

The animations of a duel get a speed above the highest one of the game. It takes the place of the slowest.

- Request: [#482](https://github.com/SyrusKyury/tagforce-decomp/issues/482). Design issue: [#483](https://github.com/SyrusKyury/tagforce-decomp/issues/483). Design lead: SyrusKyury, with an LLM.
- Tested revision: `6d09518`. The source was read. **The game was not run** for this design.
- Work packages: [WORKPACKAGES.csv](WORKPACKAGES.csv).

Claims about existing behavior are marked **[O]** observed in the source at the tested revision, **[I]** inferred from it, or **[U]** unknown.

## 1. Product intent

**Journey.** In the options the player moves the speed of the animations to the right of the highest one and reads *Extreme*. In the next duel the cards jump to their place and the effects pass quickly. After saving and loading, the choice is still there.

**Goals:** a clearly shorter duel with the same moves; nothing new in the save.

**Non-goals:** the speed of the messages, the fast-forward of the port, new values for the three speeds that stay.

## 2. Requirements

| ID | Requirement | Observable acceptance |
|---|---|---|
| R01 | Faster | With *Extreme* every animation that follows the option is at least as fast as at the highest speed of today, and moves of cards, effects, coins, arrows and character scenes are faster |
| R02 | Nothing is skipped | Every effect comes to its end, makes each of its sounds once and calls whoever waits for it |
| R03 | The option | The options of the duel, of the title screen and of the PDA have four choices: the three faster ones of today, in the same order and with their names, then *Extreme* at the right end |
| R04 | The save | Its format does not change. The choice stays after saving and loading |
| R05 | Rules | The duel engine never reads the speed: the same moves and results |
| R06 | Nothing else changes | The three speeds that stay have the same numbers. The default stays. The byte match of every module is unchanged |

## 3. Existing system and evidence

- **[O]** The option is two bits of the save, `b1_3_4` (`include/game.h`), 0 the slowest and 3 the fastest. All four values are in use.
- **[O]** What follows it, all in `src/libduel_draw`: `dd_speed_tab` 0.5, 1, 2, 5; the time of a move `dd_speed_moves` 0.5, 0.375, 0.25, 0.1 seconds; `dd_anim_speed` 0.5, 1, 2, 3; `dd_anim_step` 1, 1, 2, 2 pictures; `dd_cutin_speed_tab` 1, 1, 2, 2; a formula in `dd_select_anim.c`.
- **[O]** Three places compare the value itself: `>= 3` in `dd_cobj2.c`, `<= 1` in `dd_cmove.c`, `< 2` in `dd_cutin.c`.
- **[O]** The counters of the effects are compared with `>=`, never with `==`, and the sounds with "reached and not yet played". So a larger step ends the effect sooner and skips no end.
- **[O]** Some effects make as many sparks in a picture as the step is large.
- **[U]** Whether their lists have room for a larger step. S02 decides, and the step of such an effect stays 2 where they have not.
- **[O]** The three option screens hold the value, count it up and down and take its name from texts 14 to 17 of the game.
- **[O]** The duel engine does not read the option. The tutorial and the free duels put 1 and 2 in it and give it back at the end.

## 4. Strategy and architectural decisions

| Question | Rejected | Chosen |
|---|---|---|
| Where to keep a fifth value | One of the unnamed bits beside the option: an unmodified game could write them | No fifth value. *Extreme* takes the place of the slowest speed, as the maintainer decided |
| Which number it gets | Moving the others down: saves of today would get another speed | It uses the number of the slowest, 0. The others keep theirs |
| Order in the menus | The order of the numbers, *Extreme* on the left | The screens hold the place, not the number, and turn one into the other when they read and write |
| How fast | No animation at all: effects start others and call who waits | Every animation runs, in fewer pictures |

**Consequence:** a save that has the slowest speed today has *Extreme* in the port, and one with *Extreme* has the slowest speed in an unmodified game. The player can change it in the options.

## 5. Data model and compatibility

The save does not change. Number 0 of the option means *Extreme* in the port.

| | Highest today | Extreme |
|---|---|---|
| `dd_speed_get` | 5 | 10 |
| Time of a move | 0.1 s | 0.034 s: two pictures. Never 0, because the code divides by it |
| `dd_anim_speed` | 3 | 6 |
| `dd_anim_step` | 2 | 4 |
| Character scenes | 2 pictures | 4 pictures |
| `dd_select_anim.c` | value 3 | value 4 in the same formula |

## 6. Function and interface contracts

All under `#ifndef __MWERKS__`.

| Function | Contract | Tests |
|---|---|---|
| `host_speed_level(int value)` in `include/host_speed.h` | 4 for number 0, else the number: the order of the speeds, for comparisons and formulas | S01 |
| `host_speed_place(int value)`, `host_speed_value(int place)` | From the number to the place in the menu, 0 to 3, and back | S03 |
| The five functions of section 3 | For number 0 the values of section 5, else those of today | S01, S02 |
| Texts of the three screens | Place 3 is written *Extreme* in every language, with the font of the game; the others keep the text of the game | S03 |

## 7. Error handling and logging

There is no new error: every number of the option is valid.

## 8. Test and acceptance plan

| ID | Test | Wrong versions it must reject |
|---|---|---|
| S01 | The game's functions with each number of the option: those of 1 to 3 as at the tested revision, those of 0 faster than those of 3 | *Extreme* still counted as the slowest in a comparison |
| S02 | The effects whose lists follow the step, run by the game's code to the end at each speed with the address sanitizer: they end, each sound once, no write outside | a list that is too short |
| S03 | The three screens: from the left end to the right and back, names, reading and writing the option | *Extreme* on the left; the number and the place mixed up |
| S04 | A move of a card at each speed ends in its place with whole numbers | a time of 0 |

Two tests of the mouse change with the option: one reads the value inside the options of a duel, one compares that screen with the game before the mouse. They must keep checking every other row as before.

Existing suites that must pass: `tests/game-duel`, `tests/game-cards`, `tests/pointer`, `python3 tools/port_guard.py`.

**With the game (W02-A):** the same duel at the highest speed and with *Extreme*: time, effects of a Fusion, of a coin and of damage; the choice in the three screens; saving and loading.

## 9. Work packages

One task for the code, because the speed without the menus would only turn the slowest one into the fastest. Then the record.

## 10. Delivery and rollback

The player chooses another speed. The project reverts W01-A; saves need nothing. The maintainer accepts the feature with the record of W02-A.
