#include "sky_slice.h"

#include <stddef.h>
#include <string.h>

void race_table_init(RaceTable *t)
{
    if (t != NULL) {
        memset(t, 0, sizeof *t);
    }
}

SkyStatus race_table_set(RaceTable *t, uint32_t definition, Race race)
{
    if (t == NULL || definition == 0u || (race != RACE_OTHER && race != RACE_DRAGON)) {
        return SKY_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < t->count; i++) {
        if (t->entry[i].definition == definition) {
            t->entry[i].race = (uint8_t)race;
            return SKY_OK;
        }
    }
    if (t->count >= RACE_TABLE_MAX) {
        return SKY_INVALID_ARGUMENT;
    }
    t->entry[t->count].definition = definition;
    t->entry[t->count].race = (uint8_t)race;
    t->count++;
    return SKY_OK;
}

static int is_dragon(const RaceTable *t, uint32_t definition)
{
    for (uint32_t i = 0u; i < t->count; i++) {
        if (t->entry[i].definition == definition) {
            return t->entry[i].race == (uint8_t)RACE_DRAGON;
        }
    }
    return 0;
}

void sky_init(SkyAura *aura, CardRef dragon, uint8_t owner)
{
    if (aura != NULL) {
        memset(aura, 0, sizeof *aura);
        aura->dragon = dragon;
        aura->owner = owner;
    }
}

static int bad(const SkyAura *a)
{
    return a == NULL || a->dragon.instance.value == 0u || a->dragon.incarnation.value == 0u || a->owner > 1u;
}

SkyStatus sky_reevaluate(SkyAura *aura, StatusStore *store, const IdsRegistry *ids, const ZoneTable *zones, const RaceTable *races, int *changed)
{
    if (changed != NULL) {
        *changed = 0;
    }
    if (bad(aura) || store == NULL || ids == NULL || zones == NULL || races == NULL) {
        return SKY_INVALID_ARGUMENT;
    }
    ZoneId gy = {aura->owner, (uint8_t)ZONE_GRAVEYARD};
    uint32_t n = 0u, total = zones_count(zones, gy);
    for (uint32_t p = 0u; p < total; p++) {
        InstanceId inst;
        DefinitionId def;
        if (zones_at(zones, gy, p, &inst) != ZONES_OK || ids_definition_of(ids, inst, &def) != IDS_OK) {
            return SKY_STATUS_ERROR;
        }
        if (is_dragon(races, def.value)) {
            n++;
        }
    }
    if (aura->current.value != 0u && n == aura->counted) {
        return SKY_OK;                                           /* unchanged: nothing to do, nothing duplicated */
    }
    if (aura->current.value == 0u && n == 0u) {
        return SKY_OK;
    }
    if (aura->current.value != 0u) {
        if (status_expire(store, aura->current) != STATUS_OK) {
            return SKY_STATUS_ERROR;
        }
        aura->current.value = 0u;
        aura->counted = 0u;
    }
    if (n > 0u) {
        StatusSpec s;
        memset(&s, 0, sizeof s);
        s.source_effect = SKY_SOURCE_EFFECT;
        s.beneficiary = aura->dragon;
        s.kind = STATUS_ATK;
        s.value = (int32_t)(SKY_BONUS_PER_DRAGON * n);
        s.reset = STATUS_RESET_ON_LEAVE;
        if (status_apply(store, &s, &aura->current) != STATUS_OK) {
            return SKY_STATUS_ERROR;
        }
        aura->counted = n;
    }
    if (changed != NULL) {
        *changed = 1;
    }
    return SKY_OK;
}

SkyStatus sky_atk(const SkyAura *aura, const StatusStore *store, int32_t *atk)
{
    Effective e;
    if (bad(aura) || store == NULL || atk == NULL) {
        return SKY_INVALID_ARGUMENT;
    }
    if (status_effective(store, aura->dragon, STATUS_ATK, SKY_BASE_ATK, &e) != RECOMPUTE_OK) {
        return SKY_STATUS_ERROR;
    }
    *atk = e.value;
    return SKY_OK;
}

SkyStatus sky_remove(SkyAura *aura, StatusStore *store)
{
    if (bad(aura) || store == NULL) {
        return SKY_INVALID_ARGUMENT;
    }
    if (aura->current.value != 0u) {
        if (status_expire(store, aura->current) != STATUS_OK) {
            return SKY_STATUS_ERROR;
        }
        aura->current.value = 0u;
        aura->counted = 0u;
    }
    return SKY_OK;
}
