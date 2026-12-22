/* Where the materials go once a procedure commits.
 *
 * The procedure says per slot what happens to its materials (PROC_TO_GRAVEYARD, PROC_BANISH, PROC_RETURN_TO_DECK or
 * PROC_KEEP, the last meaning the card stays where it is). A per-material override replaces that for one position, but only when
 * the plan explicitly permits overrides ("per-material destination overrides take precedence only where explicitly permitted");
 * an override without permission is refused and nothing moves.
 * Positions are the expansion of the slots in order (slot 0's cards first), the same order the solver reports. The pile that
 * receives a card belongs to the `owner` given for that position (a card goes to its owner's graveyard, banished zone or
 * deck, whoever controlled it); a card returned to the deck goes on top.
 * The move is all or nothing: it is done on a copy of the zone table and committed only when every card moved, so a full
 * zone or a card that is not placed cannot leave half the materials moved.
 *
 * Threading: one duel; not thread safe. No allocation (the copy of the zone table is on the stack).
 */
#ifndef DUEL_DESTINATIONS_H
#define DUEL_DESTINATIONS_H

#include <stddef.h>
#include <stdint.h>

#include "../model/duel_procedure.h"
#include "../../state/zones/duel_zones.h"

#define DEST_MAX_POSITIONS 8u

typedef struct DestOverride {
    uint8_t position;
    uint8_t consume;            /* a ProcConsume */
} DestOverride;

typedef struct DestPlan {
    uint8_t allow_override;
    uint32_t override_count;
    DestOverride override_[DEST_MAX_POSITIONS];
} DestPlan;

typedef struct DestReceipt {
    uint32_t count;                             /* positions handled */
    uint8_t consume[DEST_MAX_POSITIONS];        /* the mode applied per position */
    uint8_t moved[DEST_MAX_POSITIONS];          /* 1 when the card changed zone */
    uint32_t moved_count;
} DestReceipt;

typedef enum DestStatus {
    DEST_OK = 0,
    DEST_INVALID_ARGUMENT,
    DEST_OVERRIDE_NOT_PERMITTED,
    DEST_NOT_PLACED,            /* a material is in no zone */
    DEST_ZONE_ERROR             /* the zone table refused a move (nothing moved) */
} DestStatus;

/* `instance[i]` and `owner[i]` for i in 0..total-1 where total is the sum of the slot counts. `receipt` is zeroed first;
 * on any non-OK status the zone table is unchanged. */
DestStatus destinations_apply(ZoneTable *zones, const Procedure *proc, const uint32_t *instance, const uint8_t *owner, size_t count,
                              const DestPlan *plan, DestReceipt *receipt);

#endif
