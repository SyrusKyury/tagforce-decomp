# Yu-Gi-Oh! GX Tag Force 1 EU — Phase 7 Battle Engine Static Closure

**Date:** 2026-08-31  
**Target:** canonical TF1 EU `libduel_eng.prx` SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`  
**Runtime baseline:** R6.25 safe baseline.  
**Status:** **STATICALLY CLOSED FOR COMPILER INTEGRATION, WITH EXPLICIT CAPABILITY GATES.**

Static closure here does **not** mean every battle semantic is runtime-proven or that every native battle substate has a public name. It means every item in the Phase-7 roadmap has been assigned a compiler-safe semantic, a bounded native architecture, a backend-internal role, or an explicit compile-error/open status. No roadmap item is left as an unclassified assumption.

## 1. Battle pipeline model

The compiler-facing order is:

```text
ATTACK REQUEST
  -> attack permission/quota                    E4994 family
  -> direct-attack availability                 E6CE0 + E6D24
  -> monster-target legality                    E5D3C
  -> optional compiler target post-filter       A3 Predicate IR
  -> attack declaration                         event 0x12
  -> Battle Step                                event 0x13
  -> Damage Step start                          event 0x14
  -> battle reveal / face-up initialization
  -> Damage Calculation                         event 0x0D
  -> native damage generation / piercing
  -> BattleDamageRecord creation (up to 2)
  -> receiver redirect/reflect
  -> prevention / zeroing
  -> native and custom bounded transforms
  -> event 0x0E BATTLE_DAMAGE_PENDING
  -> LP application
  -> event 0x0F BATTLE_DAMAGE_APPLIED
  -> battle-destruction/sending
  -> event 0x16 BATTLE_DESTROYED_AND_SENT
  -> event 0x17 BATTLE_PHASE_ENDING
