# TF1 — Complete Deferred Runtime Experiment Program

**Prepared:** 2026-08-31  
**Purpose:** one ordered runtime program covering every still-material validation gap from earlier campaigns plus the newly static-closed Phase 7.  
**Principle:** minimize PRX swaps and never rerun semantics already promoted to runtime-proven unless used as regression controls.

## Evidence classes used here

- **REQUIRED / PREVIOUSLY PENDING** — a runtime checkpoint had already been explicitly planned and was never executed.
- **REQUIRED / NEW STATIC CLOSURE** — Phase 7 implementation is static-audited and needs one live promotion test.
- **DEFERRED COVERAGE** — older static implementation still lacks runtime evidence but does not currently block compiler v1.
- **CONDITIONAL** — architecture is closed but a purpose-built custom extension/probe still must be assembled before it can be tested.
- **DO NOT RUN** — superseded, invalidated, redundant, or already proven.

---

# Session 0 — universal regression baseline

Run these checks once at the start of every new PRX session, not as separate experiments:

1. Normal Summon unrelated monster works normally.
2. Monster Set works normally.
3. No Hand-card pile/loop regression.
4. Ordinary attack and Battle Phase exit work on an unrelated monster.
5. Duel proceeds through End Phase without hang/crash.

Reference baseline remains **R6.25**. R6.13 broad lifecycle is permanently excluded.

---

# Session 1 — A1 generated non-summon trigger admission

**Priority:** HIGH  
**Class:** DEFERRED COVERAGE / compiler-core confidence  
**Probe:** purpose-built from R6.25-safe architecture.

Goal: promote at least one generated ordinary queued non-summon observer from static to runtime evidence.

Recommended semantic:

```text
trigger   = ON_SENT_TO_GRAVEYARD (event 0x1E)
condition = source == SELF
operation = DRAW(1)
```

Test matrix:

- send the fixture itself to GY by an ordinary effect -> exactly one draw;
- send an unrelated card to GY -> no draw;
- if useful, distinguish DISCARD event 0x1D from SEND_TO_GY 0x1E -> discard must not falsely trigger the 0x1E observer;
- no duplicate trigger/loop.

Promotion: generated A1 ordinary event admission runtime-proven for one non-summon movement event family.

---

# Session 2 — A3 + A4 cumulative Predicate / live-field Selection

**Priority:** HIGHEST  
**Class:** REQUIRED / PREVIOUSLY PENDING  
**Existing plan:** A4 cumulative runtime plan.

Generated semantic:

```text
zones       = FIELD
scope       = BOTH
predicate   = MONSTER
              AND FACEUP
              AND CURRENT_ATK <= 1500
cardinality = EXACT(2)
operation   = already-proven observable operation on both persisted operands
```

Required observations:

1. With >=2 valid candidates, the effect is activatable.
2. Only face-up monsters with current ATK <=1500 appear.
3. Face-up monster >1500 is absent.
4. Exactly two candidates must be chosen.
5. Both selected physical identities persist independently.
6. Both resolve correctly even when processed sequentially.
7. With only one valid candidate, activation/selection is rejected according to EXACT(2).

Optional stronger identity test: move/remove the first chosen card before resolving the second and confirm the second persisted operand is not corrupted.

Promotion: A3 live getter execution + generated E5/B88B4 live descriptors + A45F8 FIELD list + EXACT(2) + two live operands.

---

# Session 3 — Phase 6D R6.33 composite Spell/Trap immunity

**Priority:** HIGHEST  
**Class:** REQUIRED / PREVIOUSLY PENDING  
**Existing artifact:** `TF1_R633_FIX_NATIVE_CALLER_RA_IMMUNITY_SPLIT_PROBE.prx`  
**SHA-256:** `16851787849ad653615b63f78a974b9666025149931515a3dd48c07deb7bc0e3`

Run in strict order:

### 3.1 Dark Hole activation-vs-resolution discriminator

- Normal Summon Elfo Mistico.
- Elfo must be the only monster on the field.
- Activate Dark Hole.

Expected:

```text
Dark Hole activatable
Dark Hole resolves
Elfo remains on field
```

**Stop rule:** if this fails, stop this session and record exact UI/state behavior before testing persistent modifiers.

