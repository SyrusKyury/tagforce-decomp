# TF1 EU — Selector / Predicate / CardRef RE Delta

Date: 2026-08-28
Target: `libduel_eng.relocated-control-v2.prx`
Input SHA-256: `a989fb545ec32de775a9a8bc74f1f9498c479b5957fe5809f8e784685f661f34`

## 1. Important subsystem split

There are at least two distinct native selection layers and they must not be conflated:

1. **Field-target/action selection framework** around `0x30F6C`, globals `0x111CC0..0x111CF0`, and `slot4=0xA4330`.
2. **21-mode modal selector state machine** around `0x2DC04`, globals `0x111D00..`, modes `0..20`.

The numeric value `8` written by `0x30F6C` to `0x111CC0` is a state/action selector for the first framework. It is **not** the same semantic object as modal selector `mode 8` at `0x111D04`.

## 2. `slot4 = 0xA4330` path

`0xA4330` chooses between autonomous/CPU handling and the human path `0xA4240`.

Human path, first stage:

```text
A4240(ctx, previous)
  -> 49118(...)
  -> A34D0(ctx, previous)       // prompt/card-specific presentation helper
  -> 30F6C(effect_controller,
            ctx->card_id,
            0x48F1C)
```

`0x30F6C` stores the callback pointer in `0x111CF0`, initializes the shared field/action selection state, and sets `0x111CC0 = 8` for this selection family.

Completion is checked through `0x31044`. Once complete, `0xA4240` reads the selected coordinate state and calls:

```text
A2EAC(ctx, selected_player, selected_position)
```

This converts the selected live coordinate into the persistent operand/CardRef representation owned by `EffectContext`.

## 3. `0x48F1C` freezes the generated `slot1` ABI

`0x48F1C(ctx, candidate_player, candidate_position)`:

1. resolves the current `CardEffectEntry` via `0x48D74(ctx)`;
2. loads entry offset `+8`, i.e. `slot1`;
3. if `slot1 == NULL`, returns true;
4. otherwise calls exactly:

```c
slot1(ctx, candidate_player, candidate_position)
```

Before the normal candidate call, global `0x10CFA0` is zeroed.

Therefore a generated target predicate has a concrete ABI suitable for code generation.

## 4. `0x48F78` is the revalidation bridge

`0x48F78` performs the same `slot1(ctx, player, position)` dispatch, but temporarily sets global `0x10CFA0 = 1` during the callback and clears it afterwards.

This is consistent with the existing REV4 model of resolution-time revalidation. Predicate helpers may intentionally behave differently while the revalidation marker is active.

## 5. `0xA3174` and persistence

`0xA3174(ctx, operand_index, optional_out_coord)` resolves a persisted operand and verifies that the referenced live instance is still the expected physical card.

This is the correct high-level basis for:

```c
sdk_get_target(ctx, index, &coord)
```

The caller should not manually decode/pack `EffectContext` target storage.

## 6. `0xE1AB0` / `0xE193C` normalization

Direct binary inspection narrows this family substantially.

Operational model:

```c
int E193C(int player, CardId card_id, int excluded_position);
int E1AB0(int player, CardId card_id); // E193C(..., -1)
int E1AB8(CardId card_id);             // sum for both players
```

`E193C` selects its scan family based on the requested card's classification and scans the relevant on-field positions. It checks live occupancy/identity and counts matching instances while optionally skipping one position.

This is **not** the generic public `enumerate_cards(zone, predicate)` primitive we were looking for. It is a specialized Card-ID presence/count helper. The Ojama Delta `slot2=0x70AD4` callsites to `0xE1AB0` are consistent with explicit checks for Ojama Green/Yellow/Black.

## 7. First generated predicate probe

The first live test deliberately uses only a minimal generated predicate:

```text
candidate.controller != effect.controller
AND candidate.position < 5
AND DF3F0(candidate.controller, candidate.position) != 0
```

It therefore means approximately:

> an occupied opponent Monster Zone

It does **not yet** claim the full semantic contract `can_be_targeted_by_this_effect`. That stricter layer involves native legality helpers visible in vanilla `slot1=0x4E678` and will be normalized separately.

## 8. Runtime probes generated

### Probe A — selector/predicate

Dian Keto package becomes:

```text
slot0 = 0x11C060  custom no-op
slot1 = 0x11C000  generated opponent occupied-MZ predicate
slot2 = 0
slot3 = 0
slot4 = 0xA4330  generic one-target field selector
```

Expected live behavior with at least one ordinary monster on the opponent's field:

1. Dian Keto activates.
2. The game asks for a field target.
3. Only occupied opponent Monster Zones should be eligible.
4. After selection, resolution completes with **no +1000 LP**.
5. Normal Spell cleanup completes normally.

This validates generated `slot1` execution + selector integration, but the no-op resolver alone does not make persistence observable.

### Probe B — persistence

Same `slot1` and `slot4`, but custom `slot0` does:

```text
A3174(ctx, 0, &coord)
  if false -> return 0
  if true  -> call vanilla Dian Keto slot0 0x79CE4
```

Expected behavior:

1. choose an ordinary opponent monster;
2. selection completes;
3. persisted operand 0 resolves successfully;
4. Dian Keto gains exactly **1000 LP**;
5. cleanup completes normally.

If Probe A passes but Probe B fails, the fault is isolated to persistence/resolution rather than candidate filtering/UI selection.

## 9. Test limitation

`slot2` remains null in both probes. Therefore these files are **not** intended to prove activation-feasibility behavior when the opponent has no selectable monster. Always start the test with at least one ordinary opponent monster already on the field.

## 10. Static validation

Both generated PRXs were checked for:

- parseable ELF/PRX headers and sections;
- preserved `PT_LOAD.p_paddr = 0xFC9B0`;
- relocated Dian Keto entry still at `0x112D00`, group0 index 42;
- correct `R_MIPS_32` on custom `slot1` pointer;
- preserved `R_MIPS_32` on `slot0` and `slot4` fields;
- new `R_MIPS_26` relocations for generated direct `jal` instructions;
- exact emitted MIPS bytes at the appended VAs;
- updated PT_LOAD filesz/memsz and `.data` extent.

Static validation result: **PASS**.
