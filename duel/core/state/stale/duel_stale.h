/* Stale references, made concrete: a card that leaves a slot and comes back to the SAME slot is the same instance but a NEW
 * incarnation. A reference taken before it left names the old incarnation and is refused, even though the slot, the
 * instance id and the card definition are all unchanged. Without this a delayed effect could act on "whatever is in the
 * slot now" as if it were the card it targeted.
 *
 * stale_leave_and_return performs the movement as the rules layer must: remove from the zone, give the instance a new
 * incarnation, place it back. stale_resolve is how an effect finds its target: it takes the reference it holds and the slot
 * it expects, and accepts only the exact current incarnation standing there.
 *
 * Failure effects: a non-OK status leaves the registry and the zone table unchanged. Threading: one duel, not thread safe.
 */
#ifndef DUEL_STALE_H
#define DUEL_STALE_H

#include <stdint.h>

#include "../ids/duel_ids.h"
#include "../zones/duel_zones.h"

typedef enum StaleStatus {
    STALE_OK = 0,
    STALE_INVALID_ARGUMENT,     /* null pointer or zero ids */
    STALE_UNKNOWN_INSTANCE,     /* the reference names an instance that does not exist */
    STALE_REFERENCE_OLD,        /* the instance exists but the reference names an older incarnation */
    STALE_NOT_THERE,            /* the instance is not at the expected zone and position */
    STALE_ZONES_ERROR,          /* the zone table refused */
    STALE_IDS_ERROR             /* the registry refused (incarnation numbers used up) */
} StaleStatus;

/* The card at `position` of `zone` must be exactly the incarnation `held`. Writes the instance on success. */
StaleStatus stale_resolve(const IdsRegistry *ids, const ZoneTable *zones, ZoneId zone, uint32_t position, CardRef held,
                          InstanceId *out);

/* Removes the instance from wherever it is, gives it a new incarnation and places it at `zone`/`position`. Writes the
 * new reference. If any step fails everything is restored. */
StaleStatus stale_leave_and_return(IdsRegistry *ids, ZoneTable *zones, InstanceId instance, ZoneId zone, uint32_t position,
                                   CardRef *new_ref);

#endif