### 3.2 Stim-Pack / Spell persistent relation-stat path

Expected on Elfo:

```text
no immediate ATK increase
no later ATK decrease/recomputation
```

### 3.3 Broken Axe / Trap deferred stat path

Expected on Abisso Splendente:

```text
no immediate ATK increase
no later Standby ATK decrease
```

### 3.4 Legacy optional coverage

These were part of older R6.30/R6.31 plans and remain useful but are not required if 3.1–3.3 pass:

- Final Destiny: Elfo unaffected while ordinary monsters are affected.
- Trap activation-legality example with Abisso as only relevant monster, e.g. a suitable Mirror Force/Torrential-type condition if practical.

Promotion: compiler-v1 source-class immunity runtime-proven across activation feasibility, resolution, relation/source-bound contribution and deferred stat recomputation.

---

# Session 4 — Phase 7 Attack Engine cumulative

**Priority:** HIGH  
**Class:** REQUIRED / NEW STATIC CLOSURE  
**Build policy:** assemble a fresh selective runtime probe from the audited Phase7.4 attack branch + R6.33, rather than blindly treating a static branch as production baseline.

Fixture plan:

```text
ELFO MISTICO
  CAN_ATTACK_DIRECTLY_OPTIONAL
  ATTACK_TARGET_FILTER(FACEUP AND CURRENT_ATK <= 1500)
  MUST_ATTACK_IF_ABLE

ABISSO SPLENDENTE
  CANNOT_ATTACK_DIRECTLY
```

Required observations:

### 4.1 Optional direct attack
Opponent controls at least one legal monster. Elfo must be able to choose an ordinary monster attack **or** direct attack; direct must not be forced.

### 4.2 Target Predicate IR
Opponent controls, if practical:
- one face-up monster ATK <=1500;
- one face-up monster ATK >1500;
- one facedown monster.

Only the face-up <=1500 monster may appear as a monster attack target. The direct route remains separately available.

### 4.3 Must attack if able
Before Elfo attacks, try to end Battle Phase. It must be prevented while Elfo still has a legal attack. After Elfo consumes its legal attack quota, Battle Phase may end normally. No extra attack is granted.

### 4.4 Cannot attack directly
With Abisso and opponent controlling no monster, direct attack must be unavailable. Then give the opponent a legal monster: Abisso must still be able to attack that monster.

Regression: an unrelated monster retains vanilla direct/target behavior.

Promotion: Phase7 attack permission/direct/target/must-attack implementation family runtime-proven for the tested profiles.

---

# Session 5 — Phase 7 Damage Engine cumulative

**Priority:** HIGH  
**Class:** REQUIRED / NEW STATIC CLOSURE  
**Static evidence branch:** Phase7.5, SHA-256 `4c3ffeed22a28bc002176e5df15c32e5fab52e300422f35f90a49c451db3faa3`.

Purpose-build a diagnostic fixture set; do not put contradictory HALF+DOUBLE on one monster.

### 5.1 Piercing
Abisso attacks a Defense Position monster with `ATK > DEF`.

Expected:

```text
opponent battle damage = ATK - DEF
```

through native damage generation.

### 5.2 DOUBLE_OUTGOING_BATTLE_DAMAGE_POST_NATIVE_FINAL
Use a fixture with easy arithmetic. Example base outgoing battle damage 500 -> expected 1000.

Test both monster-target damage and, if convenient, a direct attack path to exercise `receiver_pos = 5`.

### 5.3 HALF_OUTGOING_BATTLE_DAMAGE_POST_NATIVE_FINAL
Use an odd damage amount to validate ceiling division. Example 501 -> expected 251.

### 5.4 Combined interaction sanity
Use piercing to create a known amount, then one single custom final transform on the attacker. Verify only the selected transform applies once.

Promotion: piercing + BattleDamageRecord ABI use + bounded post-native-final transform layer runtime-proven.

---

# Session 6 — Phase 7 damage prevention / reflect / redirect profiles

**Priority:** MEDIUM  
**Class:** CONDITIONAL — architecture closed, custom extension probe still to build.

Build separate diagnostic profiles rather than a single `NO_BATTLE_DAMAGE` key.

