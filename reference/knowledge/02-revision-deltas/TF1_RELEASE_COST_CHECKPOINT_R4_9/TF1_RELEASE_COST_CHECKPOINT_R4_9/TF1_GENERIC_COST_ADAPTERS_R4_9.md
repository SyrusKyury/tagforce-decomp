# TF1 Generic Cost Adapters — R4.9

Target: Yu-Gi-Oh! GX Tag Force 1 EU / `libduel_eng.prx`

## Executive conclusion

The cost subsystem is more parameterized than the vanilla card-specific callback layer initially suggests. For the first SDK, the compiler should **not** extend the vanilla Card-ID-to-cost dispatchers for ordinary generated effects. Instead, generated `slot2`/`slot3` callbacks should pass semantic cost parameters directly into existing TF1-native adapters.

This is important for scalability and for cards with multiple effects: the cost belongs to an **effect**, not to the card ID globally.

## 1. Hand costs

### 1.1 Discard N as cost

Native selector constructor:

```text
0x2DD64
```

The hand-processing state machine distinguishes `COST` with flag `0x10`. Its final movement branch is:

```text
DISCARD + COST -> 0xC388C
```

The previous R4.8 Dian Keto checkpoint runtime-proved `discard 1 as cost`, including native feasibility, selection and movement.

Recommended lowering:

```text
Cost.Discard(count=N)
  slot2: generated feasibility using the native hand candidate scanner
  slot3: 2DD64(controller, N, semantic filter flags...)
```

Do not make `5BAB8(Card ID -> count)` part of the public SDK. It is vanilla metadata plumbing.

### 1.2 Send N cards from hand to GY as cost

Native selector constructor:

```text
0x2DDDC
```

It sets selector mode 2 with flags including:

```text
0x10 = COST
0x20 = SEND_TO_GY rather than DISCARD
=> 0x30 = SEND_TO_GY + COST
```

The hand processor reaches the distinct native movement helper:

```text
SEND_TO_GY + COST -> 0xC3B18
```

Vanilla anchor `Riproduzione Magica / Magical Stone Excavation` (`5354 / 0x14EA`) uses:

```text
slot2 0x6D790
slot3 0x5EF44
```

`0x5EF44` obtains a Card-ID-specific count through `0x5BE3C`, then calls:

```text
2DDDC(effect_controller, count, 0, 1)
```

`0x6D790` uses `0x675F0` to verify that enough eligible hand cards exist before activation.

Recommended lowering:

```text
Cost.SendHandToGrave(count=N)
  slot2: generated feasibility -> 0x675F0(..., N, ..., SEND semantic)
  slot3: direct 0x2DDDC(..., N, ...)
```

`0x5BE3C(Card ID -> count)` remains vanilla-only metadata and is not needed by generated callbacks.

Status: **STATIC PROVEN / safe-through-native-adapter**. No dedicated live test is justified merely to distinguish it from discard; the movement helpers and selector flag split are explicit in native code.

## 2. Fixed LP payment

Vanilla shared cost resolver `0x5C3F8`, used by cards including Cyber-Stein, Solemn Judgment, Seven Tools of the Bandit, Premature Burial and many others, reduces to:

```text
amount = 0x5B564(ctx)       // vanilla Card-ID/dynamic amount dispatcher
player = effect controller
0xBD2E8(player, amount)
```

`0xBD2E8` emits command `0x25` with mode/reason `2`. Its use from vanilla `slot3` cost callbacks anchors this path as the ordinary LP-payment family.

Multiple native paths compare the requested amount against current LP using a strict relation:

```text
amount < current_LP
```

For example `0x5C820` and the path around `0x62784` both perform the strict test before payment. This agrees with the rule that an LP payment cannot reduce the payer to 0.

Recommended lowering for a fixed amount:

```text
Cost.PayLP(amount=N)
  slot2: generated `currentLP > N`
  slot3: direct `BD2E8(effect_controller, N)`
```

