# TF1 Generic Cost Layer + Attack-Gate Polarity — R4.8

## Scope

This delta follows the R4.7 combined restriction checkpoint.

Observed live result from R4.7:

- cannot manually change battle position: **works**;
- cannot be used as Tribute for a Tribute Summon: **works**;
- cannot attack: **did not work**.

The failure is now explained statically and does **not** invalidate the fixed-seam restriction architecture.

---

## 1. Correction: `0xE4994` has negative polarity

R4.7 named `0xE4994` as if its return value meant `can_attack`.
That semantic name was wrong.

The main action-mask builder at `0x30654` proves the actual polarity:

```text
call E4994(player, position)

return != 0  -> skip normal attack availability
return == 0  -> continue to E4E0C target availability
                and possibly expose action bit 0x001
```

The deeper execution path at `0xE4FE4` has the same polarity:

```text
E4994(...) == 0 -> continue into E5020 attack path
E4994(...) != 0 -> reject
```

Therefore the correct operational name is closer to:

```text
attack_blocked(player, position)
```

or

```text
has_attack_restriction(player, position)
```

not `can_attack`.

### R4.7 bug

The custom wrapper returned `0` when EffectKey `0x6001` was present.
That told TF1 exactly:

```text
no attack restriction
```

so the monster remained able to attack.

### R4.8 fix

```text
EffectKey 0x6001 present -> return 1
otherwise                 -> execute vanilla E4994 unchanged
```

No additional engine seam is required.

---

## 2. Generic discard-cost architecture

The shared vanilla discard-cost callback is:

```text
slot3 = 0x5C440
```

It is used by the Raigeki Break / Magic Jammer / Divine Wrath / Karma Cut / Phoenix Wing Wind Blast family and other discard-cost effects.

`0x5C440` does **not** hardcode the number of cards to discard. It asks:

```text
0x5BAB8(EffectContext*) -> discard count
```

`0x5BAB8` is a Card-ID metadata dispatcher. Raigeki Break (`0x15A8`) is one of the IDs mapped to count `1`.

The same count dispatcher is used by:

```text
slot2 = 0x67844
```

before activation. Thus one metadata extension supplies both:

1. cost feasibility;
2. actual cost-selection count.

### Vanilla flow retained

```text
slot2 0x67844
  -> 5BAB8 count
  -> native feasibility / hand candidate logic

slot3 0x5C440
  -> 5BAB8 count
  -> 2DD64 selector constructor
  -> shared hand-selection state machine
  -> DISCARD + COST semantics
```

R4 already statically established the physical movement distinction:

```text
C388C = discard as cost / pre-resolution
C37E8 = discard as effect
C3B18 = send Hand->GY as cost
C3B08 = send Hand->GY as effect
```

The `0x5C440` family lowers through the discard-cost branch rather than generic Hand->GY.

---

## 3. Scalable extension seam

R4.8 does **not** append a new Card-ID branch inside vanilla `0x5BAB8`.

The entrypoint is intercepted once:

```text
0x5BAB8
   -> custom generated cost metadata dispatcher
       -> custom Card/effect metadata found: return count
       -> no custom metadata: reproduce overwritten instructions
                              and tail-jump to 0x5BAC0 vanilla
```

Current checkpoint metadata:

```text
Dian Keto 4348 / 0x10FC -> discard_count = 1
```

The checkpoint emits one comparison because there is one custom entry.
The final linker can compile an arbitrary custom metadata set into the same single dispatcher (linear, binary-tree, or table-backed implementation) without adding additional engine patch points.

Engine patch count for this cost family remains:

```text
1
```

independent of the number of custom cards/effects using the adapter.

---

## 4. Combined R4.8 checkpoint

Dian Keto package:

```text
slot0 = generated restriction installer
slot1 = generated own-Monster-Zone predicate
slot2 = 0x67844  vanilla discard-cost feasibility
slot3 = 0x5C440  vanilla discard-cost selection/payment
slot4 = 0xA4330  vanilla field target selector
```

Custom cost metadata:

```text
0x10FC -> discard 1
```

Resolution installs the already tested class-2 EffectKeys:

```text
0x6001 cannot attack              [R4.8 polarity fixed]
0x6002 cannot change position     [RUNTIME PROVEN R4.7]
0x6003 cannot Tribute Summon      [RUNTIME PROVEN R4.7]
```

### Expected order

```text
activate Dian Keto
   -> choose/discard 1 hand card as cost
   -> choose one own monster
   -> resolve
   -> chosen monster cannot attack
```

Position-change and Tribute-Summon restrictions remain present as regression coverage but do not require another dedicated test because they were already runtime-proven in R4.7.

---

## 5. Static build audit

Built from runtime-proven:

```text
libduel_eng.relocated-control-v2.prx
SHA-256 a989fb545ec32de775a9a8bc74f1f9498c479b5957fe5809f8e784685f661f34
```

Audit passed:

- fixed ELF section-header insertion geometry;
- original relocation prefixes preserved byte-for-byte;
- no duplicate relocations;
- `R_MIPS_32` added for newly non-null Dian Keto slot2/slot3;
- one fixed `R_MIPS_26` seam at `0x5BAB8`;
- existing three restriction seams retained;
- custom code remains append-only in the loaded segment.

---

## Status before live checkpoint

| Capability | Status |
|---|---|
| E4994 negative attack-block polarity | **STATIC PROVEN** |
| R4.7 attack failure explained by polarity inversion | **STATIC PROVEN + runtime observation matches** |
| E4418 position restriction | **RUNTIME PROVEN** |
| E2D74 Tribute-Summon restriction | **RUNTIME PROVEN** |
| 5BAB8 = discard-count metadata dispatcher | **STATIC PROVEN** |
| 67844 + 5C440 shared discard-cost adapter | **STATIC PROVEN** |
| generated custom discard-count metadata seam | **STATIC PROVEN, awaiting checkpoint** |
