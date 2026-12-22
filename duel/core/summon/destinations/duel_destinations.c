#include "duel_destinations.h"

#include <string.h>

static int zone_for(ProcConsume c, uint8_t owner, ZoneId *z)
{
    z->player = owner;
    switch (c) {
    case PROC_TO_GRAVEYARD:
        z->kind = (uint8_t)ZONE_GRAVEYARD;
        return 1;
    case PROC_BANISH:
        z->kind = (uint8_t)ZONE_BANISHED;
        return 1;
    case PROC_RETURN_TO_DECK:
        z->kind = (uint8_t)ZONE_DECK;
        return 1;
    case PROC_KEEP:
    default:
        return 0;
    }
}

DestStatus destinations_apply(ZoneTable *zones, const Procedure *proc, const uint32_t *instance, const uint8_t *owner, size_t count,
                              const DestPlan *plan, DestReceipt *receipt)
{
    if (receipt != NULL) {
        memset(receipt, 0, sizeof *receipt);
    }
    if (zones == NULL || proc == NULL || instance == NULL || owner == NULL || plan == NULL || receipt == NULL || proc->slot_count == 0u ||
        proc->slot_count > PROC_MAX_SLOTS || plan->override_count > DEST_MAX_POSITIONS) {
        return DEST_INVALID_ARGUMENT;
    }
    uint8_t mode[DEST_MAX_POSITIONS];
    size_t total = 0u;
    for (uint32_t s = 0u; s < proc->slot_count; s++) {
        for (uint32_t k = 0u; k < proc->slot[s].count; k++) {
            if (total >= DEST_MAX_POSITIONS) {
                return DEST_INVALID_ARGUMENT;
            }
            mode[total++] = proc->slot[s].consume;
        }
    }
    if (count != total) {
        return DEST_INVALID_ARGUMENT;
    }
    for (size_t i = 0u; i < total; i++) {
        if (instance[i] == 0u || owner[i] >= zones->player_count) {
            return DEST_INVALID_ARGUMENT;
        }
        for (size_t j = 0u; j < i; j++) {
            if (instance[j] == instance[i]) {
                return DEST_INVALID_ARGUMENT;           /* one card cannot be consumed twice */
            }
        }
    }
    if (plan->override_count > 0u && !plan->allow_override) {
        return DEST_OVERRIDE_NOT_PERMITTED;
    }
    for (uint32_t i = 0u; i < plan->override_count; i++) {
        const DestOverride *o = &plan->override_[i];
        if (o->position >= total || o->consume < (uint8_t)PROC_TO_GRAVEYARD || o->consume > (uint8_t)PROC_KEEP) {
            return DEST_INVALID_ARGUMENT;
        }
        mode[o->position] = o->consume;
    }
    ZoneTable work = *zones;
    for (size_t i = 0u; i < total; i++) {
        ZoneId where;
        ZoneId dest;
        InstanceId id;
        id.value = instance[i];
        receipt->consume[i] = mode[i];
        if (zones_locate(&work, id, &where) != ZONES_OK) {
            memset(receipt, 0, sizeof *receipt);
            return DEST_NOT_PLACED;
        }
        if (!zone_for((ProcConsume)mode[i], owner[i], &dest)) {
            continue;                                       /* KEEP: stays where it is */
        }
        if (zones_move(&work, id, dest, zones_count(&work, dest)) != ZONES_OK) {
            memset(receipt, 0, sizeof *receipt);
            return DEST_ZONE_ERROR;
        }
        receipt->moved[i] = 1u;
        receipt->moved_count++;
    }
    receipt->count = (uint32_t)total;
    *zones = work;
    return DEST_OK;
}