`0x5B564` is not needed for generated fixed costs; it exists to translate vanilla Card IDs into amounts/formulas.

Status: **STATIC PROVEN / safe-through-native-adapter** for fixed LP amounts. Dynamic costs such as half current LP should be represented as separate semantic amount expressions and lowered only when their exact rule is known.

## 3. Release / Tribute as an effect cost

This must remain distinct from the already-proven gate:

```text
0xE2D74 = can be used as a Tribute for a Tribute Summon
```

Effect costs use the broader native Release legality family:

```text
0xE2F08
```

### 3.1 Mode 8 ABI

Wrapper:

```text
0x2DF0C(player, excluded_coord, N)
```

low-level setup becomes:

```text
selector mode      = 8
0x111D0C           = excluded_coord
0x111D0E low byte  = exact selection count N
0x111D0E high byte = 0 for 2DF0C
```

`excluded_coord` is a packed `(player, position)` coordinate. `0xFFFF` means no exclusion.

Evidence:

* mode-8 predicate `0x2B614` rejects a candidate when its packed coordinate equals `0x111D0C`;
* it calls `0xE2F08(effect_controller, candidate_player, candidate_position)`;
* it accumulates the selected field-zone bit set;
* the mode-8 state machine repeats until the exact low-byte count is satisfied;
* the commit path uses the native Release-oriented command path (`0x28`) and normal engine cleanup.

Alternative wrapper `0x2DF1C` packs an optional effective-Type filter into the high byte while retaining the count in the low byte. This should become a separate filtered Release adapter rather than raw mode exposure.

### 3.2 Feasibility

`0xE345C(effect_controller, excluded_coord)` iterates field Monster Zones and sums candidates passing `0xE2F08`, excluding the requested coordinate.

Thus a generated feasibility check can use:

```text
E345C(controller, excluded_coord) >= N
```

Vanilla `slot2 = 0x67BD8` is the clean N=1 / no-exclusion form:

```text
E345C(effect_controller, 0xFFFF) > 0
```

Vanilla `slot3 = 0x5CB30`, shared by Cannon Soldier, Share the Pain, Tribute Doll, Monster Gate and others, is the clean exact-one form:

```text
2DF0C(effect_controller, 0xFFFF, 1)
```

Status before R4.9 checkpoint: **STATIC PROVEN**, runtime checkpoint pending.

## 4. SDK direction

The cost IR should be effect-scoped, for example:

```text
Cost.Discard(count)
Cost.SendHandToGrave(count)
Cost.PayLP(amount_expr)
Cost.Release(count, filter, excluded_source)
```

Lowering should produce generated `slot2`/`slot3` code that calls TF1-native parameterized adapters. Do **not** expose selector modes or native bit flags in the public IR.

This removes the need for per-card `if` chains and also solves the multiple-effects-per-card problem.

## 5. Remaining open point: composition

Individual cost nodes are now substantially understood. A separate compiler problem remains:

```text
multiple selection-bearing costs in one activation
```

For example:

```text
send 1 card from hand to GY
AND release 1 monster
AND pay 500 LP
```

TF1 selectors are state machines. The compiler must not simply emit several asynchronous selector constructors back-to-back until the slot3 resume/progress contract is frozen. Cost **composition/coroutine lowering** therefore remains OPEN even though the individual native adapters are understood.

## 6. R4.9 live checkpoint

To validate the only still-complex individual primitive, the checkpoint layers on the already-runtime-proven safe-banish Dian Keto build and changes only:

```text
slot2 = 0x67BD8
slot3 = 0x5CB30
```

Effect flow:

```text
activate Dian Keto
  -> TF1 requires at least one legal Release candidate
  -> select/release exactly one monster through native mode 8
  -> select one opponent monster through the already-proven target path
  -> banish it through already-proven CA378 path
```

No new generated MIPS is required for the Release cost itself. Only two `R_MIPS_32` relocations are added to the relocated Dian Keto entry.
