# TF1 Modifier Checkpoint — ELF/Relocation Failure Analysis R4.4A

**Date:** 2026-08-29  
**Target:** Yu-Gi-Oh! GX Tag Force 1 EU / PSP  
**Binary:** `libduel_eng.prx`

## 1. Runtime symptom

All three experimental stat-modifier PRXs crashed with the same PPSSPP signature in unrelated duel flow:

```text
Bad Execution Address
Destination: CPU Jump to 0000375c
PC: 09e6bb58
RA: 09e6c454
```

The latest observation narrowed the trigger: the opponent can activate a Spell, but the crash tends to occur in Main Phase 1 around monster Summon / subsequent stat evaluation.

With module base `0x09D80000`:

```text
PC -> PRX VA 0xEBB58
RA -> PRX VA 0xEC454
```

Both addresses are inside the large vanilla stat-calculation region. This is consistent with the fact that monster Summon forces ATK/DEF/state recomputation.

## 2. Root structural defect found in the experimental builders

The modifier builders added a new `.rel.text` relocation because they patched vanilla `.text` at an inline engine seam.

Their generic `insert_tail()` routine incorrectly did:

```python
shoff += inserted_size
```

**unconditionally**, even when the insertion position was *after* the ELF section-header table.

That makes ELF `e_shoff` point past the real section-header table.

### Known-good files

For the stable/runtime-proven line, the invariant is:

```text
e_shoff + e_shnum * e_shentsize == .rel.text file offset
```

Examples:

```text
relocated-control-v2             delta = 0
selector predicate probe         delta = 0
safe-target banish probe         delta = 0
generic revival registry probe   delta = 0
```

### Crashing modifier files

```text
generic stat modifier V1         delta = -0x60
generic stat modifier V4         delta = -0x60
EffectKey stat modifier V2       delta = -0x78
```

For EffectKey V2 specifically:

```text
e_shoff        = 0x11C448
section hdr end= 0x11C830
.rel.text off  = 0x11C7B8
```

Thus the declared section-header table overlaps what the ELF header claims is `.rel.text` by `0x78` bytes.

Reading `.rel.text` through the malformed section metadata yields section-header words instead of the original relocation array.

This is a structural ELF error independent of the EffectKey semantics.

## 3. Why the symptom can appear around Summon

The PRX still has a valid PT_LOAD and can execute substantial vanilla logic, so failure does not need to occur immediately at duel startup.

However TF1 relies heavily on relocated code/data pointers and jump tables. Monster Summon triggers stat/state evaluation. Entering a path that uses a relocation which was not interpreted correctly can produce a bad indirect jump only at that point.

The repeated `Bad Execution Address` is therefore compatible with corrupted relocation metadata. The exact provenance of destination `0x0000375C` is not frozen without a CPU register/memory dump, but it is consistent with a raw/unrelocated or otherwise invalid pointer reaching an indirect jump.

## 4. Important consequence

The three runtime crashes **do not currently disprove**:

- native `RuntimeEffectRecord` creation through `C14E4 -> CMD36 -> D8D2C`;
- the EffectKey namespace design;
- the late unknown-key extension at `0xED250`.

Those semantics were never reached under a structurally trustworthy ELF in the failed checkpoints.

They must remain **RUNTIME UNPROVEN** until tested with a corrected container.

## 5. Builder fix

The correct insertion rule is:

```python
raw[pos:pos] = payload
if pos <= e_shoff:
    e_shoff += len(payload)
```

Appending to `.rel.text` or `.rel.data` after the section-header table must **not** move `e_shoff`.

The corrected builder also checks:

1. final section-header end equals `.rel.text` offset;
2. the complete original `.rel.text` array is byte-for-byte preserved as a prefix;
3. the complete original `.rel.data` array is byte-for-byte preserved as a prefix;
4. only the expected new relocations are appended;
5. all relocation target offsets stay inside the PT_LOAD memory extent;
6. no duplicate relocation is introduced at Dian Keto `slot0`.

## 6. Corrected checkpoint

`TF1_DIAN_KETO_EFFECTKEY_STAT_PROBE_V3_FIXED_ELF.prx`

SHA-256:

```text
e7d9bdbf061258040c9cbda63c0b65c42155394ef54a7c53a2c9f22177c0541a
```

Static audit:

```text
PASS_ELF_LAYOUT_AND_RELOCATION_PREFIX_AUDIT_V3
```

Expected semantic behavior remains:

```text
Dian Keto -> select opponent monster -> native RuntimeEffectRecord -> ATK +500 / DEF +500
```

A single live checkpoint is sufficient to test both corrected ELF relocation integrity and the EffectKey semantic path.
