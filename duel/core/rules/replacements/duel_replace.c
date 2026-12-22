#include "duel_replace.h"

#include <stddef.h>
#include <string.h>

void repl_init(ReplTable *t)
{
    if (t != NULL) {
        memset(t, 0, sizeof *t);
    }
}

ReplStatus repl_define(ReplTable *t, const Replacement *r)
{
    if (t == NULL || r == NULL || r->key == 0u || r->owner > 1u || r->when_dest > 7u || r->to_dest > 7u || r->when_dest == r->to_dest ||
        (r->cause_any & ~31u) != 0u) {
        return REPL_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0u; i < t->count; i++) {
        if (t->def[i].key == r->key) {
            return REPL_DUPLICATE;
        }
    }
    if (t->count >= REPL_MAX) {
        return REPL_FULL;
    }
    t->def[t->count++] = *r;
    return REPL_OK;
}

static int applies(const Replacement *r, const MoveRequest *m, uint8_t dest, uint32_t used)
{
    (void)used;
    return r->owner == m->owner && r->when_dest == dest && (r->cause_any == 0u || (r->cause_any & m->causes) != 0u);
}

static uint32_t candidates(const ReplTable *t, const MoveRequest *m, uint8_t dest, uint32_t used_mask, uint32_t *idx)
{
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < t->count; i++) {
        if ((used_mask & (1u << i)) == 0u && applies(&t->def[i], m, dest, used_mask)) {
            idx[n++] = i;
        }
    }
    return n;
}

ReplStatus repl_resolve(const ReplTable *t, const MoveRequest *m, const uint8_t *picks, uint32_t pick_count, ReplResult *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (t == NULL || m == NULL || out == NULL || m->instance == 0u || m->owner > 1u || m->dest > 7u || m->causes == 0u ||
        (m->causes & ~31u) != 0u || (pick_count > 0u && picks == NULL)) {
        return REPL_INVALID_ARGUMENT;
    }
    uint8_t dest = m->dest;
    uint32_t used = 0u, next_pick = 0u;
    for (uint32_t step = 0u; step < REPL_MAX_STEPS; step++) {
        uint32_t idx[REPL_MAX];
        uint32_t n = candidates(t, m, dest, used, idx);
        out->dest = dest;
        if (n == 0u) {
            break;
        }
        uint32_t chosen = 0u;
        if (n > 1u) {
            if (next_pick >= pick_count) {
                out->candidate_count = n;
                for (uint32_t i = 0u; i < n; i++) {
                    out->candidate[i] = t->def[idx[i]].key;
                }
                return REPL_NEEDS_CHOICE;
            }
            if (picks[next_pick] >= n) {
                return REPL_BAD_PICK;
            }
            chosen = picks[next_pick++];
        }
        const Replacement *r = &t->def[idx[chosen]];
        used |= 1u << idx[chosen];
        out->applied[out->applied_count++] = r->key;
        out->redirected = 1u;
        dest = r->to_dest;
        out->dest = dest;
    }
    return REPL_OK;
}

static int reach(const ReplTable *t, const MoveRequest *m, uint8_t dest, uint32_t used, uint8_t want, uint32_t depth)
{
    uint32_t idx[REPL_MAX];
    uint32_t n = candidates(t, m, dest, used, idx);
    if (n == 0u || depth >= REPL_MAX_STEPS) {
        return dest == want;
    }
    for (uint32_t i = 0u; i < n; i++) {
        if (reach(t, m, t->def[idx[i]].to_dest, used | (1u << idx[i]), want, depth + 1u)) {
            return 1;
        }
    }
    return 0;
}

int repl_payment_possible(const ReplTable *t, const MoveRequest *m, uint8_t required_dest)
{
    if (t == NULL || m == NULL || m->instance == 0u || m->owner > 1u || m->dest > 7u || required_dest > 7u || m->causes == 0u) {
        return 0;
    }
    return reach(t, m, m->dest, 0u, required_dest, 0u);
}
