# TF1 EffectKey Modifier Architecture — R4.4

**Target:** Yu-Gi-Oh! GX Tag Force 1 EU / PSP  
**Binary:** `libduel_eng.prx`  
**Date:** 2026-08-28  
**Scope:** scalable temporary/self-bound numeric ATK/DEF modifiers using native runtime-effect storage/lifecycle.

## 1. Status and superseded experiment

The earlier R4.3/R4.3A modifier probes that hooked the global CMD36/stat paths are **ABANDONED / UNSAFE**. They caused runtime crashes in unrelated duels and must not be reused.

R4.4 does **not** hook CMD36, does **not** modify `RuntimeEffectRecord`, does **not** use `reserved_03`, and does **not** intercept the general class dispatcher at `0xECD98`.

The R4.4 design uses the native chain:

```text
custom effect resolution
  -> C14E4
  -> CD700 / command 0x36
  -> D1568
  -> D8D2C
  -> vanilla RuntimeEffectRecord
  -> vanilla lifetime / unlink / cleanup
```

Only the already-existing **unknown-key no-op fallthrough** for class 1–4 stat records is extended once.

---

## 2. Vanilla producer contract

`0xC14E4` is a high-level vanilla runtime-effect producer. The observed ABI is:

```c
C14E4(ctx, target_player, target_position, key, class_mode, value)
```

with the last two arguments carried in `$t0/$8` and `$t1/$9` by the native calling convention used here.

It checks native applicability through `0xE7FD8`, emits command `0x36` through `0xCD700`, and returns accepted/rejected.

The command handler at `0xD1568`:

- uses bit 15 of the command/attachment domain separately;
- reads the effect `key`;
- tests `key & 0x8000` to choose the source-bound/instance-bound attachment path;
- passes `key & 0x7FFF` to the runtime-record allocator/attacher.

Therefore any custom self-bound EffectKey must keep bit 15 clear.

### 2.1 Complete C14E4 callsite audit

The supplied TF1 binary contains **34** direct callsites to `0xC14E4`.

For every audited callsite using class **1, 2, 3, or 4**, the vanilla producer obtains `$a3/$7` from the effect/card context (`lhu ... 0(ctx)`), i.e. the card/effect identity family.

The callsites that construct packed coordinate-like keys instead use higher/source-bound classes (for example 7, 8, 22).

This is strong static evidence for the split:

```text
class 1..4  key = self/effect identity domain
class >=6   key may encode source identity / coordinates / relation semantics
```

R4.4 deliberately does **not** reserve synthetic keys for source-bound classes.

---

## 3. Why an EffectKey namespace is collision-safe

The maximum vanilla TF1 Card ID in the existing inventory is:

```text
6957 decimal = 0x1B2D
```

The class-1..4 ATK/DEF consumer's hardcoded key chain (`0xECDC4..0xED250`) contains 101 immediate identity constants; the largest observed identity constant is `0x1A7A`.

Reserve:

```text
0x6000 .. 0x7FFF
```

for compiler-generated self-bound EffectKeys.

Properties:

- no overlap with vanilla Card IDs;
- no overlap with the known class-1..4 stat identity constants;
- bit 15 remains clear, so CMD36 still chooses `D8D2C`, not the source-bound `D8DEC` path;
- the key remains a normal `uint16_t` stored by vanilla code.

---

## 4. EffectKey encoding

Backend-only encoding for the first numeric-stat capability:

```text
EffectKey = 0x6000 | (stat_op << 10) | uid10
```

where:

```text
bits 15       = 0              required by native CMD36 domain semantics
bits 14..13   = 11             custom self-bound namespace
bits 12..10   = stat operation
bits  9..0    = linker UID
```

Initial operation table:

| op | semantic |
|---:|---|
| 1 | `ATK += value` |
| 2 | `ATK -= value` |
| 3 | `DEF += value` |
| 4 | `DEF -= value` |
| 5 | `ATK += value; DEF += value` |
| 6 | `ATK -= value; DEF -= value` |
| 0 | invalid / no custom operation |
| 7 | reserved |

The public Effect IR must **not** expose this bit layout. It is a TF1-backend implementation detail.

A single card may own multiple generated runtime modifiers because each effect gets a distinct `uid10`.

---

## 5. Vanilla stat-consumer seam

At `0xECD54`, the stats consumer loads the current `RuntimeEffectRecord`:

```text
key        -> $3
class      -> stack 0x40
value      -> $16
next_index -> stack 0xC4
```

The class dispatcher routes classes 1–4 to `0xECDC4`, a large hardcoded identity chain.

Useful existing formula blocks include:

```text
0xED258  ATK += value
0xED2A0  ATK -= value
0xED2B8  ATK += value ; DEF += value
0xED2F0  ATK -= value ; DEF -= value
```

After every known vanilla class-1..4 key comparison has failed, vanilla reaches:

```asm
ED250: b  EE264
ED254: nop
```

So the existing semantics for an unknown class-1..4 key are simply:

```text
unknown key -> no stat change -> next record
```

### 5.1 Single structural extension

R4.4 changes only that seam:

```text
ED250 -> custom_effectkey_fallback
```

The fallback:

