#include "duel_status.h"

#include <stddef.h>
#include <string.h>

void status_init(StatusStore *store)
{
    if (store != NULL) {
        memset(store, 0, sizeof *store);
        store->next_sequence = 1u;
    }
}

static StatusEntry *find(StatusStore *store, StatusId id)
{
    if (id.value == 0u || id.value > store->count) {
        return NULL;
    }
    return &store->entry[id.value - 1u];
}

StatusStatus status_apply(StatusStore *store, const StatusSpec *spec, StatusId *out_id)
{
    if (store == NULL || spec == NULL || spec->source_effect == 0u || spec->beneficiary.instance.value == 0u ||
        spec->beneficiary.incarnation.value == 0u ||
        (spec->kind != STATUS_ATK && spec->kind != STATUS_DEF && spec->kind != STATUS_LEVEL) ||
        (unsigned)spec->reset > (unsigned)STATUS_RESET_ON_FACE_DOWN) {
        return STATUS_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < store->count; i++) {
        const StatusEntry *e = &store->entry[i];
        if (e->state != STATUS_EXPIRED && e->spec.source_effect == spec->source_effect &&
            e->spec.beneficiary.instance.value == spec->beneficiary.instance.value &&
            e->spec.beneficiary.incarnation.value == spec->beneficiary.incarnation.value && e->spec.position == spec->position) {
            return STATUS_DUPLICATE;
        }
    }
    if (store->count >= STATUS_MAX) {
        return STATUS_FULL;
    }
    StatusEntry *e = &store->entry[store->count++];
    e->id.value = store->count;
    e->spec = *spec;
    e->created = store->next_sequence++;
    e->state = STATUS_ACTIVE;
    if (out_id != NULL) {
        *out_id = e->id;
    }
    return STATUS_OK;
}

static StatusStatus move(StatusStore *store, StatusId id, StatusState from_a, StatusState from_b, StatusState to)
{
    if (store == NULL) {
        return STATUS_INVALID_ARGUMENT;
    }
    StatusEntry *e = find(store, id);
    if (e == NULL) {
        return STATUS_UNKNOWN;
    }
    if (e->state != from_a && e->state != from_b) {
        return STATUS_BAD_TRANSITION;
    }
    e->state = to;
    return STATUS_OK;
}

StatusStatus status_suspend(StatusStore *store, StatusId id)
{
    return move(store, id, STATUS_ACTIVE, STATUS_ACTIVE, STATUS_SUSPENDED);
}

StatusStatus status_resume(StatusStore *store, StatusId id)
{
    return move(store, id, STATUS_SUSPENDED, STATUS_SUSPENDED, STATUS_ACTIVE);
}

StatusStatus status_expire(StatusStore *store, StatusId id)
{
    return move(store, id, STATUS_ACTIVE, STATUS_SUSPENDED, STATUS_EXPIRED);
}

StatusStatus status_get(const StatusStore *store, StatusId id, StatusEntry *out)
{
    if (store == NULL || out == NULL) {
        return STATUS_INVALID_ARGUMENT;
    }
    if (id.value == 0u || id.value > store->count) {
        return STATUS_UNKNOWN;
    }
    *out = store->entry[id.value - 1u];
    return STATUS_OK;
}

uint32_t status_count_in(const StatusStore *store, StatusState state)
{
    uint32_t n = 0u;
    if (store == NULL) {
        return 0u;
    }
    for (uint32_t i = 0u; i < store->count; i++) {
        if (store->entry[i].state == state) {
            n++;
        }
    }
    return n;
}
