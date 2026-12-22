# W01-B · Field widths, stat scale and the unknown-stat value (U02, U03)

- Claim: SyrusKyury/tagforce-decomp#1 · branch `agent/W01-B` · base SHA `0ff9bb82c984ef2f465740b33b8499d2dd9351ee`
- Edition: US (ULUS-10136), decompiled C source in this repository. No EU offsets were used.
- Method: **static source reading only**. No game data was opened, no build was made and the game was not run.
  Every row below is marked `static-only`, `synthetic` or `unresolved`. Nothing is marked `observed-US`.
- Line numbers refer to the base SHA.

## Summary

1. A card's base ATK and DEF are stored in 9 bits each, as the value divided by ten. The representable values are
   0, 10, …, 5100. The raw value `0x1FF` (511) is reserved for the unknown stat (`?`). Any value that is not a multiple of
   ten, or is above 5100, cannot be stored (for example 1801 or 5110).
2. There are two getters for each stat, and they disagree only on `0x1FF`:
   - `card_get_atk` / `card_get_def` (ordinary) return **0** for `?`.
   - `card_get_atk_q` / `card_get_def_q` (query) return **0xFFFF** (65535) for `?`.
3. The duel engine uses the ordinary getter for the **base stats on the field** (`?` counts as 0 there). It uses the query
   getter for **thresholds and selections** (`ATK 1500 or less`, "monster in hand with the highest ATK"). The value
   0xFFFF either fails every `<` / `<=` threshold or is excluded by an explicit `!= 0xFFFF` test. Display code turns
   0xFFFF into −1 and draws `?`.
4. Counterexample (required by the part): in `duel_draws.c`, one drawn card is tested twice. `card_get_atk(id) >= 1500`
   uses the ordinary getter, and `card_get_atk_q(id) <= 1500` uses the query getter. A `?` monster satisfies **neither**.
   An engine that used one getter for both, or treated `?` as a visible number (0 or 65535), would wrongly accept a `?`
   monster in one of the two branches.
5. U02: `card_index_from_id` returns table index 0 for every id below 4000. Above that it reads a 16-bit index from
   `CARD_IntID.bin` with **no upper-bound check**. Name, text and property lookups all go through it, so they inherit the
   same missing bound.

## Field widths

| Field | Where | Width | Meaning | Mark |
|---|---|---|---|---|
| `CardProp` record | `include/card_db.h:12-25` | 8 bytes per card | property record, indexed by table index | static-only |
| `CardProp.unk0` | `card_db.h:13` | 13 bits (bits 0–12 of word 0) | `docs/formats.md` says it holds the card id; the name in the header is still `unk0` | static-only (meaning from an existing doc, not re-checked) |
| `CardProp.atk` | `card_db.h:14` | 9 bits (13–21) | ATK / 10; `0x1FF` = `?` | static-only |
| `CardProp.def` | `card_db.h:15` | 9 bits (22–30) | DEF / 10; `0x1FF` = `?` (same getter shape as ATK) | static-only |
| `CardProp.in_game` | `card_db.h:16` | 1 bit (31) | `card_get_flag31` turns it into 0 or 0xFFFF (`card_db.c:483-486`) | static-only |
| `CardProp.attribute`, `kind`, `level`, `type` | `card_db.h:17-22` | 4, 4, 4, 5 bits | legacy names in layout order. Read these as category, attribute, level and card type. See [field map](../../CARD-DATABASE.md) | static-only |
| `CARD_IntID.bin` entry | `card_db.h:42`, `card_db.c:449` | u16 | id − 4000 → table index | static-only |
| `CardIndex` | `card_db.h:7-10` | 2 × u32 | name and description byte offsets | static-only |
| `DuelCard.id` | `include/duel.h:9` | 13 bits | card id inside the duel (max 8191, so the whole id range 4000–6957 fits) | static-only |
| `DuelStats.atk/def/batk/bdef` | `include/duel.h:88-91` | 32-bit signed `int` | current and base stats during a duel. They are not limited to 9 bits, so derived values above 5100 are representable | static-only |

