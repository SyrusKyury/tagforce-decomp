# TF1 EU — Runtime Modifier / Generic Stat-Delta Delta R4.3

**Date:** 2026-08-28  
**Target:** Yu-Gi-Oh! GX Tag Force 1 EU / PSP  
**Primary binary:** `libduel_eng.prx`  
**Purpose:** extend the generic Effect SDK with a modifier representation that preserves vanilla `RuntimeEffectRecord` lifecycle semantics while avoiding Card-ID-specific stat logic.

---

## 1. Status and scope

The runtime-record storage/lifecycle subsystem was already substantially decoded in REV3/REV4. The new result is that the **native ATK/DEF consumer is not itself generic**: for ordinary temporary record classes, TF1 dispatches on `RuntimeEffectRecord.key` and interprets `value` according to hardcoded vanilla Card IDs.

Therefore this is unsafe as a custom SDK design:

```text
new custom Card ID
  -> create vanilla RuntimeEffectRecord(key = custom Card ID, value = 500)
  -> assume engine understands "+500 ATK"
```

It does not. Storage is generic; stat semantics are largely Card-ID-specific.

R4.3 introduces a minimal compatibility extension which leaves the native record layout, native allocation, native attachment, native linked-list lifetime, and the true `key` intact.

This checkpoint covers only **signed additive ATK/DEF deltas**. SET/override semantics, ordering/precedence, non-stat restrictions, aura/source-bound modifiers, and other continuous-effect consumers remain separate capability targets.

---

## 2. RuntimeEffectRecord layout retained unchanged

Current 8-byte layout:

```c
typedef struct RuntimeEffectRecord {
    uint16_t key;          // +0
    uint8_t  class_mode;   // +2
    uint8_t  reserved_03;  // +3
    uint16_t value;        // +4
    uint16_t next_index;   // +6
} RuntimeEffectRecord;
```

Relevant native attachment paths:

```text
0xD8D2C = attach to live player/position
0xD8DEC = attach to runtime instance/serial
```

Operational live-card ABI already reconstructed:

```c
d8d2c(player, position, class_mode, key, value)
```

`value` is the fifth argument (`$8` / `t0` under the observed calling convention).

---

## 3. Exact CMD36 creation path

The useful native wrapper is:

```text
0xC14E4
   -> native command emission
   -> command 0x36
   -> handler around 0xD1568
   -> D8D2C or D8DEC
```

Observed command payload includes:

```text
~0x10D0C2 target/class packing
~0x10D0C4 key
~0x10D0C6 value
```

Native bit `0x8000` in the transported key is already meaningful: it selects instance-bound attachment and is cleared before the final stored key is used. It must remain reserved to vanilla semantics.

After the native allocator/attachment call, the handler still has access to the newly allocated `RuntimeEffectRecord`, making this an ideal compatibility seam for adding a semantic tag without replacing the native record allocator or lifecycle machinery.

---

## 4. Why a permanent custom-key namespace was rejected

An earlier candidate design used persistent synthetic keys such as `0x4001`, `0x4002`, etc. This was rejected before runtime testing.

Reason: `record.key` is consumed outside the ATK/DEF calculation too. Even if the stat consumer could understand a synthetic key, another native consumer could interpret it as a Card ID or another vanilla key family. That would unnecessarily widen the compatibility risk.

The safer design is:

> keep `record.key` equal to its true vanilla-compatible key at rest; store custom modifier semantics separately.

---

## 5. R4.3 transport/tag extension

### 5.1 Wire-only opcode

For the current TF1 EU inventory, the highest observed Card ID is:

```text
6957 = 0x1B2D
```

Therefore Card-ID bits 13 and 14 are unused by the current database. R4.3 uses those two bits **only while transporting a custom record through command 0x36**:

```text
bits 13..14 = temporary custom modifier opcode
bit 15      = untouched native instance-attachment selector
```

Mask:

```text
0x6000
```

This is not a persistent key namespace.

### 5.2 Immediate post-handler normalization

Patch site:

```text
0xD15D4
```

Custom hook:

```text
0x11C000
```

The hook:

1. reads the just-created record key;
2. extracts `(key >> 13) & 3`;
3. clears bits 13..14 (`key &= 0x9FFF`);
4. writes the restored true key back to `record.key`;
5. writes the extracted opcode into `record.reserved_03`;
6. resumes the unmodified command completion path at `0xD15DC`.

Thus ordinary native consumers see the true key, not the temporary transport encoding.

### 5.3 Persistent semantic tag

R4.3 uses:

```text
RuntimeEffectRecord.reserved_03
```

as the custom semantic tag for these generated records.

