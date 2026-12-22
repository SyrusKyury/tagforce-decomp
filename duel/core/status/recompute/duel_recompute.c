#include "duel_recompute.h"

#include <stddef.h>
#include <string.h>

RecomputeStatus status_effective(const StatusStore *store, CardRef card, StatusKind kind, int32_t base, Effective *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (store == NULL || out == NULL || card.instance.value == 0u || card.incarnation.value == 0u || base < 0 ||
        base > STATUS_VALUE_MAX) {
        return RECOMPUTE_INVALID_ARGUMENT;
    }
    int64_t sum = base;
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < store->count; i++) {
        const StatusEntry *e = &store->entry[i];
        if (e->state == STATUS_ACTIVE && e->spec.kind == kind && e->spec.beneficiary.instance.value == card.instance.value &&
            e->spec.beneficiary.incarnation.value == card.incarnation.value) {
            sum += e->spec.value;
            n++;
        }
    }
    if (sum < 0) {
        sum = 0;
        out->clamped = 1u;
    } else if (sum > STATUS_VALUE_MAX) {
        sum = STATUS_VALUE_MAX;
        out->clamped = 1u;
    }
    out->value = (int32_t)sum;
    out->contributions = n;
    return RECOMPUTE_OK;
}
