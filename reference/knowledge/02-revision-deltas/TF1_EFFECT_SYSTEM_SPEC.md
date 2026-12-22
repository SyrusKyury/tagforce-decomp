# Yu-Gi-Oh! GX Tag Force 1 (EU): card effect system

Status: reverse-engineered static specification, revision 0.3  
Target binaries:

- `EBOOT.elf` SHA-256 `3f519d74348a1ec05c66c35624e00d7b2c56ab177cc29282ea4b8da085bb17b5`
- `libduel_eng.prx` SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`

This document distinguishes facts demonstrated by binary structure or code flow
from semantic names that remain hypotheses. Addresses are module-relative virtual
addresses unless explicitly marked as file offsets. In these two decrypted ELF/PRX
files, loaded section bytes begin at file offset `0x60`, so for the relevant
sections:

```text
file_offset = virtual_address + 0x60
```

The exhaustive dispatch and cross-resource inventories added in revision 0.3
are documented in `ACTION_CONTROL_MULTI_EFFECT_RESOURCE_MODEL.md`.

## 1. Architectural result

Card effects are native MIPS code in `libduel_eng.prx`. They are not stored in
the card description database and there is no evidence that the ordinary card
effects are interpreted scripts.

`libduel_eng.prx` imports 1,246 functions and two variables from `libehsys`,
which is exported by the EBOOT. The import NIDs and EBOOT exports match in count
and order. Consequently, effect handlers in the PRX can call engine primitives
implemented in the EBOOT.

The main association is:

```text
external Card ID
  -> effect category selected from the runtime context
  -> binary search in one of four CardEffectEntry arrays
  -> five optional native callbacks
```

### Names versus addresses

| Layer | Resolution mechanism | Expansion consequence |
|---|---|---|
| EHP archive | ASCII member names such as `CARD_Prop.bin` | members can be repacked and enlarged if their internal formats remain consistent |
| external Card ID | indexed lookup in `CARD_IntID.bin` | an unused ID in the existing range can map to a newly appended internal record |
| effect registration | sorted records containing native function addresses | no symbolic callback-name lookup exists at runtime |
| PRX references | MIPS addresses plus PSP relocation records | data can be appended safely if old virtual addresses are preserved and new pointers receive relocations |

EBOOT `0x471A0..0x47420` resolves the EHP members by ASCII names, including
`CARD_Name_LANG.bin`, `CARD_Indx_LANG.bin`, `CARD_Desc_LANG.bin`,
`CARD_Prop.bin`, `CARD_IntID.bin` and the other side tables. Thus EHP member
placement is symbolic, while record selection inside those members is numeric.

This is not a purely symbolic system, but neither is every file offset
hardwired. File offsets are ELF storage details; loaded code uses virtual
addresses. Inserting data in the middle would move objects and break references.
Appending beyond the old allocated range avoids that failure mode.

## 2. Static card database

The European archive `duelsys/cardinfo_ita.ehp` is an `EHP03` archive and
contains:

| File | Size | Meaning |
|---|---:|---|
| `CARD_IntID.bin` | 5,916 | 2,958 little-endian `uint16_t` external-to-internal mappings |
| `CARD_Prop.bin` | 19,840 | 2,480 records of eight bytes, including internal record zero |
| `CARD_Pass.bin` | 9,920 | 2,480 little-endian passwords |
| `CARD_Indx_I.bin` | 19,848 | 2,480 offset pairs plus one terminal end-offset pair |
| `CARD_Name_I.bin` | 97,132 | UTF-16LE card names |
| `CARD_Desc_I.bin` | 915,728 | UTF-16LE descriptions |

For Tag Force 1 EU, `CARD_IntID.bin[external_id - 4000]` returns the internal
record index. Zero means no card. This is demonstrated by EBOOT function
`0x4743C`:

```c
uint16_t card_id_to_internal(uint16_t id) {
    if (id < 4000)
        return 0;
    return CARD_IntID[id - 4000];
}
```

The function itself performs no upper-bound check. Existing loops commonly use
`6958` (`0x1B2E`) as the exclusive upper bound. Raising the global maximum would
therefore require auditing and patching many constants in the EBOOT and several
PRXs.

### Safe ID expansion strategy

There are 2,958 possible IDs in the existing `4000..6957` interval but only
2,479 nonzero card records. Unused IDs inside this interval are preferable for
new cards: they avoid changing the numerous hardcoded upper bounds. A new card
can receive the next internal index, with all internal-indexed files extended
consistently.

For the Italian database, appending one record requires extending
`CARD_Prop`, `CARD_Pass`, `CARD_Genre`, `CARD_Sort_I`, `CARD_Indx_I`,
`CARD_Name_I` and `CARD_Desc_I`, and changing the selected `CARD_IntID` entry.
The old terminal index pair becomes the new record's start pair, and a new
terminal pair is appended. `CARD_Top_I` and `CARD_SamePict_I` are not
per-internal-record arrays and are unchanged by the current proof.

The low 13 bits of `CARD_Prop.Prop1` store the external Card ID, establishing an
absolute representable ceiling of 8,191 for this format. This is not a claim
that every ID through 8,191 is accepted without other patches.

## 3. Main effect record

The verified record is 24 bytes:

```c
typedef int (*EffectCallback)(void *effect_context, ...);

