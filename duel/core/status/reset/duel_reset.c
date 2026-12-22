#include "duel_reset.h"

#include <stddef.h>
#include <string.h>

static int covers(StatusReset policy, CardEvent event)
{
    switch (policy) {
    case STATUS_RESET_ON_LEAVE:
        return event == CARD_LEFT_PLAY;
    case STATUS_RESET_ON_CONTROL_CHANGE:
        return event == CARD_LEFT_PLAY || event == CARD_CONTROL_CHANGED;
    case STATUS_RESET_ON_FACE_DOWN:
        return event == CARD_LEFT_PLAY || event == CARD_TURNED_FACE_DOWN;
    case STATUS_RESET_NEVER:
    default:
        return 0;
    }
}

ResetStatus status_card_event(StatusStore *store, Schedule *sched, CardRef card, CardEvent event, ResetReport *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (store == NULL || out == NULL || card.instance.value == 0u || card.incarnation.value == 0u ||
        (event != CARD_LEFT_PLAY && event != CARD_CONTROL_CHANGED && event != CARD_TURNED_FACE_DOWN)) {
        return RESET_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < store->count; i++) {
        StatusEntry *e = &store->entry[i];
        if (e->state == STATUS_EXPIRED || e->spec.beneficiary.instance.value != card.instance.value ||
            e->spec.beneficiary.incarnation.value != card.incarnation.value) {
            continue;
        }
        if (!covers(e->spec.reset, event)) {
            continue;
        }
        if (out->count < RESET_FACTS_MAX) {
            ResetFact *f = &out->fact[out->count++];
            f->status = e->id;
            f->event = (uint8_t)event;
            f->prior_state = (uint8_t)e->state;
            f->reset = 0u;
        }
        if (status_expire(store, e->id) == STATUS_OK) {
            if (out->count > 0u && out->fact[out->count - 1u].status.value == e->id.value) {
                out->fact[out->count - 1u].reset = 1u;
            }
            out->reset_count++;
            if (sched != NULL) {
                (void)sched_cancel(sched, e->id);
            }
        }
    }
    return RESET_OK;
}
