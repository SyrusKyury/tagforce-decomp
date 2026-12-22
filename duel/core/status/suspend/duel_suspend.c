#include "duel_suspend.h"

#include <stddef.h>

static SuspendStatus sweep(StatusStore *store, uint32_t source_effect, uint32_t *changed, StatusState from)
{
    if (changed != NULL) {
        *changed = 0u;
    }
    if (store == NULL || changed == NULL || source_effect == 0u) {
        return SUSPEND_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < store->count; i++) {
        StatusEntry *e = &store->entry[i];
        if (e->spec.source_effect == source_effect && e->state == from) {
            StatusStatus s = from == STATUS_ACTIVE ? status_suspend(store, e->id) : status_resume(store, e->id);
            if (s == STATUS_OK) {
                (*changed)++;
            }
        }
    }
    return SUSPEND_OK;
}

SuspendStatus status_suspend_source(StatusStore *store, uint32_t source_effect, uint32_t *changed)
{
    return sweep(store, source_effect, changed, STATUS_ACTIVE);
}

SuspendStatus status_resume_source(StatusStore *store, uint32_t source_effect, uint32_t *changed)
{
    return sweep(store, source_effect, changed, STATUS_SUSPENDED);
}