typedef struct CardEffectEntry {
    uint32_t card_id;       // +0x00
    EffectCallback slot0;   // +0x04
    EffectCallback slot1;   // +0x08
    EffectCallback slot2;   // +0x0C
    EffectCallback slot3;   // +0x10
    EffectCallback slot4;   // +0x14
} CardEffectEntry;
```

The table occupies virtual addresses `0x100644..0x109D33` and contains 1,610
records in four ordered groups:

| Group | VA start | File start | Records | Last binary-search index |
|---:|---:|---:|---:|---:|
| 0 | `0x100644` | `0x1006A4` | 765 | `0x2FC` |
| 1 | `0x104DFC` | `0x104E5C` | 455 | `0x1C6` |
| 2 | `0x1078A4` | `0x107904` | 176 | `0x0AF` |
| 3 | `0x108924` | `0x108984` | 214 | `0x0D5` |

Each group is sorted by `card_id`. The same Card ID may occur in more than one
group because a card can participate in several effect categories.

## 4. Lookup algorithm at `libduel_eng:0x48D74`

The input is a runtime effect/card context. The Card ID is its first
little-endian halfword. Category selection is derived from context fields:

```c
uint32_t category = (ctx->byte3 >> 4) & 3;

switch (category) {
case 0: table = group0; last_index = 764; break;
case 1: table = group1; last_index = 454; break;
case 2:
    subtype = (read_u16(ctx + 2) >> 6) & 0x3F;
    if (subtype == 0x23) {
        table = group0; last_index = 764;
    } else {
        table = group2; last_index = 175;
    }
    break;
case 3: table = group3; last_index = 213; break;
}

