#include "duel_stale.h"

#include <stddef.h>
#include <string.h>

StaleStatus stale_resolve(const IdsRegistry *ids, const ZoneTable *zones, ZoneId zone, uint32_t position, CardRef held,
                          InstanceId *out)
{
    if (ids == NULL || zones == NULL || out == NULL) {
        return STALE_INVALID_ARGUMENT;
    }
    switch (ids_ref_check(ids, held)) {
    case IDS_OK:
        break;
    case IDS_STALE:
        return STALE_REFERENCE_OLD;
    case IDS_UNKNOWN_INSTANCE:
        return STALE_UNKNOWN_INSTANCE;
    default:
        return STALE_INVALID_ARGUMENT;
    }
    InstanceId at = {0u};
    if (zones_at(zones, zone, position, &at) != ZONES_OK || at.value != held.instance.value) {
        return STALE_NOT_THERE;
    }
    *out = at;
    return STALE_OK;
}

StaleStatus stale_leave_and_return(IdsRegistry *ids, ZoneTable *zones, InstanceId instance, ZoneId zone, uint32_t position,
                                   CardRef *new_ref)
{
    if (ids == NULL || zones == NULL || new_ref == NULL || instance.value == 0u) {
        return STALE_INVALID_ARGUMENT;
    }
    /* Work on copies of the small parts that change, so a failure can put everything back exactly. */
    IdsRegistry saved_ids;
    ZoneTable saved_zones;
    memcpy(&saved_ids, ids, sizeof saved_ids);
    memcpy(&saved_zones, zones, sizeof saved_zones);
    CardRef fresh = {{0u}, {0u}};
    ZonesStatus z = zones_remove(zones, instance);
    if (z != ZONES_OK && z != ZONES_NOT_PLACED) {
        return STALE_ZONES_ERROR;
    }
    IdsStatus s = ids_instance_new_incarnation(ids, instance, &fresh);
    if (s != IDS_OK) {
        memcpy(zones, &saved_zones, sizeof saved_zones);
        return s == IDS_UNKNOWN_INSTANCE ? STALE_UNKNOWN_INSTANCE : STALE_IDS_ERROR;
    }
    if (zones_place(zones, instance, zone, position) != ZONES_OK) {
        memcpy(ids, &saved_ids, sizeof saved_ids);
        memcpy(zones, &saved_zones, sizeof saved_zones);
        return STALE_ZONES_ERROR;
    }
    *new_ref = fresh;
    return STALE_OK;
}
