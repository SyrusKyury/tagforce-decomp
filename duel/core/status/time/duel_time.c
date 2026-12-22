#include "duel_time.h"

#include <stddef.h>
#include <string.h>

void sched_init(Schedule *s)
{
    if (s != NULL) {
        memset(s, 0, sizeof *s);
    }
}

TimeStatus sched_add(Schedule *s, StatusId status, SchedKind kind, uint8_t player, uint8_t phase, uint32_t remaining,
                     uint32_t created_turn, int include_current)
{
    if (s == NULL || status.value == 0u || kind < SCHED_TURN_CLOSE || kind > SCHED_PHASE_ENTRY || player > 1u || remaining == 0u ||
        remaining > 1000u || created_turn == 0u) {
        return TIME_INVALID_ARGUMENT;
    }
    if (s->count >= SCHED_MAX) {
        return TIME_FULL;
    }
    SchedEntry *e = &s->entry[s->count++];
    e->status = status;
    e->kind = (uint8_t)kind;
    e->player = player;
    e->phase = phase;
    e->live = 1u;
    e->remaining = remaining;
    e->created_turn = created_turn;
    e->include_current = include_current ? 1u : 0u;
    return TIME_OK;
}

uint32_t sched_cancel(Schedule *s, StatusId status)
{
    uint32_t n = 0u;
    if (s == NULL) {
        return 0u;
    }
    for (uint32_t i = 0u; i < s->count; i++) {
        if (s->entry[i].live && s->entry[i].status.value == status.value) {
            s->entry[i].live = 0u;
            n++;
        }
    }
    return n;
}

uint32_t sched_pending(const Schedule *s)
{
    uint32_t n = 0u;
    if (s == NULL) {
        return 0u;
    }
    for (uint32_t i = 0u; i < s->count; i++) {
        n += s->entry[i].live ? 1u : 0u;
    }
    return n;
}

static int matches(const SchedEntry *e, const TimeEvent *ev)
{
    if (ev->kind == TIME_TURN_CLOSE) {
        if (e->kind == (uint8_t)SCHED_TURN_CLOSE) {
            return 1;
        }
        return e->kind == (uint8_t)SCHED_PLAYER_TURN_CLOSE && e->player == ev->player;
    }
    return e->kind == (uint8_t)SCHED_PHASE_ENTRY && e->player == ev->player && e->phase == ev->phase;
}

TimeStatus time_fire(Schedule *s, StatusStore *store, const TimeEvent *ev, TimeResult *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (s == NULL || store == NULL || ev == NULL || out == NULL || ev->turn_id == 0u || ev->player > 1u ||
        (ev->kind != TIME_TURN_CLOSE && ev->kind != TIME_PHASE_ENTER)) {
        return TIME_INVALID_ARGUMENT;
    }
    if (ev->kind == TIME_TURN_CLOSE) {
        if (ev->turn_id == s->last_closed_turn) {
            out->ignored_duplicate = 1u;
            return TIME_OK;
        }
        s->last_closed_turn = ev->turn_id;
    }
    uint32_t snapshot = s->count;       /* entries added later cannot re-enter this boundary */
    for (uint32_t i = 0u; i < snapshot; i++) {
        SchedEntry *e = &s->entry[i];
        if (!e->live || !matches(e, ev)) {
            continue;
        }
        if (ev->kind == TIME_TURN_CLOSE && !e->include_current && ev->turn_id == e->created_turn) {
            continue;
        }
        e->remaining--;
        if (e->remaining > 0u) {
            continue;
        }
        e->live = 0u;
        if (status_expire(store, e->status) == STATUS_OK) {
            out->expired++;
        } else {
            out->stale++;
        }
    }
    return TIME_OK;
}

TimeStatus time_compact(Schedule *s, StatusStore *store)
{
    uint32_t new_id[STATUS_MAX + 1u] = {0u};
    uint32_t kept = 0u;
    if (s == NULL || store == NULL || store->count > STATUS_MAX || s->count > SCHED_MAX) {
        return TIME_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < store->count; i++) {
        if (store->entry[i].state != STATUS_EXPIRED) {
            store->entry[kept] = store->entry[i];
            store->entry[kept].id.value = kept + 1u;
            new_id[i + 1u] = ++kept;
        }
    }
    memset(&store->entry[kept], 0, (STATUS_MAX - kept) * sizeof store->entry[0]);
    store->count = kept;
    kept = 0u;
    for (uint32_t i = 0u; i < s->count; i++) {
        SchedEntry e = s->entry[i];
        if (e.live && e.status.value <= STATUS_MAX && new_id[e.status.value] != 0u) {
            e.status.value = new_id[e.status.value];
            s->entry[kept++] = e;
        }
    }
    memset(&s->entry[kept], 0, (SCHED_MAX - kept) * sizeof s->entry[0]);
    s->count = kept;
    return TIME_OK;
}