## Stat scale

The ordinary and query getters (`src/BOOT/card_db.c:576-611`) multiply the stored 9-bit value by ten. The only special
case is `0x1FF`. So:

| Stored raw | Ordinary (`card_get_atk`) | Query (`card_get_atk_q`) |
|---|---|---|
| 0 | 0 | 0 |
| 1 | 10 | 10 |
| 0x1FE (510) | 5100 | 5100 |
| 0x1FF (511) | 0 | 0xFFFF (65535) |

A synthetic recomputation of this table (Python arithmetic copying the getters, no game data) gave the same values.
See the handoff for the command. Because the stored form is "value / 10", the encoder of a future card package must
**reject** 1801, not round it to 1800 or 1810. It must also reject 5110 and above, because 5110 would encode as `0x1FF`
and silently become `?`. This report did not find the original game's encoder, so this is an `inferred` requirement
taken from the decoder.

## Who reads which getter

Static `grep` over `src/` at the base SHA:

- **Base stats in the duel: ordinary getter (`?` → 0).** `src/libduel_eng/field_stats.c:1133-1134` and
  `src/libduel_eng/field_bonus.c:289-290` copy `card_get_atk` / `card_get_def` into `DuelStats`. The ordinary getter is
  also used by the CPU (`ai_*.c`, `ai_cond*.c`), by effects (`effects_p.c`, `effects_r.c`, `effects_u.c`, …),
  `duel_result.c` and `libduel_draw/dd_event_cmd.c`.
- **Thresholds and selections in the duel: query getter (`?` → 0xFFFF).** These include `duel_draws.c:341` (`<= 1500`),
  `effects_088B2D0C.c:19`, `effects_088B3360.c:107,260,330`, `effects_088B4560.c:123,671,788,874`,
  `effects_088B7D94.c:361`, `effects_088B9CC8.c:126,205`, `effects_088BB8C0.c:267`, `effects_088BC9E0.c:340`, `effects_r.c:718,756`. They all
  compare with `<` or `<=` a constant (1500, 2000 or 1200), which 0xFFFF fails.
- **Explicit exclusion of `?`.** `act_cond2.c:3718-3720`, `effects_l.c:200-202` and `effects_08865F2C.c:318-319` read
  the query value and skip it when it equals 0xFFFF.
- **Display: query getter, then −1.** `libduel_draw/dd_info.c:404-405,423-424` and `BOOT/cardlist.c:627-628,1540-1541`
  map 0xFFFF to −1 for drawing. `libduel_draw/dd_card_select.c:510-512` and `dd_mon_anim.c:342-344` test 0xFFFF
  directly. The deck editor, shop, limit list and card selection modules (`libdeck*`, `libshop`, `liblimitlist`,
  `libselect_card`) also use only the query getters.

## Index lookup (U02)

- `card_index_from_id` (`card_db.c:445-450`) returns 0 when `id < 4000`. Otherwise it returns
  `CARD_IntID.bin[id - 4000]` with **no upper-bound check**. `card_index_from_id2` (`:439-442`) only forwards to it.
- `card_get_name` (`:452-458`), `card_get_desc` (`:469-475`), `card_prop` (`:477-480`), `card_get_sort`,
  `card_get_password` and `card_get_genre` all index their tables with that result. None of them checks the index or the
  text offset.
- `card_id_from_password` (`:504-516`) scans ids 0xFA7 (4007) to 0x1B2D (6957). That upper end equals
  4000 + 2958 − 1, the `CARD_IntID.bin` size given in `docs/formats.md`. This cross-check agrees with that document but
  does not prove the table size.
- Index 0 is described as the null record in `docs/formats.md`. Ids below 4000, and (inferred) holes in `CARD_IntID.bin`,
  land on it. What its property record contains, for example whether its ATK reads as 0 or `?`, was **not** checked
  here.

