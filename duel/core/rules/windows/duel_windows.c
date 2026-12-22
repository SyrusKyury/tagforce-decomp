#include "duel_windows.h"

#include <stddef.h>
#include <string.h>

void trig_init(TriggerTable *t)
{
    if (t != NULL) {
        memset(t, 0, sizeof *t);
        t->next_seq = 1u;
    }
}

TrigStatus trig_define(TriggerTable *t, const TriggerDef *d)
{
    if (t == NULL || d == NULL || d->key == 0u || d->controller > 1u || d->kind < EV_DISCARDED || d->kind > EV_KIND_LAST ||
        (d->cause_all & ~CAUSE_ALL) != 0u || (d->cause_none & ~CAUSE_ALL) != 0u || (d->cause_all & d->cause_none) != 0u || d->mandatory > 1u) {
        return TRIG_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < t->def_count; i++) {
        if (t->def[i].key == d->key) {
            return TRIG_DUPLICATE;
        }
    }
    if (t->def_count >= TRIG_MAX_DEFS) {
        return TRIG_FULL;
    }
    t->def[t->def_count++] = *d;
    return TRIG_OK;
}

static int matches(const TriggerDef *d, const GameEvent *ev)
{
    return d->kind == ev->kind && (ev->causes & d->cause_all) == d->cause_all && (ev->causes & d->cause_none) == 0u;
}

TrigStatus trig_event(TriggerTable *t, const GameEvent *ev, uint32_t *queued)
{
    if (queued != NULL) {
        *queued = 0u;
    }
    if (t == NULL || ev == NULL || ev->id == 0u || ev->kind < EV_DISCARDED || ev->kind > EV_KIND_LAST || ev->causes == 0u ||
        (ev->causes & ~CAUSE_ALL) != 0u || ev->player > 1u || ev->group == 0u || (ev->instance == 0u) != (ev->kind == EV_PHASE_STARTED)) {
        return TRIG_INVALID_ARGUMENT;
    }
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < t->def_count; i++) {
        n += matches(&t->def[i], ev) ? 1u : 0u;
    }
    if (t->pending_count + n > TRIG_MAX_PENDING) {
        return TRIG_FULL;
    }
    for (uint32_t i = 0u; i < t->def_count; i++) {
        if (matches(&t->def[i], ev)) {
            PendingTrigger *p = &t->pending[t->pending_count++];
            p->seq = t->next_seq++;
            p->key = t->def[i].key;
            p->controller = t->def[i].controller;
            p->mandatory = t->def[i].mandatory;
            p->event_id = ev->id;
            p->group = ev->group;
        }
    }
    if (queued != NULL) {
        *queued = n;
    }
    return TRIG_OK;
}

TrigStatus trig_open_window(TriggerTable *t, PendingTrigger *out, uint32_t cap, uint32_t *n)
{
    if (n != NULL) {
        *n = 0u;
    }
    if (t == NULL || n == NULL || (cap > 0u && out == NULL)) {
        return TRIG_INVALID_ARGUMENT;
    }
    if (t->pending_count > cap) {
        return TRIG_FULL;
    }
    for (uint32_t i = 0u; i < t->pending_count; i++) {
        out[i] = t->pending[i];
    }
    *n = t->pending_count;
    t->pending_count = 0u;
    return TRIG_OK;
}