### 6.1 ZERO_CURRENT_BATTLE_DAMAGE
Generate a reactive effect using native CMD0x27-compatible adapter. Create known battle damage and activate/resolve the fixture in the relevant window. Expected current BattleDamageRecord amount becomes zero and no LP loss occurs.

### 6.2 Player-duration battle-damage prevention
Install one bounded player-profile policy for one turn. Verify damage from two different battles becomes zero and expires at the intended lifetime boundary.

### 6.3 Battle-involving-self prevention
Only battles involving the marked monster produce zero damage; another battle in the same turn still damages normally.

### 6.4 Reflect involving self
Known damage that would be received by the controller is reassigned to the opponent. Verify this is receiver rewrite, not duplicate damage: only the intended player loses the expected amount.

### 6.5 Redirect current damage
Reactive/current-damage redirect to opponent, independent of permanent self-involving reflect profile.

Do not test two prevention/reflect profiles simultaneously until precedence is explicitly defined.

---

# Session 7 — Phase 6 negation / interception

**Priority:** MEDIUM-HIGH  
**Class:** DEFERRED COVERAGE / CONDITIONAL probe assembly.

### 7.1 NEGATE_EFFECT suppress-only
Custom response should suppress the previous effect without falsely marking its activation as negated. Choose a visible effect whose source can remain distinguishable after resolution.

### 7.2 NEGATE_ACTIVATION with non-destroy destination
Use the architecture proving negation is separate from source movement. Negate an activation and route its source to a non-destruction destination in a controlled probe; verify chain outcome and destination independently.

### 7.3 PREVENT_EFFECT_DAMAGE generic policy
Use the normalized Ring-of-Defense-compatible policy. Generate known effect damage; expected damage becomes zero while unrelated non-effect damage is unaffected.

### 7.4 Bounded compatibility policies
Only if needed by the public compiler: one redirect-damage compatibility policy and/or operation-replacement compatibility policy. Do not generalize arbitrary `REPLACE_EFFECT_WITH` from these tests.

---

# Session 8 — advanced multi-attack family left from R6.15–R6.19

**Priority:** MEDIUM  
**Class:** DEFERRED COVERAGE / PREVIOUS STATIC IMPLEMENTATIONS NOT LIVE-PROVEN.

Do **not** retest fixed two attacks (`0x600C`): already runtime-proven.

Purpose-build one fixture per mutually distinct quota policy or a safely discriminable multi-fixture PRX:

### 8.1 ATTACK_EACH_OPPONENT_MONSTER_ONCE (`0x600D`)
Two opponent monsters. Marked attacker can attack each once. Verify target-history prevents re-attacking the same monster and distinguish direct attack behavior.

### 8.2 ADDITIONAL_ATTACK_PER_EQUIP_CARD (`0x600E`)
0, 1, then 2 valid Equip relations -> expected max attacks `1, 2, 3`; remove an Equip relation and re-check.

### 8.3 ADDITIONAL_ATTACK_PER_COPY_OF_SELF_IN_GY (`0x600F`)
0/1/2 self copies in own GY -> expected max `1/2/3`.

### 8.4 MAX_MONSTER_ATTACKS_PER_BATTLE_PHASE(N) (`0x6010`)
Use `N=3`; verify three monster attacks maximum and the documented direct-attack alternative behavior.

### 8.5 Temporary valued max-attack helper
Apply temporary max N, verify it works during the intended lifetime and disappears after cleanup. Do not combine with intrinsic class3 `0x6010` until precedence is defined.

---

# Session 9 — advanced ATK/DEF transforms + relation stat policy

**Priority:** MEDIUM  
**Class:** DEFERRED COVERAGE / PREVIOUS STATIC IMPLEMENTATIONS NOT LIVE-PROVEN.

Simple additive class2 stat changes are already runtime-proven; do not retest them just to prove addition again.

Use a cumulative fixture set to validate:

### 9.0 Additive reintegration smoke check
One simple class-2 additive ATK or DEF delta is enough. The underlying semantic is already runtime-proven; this is only a smoke test that the final cumulative compiler/backend integration has not broken the reintegrated R6.20 path. Do not spend a separate PRX session on it.

### 9.1 SET_CURRENT_ATK / SET_CURRENT_DEF
Known original and current modifiers; verify set-layer ordering matches native anchor.