The earlier runtime-record RE found no meaningful vanilla consumer for this byte. Vanilla records have tag `0`, so the stat hook can preserve exact vanilla behavior for them.

Current R4.3 opcodes:

```text
0 = vanilla / no custom stat semantics
1 = signed additive ATK delta
2 = signed additive DEF delta
3 = signed additive ATK + DEF delta
```

For opcodes 1..3:

```text
record.value = signed int16 delta
```

Therefore one opcode supports both positive and negative modifiers.

Examples:

```text
opcode 1, value +500  => ATK +500
opcode 1, value -500  => ATK -500
opcode 2, value +700  => DEF +700
opcode 3, value -300  => ATK -300 / DEF -300
```

---

## 6. Generic stat-consumer hook

Native ATK/DEF record loop patch site:

```text
0xECD98
```

Custom hook:

```text
0x11C030
```

Behavior:

```text
read record.reserved_03

0:
    execute original vanilla path

1:
    sign_extend(record.value)
    ATK += delta
    continue next runtime record

2:
    sign_extend(record.value)
    DEF += delta
    continue next runtime record

3:
    sign_extend(record.value)
    ATK += delta
    DEF += delta
    continue next runtime record
```

The hook does not replace the vanilla Card-ID switch. It intercepts only explicitly tagged custom records. All tag-0 records fall back to the original consumer.

This is deliberately a **compatibility extension**, not a rewrite of Konami's stat engine.

---

## 7. One high-value runtime checkpoint

Test card:

```text
Dian Keto il Curatore
Card ID 4348 / 0x10FC
```

Generated package:

```text
slot0 = 0x11C160   custom resolution
slot1 = 0x11C0A0   already-proven safe opponent-monster predicate
slot2 = 0
slot3 = 0
slot4 = 0xA4330    already-proven one-field-target selector
```

The resolution performs:

```text
A3174
 -> 48F78
 -> C14E4(...)
 -> native CMD36
 -> native D8D2C allocation/attachment
 -> R4.3 CMD36 posthook
 -> tagged RuntimeEffectRecord
 -> native stat recomputation
 -> R4.3 stat hook
```

Probe record:

```text
true key  = 0x10FC     (Dian Keto)
wire key  = 0x70FC     (0x10FC | opcode3<<13)
class     = 2
opcode    = 3
value     = +500
```

Expected live result:

```text
activate Dian Keto
 -> choose one ordinary face-up opponent monster
 -> no LP gain
 -> selected monster ATK +500
 -> selected monster DEF +500
 -> no crash/freeze
```

This single test is designed to validate the full new generic stat-delta path. It is not necessary to run separate +ATK, +DEF, negative-value, or multiple-destination tests unless this checkpoint exposes an unexpected discrepancy.

---

## 8. Capability status after static construction

Before live testing:

```text
native RuntimeEffectRecord allocation/lifecycle             previously established
CMD36 exact transport/attachment path                       STATIC PROVEN
native stat consumer Card-ID-specific semantics             STATIC PROVEN
CMD36 posthook implementation                               STATIC VERIFIED
true-key restoration                                        STATIC VERIFIED
reserved_03 tag propagation                                 STATIC VERIFIED
custom stat consumer + vanilla fallback                     STATIC VERIFIED
signed delta opcode lowering                                STATIC VERIFIED
runtime ATK/DEF result                                      OPEN — checkpoint required
```

Do not promote the additive modifier SDK to RUNTIME PROVEN until the checkpoint is observed live.

---

## 9. Proposed SDK surface after successful checkpoint

Do not expose command encoding or record internals publicly.

Logical IR/API:

```text
modify_stats(
    target,
    atk_delta = signed value,
    def_delta = signed value,
    lifetime = ...
)
```

Backend lowering can choose opcode 1/2/3 and native record class/lifetime.

Important: only the additive numeric operation is addressed here. `set ATK`, `set DEF`, swap, copy, halve/double, continuous source dependencies, and ordering rules require separate semantic adapters or additional RE.

---

## 10. Files / reproducibility

Probe:

```text
TF1_DIAN_KETO_GENERIC_STAT_MODIFIER_PROBE.prx
SHA-256 575386725ef4dc08ef0adf18b49aac4216e388d7d1a06e4936465ac4a856c0eb
```

Builder:

```text
build_dian_keto_generic_stat_modifier_probe.py
```

Machine-readable report:

```text
TF1_DIAN_KETO_GENERIC_STAT_MODIFIER_PROBE.prx.json
```

Input runtime-proven relocated control:

```text
SHA-256 a989fb545ec32de775a9a8bc74f1f9498c479b5957fe5809f8e784685f661f34
```

New PT_LOAD extent:

```text
0x11C200
```

The build's static verifier reports PASS.