## Evidence rows

| # | Path · symbol | Inputs | Reader → result | Writes | Expected | Observation | Mark · confidence | Open question |
|---|---|---|---|---|---|---|---|---|
| 1 | `card_db.h:12-25` · `CardProp` | layout | — | none | 9-bit ATK/DEF after a 13-bit field | as expected | static-only · high (the file matches the original byte for byte per the README) | GCC bitfield order (LSB first on little-endian MIPS) assumed; it agrees with `docs/formats.md` |
| 2 | `card_db.c:576-592` · `card_get_atk/def` | raw 0, 1, 0x1FE, 0x1FF | 0, 10, 5100, **0** | none | ×10, `?` → 0 | as expected | static-only + synthetic · high | — |
| 3 | `card_db.c:594-611` · `card_get_atk_q/def_q` | same | 0, 10, 5100, **0xFFFF** | none | ×10, `?` → 0xFFFF | as expected | static-only + synthetic · high | — |
| 4 | `duel_draws.c:338,341` · draw checks | `?` monster drawn | `card_get_atk >= 1500` false; `card_get_atk_q <= 1500` false | (would queue a draw effect) | neither branch fires | as expected statically | static-only · medium (branch not reached at runtime) | Which card effects these branches belong to (0x123B, 0x188C) is not resolved here |
| 5 | `field_stats.c:1133-1134`, `field_bonus.c:289-290` | `?` monster on field | base ATK/DEF = 0 | `DuelStats` | `?` counts as 0 in battle | static-only | static-only · medium | Not traced through a battle; W01-G owns derived stats |
| 6 | `act_cond2.c:3718-3720`, `effects_l.c:200-202`, `effects_08865F2C.c:318-319` | `?` in hand | skipped by `!= 0xFFFF` | `w[2]` only when not `?` | `?` never becomes a numeric ATK there | as expected | static-only · high | — |
| 7 | `effects_088BC9E0.c:184,326` | threshold from a parameter (`c & 0xFFFFFFF`, `c`) | `card_get_atk_q <= c` | — | `?` excluded if `c < 65535` | depends on caller | **unresolved** | Callers' values of `c` not traced; a `c ≥ 65535` would include `?` |
| 8 | `card_db.c:445-450` · `card_index_from_id` | id < 4000; id > 6957 | 0; out-of-table read | none | lower bound only | as expected | static-only · high | Runtime size of `CARD_IntID.bin` not measured here |
| 9 | `dd_info.c:404-405`, `cardlist.c:627-628` | `?` | displayed as −1 / `?` | view struct | display never shows 65535 | as expected | static-only · medium | Rendering not observed |

## Not done, and why

- **Runtime evidence (T01, T02): not run.** No disc was used and the game was not built or started. No branch above was
  reached at runtime. Rows 4, 5 and 9 are static readings only.
- `?` DEF was assumed to follow ATK because the getters are identical in shape. No caller pair like row 4 was looked for
  on DEF beyond the `grep` lists above.
- The full list of `card_get_atk` callers in `ai_*.c` and `effects_*.c` was not read one by one. Only the query-getter
  callers in `libduel_eng` were read.
- The original encoder (if any) of `CARD_Prop.bin` was not looked for. It is probably not in the game, which only reads
  the table.

## Consequences for the new engine (candidates, not decisions)

These are notes for W03/W04 and C07/C08. They do not change any contract:

- Represent "unknown stat" as its own state, not as 0 or 65535, and keep **two** query meanings: "value for battle"
  (unknown counts as 0) and "value for a threshold or selection" (unknown never satisfies it).
- Admission (C08) should reject an ATK or DEF that is negative, not a multiple of ten, or above 5100 when exporting to
  the original 9-bit form. It should never round.
- Any id → index lookup needs both bounds checked, plus a hole check (index 0).