return binary_search_by_card_id(table, ctx->card_id);
```

The exact gameplay names of the four categories are not yet proven. They must
not be labelled monster/spell/trap: database sampling disproves that simple
interpretation because every group contains mixed card kinds.

## 5. Callback ABI and current semantics

The five pointers are invoked independently by wrappers near `0x48ED0..0x49838`.

| Slot | Wrapper | Invocation | Missing callback | Supported interpretation | Bindings / distinct callbacks |
|---:|---:|---|---:|---|---:|
| 0 | `0x49744` | `fn(ctx, arg)` | returns 0 | main resolution/state-machine callback | 1,584 / 585 |
| 1 | `0x48F1C` | `fn(ctx, player, position)` | returns 1 | target/candidate predicate used to build selection masks | 592 / 179 |
| 2 | `0x48ED0` | `fn(ctx, arg)` | returns 1 | activation/feasibility precondition | 972 / 476 |
| 3 | `0x49644` | `fn(ctx, arg)` | returns 1 | lifecycle control; exact gameplay role unknown | 537 / 121 |
| 4 | `0x496C4` | `fn(ctx, arg)` | returns 1 | lifecycle control; exact gameplay role unknown | 546 / 71 |

Evidence for slot 1 is structural: wrapper `0x49070` invokes it across two
players and eleven positions and sets one result bit for every nonzero return.
Other wrappers enumerate subsets of the same grid.

Evidence for slot 2 includes the shared function at `0x68F54`: it reads the
context Card ID, requires two cards for Pot of Greed (`0x12EC`), three for
Graceful Charity (`0x12CC`), and one otherwise, then compares that amount with
the current player's deck count.

## 6. Verified case: Graceful Charity

External Card ID: decimal 4,812, hexadecimal `0x12CC`.  
Italian database name: `Carità Graziosa`.  
Internal database index: 773.

Its relevant effect record at file offset `0x100FBC` is:

```text
card_id = 0x12CC
slot0   = 0x7F374
slot1   = 0
slot2   = 0x68F54
slot3   = 0
slot4   = 0xA4934
```

`slot2 = 0x68F54` verifies that three cards must be drawable.

`slot0 = 0x7F374` is a native state machine shared by Graceful Charity, Spiral
Spear Strike and Treasure Map. For Graceful Charity it:

1. selects draw count three;
2. saves the player's current hand count;
3. calls wrapper `0xBEBFC`, which forwards to `0xBE2B8` with a fixed third
   argument and implements drawing cards;
4. on a later invocation computes the actual hand-count delta;
5. requests selection of `actual_drawn - 1` cards through `0x2DC78`.

`0x2DC78` configures the asynchronous card-selection subsystem. It must not yet
be named `DiscardCards`: the physical move to the Graveyard occurs later.

## 7. Secondary eight-byte tables

Eight arrays of `{ uint32_t card_id; function *handler; }` contain 941 records:

| VA start | Records |
|---:|---:|
| `0xFE1C0` | 257 |
| `0xFE9C8` | 86 |
| `0xFEC78` | 61 |
| `0xFEE60` | 182 |
| `0xFF410` | 4 |
| `0xFF430` | 5 |
| `0xFF458` | 259 |
| `0xFFC70` | 87 |

These tables are consumed by several separate engine passes around `0x11000`,
`0x18400`, `0x1C700` and `0x1D3D0`. Their exact event names are not yet proven.
They are additional registrations and cannot be ignored when cloning an effect:
some cards require entries here as well as a `CardEffectEntry`.

Helpers `0x10C20` and `0x1BF60` construct a 24-byte runtime card context,
perform shared eligibility checks, call the entry handler, and can queue through
`0x314B8` with event/action code 3 after a nonzero result. The table consumers
scan in order and stop at the first success. Six Card-ID/group pairs contain two
ordered rows in the same secondary group; those rows are conditional
alternatives, not proof that both handlers always run.

Across all main and secondary structures there are 2,551 registration records,
5,172 non-null callback bindings and 1,706 distinct callback addresses. The
machine-readable inventories preserve every record and address.

## 7.1 Multiple-effect representation

A multi-effect card can use several independent layers:

1. several role callbacks inside one 24-byte main record;
2. one main record in more than one context-selected group;
3. secondary registrations in several engine passes;
4. multiple ordered secondary rows in one group.

There are 137 Card IDs with two main records and one with three. There are 49
Card IDs with two or three secondary records. A complete clone must preserve
every record, group, slot, duplicate and table order; copying `slot0` alone is
not an effect clone.

## 7.2 Artwork linkage

Italian artwork is stored separately in `cardh_i.cip` and `cardm_i.cip`. Both
packages declare Card-ID range `4007..6957`, index-table offset `0x30`, and an
eight-byte entry selected by:

```text
0x30 + (card_id - 4007) * 8
```

EBOOT `0x4DB7C` performs the minimum/maximum checks, subtraction and eight-byte
indexing; `0x4DD24` uses the same scheme on the data path. Loaders `0x4D998`
and `0x4DA50` choose language-specific high/medium packages.

The 2,479 active database Card IDs exactly equal the nonempty-ID sets in both
Italian artwork packages. Conversely, 13 IDs have native PRX registrations but
no active Italian database or artwork entry. This establishes Card ID as a
cross-resource join key, not a monolithic card object.

## 8. Practical modification tiers

### Tier A: replace an existing card

Change its database record, name, description and artwork. Keep or replace its
existing effect-table callbacks. This requires no table growth and is the
lowest-risk proof path.

### Tier B: alias an existing native effect

Copy all main and secondary registrations from a donor Card ID to a recipient
Card ID. This creates a different card using an already implemented effect.
Handlers that branch on a hardcoded donor ID may behave differently and require
inspection.

### Tier C: compose existing callbacks

Select slot pointers from known compatible records. This is only safe when the
callbacks accept the recipient category and do not dispatch exclusively on
hardcoded IDs. Each composition needs static checks and an emulator test.

### Tier D: expand the native PRX tables

Copy the ordered main tables beyond the old `LOAD.p_memsz`, add records in sort
order, generate relocation entries for every non-null callback pointer, and
patch the lookup's relocated bases and last-index constants. This design has
passed structural ELF validation but still requires a PPSSPP runtime test.

### Tier E: new native handler

Add MIPS code that follows the callback ABI and calls verified engine
primitives. Code can be appended with the same address-preserving design and
the required call/data relocations. A runtime plugin remains useful for tracing
and rapid development, but is no longer considered the only viable route.

### Tier F: new card without sacrificing a vanilla ID

Use an unused external ID inside `4000..6957`, append consistent internal
database records, provide artwork, and register its callbacks through expanded
native tables or a custom lookup hook. This avoids changing the global
upper-bound constants.

## 9. Required validation protocol

Static correctness is insufficient for asynchronous duel effects. Each new
handler must be tested in PPSSPP with Fast Memory disabled and with repeatable
save states covering:

- normal activation and resolution;
- insufficient targets/resources;
- negation;
- both players as controller;
- empty/full hand, field, Deck and Graveyard as relevant;
- chain position and phase restrictions;
- save/reload and deck construction visibility.

## 10. Remaining unknowns

- canonical gameplay names for effect groups 0..3;
- exact semantics of slots 3 and 4;
- complete event meanings of the eight secondary tables;
- semantic catalogue of the engine primitives reached by all 1,706 callbacks;
- physical Hand-to-Graveyard primitive after asynchronous selection;
- complete payload format inside the artwork packages beyond their index;
- live confirmation on PPSSPP/PSP.

These unknowns limit claims about arbitrary brand-new effects, but they do not
block database editing, effect aliasing, callback analysis or a replacement-card
proof of concept.

## 11. Native PRX expansion experiment

Inspection of the EU relocation sections established that this PRX uses normal
MIPS relocation kinds inside PSP `SHT_PRXRELOC` sections:

| Value | Relocation | Observed use |
|---:|---|---|
| 2 | `R_MIPS_32` | callback/data pointers |
| 4 | `R_MIPS_26` | jump/call targets |
| 5 | `R_MIPS_HI16` | high half of relocated addresses |
| 6 | `R_MIPS_LO16` | low half of relocated addresses |

For example, every non-null callback pointer in the Graceful Charity record has
an `R_MIPS_32` relocation at the pointer's virtual address.

The conservative expansion design does not insert bytes between existing
allocated objects. Instead it:

1. preserves all original virtual addresses;
2. turns the old zero-initialized tail into explicit zero file bytes;
3. places a copied table at or beyond the old `LOAD.p_memsz` boundary;
4. extends `LOAD.p_filesz`, `LOAD.p_memsz` and `.data.sh_size`;
5. adds `R_MIPS_32` records for every copied non-null callback;
6. updates only the relocated HI16/LO16 table-base constants in lookup
   `0x48D74`;
7. shifts ELF metadata and relocation-section file offsets, not their virtual
   targets.

This avoids invalidating any old virtual address. `relocate-main-table` creates
either an identical-table control build or an expanded build with
`--clone-card` and `--new-card-id`.

| Static proof | Result |
|---|---|
| relocation control | four unchanged tables moved to VA `0x112910`; 4,231 new `R_MIPS_32` entries |
| Card ID 4661 | donor 5593 inserted in group 1; counts 765/456/176/214; 4,232 new `R_MIPS_32` entries |

The expanded load segment ends at VA `0x11C018`; all original allocated virtual
addresses remain unchanged. `readelf` accepts the result, and ID 4661 points to
callback `0x92084`. Donor 5593 has no secondary-table entries, so this proof
does not omit a known secondary registration. A matching database maps ID 4661
to appended internal record 2480 and preserves valid terminal text offsets.

These remain static proofs. First test the control PRX through complete duels in
PPSSPP, then test the paired ID 4661 resources.

The artwork packages use their own declared range, `4007..6957`; this excludes
database-free IDs 4000..4006 from a simple end-to-end proof. ID 4661 is the
first database-free ID inside that range. Copying its eight-byte `cardh_i` and
`cardm_i` index entries from donor 5593 aliases the existing donor image without
moving or enlarging either CIP package.

Disassembly of callback `0x92084` shows a short generic adapter. It reads fields
from the runtime context, passes the context Card ID in `a1`, calls engine
routine `0xC04EC`, returns zero, and contains no immediate comparison with donor
ID 5593. This removes the main static concern that the selected callback would
reject ID 4661, though runtime behavior still requires PPSSPP confirmation.
