# Primitives for custom cards

What an effect made in the [card editor](duel-engine/CARD-AUTHORING.md) can do in the game, compared with the script functions of
[EDOPro](https://projectignis.github.io/scrapi-book/api/namespaces/Duel.html), and how each part is done. The list started from what the
editor could not express on 23 December 2026.

*Done* means: in the editor, in the card file, carried out by the game's own duel engine, with a scenario in `tests/game-duel` whose name
starts with the number. No row has been tried in the finished game with a disc yet.

The column *In the game* names the function the game uses for its own cards, or the place where it asks about a card of the player. The numbers in it are cards of the game
that do the same.

| | Primitive | EDOPro | In the game | State |
|---|---|---|---|---|
| P01 | Negate an attack | `Duel.NegateAttack` | command `0x20`, as `0x1404` | done |
| P02 | End the Battle Phase | `Duel.SkipPhase(PHASE_BATTLE)` | command `0x1C`, `duel_08886E3C` | done |
| P03 | Negate a Summon | `Duel.NegateSummon` | events `0x1F`-`0x21`, `duel_08886C04`; also a monster's own way from the hand | done |
| P04 | Negate an activation and leave the card | `Duel.NegateActivation` | flags of the chain link, `duel_088CBAA4` | done |
| P05 | Negate the effects of face-up cards | `EFFECT_DISABLE` | `duel_0886BCDC` asks `host_slot_change` | done |
| P06 | Change Level, attribute, type | `EFFECT_UPDATE_LEVEL`, `EFFECT_CHANGE_ATTRIBUTE`, `EFFECT_CHANGE_RACE` | `field_props.c` | done |
| P07 | Tokens with any attribute, type, Level, ATK, DEF | `Duel.CreateToken` | `duel_0882619C`, as `0x12D2`. They have the name and picture of the game's own Token `0x14F9` | done |
| P08 | Counters: put, remove, pay, count, as a condition | `Card.AddCounter`, `Duel.RemoveCounter` | `duel_088CC284`, `card_get_group_value_1983`. One kind of counter | done |
| P09 | Moments of the other player's turn; triggers and an effect by hand for Continuous and Field Spells and Traps | `EVENT_PHASE`, `EFFECT_TYPE_FIELD` | the step machines of the two phases, `host_watch` | done |
| P10 | What a player cannot do: attack, enter the Battle Phase, activate Spells and Traps, Special Summon, Normal Summon, draw, take battle damage | `EFFECT_CANNOT_*` with a player | a note on the player, asked by `host_forbidden` | done, for this turn or the next one too |
| P11 | Look at a hand, or at the top of a deck | `Duel.ConfirmCards`, `Duel.ConfirmDecktop` | `duel_088C7810`, the list of cards | done |
| P12 | Put the top cards in order; act only on the first cards; put a card on top or at the bottom | `Duel.SortDecktop`, `Duel.GetDecktopGroup`, `Duel.MoveToDeckTop` | command `0x57` | done |
| P13 | More moments: leaves the field, banished, inflicts battle damage, destroys by battle, another monster is Summoned, a Spell resolves, chosen by an effect, drawn | `EVENT_LEAVE_FIELD`, `EVENT_REMOVE`, `EVENT_BATTLE_DAMAGE`, `EVENT_BATTLE_DESTROYING`, `EVENT_SUMMON_SUCCESS`, `EVENT_CHAIN_SOLVED`, `EVENT_BECOME_TARGET`, `EVENT_DRAW` | `leave_field.c`, `duel_draws.c`, `chain_resolve.c`, `ai_08820618.c` | done |
| P14 | One of several actions, chosen by the player | `Duel.SelectOption` | the game's question with yes and no, one action after the other | done |
| P15 | "And if you do" | result of the action before | `host_run.did` | done |
| P16 | More effects for the same moment on one card | several `Effect` | triggers follow each other, for the others the player is asked | done. Not for Summoned in any way together with flipped |
| P17 | Equip a monster to a monster | `Duel.Equip` | `duel_088CA184`, `duel_088C8B70` | done, with an amount of ATK |
| P18 | Control for good; two monsters change sides | `Duel.GetControl`, `Duel.SwapControl` | `duel_field_controller`, `duel_088CA270` | done |
| P19 | The extra deck as a place | `LOCATION_EXTRA` | pile `0xC` | done |
| P20 | Special Summon to the other field, in Defense, face-down | parameters of `Duel.SpecialSummon` | `duel_0882619C` | done |
| P21 | The opponent chooses | the player of `Duel.SelectMatchingCard` | the list opens for the other player | done |
| P22 | Scripts written by hand | the whole card script | the game carries out only the choices of the editor | **not yet** |

## Outside of the list

These are in EDOPro and not here. They need rules this game does not have, or were left out on purpose.

- Synchro, Xyz, Pendulum and Link Summons, their materials and zones: the game is from 2006.
- Changing the damage calculation, redirecting an attack to another monster, more than two attacks.
- Copying the name or the effects of another card.
- Winning or losing the duel by an effect, extra Normal Summons, extra turns.
- Counters with different names on the same card, Tokens with a name and a picture of their own.
- The effects of monsters as something a player cannot use (P10 covers Spells and Traps).

## How a row is added

1. A verb, a moment or a field in `duel/content/patch-js/card_writer.js` (choices, limits, the sentence), and the form in
   `duel/release/browser-solo/editor.js`.
2. Its number in `platform/web/ui/lib/game_cards.js` and `include/host_cards.h`; `platform/pc/cards.c` refuses what is out of range.
3. What it does in `include/host_effects.h`. A question of the game about its own cards gets one line under `#ifndef __MWERKS__`.
4. A card in `tests/game-duel/cards.js` and a scenario in `duel_test.c`. `write_all.js` tries the choice with every kind of card.
