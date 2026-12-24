# LV monsters and cards that name each other

How the game carries out "level up" and "level down", which of its cards belong together, and how a card of the player joins them. The numbers
come from the code: `card_id_remap_1a6c` in `src/BOOT/card_groups.c` (which LV monsters the text of a card names), the listing in
`src/libduel_eng/effects_088B2D0C.c` (what each effect brings), and the step machines of the phases, `ai_0884451C.c` and `ai_088400B0.c`.

## The lines

| Line | Members | Levels up |
|---|---|---|
| Ultimate Insect | LV1 `0x17D1`, LV3 `0x1822`, LV5 `0x185E`, LV7 `0x18AF` | Standby Phase, each of the first three |
| Horus the Black Flame Dragon | LV4 `0x17D2`, LV6 `0x17D3`, LV8 `0x17D4` | End Phase, after it destroyed a monster by battle |
| Dark Mimic | LV1 `0x17D5`, LV3 `0x17D6` | Standby Phase |
| Mystic Swordsman | LV2 `0x17D7`, LV4 `0x17D8`, LV6 `0x1823` | End Phase, after it destroyed a monster by battle |
| Armed Dragon | LV3 `0x17D9`, LV5 `0x17DA`, LV7 `0x17DB`, LV10 `0x198C` | LV3 in the Standby Phase, LV5 in the End Phase after it destroyed a monster by battle; LV10 comes from the hand by Tributing LV7 |
| Silent Swordsman | LV3 `0x1812`, LV5 `0x1814`, LV7 `0x1816` | Standby Phase; LV5 only after it inflicted battle damage by a direct attack |
| Silent Magician | LV4 `0x1817`, LV8 `0x181A` | Standby Phase, with 5 Spell Counters |
| Winged Kuriboh | LV10 `0x1906` | only by Transcendent Wings `0x1907` |

The monster sends itself to the Graveyard and the next one comes from the hand or the Deck. The condition "destroyed a monster" is an entry
`0x17D2` on the zone, written in the damage step (`ai_08839360.c`).

## What a card names

`Level Up!` (`0x17F5`) sends one of these monsters to the Graveyard and brings one **named in its text**, not simply the next one. So for the last
card of a line it brings the one before it: the game has no other "level down".

| Sent | Brings |
|---|---|
| Ultimate Insect LV1 / LV3 / LV5 / LV7 | LV3 / LV1 or LV5 / LV3 or LV7 / LV5 |
| Horus LV4 / LV6 / LV8 | LV6 / LV8 / LV6 |
| Dark Mimic LV1 / LV3 | LV3 / LV1 |
| Mystic Swordsman LV2 / LV4 / LV6 | LV4 / LV6 / nothing |
| Armed Dragon LV3 / LV5 / LV7 / LV10 | LV5 / LV7 / LV5 / LV7 |
| Silent Swordsman LV3 / LV5 / LV7 | LV5 / LV7 / LV5 |
| Silent Magician LV4 / LV8 | LV8 / LV4 |
| Winged Kuriboh LV10 | nothing |

`Level Modulation` (`0x1944`) takes any LV monster of the Graveyard that was properly Summoned. All of these are the list
`card_is_in_group_198c`, the archetype `lv` of the editor.

## Other cards that bring a certain card

They use the same listing with a card written in the code. In the editor this is the filter *One card*.

| Card | Brings |
|---|---|
| Time Wizard | Dark Sage |
| Elegant Egotist | Harpie Lady, Harpie Lady Sisters |
| Great Dezard | Fushioh Richie |
| Paladin of White Dragon | Blue-Eyes White Dragon |
| Dark Flare Knight | Mirage Knight |
| A Deal with Dark Ruler | Berserk Dragon |
| Sage's Stone | Dark Magician (`0xFC9`) |
| The Agent of Creation - Venus | Mystical Shine Ball |
| The First Sarcophagus | Spirit of the Pharaoh |
| Peten the Dark Clown, Theinen the Great Sphinx, Des Frog | another copy of itself |
| Hand of Nephthys | Sacred Phoenix of Nephthys |
| Release Restraint | Gearfried the Swordmaster |
| Commander Covington | Machiners Force |
| Transcendent Wings | Winged Kuriboh LV10 |
| Attack Reflector Unit | Cyber Barrier Dragon |
| `0x19D8`, with White Magician Pikeru or Ebon Magician Curran | Princess Pikeru, Princess Curran |
| Clock Tower Prison | Destiny Hero - Dreadmaster |
| Macro Cosmos | Helios - The Primordial Sun |
| Chrysalis Dolphin, Contact | Neo-Spacian Aqua Dolphin |

## A line of your own

1. On each monster open **LV line** in the card editor (`lv_names` in card.toml, at most two) and write the monsters its text names. They can be yours or
   the game's. The card then counts as an LV monster for every card of the game.
2. **Add: levels up in the Standby Phase** or **after it destroys a monster** writes the usual effect. It is an ordinary effect and can be changed: the cost
   *Send this card to the Graveyard*, then a Special Summon of cards whose *LV line* is *The next Level of this card*.
3. For the higher ones choose *How it is Summoned*: only by effects.

- `Level Up!` brings what the monster names. A card of yours that names the last card of a line of the game, with a higher Level, goes on with that line:
  `Level Up!` on Armed Dragon LV10 brings an LV12 that names it.
- *The next Level* and *The Level before* look in both directions: it is enough that one of the two names the other.
- A level up counts as a proper Summon, so the monster can come back from the Graveyard later.
- A Spell that levels down: send 1 of your monsters to the Graveyard, then Special Summon from the Graveyard or Deck with *The Level before the cards chosen before*.

Checked in `tests/game-duel` (P57). The game's own `Level Up!` needs the tables of the disc: the test only checks what it asks for.