```

`event 0x15` remains a separate direct battle-specific post-Damage-Calculation reveal/face-up effect-processing context, not an ordinary queued A9E94 event.

## 2. Attack engine

### 2.1 Permission / quota

`E4994(player,position)` has negative polarity:

```text
return != 0 -> attack blocked
return == 0 -> continue to target/direct availability
```

Public `CANNOT_ATTACK` is already runtime-proven.

The multi-attack family remains deliberately split rather than collapsed into a single integer:

```text
CAN_ATTACK_TWICE_PER_BATTLE_PHASE             runtime proven
ATTACK_EACH_OPPONENT_MONSTER_ONCE             static implementation
ADDITIONAL_ATTACK_PER_EQUIP_CARD              static implementation
ADDITIONAL_ATTACK_PER_COPY_OF_SELF_IN_GY       static implementation
MAX_MONSTER_ATTACKS_PER_BATTLE_PHASE(N)        static implementation
TEMPORARY_MAX_MONSTER_ATTACKS_PER_BATTLE_PHASE static implementation
```

The compiler must not stack multiple custom quota policies unless a precedence rule is explicitly defined.

### 2.2 Monster target legality

`E5D3C` has one common legal success tail at `0xE6824` returning `1`; rejection paths return `0`. Attacker and target live references remain available at that success tail.

This supports:

```text
ATTACK_TARGET_FILTER(predicate)
```

as:

```text
native E5D3C legality
AND
compiled A3 Predicate IR
```

The custom predicate is a post-filter only and therefore cannot legalize a target rejected by vanilla TF1.

Phase7.2/7.4 implemented the fixture predicate:

```text
FACEUP AND CURRENT_ATK <= 1500
```

**Status:** STATIC_PROVEN_IMPLEMENTATION / DESIGN_READY.

### 2.3 Direct attacks

Direct availability is a union of two native paths:

```text
E6CE0 -> ordinary direct attack when no effective blocker remains
E6D24 -> attacker-specific special direct mode
```

`E6D24` return classification:

```text
0 = no special direct route
1 = optional direct attack
2 = forced / rerouted direct attack
```

Direct target position sentinel is `5`.

Implemented public rules:

```text
CAN_ATTACK_DIRECTLY_OPTIONAL  -> E6D24 return-1-compatible adapter
CANNOT_ATTACK_DIRECTLY        -> veto BOTH E6CE0 and E6D24
```

`CANNOT_ATTACK_DIRECTLY` intentionally leaves `E5D3C` untouched, so attacks on monsters remain legal.

**Status:** STATIC_PROVEN_IMPLEMENTATION / DESIGN_READY.

### 2.4 Must attack

Native Battle-Phase exit/mandatory-attack manager is around `0x31F4C`. The custom seam is after native phase/global preconditions. A marked monster is queried through `E4E0C(player,pos,1)` so TF1 itself decides whether it still has any legal attack.

```text
MUST_ATTACK_IF_ABLE
```

therefore does not grant a new attack and does not globally lock the Battle Phase after the monster has exhausted its legal attacks.

**Status:** STATIC_PROVEN_IMPLEMENTATION / DESIGN_READY.

### 2.5 Redirect / replay / forced attacker

Native commands:

```text
CMD 0x19 REDIRECT_ATTACK_TARGET
CMD 0x1A FORCE_ATTACKER
CMD 0x1B UPDATE_MONSTER_ATTACK_STATE
CMD 0x1C END_BATTLE_PHASE
```

`CMD 0x19` is the clean reusable public operation: it atomically mutates BattleContext target state.

Attack Replay is not exposed as a raw flag. It is a native **revalidation protocol/consequence** after battle context changes.

`CMD 0x1A` and raw `CMD 0x1B` modes remain bounded/specialized until their complete mode contracts are needed.

## 3. Battle damage engine

### 3.1 BattleDamageRecord ABI

The builder around `0x42BD4` materializes at most two simultaneous records:

```c
struct BattleDamageRecord {
    int amount;           // +0
    int attacker_player;  // +4
    int attacker_pos;     // +8
    int receiver_player;  // +12
    int receiver_pos;     // +16
};
```

Runtime array:

```text
base   0x10C63C
stride 20 bytes
count  2
direct receiver_pos = 5
```

This two-record model is required by native redirect/reflect families.

### 3.2 Piercing

A final native piercing-enabler gate before BattleDamageRecord materialization was isolated and wrapped in Phase7.1.

```text
PIERCING_BATTLE_DAMAGE
```

uses the exact native damage-generation continuation rather than computing ATK-DEF externally.

**Status:** STATIC_PROVEN_IMPLEMENTATION / DESIGN_READY.

### 3.3 Reactive zeroing

`CMD 0x27` / handler `0xCD678` finds the current BattleDamageRecord for the relevant player/context and sets `amount = 0`.

Public operation:

```text
ZERO_CURRENT_BATTLE_DAMAGE
```

Kuriboh is the canonical native anchor.

**Status:** STATIC_PROVEN native operation.

### 3.4 Passive no-battle-damage is not one bool

Static census proves several different scopes:

```text
PLAYER / duration-scoped battle-damage prevention
BATTLE_INVOLVING_SELF prevention
broader all-damage prevention whose battle filter is one consumer
reactive ZERO_CURRENT_BATTLE_DAMAGE
```

Native anchors include Tornado Wall, Winged Kuriboh, Spirit Barrier, Life Absorbing Machine-family style state, Dark Flare Knight / Monk Fighter / Amazoness Fighter-style participant filters.

Therefore the public compiler must reject a vague raw `NO_BATTLE_DAMAGE` flag. It must lower an explicit scope/profile.

**Status:** STATIC_PROVEN_ARCHITECTURE; generic one-bit abstraction rejected.

### 3.5 Reflect / redirect damage

The `0x42BD4` record builder contains receiver-rewrite logic for participant-scoped reflect/redirect families such as Amazoness Swords Woman and Metal Devil Token-style behavior; reactive cards such as Dimension Wall enter a player-level/current-damage redirect family.

Compiler-facing split:

```text
REFLECT_BATTLE_DAMAGE_FROM_BATTLE_INVOLVING_SELF  bounded static architecture
REDIRECT_CURRENT_BATTLE_DAMAGE_TO_OPPONENT        bounded static architecture
```

These are receiver rewrites, not zeroing followed by synthetic LP damage.

**Status:** STATIC_PROVEN_ARCHITECTURE / capability-gated; no generic custom runtime extension promoted yet.

### 3.6 Half / double / set / zero ordering

Vanilla effects exist at more than one layer. Anchors include:

```text
Susa Soldier               outgoing damage halved
Piranha Army               direct battle damage doubled
Stone Statue of the Aztecs incoming reflected battle difference doubled
Rod of the Mind's Eye      inflicted battle damage becomes 1000
United We Stand / bounded family records can zero damage in later processing
```

Phase7.5 therefore deliberately exposes a **bounded compiler layer**, not a claim about universal vanilla priority:

```text
POST_NATIVE_FINAL outgoing transform
    HALF_OUTGOING_BATTLE_DAMAGE
    DOUBLE_OUTGOING_BATTLE_DAMAGE
