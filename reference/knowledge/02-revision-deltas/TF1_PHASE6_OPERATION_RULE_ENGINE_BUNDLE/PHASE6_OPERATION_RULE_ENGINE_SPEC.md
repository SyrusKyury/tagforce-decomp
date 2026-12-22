# TF1 Campaign B1 / Phase 6 — Operation & Rule Engine v1

Target: Yu-Gi-Oh! GX Tag Force 1 EU / PSP

## Evidence vocabulary
- RUNTIME_PROVEN: observed live with predicted semantics.
- STATIC_PROVEN: binary/callgraph/dataflow contract closed.
- DESIGN_READY: semantic lowering is defined but generated/custom lowering still awaits focused runtime validation.
- COMPAT_ONLY: exact native policy can be reused, but it is not a general public semantic.
- OPEN: compiler must reject rather than approximate.

## 6A Movement model
The public IR does not expose raw CMD40/C9D80 destination/reason bits. Movement is factored as semantic action + cause + source/destination profile.

Central field movement family:

    semantic wrapper -> C9D80 -> C9564 -> CMD40 -> CF91C

Destination codes and transition flags are backend-private.

Normalized public nodes:
- DESTROY(target): CA1AC, includes E8290(...,1) destruction legality and destruction-reason field transition. RUNTIME_PROVEN substrate.
- SEND_TO_GRAVE(target): field non-destruction uses CA94C; Hand effect/cost use C3B08/C3B18.
- DISCARD(hand_card, EFFECT|COST|RULE): distinct from SEND; event 0x1D.
- RELEASE(resource, COST): 2DF0C selection + CA7A4/CA854 commit; release/tribute reason. RUNTIME_PROVEN at N=1 and in generated A5 composition.
- BANISH(target, EFFECT): CA378. RUNTIME_PROVEN.
- BANISH_FROM_GY(resource, COST): list selector + C40F4 family, STATIC_PROVEN architecture (Bazoo/Lekunga).
- RETURN_HAND(target): CA534.
- RETURN_DECK_TOP(target): CA608.
- RETURN_DECK_BOTTOM(target): CA64C.
- SHUFFLE_DECK(player): C05F8 -> CMD54 -> DF794 Fisher-Yates family.

Important separation:
- event 0x24 is DECK_STATE_CHANGED_REEVALUATION / invalidation pulse, not SHUFFLE.
- field transition event 0x1B is an observer consequence, not a public movement parameter.
- destroy/send/release are not synonyms merely because destination may be Graveyard.

## 6B Negation model
EffectContext lifecycle has separable concepts:
- activation negated
- effect suppressed
- operation terminal/cleanup

Raw flags remain backend-private.

### NEGATE_EFFECT(previous)
Vanilla family 0x80C2C proves suppress-only behavior without activation-negated state. Public semantic is DESIGN_READY.

### NEGATE_ACTIVATION(previous)
Vanilla Goblin Out of the Frying Pan callback 0xF2C78 proves activation negation is independent of the source's final destination: it negates/suppresses/terminalizes, then returns the source to Hand.

Therefore source disposition is a composable operation:

    NEGATE_ACTIVATION(previous)
    THEN source disposition = NONE | RETURN_HAND | DESTROY ...

### NEGATE_ACTIVATION_AND_DESTROY(previous)
Convenience semantic lowered compositionally to the shared 0x79DC8/CA2A8 family: negate activation + suppress + terminalize + destruction with negate/counter destruction reason.

C4790/CMD43 is backend-private notification/protocol support. Historical `CMD43 = negate` naming is rejected.

## 6C Replacement / interception
runtime_flags bit 0x20 is an interception protocol consumed at three bounded central seams (slot0 resolution, active-chain lifecycle, damage router). It is not a generic public replacement boolean.

Public/general v1:
- PREVENT_EFFECT_DAMAGE: DESIGN_READY through InterceptionPolicyRegistry.

Compatibility-only native policy bodies:
- REDIRECT_DAMAGE_SPELL_OF_PAIN_COMPAT
- REDIRECT_DAMAGE_BARREL_BEHIND_DOOR_COMPAT
- PREVENT_DAMAGE_AND_BOARD_ERASER_COMPAT
- REPLACE_PREVIOUS_OPERATION_DARK_DEAL_COMPAT

OPEN / compile error:
- arbitrary REPLACE_EFFECT_WITH(operation)
- generic REPLACE_DESTRUCTION

Fake Trap's context marker is a specific protocol, not general destruction replacement. Union destruction substitution remains relation-subsystem work.

## 6D Source-class immunity model
`UNAFFECTED_BY_SPELL_EFFECTS` / `UNAFFECTED_BY_TRAP_EFFECTS` must be lowered as a multi-plane rule, not a single E7FD8 query:

1. attempt / activation legality
   - custom source-class immunity must not incorrectly erase a sole activation candidate when card activation should remain legal.
2. resolution / revalidation
   - native source-class mask prevents application at resolution.
3. continuous/source-bound stat recomputation
   - source-bound RuntimeEffectRecord class 6..13 contribution is skipped when source class is immune.
4. relation/direct lower-helper consumers
   - native lower immunity mask producer must return the custom immunity mask to relation consumers.
5. passive lifetime
   - property record lifetime is managed separately by the A2 WHILE_FACE_UP architecture.

Composite implementation evidence:
- R6.28: source-bound stat filter around ECD98.
- R6.29: custom Spell/Trap keys integrated into E7C30/E7EA4 native mask producers.
- R6.31: activation-vs-resolution policy split using the slot1 mode distinction.
- R6.32: obsolete direct E7FD8 hooks retired.
- R6.33: true caller RA read from native helper frame, fixing the R6.31 mode discrimination bug.

Current status before live test: STATIC_ROOT_CAUSE_CONFIRMED / DESIGN_READY.
