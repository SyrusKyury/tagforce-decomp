/* Declared targets of an effect, rechecked right before it resolves.
 *
 * At activation the effect declares up to TARGETS_MAX targets: each is a held CardRef plus the zone and position where the card
 * was when chosen. Before resolution each one is rechecked with stale_resolve: the very same incarnation must still be at the
 * very same place. A card that left and a different card (or the same card, new incarnation) that now occupies the slot is
 * NOT the target: the reference is never redirected to the new occupant.
 * The declared policy says what a missing target does:
 *   TARGET_POLICY_ALL      every target must still be valid, otherwise the effect does not resolve (fizzles) with nothing applied;
 *   TARGET_POLICY_SURVIVORS the effect resolves for the targets still valid; it fizzles only when none is.
 * The result lists, per declared target, whether it is still valid, and the surviving instances in declaration order.
 * A cost is not a target: nothing here touches costs.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_TARGETS_H
#define DUEL_TARGETS_H

#include <stdint.h>

#include "../../state/stale/duel_stale.h"

#define TARGETS_MAX 4u

typedef enum TargetPolicy { TARGET_POLICY_ALL = 1, TARGET_POLICY_SURVIVORS = 2 } TargetPolicy;

typedef struct DeclaredTarget {
    CardRef held;
    ZoneId zone;
    uint32_t position;
} DeclaredTarget;

typedef struct TargetSet {
    TargetPolicy policy;
    uint32_t count;
    DeclaredTarget target[TARGETS_MAX];
} TargetSet;

typedef enum TargetsStatus {
    TARGETS_OK = 0,
    TARGETS_INVALID_ARGUMENT,
    TARGETS_FULL
} TargetsStatus;

typedef struct TargetCheck {
    int resolves;                       /* 1 when the effect goes ahead under its policy */
    uint32_t valid_count;
    uint8_t valid[TARGETS_MAX];         /* per declared target */
    InstanceId survivor[TARGETS_MAX];   /* valid instances, in declaration order */
} TargetCheck;

void targets_init(TargetSet *set, TargetPolicy policy);

/* Declares one target; nothing changes on a non-OK status. */
TargetsStatus targets_declare(TargetSet *set, CardRef held, ZoneId zone, uint32_t position);

/* Rechecks every declared target against the current state. `out` is always filled (zeroed on invalid arguments). */
TargetsStatus targets_recheck(const TargetSet *set, const IdsRegistry *ids, const ZoneTable *zones, TargetCheck *out);

#endif
