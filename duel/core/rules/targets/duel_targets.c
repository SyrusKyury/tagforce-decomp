#include "duel_targets.h"

#include <stddef.h>
#include <string.h>

void targets_init(TargetSet *set, TargetPolicy policy)
{
    if (set == NULL) {
        return;
    }
    memset(set, 0, sizeof *set);
    set->policy = policy;
}

TargetsStatus targets_declare(TargetSet *set, CardRef held, ZoneId zone, uint32_t position)
{
    if (set == NULL || held.instance.value == 0u || held.incarnation.value == 0u) {
        return TARGETS_INVALID_ARGUMENT;
    }
    if (set->count >= TARGETS_MAX) {
        return TARGETS_FULL;
    }
    DeclaredTarget *t = &set->target[set->count++];
    t->held = held;
    t->zone = zone;
    t->position = position;
    return TARGETS_OK;
}

TargetsStatus targets_recheck(const TargetSet *set, const IdsRegistry *ids, const ZoneTable *zones, TargetCheck *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (set == NULL || ids == NULL || zones == NULL || out == NULL ||
        (set->policy != TARGET_POLICY_ALL && set->policy != TARGET_POLICY_SURVIVORS)) {
        return TARGETS_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < set->count; i++) {
        InstanceId found = {0u};
        const DeclaredTarget *t = &set->target[i];
        if (stale_resolve(ids, zones, t->zone, t->position, t->held, &found) == STALE_OK) {
            out->valid[i] = 1u;
            out->survivor[out->valid_count++] = found;
        }
    }
    if (set->count == 0u) {
        out->resolves = 0;
    } else if (set->policy == TARGET_POLICY_ALL) {
        out->resolves = out->valid_count == set->count;
    } else {
        out->resolves = out->valid_count > 0u;
    }
    return TARGETS_OK;
}
