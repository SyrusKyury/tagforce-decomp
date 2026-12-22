# Phase 6 Static Evidence Notes

## Movement
- Central field mover is destination+reason based; do not expose raw CMD40/C9D80.
- Field-left event 0x1B payload carries original coord, destination and destruction-related bits; observer event is downstream of movement.
- Discard event 0x1D and Send-to-GY event 0x1E are distinct. Effect/cost/rule modes are separate.
- True Deck shuffle is C05F8 -> CMD54 -> DF794; event 0x24 is broader Deck-state invalidation.

## Negation
- 0x79DC8: shared full activation-negate/suppress/terminal + destroy-source resolver.
- 0x80C2C: writes effect-suppressed state without activation-negated state; anchors NEGATE_EFFECT as a distinct lifecycle operation.
- 0xF2C78 (Goblin Out of the Frying Pan): sets activation-negated/suppressed/terminal then uses CA534 RETURN_HAND. This proves activation negation and source disposition are independent dimensions.
- C4790 emits command/notification family 0x43 and is widely used outside a single negate primitive; keep it private.

## Replacement
- F0AF8 marks previous context as intercepted.
- Consumers are bounded to 0x49744, 0x4D754, 0xBD388.
- 0x1975 Dark Deal is special in operation-resolution and lifecycle consumers.
- Four damage interceptor IDs have distinct branches in BD388.
- Therefore only PREVENT_EFFECT_DAMAGE is normalized generically in v1; other policies remain compatibility profiles.

## Immunity
- R6.27 falsified the old single-gate interpretation: Stim-Pack and Broken Axe leaked through persistent stat paths.
- R6.28 adds central source-bound stat contribution filtering.
- R6.29 integrates custom keys into native Spell/Trap immunity masks.
- R6.31 discovers activation mode0 vs resolution/revalidation mode1 distinction.
- R6.32 removes obsolete direct E7FD8 custom hooks that defeated the split.
- R6.33 fixes caller discrimination by reading native saved RA instead of live RA clobbered by DF3F0.