### 9.2 Original-based transforms
`SET_CURRENT_ATK_TO_HALF_ORIGINAL` and `...DOUBLE_ORIGINAL` with easy base values.

### 9.3 Current-layer transforms
`HALVE_CURRENT_ATK`, `DOUBLE_CURRENT_ATK`, `HALVE_CURRENT_DEF`; use odd ATK for ceiling behavior where specified.

### 9.4 SWAP_ORIGINAL_ATK_DEF_UNTIL_END_OF_TURN
Verify original/base stage is swapped before later modifiers, then restored at End Phase/turn cleanup.

### 9.5 RELATION_STAT_DELTA
Create native Equip relation type 10 with fixed signed ATK/DEF deltas. Verify:
- delta appears while relation is live;
- retarget if supported preserves relation class correctly;
- removing source/relation removes delta;
- unrelated Equip remains vanilla.

Do not test `DOUBLE_CURRENT_DEF` or `SWAP_CURRENT_ATK_DEF`: they remain compile-error/open.

---

# Session 10 — A4 selector / hidden-information coverage

**Priority:** LOW-MEDIUM  
**Class:** OPTIONAL COVERAGE, not required to unblock v1 after Session 2.

Only run if these public surfaces are going to be exposed immediately:

### 10.1 UP_TO(N)
Verify user may choose fewer than N, including the minimum allowed by the chosen semantic.

### 10.2 Fusion Deck list selection
Verify B88B4/A45F8 preserves Fusion Deck location descriptors and re-resolves chosen physical identity.

### 10.3 Revealed opponent Hand bounded choice
Mode5-compatible `REVEAL_AND_CHOOSE opponent Hand EXACT(1) ANY_CARD`; verify reveal UI and no hidden-info leak beyond intended reveal.

### 10.4 RANDOM_HIDDEN Hand discard
Mode3-compatible random opponent Hand discard; repeated controlled trials should show no manual choice/reveal list and a valid random index.

Do not test arbitrary custom predicates inside mode5: compiler correctly rejects them.

---

# Session 11 — A3 extended live-getter coverage

**Priority:** LOW  
**Class:** OPTIONAL COVERAGE.

Session 2 covers face state + current ATK. If the public compiler exposes the remaining getters before they are naturally exercised elsewhere, use one generated selection/condition probe combining:

```text
effective race
effective attribute
effective level
current DEF
original/base-stage ATK
original/base-stage DEF
```

Prefer one predicate that can be made true/false with known vanilla modifier cards so base vs current values are distinguishable.

---

# Superseded / completed / DO NOT RUN

These must **not** consume future live time:

```text
A2 passive lifecycle tests                    COMPLETED / runtime proven
A2.1E battle-reveal draw marker              COMPLETED / runtime proven
A5 RELEASE -> SEND_HAND_TO_GY cost composer  COMPLETED / runtime proven
R6.25 regression baseline fix                COMPLETED / runtime proven
R6.26/R6.27 already reported PASS semantics  COMPLETED where promoted
R6.30, R6.31, R6.32 immunity probes          SUPERSEDED by R6.33
R6.13 broad lifecycle                        INVALIDATED / DO NOT USE
R6.7 original position interpretation        INVALIDATED / DO NOT USE
R6.9 proper-marking probe                    CANCELLED/REDUNDANT
raw 0x219D8 position permutations             ALREADY CLOSED
Ancient Gear Golem IGNORE-condition proof    ALREADY RUNTIME PROVEN
CAN_ATTACK_TWICE 0x600C                      ALREADY RUNTIME PROVEN
basic C1884 relation existence               NOT WORTH RETESTING
```

---

# Recommended execution order when live testing becomes available

To maximize information per PRX load:

```text
1. A3+A4 compiler-core cumulative
2. R6.33 immunity + Phase7 Attack (one deliberately assembled cumulative build)
3. Phase7 Damage
4. Phase6 negation/interception
5. advanced multi-attack
6. advanced stats + relation
7. scoped prevention/reflect/redirect
8. optional selector/info and extended getter coverage
9. A1 non-summon trigger can be moved earlier if event triggers become a product priority
```

A1 is listed first in this document because it is an older static-only compiler gap, but operationally it can be run after the higher-value A3/A4 + immunity/Battle sessions if minimizing near-term probe builds is more important.