```c
if ((key & 0x6000) != 0x6000)
    goto EE264;                 // exact vanilla unknown-key behavior

op = (key >> 10) & 7;
apply op to the existing ATK/DEF accumulators using record.value;
goto EE264;
```

Known vanilla keys branch to their formulas **before `ED250`** and therefore never execute the custom dispatcher.

Unknown non-custom keys still no-op exactly as before.

The fallback:

- allocates no stack;
- calls no function;
- writes no global state;
- does not touch the runtime record;
- uses `$2/$4` as temporary registers;
- reads `$3` (key) and `$16` (value);
- modifies only the existing stat accumulators `$17` (ATK) and/or `$21` (DEF);
- rejoins at the native next-record block `0xEE264`.

This is qualitatively different from the failed R4.3 global hook: it is a **late extension point that normal known vanilla modifier records never traverse**.

---

## 6. RuntimeEffectRecord remains fully vanilla

No layout extension is required:

```c
typedef struct RuntimeEffectRecord {
    uint16_t key;
    uint8_t  class_mode;
    uint8_t  reserved_03;
    uint16_t value;
    uint16_t next_index;
} RuntimeEffectRecord;
```

For the R4.4 path:

```text
key          = generated EffectKey
class_mode   = native class 1..4
reserved_03  = untouched
value        = native numeric magnitude
next_index   = native pool linkage
```

Creation, linking, lifetime cleanup, equality queries, and unlink/free continue through the native engine.

A sweep of the known runtime-pool consumers shows that class `<6` key consumers use the key as an identity/equality value or compare it against explicit special keys; source-coordinate decoding is gated to source-bound class families. This supports the synthetic identity namespace for class 1–4. It is not yet claimed for classes >=6.

---

## 7. Scalability model

This is **not**:

```c
if (card_id == CUSTOM_CARD_A) ...
else if (card_id == CUSTOM_CARD_B) ...
else if (card_id == CUSTOM_CARD_C) ...
```

It is:

```text
ONE engine extension at the native unknown-key seam
+
N linker-generated EffectKeys / callback packages
```

Complexity:

```text
engine patch points: O(1)
custom effects:      O(N) generated data/code identities
```

The linker can assign a different EffectKey to every effect instance definition, even when multiple effects belong to the same card.

---

## 8. R4.4 checkpoint probe

Target card:

```text
Dian Keto il Curatore
Card ID = 4348 / 0x10FC
```

Effect package:

```text
slot0 = custom native-record producer
slot1 = runtime-proven safe opponent-monster predicate
slot2 = 0
slot3 = 0
slot4 = 0xA4330
```

Probe EffectKey:

```text
0x7401
namespace = custom self-bound
op        = 5 / ATK_DEF_ADD
uid       = 1
class     = 2
value     = 500
```

Resolution:

```text
A3174 target recovery
 -> 48F78 native revalidation
 -> C14E4(ctx, target, 0x7401, class=2, value=500)
 -> native CMD36
 -> native D8D2C
 -> vanilla RuntimeEffectRecord
```

Expected live result:

```text
select one valid opponent monster
ATK +500
DEF +500
no LP gain
normal duel stability
```

### 8.1 Relocation audit correction

An earlier pre-release R4.4 build accidentally appended a second `R_MIPS_32` relocation at Dian Keto `slot0`, even though the runtime-proven relocated base already contained one at that word. That build was **never released for live testing and is superseded**.

The final V2 builder reuses the existing relocation and adds only missing relocation records. Final audit:

```text
Dian Keto slot0 R_MIPS_32 count = 1
Dian Keto slot1 R_MIPS_32 count = 1
ED250 custom jump R_MIPS_26 count = 1
.rel.data duplicate records       = 0
```

---

## 9. Evidence state after static RE

| Claim | State before live checkpoint |
|---|---|
| native `C14E4 -> CMD36 -> D8D2C` producer chain | STATIC PROVEN / vanilla anchored |
| all audited C14E4 class1–4 producers use card/effect identity key family | STATIC PROVEN for all 34 direct callsites inventory |
| vanilla max Card ID below EffectKey namespace | STATIC PROVEN from inventory |
| class1–4 stat hardcoded identities do not overlap `0x6000..0x7FFF` | STATIC PROVEN |
| unknown class1–4 stat key normally no-ops at `ED250` | STATIC PROVEN |
| EffectKey fallback preserves unknown non-custom no-op | STATIC PROVEN |
| known vanilla stat keys do not execute fallback | STATIC PROVEN by dispatch placement |
| class1–4 custom EffectKey numeric modifier works live | **RUNTIME TEST REQUIRED** |
| class>=6 source-bound/aura/equip custom EffectKeys | **NOT SUPPORTED / separate design required** |

---

## 10. Next architecture after this checkpoint

If the R4.4 live checkpoint succeeds, the compiler can expose temporary/self-bound numeric stat operations through semantic IR while keeping the EffectKey encoding backend-private.

Do **not** generalize the result to continuous source-bound effects. The next RE track must preserve the native semantics of classes 6–13, where `key` can carry source coordinates/relations and where Equip/Union/aura cleanup semantics differ fundamentally.
