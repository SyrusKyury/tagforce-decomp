# TF1 Relation / Equip / Union Architecture — Static Census V2

## Scope

This report narrows the compiler-facing architecture for persistent card-to-card relations. The runtime record substrate was already operationally mapped in REV6; V2 focuses on **how relations are created, retargeted, typed, broadcast, and cleaned up**.

## Frozen runtime substrate

TF1 stores persistent runtime effect/relation state in a managed pool of 512 eight-byte `RuntimeEffectRecord`s. Classes `6..13` are live-source-bound. Relation classes of interest are:

```text
10  EQUIPMENT
11  UNION
12  SWORD_HUNTER_CAPTURE_RELATION
13  CAPTURED
```

For source-bound classes, `key` commonly encodes the source live coordinates:

```text
source_player   = key & 0xFF
source_position = key >> 8
```

Source invalidation/cleanup is generic: dependent source-bound records are retired when their providing live source is no longer valid.

## Central creation primitive

The central relation creator is `0xC1884`.

Conceptually its stable semantic core is:

```text
create_card_relation(source_live_ref, target_live_ref, relation_type)
```

There is an additional low-level command/notification flag in the raw ABI; it should stay backend-private.

`C1884` emits `CMD 0x42 CREATE_CARD_RELATION`. The command handler is `0xD4534`.

### Command-handler consequence

`D4534` eventually calls the live-card RuntimeEffectRecord allocator `0xD8D2C` with:

- target live card coordinates,
- relation class/type,
- source identity/coordinates encoded as the record key,
- relation value/state.

Therefore relation type is not a parallel enum disconnected from RuntimeEffectRecord class: **CMD42 relation type is directly the runtime class domain for 10..13**.

After relation creation, `C1884` emits queued event `0x18` (`Equip/card relation established`) through `A9E94`.

This gives one coherent lifecycle:

```text
source + target selected
  -> C1884
  -> CMD42
  -> D4534
  -> class 10/11/12/13 RuntimeEffectRecord on target
  -> relation-specific native consumers become active
  -> event 0x18 broadcast to ordinary observers
```

## Direct relation-type producers

All eight direct `jal C1884` callsites in the pristine PRX were enumerated. Four constant relation types are confirmed.

### Type 10 — EQUIPMENT

Direct anchors:

- `Cavalcatore di Unioni` special branch in callback `0x7DF2C`.
- `Guardiano Elma`, `Chopman il Fuorilegge Disperato`, `Uomo-Calcio` in callback `0x93A00`.

These callers pass `a3/type = 10` to `C1884`.

### Type 11 — UNION

Direct anchors:

- 12 Union-family monsters in callback `0x915F8`.
- `Formazione per l'Unione` in `0x92C60`.
- `Attaccati!` in `0xF0B88`.

These callers pass relation type `11`.

### Type 12 — Sword Hunter special

The battle-engine callsite `0x3A0F0` passes type `12`. Immediately afterwards the engine installs/updates Sword Hunter state for Card ID `4774 / 0x12A6`, `Cacciatore di Spada`.

This confirms class 12 is not a generic capture class; it is the dedicated Sword Hunter relation lifecycle already identified by the runtime-record consumer.

### Type 13 — CAPTURED

Callback `0x7DF2C` uses type `13` for:

- `Abbandono` / Relinquished
- `Limite dei 1000 Occhi` / Thousand-Eyes Restrict

The same callback has a separate Card-ID branch for `Cavalcatore di Unioni` using type 10, which is a useful static differential proof that the relation type, not the callback identity itself, determines the persistent relation class.

See `relation_c1884_callsites.csv` and `relation_type_anchor_cards.csv`.

## Generic retarget / relation transfer helper

`0xC1AD0` is a high-value generic relation retarget helper.

Its static sequence is:

```text
input old/source live card + new target
  -> DA350(source)                      find card currently related to source
  -> if none: relation_type = 10       default EQUIPMENT
  -> else DA1DC(...)                    recover existing relation type
  -> C15C4(...)                         remove old source-bound relation match
  -> C1884(..., same relation_type)     create relation to new target
```

Registered callers are exactly the kind of effects expected to move/retarget Equip relations:

- `Predone Cibernetico`
- `Il Sarto Incostante`
- `Potere Riunito`

This is strong evidence that relation transfer can be exposed as a **generic backend operation preserving the native relation class**, rather than implemented per card.

See `relation_retarget_c1ad0_callers.csv`.

## Removal / cleanup primitives

The RuntimeEffectRecord API already provides generic cleanup:

- `C15C4` — remove source-bound (`class >= 6`) records matching a source key/relation.
- `C16C8` — remove self/instance-bound (`class < 6`) records matching a key.
- `C1744` — remove exact class + key.
- central invalidation scans retire live-source-bound records when the source ceases to be valid.

Thus an Equip/Union compiler does **not** need to reproduce per-card teardown logic for the basic relation lifecycle.

## Important distinction: mechanical relation vs relation consumer

Creation is now highly normalized, but classes 10..13 have different consumers:

```text
class 10/11 -> shared Equip/Union relation consumer family
class 12    -> dedicated Sword Hunter consumer
class 13    -> dedicated Captured consumer
```

Therefore the compiler must distinguish two layers:

1. **relation lifecycle** — select source/target, create/retarget/remove persistent relation;
2. **gameplay semantics attached to that relation** — Equip stat modifiers, Union destruction substitution / unequip behavior, Captured restrictions, Sword Hunter special behavior.

The first layer is now **STATIC_PROVEN_ARCHITECTURE / DESIGN_READY**. The second is only partially generalized and is the remaining work.

## Event `0x18`

`C1884` ends by broadcasting event `0x18`. Since V2 also proved ordinary queued-event admission is generic through `49ECC -> 49520 -> CardEffectEntry slot2/slot1`, observers of a newly established relation should not require a dedicated event hook.

This links the two V2 campaigns cleanly:

```text
CREATE_RELATION
  -> native persistent record
  -> event 0x18
  -> native generic observer admission
```

## Compiler consequence

A future relation backend can safely be shaped around semantic operations such as:

```text
CREATE_RELATION(source, target, EQUIPMENT|UNION|CAPTURED|...)
RETARGET_RELATION(source, new_target, PRESERVE_TYPE)
REMOVE_RELATION(source, target/type constraints)
```

This is an architectural statement only; the final authoring language is deliberately not being designed yet.

Raw command flags, packed coordinates, and RuntimeEffectRecord fields should remain private implementation details.

## Live-test decision

No live test is warranted for basic relation creation yet. The native creation path has multiple independent vanilla anchors for every public relation class 10/11/13, plus the unique class12 anchor, and the runtime record substrate is already strongly mapped.

A future live probe becomes valuable only when we generate a **new relation consumer semantic** (for example generic Union substitution/unequip) rather than merely calling `C1884` with another source/target pair.
