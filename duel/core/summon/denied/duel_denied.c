#include "duel_denied.h"

#include <stddef.h>
#include <string.h>

AttemptStatus attempt_init(SummonAttempt *a, uint32_t route_window)
{
    if (a == NULL || route_window < WINDOW_ORDINARY || route_window > WINDOW_FUSION) {
        return ATT_INVALID_ARGUMENT;
    }
    memset(a, 0, sizeof *a);
    a->state = ATT_NEW;
    a->route_window = route_window;
    return ATT_OK;
}

AttemptStatus attempt_prevent(SummonAttempt *a, uint32_t by_effect)
{
    if (a == NULL || by_effect == 0u) {
        return ATT_INVALID_ARGUMENT;
    }
    if (a->state != ATT_NEW) {
        return ATT_BAD_STATE;
    }
    a->state = ATT_PREVENTED;
    a->denied_by = by_effect;
    return ATT_OK;
}

AttemptStatus attempt_pay(SummonAttempt *a, uint32_t paid)
{
    if (a == NULL || paid > 32u) {
        return ATT_INVALID_ARGUMENT;
    }
    if (a->state != ATT_NEW) {
        return ATT_BAD_STATE;
    }
    a->state = ATT_ATTEMPTING;
    a->paid = paid;
    return ATT_OK;
}

AttemptStatus attempt_deny(SummonAttempt *a, uint32_t by_effect)
{
    if (a == NULL || by_effect == 0u) {
        return ATT_INVALID_ARGUMENT;
    }
    if (a->state != ATT_ATTEMPTING) {
        return ATT_BAD_STATE;
    }
    a->state = ATT_DENIED;
    a->denied_by = by_effect;                       /* a->paid is kept: no refund */
    return ATT_OK;
}

AttemptStatus attempt_complete(SummonAttempt *a)
{
    if (a == NULL) {
        return ATT_INVALID_ARGUMENT;
    }
    if (a->state != ATT_ATTEMPTING) {
        return ATT_BAD_STATE;
    }
    a->state = ATT_COMPLETED;
    a->proper = 1u;
    return ATT_OK;
}

SummonWindow attempt_window(const SummonAttempt *a)
{
    if (a == NULL) {
        return SW_NONE;
    }
    switch (a->state) {
    case ATT_NEW:
        return SW_PRE;
    case ATT_ATTEMPTING:
        return SW_ATTEMPT;
    case ATT_COMPLETED:
        return SW_DONE;
    case ATT_PREVENTED:
    case ATT_DENIED:
    default:
        return SW_NONE;
    }
}

SummonWindow attempt_denial_window(const SummonAttempt *a)
{
    if (a == NULL) {
        return SW_NONE;
    }
    if (a->state == ATT_PREVENTED) {
        return SW_PRE;
    }
    return a->state == ATT_DENIED ? SW_ATTEMPT : SW_NONE;
}