```

Hook: `0x36548`, after native damage calculation / visible record mutation and before `event 0x0E`.

The compiler v1 rejects simultaneous custom HALF+DOUBLE on one attacker.

**Status:** STATIC_PROVEN_IMPLEMENTATION / DESIGN_READY for this explicit layer.  
**OPEN:** exact precedence equivalence against every possible concurrent vanilla transform.

## 4. Battle destruction / resolution

Native battle outcome uses an internal destruction-candidate state (observed at participant battle state `+0x2C`). That raw field is backend-private.

`CANNOT_BE_DESTROYED_BY_BATTLE` hooks the mirrored native survival/result-clear paths and is already runtime-proven.

For an effect that says “destroy the opponent's monster” at a battle timing window, the compiler should normally compose:

```text
Battle trigger/window + conditions + Phase6 DESTROY(target)
```

rather than expose `MARK_BATTLE_DESTROYED` or write the raw native result flag.

Public raw `MARK_BATTLE_DESTROYED` is therefore rejected.

## 5. Battle timing

Safe compiler windows:

```text
ON_ATTACK_DECLARED                   0x12
ON_BATTLE_STEP                       0x13
ON_DAMAGE_STEP_STARTED               0x14
ON_DAMAGE_CALCULATION                0x0D
BATTLE_FACEUP_REVEAL_EFFECT_PROCESSING 0x15 direct context
ON_BATTLE_DAMAGE_PENDING             0x0E
ON_BATTLE_DAMAGE_APPLIED             0x0F
ON_BATTLE_DESTROYED_AND_SENT         0x16
ON_BATTLE_PHASE_ENDING               0x17
```

The phrase `BEFORE_DAMAGE_CALCULATION` must not automatically alias a broader known window unless a desired effect is proven to match it. Narrow subwindow aliases remain capability-gated.

Battle reveal lifecycle itself is already runtime-proven through A2 at the native defender face-up initialization seam `0x35B0C`.

## 6. Explicitly backend-private / compile-error surfaces

The compiler v1 must not expose or approximate:

```text
raw Attack Replay flag/state
raw CMD 0x1A FORCE_ATTACKER modes
raw CMD 0x1B UPDATE_MONSTER_ATTACK_STATE modes
raw CMD 0x1F BATTLE_SKIP_DAMAGE_TRANSITION
raw CMD 0x20 BATTLE_RESPONSE_TRANSITION
raw battle destruction candidate (+0x2C)
generic unspecific NO_BATTLE_DAMAGE bool
unqualified universal damage-transform priority
precise BEFORE_DAMAGE_CALCULATION alias without a proven narrower seam
```

This is a feature, not an incomplete implementation: unsupported semantics fail at compile time rather than silently using a nearby but wrong mechanic.

## 7. Static implementation lineage

Newest deferred runtime evidence branch:

```text
Phase7.1  immunity + optional direct + piercing
Phase7.2  + generated ATTACK_TARGET_FILTER(A3 Predicate IR)
Phase7.3  + CANNOT_ATTACK_DIRECTLY + MUST_ATTACK_IF_ABLE
Phase7.4  rebased/audited Attack Engine branch
Phase7.5  + bounded POST_NATIVE_FINAL HALF/DOUBLE outgoing damage
```

Phase7.5:

```text
TF1_PHASE7_5_CUMULATIVE_DAMAGE_TRANSFORM_PROBE.prx
SHA-256 4c3ffeed22a28bc002176e5df15c32e5fab52e300422f35f90a49c451db3faa3
status: STATIC_AUDITED; RUNTIME DEFERRED
```

It is evidence, **not** the safe runtime baseline. R6.25 remains the safe baseline; the future live probe should be deliberately assembled/selectively audited when testing resumes.

## 8. Closure verdict

**PHASE 7 — BATTLE ENGINE = STATICALLY CLOSED FOR COMPILER INTEGRATION.**

The closure boundary is:

- attack permission/direct/target/must-attack/multi-attack: modeled;
- attack redirect/replay: architecture modeled, replay backend-private;
- piercing: static implementation;
- battle damage record ABI: static closed;
- reactive zero damage: static native operation;
- prevention/reflect/redirect: scoped architectures, not collapsed into one bool;
- half/double: bounded post-native-final implementation;
- battle destruction: rule gate + Phase6 operation composition;
- battle timing/reveal: known windows exposed, narrower unproven aliases rejected.

No further binary archaeology is required to begin Phase 8. Remaining Phase-7 work is **runtime validation and optional future expansion of bounded profiles**, not unresolved core architecture.
