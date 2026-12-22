# Field ledger (US, static-only)

Rows from the W01 reports, read at revision `c1b800a0`. Columns follow the specification (section 4): revision, symbol,
width, signedness, unit, readers, writers, conversion, confidence and test ID. "Readers" and "writers" list what the
reports traced, not everything that exists. Confidence is always `static-only` or `inferred`: nothing was run, so nothing is
`observed-US`. The source report of each row is in the last column.

| Symbol | Width | Signed | Unit | Readers | Writers | Conversion | Confidence | Test | Report |
|---|---|---|---|---|---|---|---|---|---|
| `CardProp.unk0` (card id) | 13 bits | no | card id | `card_prop`, mapping tools | none in the game; loaded from `CARD_Prop.bin` | none | static-only | T07 | W01-B |
| `CardProp.atk` | 9 bits | no | value / 10; `0x1FF` = unknown | `card_get_atk`, `card_get_atk_q` | none in the game | ordinary: x10, `?` -> 0; query: x10, `?` -> 0xFFFF | static-only | T07 | W01-B |
| `CardProp.def` | 9 bits | no | value / 10; `0x1FF` = unknown | `card_get_def`, `card_get_def_q` | none in the game | as `atk` | static-only | T07 | W01-B |
| `CardProp.in_game` | 1 bit | no | flag | `card_get_flag31` | none | 0 or 0xFFFF | static-only | T07 | W01-B |
| `CardProp.attribute`, `kind`, `level`, `type` | 4, 4, 4, 5 bits | no | legacy names for category, attribute, level and type | stat getters | none | none | static-only | T07 | W01-B |
| `CardProp.prop5_hi`, `prop6_hi` | 3 bits each | no | icon and raw rarity | activation and shop | none | [field map](../../duel-engine/CARD-DATABASE.md) | static-only | T07 | W13-A |
| `CardIndex.name_off`, `desc_off` | 32 bits | no | byte offset into the text blob | `card_get_name`, `card_get_desc` | none | none; offset not checked against the blob | static-only | T07 | W01-A, W01-B |
| `CARD_IntID.bin[id - 4000]` | 16 bits | no | table index | `card_index_from_id` | none | id below 4000 -> 0; **no upper bound** on the index read | static-only | T07 | W01-B |
| `card_db` table pointers (14) | pointer | n/a | into `card_db_buffer` | every card lookup | `card_db_load` | not cleared when a reload starts; one buffer, no generation number | static-only | T01 | W01-A |
| `DuelCard.id` | 13 bits | no | card id | the whole engine | deck builders, take/put | ID zero and kind 9 (Token) skipped in hand, grave and zone F | static-only | T03 | W01-C |
| `DuelCard.owner` | 1 bit | no | player | uid derivation | builders | bit 0 of the uid | static-only | T03 | W01-C |
| `DuelCard.uid_hi` | 8 bits | no | uid bits 1-8 | uid derivation | `duel_uid_next` | wraps at 0x100 into live uids | static-only | T03 | W01-C |
| instance id (`uid`) | 9 bits (derived) | no | `owner + uid_hi * 2` | `duel.list[uid]` | builders | index into 512 entries, unchecked | static-only | T03 | W01-C |
| `duel.list` | 512 entries | n/a | `DuelCard` | everything by uid | three deck builders, `req_088D28F8.c:707` | capacity not checked on write | static-only | T03 | W01-C |
| `duel.effects` | 513 entries (0 unused) | n/a | `DuelEffect` | field stats, tick, resolution | `duel_effect_alloc` | allocation scans with no bound | static-only | T04 | W01-G |
| `DuelEffect.kind` / `kind_hi` | 4 + 4 bits | no | effect kind / timer | stats, tick | `duel_slot_effect_add` | kinds >= 6 hold a slot address in `src` | static-only | T04 | W01-G |
| `DuelEffect.src` | 16 bits | no | card id (kinds 1-5) or `player | zone << 8` (kinds >= 6) | stats, cleanup | adders, `duel_effect_set` | the meaning depends on the kind | static-only | T04 | W01-G |
| `DuelEffect.arg`, `next` | 16 bits each | no | argument, list link | list walks | adders | no cycle guard | static-only | T04 | W01-G |
| `DuelAct.b3_4` | 2 bits | no | selects one of four descriptor tables | `card_desc.c` | action builders | kind `0x23` redirects to the main table without fallback | static-only | T05 | W01-E |
| descriptor tables | 0x2FC / 0x1C6 / 0xAF / 0xD5 entries | n/a | handlers | resolution, CPU evaluation | static | defaults asymmetric: condition and two handlers -> 1, resolve -> 0 | static-only | T05 | W01-E |
| `DuelStats.atk/def/batk/bdef` | 32 bits | **yes** | points | `duel_field_stats` | derived per call | not limited to the 9-bit card value; derived values above 5100 exist | static-only | T03 | W01-B, W01-G |
| event record: `duel_ev_kind`, `duel_w_08919670` | int, unsigned | n/a | kind 1-20, player | `duel_ev_run` | every `duel_ev_set*` | a single slot, overwritten; kind 0 or above 20 stalls the chain | static-only | T05 | W01-H |
| `duel_ev_data[8]` | 16 bits x 8 | no | event arguments | the kind's runner | setters | words not set keep the previous event's value | static-only | T05 | W01-H |
| answer block `duel_w_0891968C` | 16 bytes at `Duel + 0x3830` | no | count then 7 halfwords | question runners, chain resolution | 40+ writers and message `0x1F` | shared with chain scratch and dice results; no event number | static-only | T05 | W01-I |
| `duel_must_answer(p)` inputs `unk3798`, `unk37a0`, `unk37d4` | int | n/a | state flags | `dmgr_main.c` timers | engine | meaning unresolved | static-only | T05 | W01-I |
| `DuelResults.n_duels`, `duels[3]` | 16 bits, 3 entries | no | series results | `duel_series_result` | `duel_finish` | no bound on `n_duels`, no repeat guard | static-only | T01 | W01-J |
| view accessors `dv_zone_card_id` etc. | int | n/a | id, uid, face-up | draw modules | none | returns the real id; each caller must hide it | static-only | T19 | W01-J |

Rows marked "unresolved" in a source report stay unresolved here.
