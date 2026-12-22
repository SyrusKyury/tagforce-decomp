# Card database evidence map

This is the semantic vocabulary for W13-A and W13-B. The original C functions keep their historical names and behavior. Sources are the EU R6.27 research compilation, database sections 5–16, and the US checkout at f9c89aa. Counts refer to historical EU observations, never a new US census.

## CARD_Prop.bin

Each record consists of two little-endian 32-bit words. Bits below are local to each word, numbered from the least significant bit. The research called these prop1 and prop2. The reader calls them prop0 and prop1. Preserve both words unmodified.

| Word | Bits | Reader | Meaning and evidence |
|---|---|---|---|
| 0 | 0–12 | card_id | External ID, distinct from row index and duel UID |
| 0 | 13–21 | atk_raw | Multiply by 10 unless 511 |
| 0 | 22–30 | def_raw | Same encoding as ATK |
| 0 | 31 | flag31, active | Presence flag. Set on all 2,479 active EU rows. Preserve row zero |
| 1 | 0–3 | kind | Card category. Legacy CardProp.attribute and card_get_attribute |
| 1 | 4–7 | attribute | Element or family sentinel. Legacy CardProp.kind and card_get_kind |
| 1 | 8–11 | level | Raw 0–15. Schema restrictions apply later |
| 1 | 12–14 | icon | Spell/Trap subtype, legacy prop5_hi |
| 1 | 15–19 | type_ | Monster race or card family, not the TOML type enum |
| 1 | 20–22 | rarity_raw | Legacy prop6_hi. No verified conversion to pack tier names |
| 1 | 23–31 | reserved_raw | Zero in the active EU sample. Meaning unresolved. Preserve nonzero bits |

Unknown ATK or DEF becomes zero in ordinary getters and 65535 in query getters. Export as the text "?" at the schema boundary. A stored 0 means an actual zero. Reject negative, non-multiple-of-ten and above-5100 numeric exports. Never quantize 1801 to 1800.

## Why the names differ

The [EU packer](../../reference/TF1Effects/src/tf1_new_card.c) writes kind first and attribute second. EU static getters at 0x477C8 and 0x47754 agree. The [US reference vector](../formats.md) for ID 4007 has second word 0x00408810. It yields Normal Monster, LIGHT, level 8, Dragon, rarity code 4. Inverting the nibbles yields Effect Monster and dynamic attribute.

The [US getters](../../src/BOOT/card_db.c) provide three independent cross-checks. card_is_monster tests the high nibble below 8 for nonzero IDs. card_is_attribute9 tests the low nibble for a Token. card_get_attribute_icon maps low values 2 and 3 to the same Fusion class 3. This derived class is distinct from the stored icon. Swapping the C accessors would silently change existing callers. The [reader](../../duel/import/reader/card_db_reader.py) exposes semantic field names at the import boundary instead.

## EU value dictionaries

| Field | Codes in numerical order |
|---|---|
| kind | 0 Normal, 1 Effect, 2 Fusion, 3 Fusion Effect, 4 Ritual, 5 Ritual Effect, 6 Toon, 7 Spirit, 8 Union, 9 Token, 13 Spell, 14 Trap. Codes 10–12 and 15 unobserved |
| attribute | 0 dynamic/none, 1 LIGHT, 2 DARK, 3 WATER, 4 FIRE, 5 EARTH, 6 WIND, 7 DIVINE, 8 Spell, 9 Trap |
| type_ 0–8 | 0 dynamic/none, 1 Dragon, 2 Zombie, 3 Fiend, 4 Pyro, 5 Sea Serpent, 6 Rock, 7 Machine, 8 Fish |
| type_ 9–16 | 9 Dinosaur, 10 Insect, 11 Beast, 12 Beast-Warrior, 13 Plant, 14 Aqua, 15 Warrior, 16 Winged Beast |
| type_ 17–24 | 17 Fairy, 18 Spellcaster, 19 Thunder, 20 Reptile, 21 Divine-Beast, 22 Spell, 23 Trap, 24 Ticket |
| icon | 0 normal/none, 1 Counter, 2 Field, 3 Equip, 4 Continuous, 5 Quick-Play, 6 Ritual. Code 7 unobserved |
| rarity_raw | 0 on 1,513 cards, 1 on 510, 3 on 300, 4 on 156. Other codes unobserved |

DIVINE, Divine-Beast and Ticket have historical labels but no active EU examples. Dynamic Tokens need separate treatment. Never create an invented race, pack membership or rarity from missing evidence. The TOML validator treats Counter as Trap-only, Field/Equip/Quick-Play/Ritual as Spell-only and Continuous/Normal as shared. The raw reader remains lossless even when the schema cannot represent a row.

## Related tables and validation

- CARD_IntID maps external ID minus 4000 to a little-endian 16-bit index. Zero means absent. Report an out-of-range or contradictory mapping and keep it out of id_to_index. Preserve the underlying row.
- CARD_Indx contains pairs of byte offsets into localized UTF-16LE name and description streams. The historical 2,480-row pack has 2,481 pairs. The last pair gives both stream lengths. Check it when present. Small synthetic packs may omit it.
- CARD_Pass is one 32-bit printed password per row. CARD_Sort is a localized 16-bit rank. Nonzero EU ranks form a permutation of 1 through 2479. Rebuild sort and initial-letter navigation for each language.
- CARD_SamePict stores a count then pairs of internal index and extra image count. The US getter returns zero without the table, one for an unlisted row, otherwise one plus the extra count.
- CARD_Genre stores three little-endian 16-bit words. Read bit i from word i divided by 16, shifted by i modulo 16. The UI synthesizes 0 from new-card state and 35 from alternate images. Positions 36–47 were zero in the EU sample.

| Stored genre positions | Search semantics in order |
|---|---|
| 1–5 | Banish, destroy Spell/Trap, destroy monster, deck destruction, hand destruction |
| 6–10 | LV, Toon, Spirit, Union, Fusion material |
| 11–15 | Token, Flip, position change, control change, negate effect |
| 16–20 | Attribute, Type, return, draw, search |
| 21–25 | Recover from Graveyard, stat change, piercing, destruction resistance, attack restriction |
| 26–30 | Direct attack, multiple attacks, damage, LP recovery, Spell Counter |
| 31–34 | Chance, Special Summon, Normal Summon restriction, game original |

Before promoting W13-B, run a local US census. Compare counts, unknown codes, index mismatches, text bounds, unused bits and subtype combinations. Record deviations by edition. Retain opaque original C behavior for unsupported rules. Do not infer a summoning prohibition or an archetype from a search flag.
