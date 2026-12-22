#include "duel_rule_history.h"

#include <stddef.h>

void hist_init(History *h)
{
    uint32_t i;
    if (h == NULL) {
        return;
    }
    h->count = 0u;
    for (i = 0u; i < HIST_MAX; i++) {
        h->rec[i].kind = 0u;
        h->rec[i].subject = 0u;
        h->rec[i].a = 0u;
        h->rec[i].b = 0u;
    }
}

HistStatus hist_add(History *h, HistKind kind, uint32_t subject, uint32_t a, uint32_t b)
{
    HistRecord *r;
    if (h == NULL || h->count > HIST_MAX) {
        return HIST_INVALID_ARGUMENT;
    }
    if (h->count == HIST_MAX) {
        return HIST_FULL;
    }
    r = &h->rec[h->count];
    r->kind = (uint32_t)kind;
    r->subject = subject;
    r->a = a;
    r->b = b;
    h->count++;
    return HIST_OK;
}

static uint32_t pack_perm(const OrderLogEntry *e)
{
    uint32_t v = 0u;
    uint32_t i;
    for (i = 0u; i < e->count && i < ORDER_SEG_MAX; i++) {
        v |= ((uint32_t)e->perm[i] & 0xFu) << (4u * i);
    }
    return v;
}

HistStatus hist_from_order(History *h, const OrderPlan *plan, const PendingTrigger *fin, uint32_t n)
{
    uint32_t i;
    HistStatus st;
    if (h == NULL || plan == NULL || (fin == NULL && n > 0u) || plan->log_count > ORDER_SEGMENTS) {
        return HIST_INVALID_ARGUMENT;
    }
    if (h->count + plan->log_count + n > HIST_MAX) {
        return HIST_FULL;    /* nothing is added when the whole record would not fit */
    }
    for (i = 0u; i < plan->log_count; i++) {
        st = hist_add(h, HK_ORDER_CHOICE, plan->log[i].segment, pack_perm(&plan->log[i]), plan->log[i].count);
        if (st != HIST_OK) {
            return st;
        }
    }
    for (i = 0u; i < n; i++) {
        st = hist_add(h, HK_ORDER_FINAL, i, fin[i].key, fin[i].seq);
        if (st != HIST_OK) {
            return st;
        }
    }
    return HIST_OK;
}

int hist_compare(const History *expected, const History *actual, HistDivergence *out)
{
    uint32_t i;
    uint32_t common;
    if (expected == NULL || actual == NULL || out == NULL) {
        return -1;
    }
    if (expected->count > HIST_MAX || actual->count > HIST_MAX) {
        return -1;
    }
    out->index = 0u;
    out->field = HF_NONE;
    out->expected = 0u;
    out->actual = 0u;
    common = expected->count < actual->count ? expected->count : actual->count;
    for (i = 0u; i < common; i++) {
        const HistRecord *e = &expected->rec[i];
        const HistRecord *a = &actual->rec[i];
        out->index = i;
        if (e->kind != a->kind) {
            out->field = HF_KIND;
            out->expected = e->kind;
            out->actual = a->kind;
            return 1;
        }
        if (e->subject != a->subject) {
            out->field = HF_SUBJECT;
            out->expected = e->subject;
            out->actual = a->subject;
            return 1;
        }
        if (e->a != a->a) {
            out->field = HF_A;
            out->expected = e->a;
            out->actual = a->a;
            return 1;
        }
        if (e->b != a->b) {
            out->field = HF_B;
            out->expected = e->b;
            out->actual = a->b;
            return 1;
        }
    }
    if (expected->count > common) {
        out->index = common;
        out->field = HF_MISSING;
        out->expected = expected->rec[common].kind;
        return 1;
    }
    if (actual->count > common) {
        out->index = common;
        out->field = HF_EXTRA;
        out->actual = actual->rec[common].kind;
        return 1;
    }
    out->index = 0u;
    return 0;
}

static uint32_t fnv_word(uint32_t h, uint32_t w)
{
    uint32_t i;
    for (i = 0u; i < 4u; i++) {
        h ^= (w >> (8u * i)) & 0xFFu;
        h *= 16777619u;
    }
    return h;
}

uint32_t hist_digest(const History *h)
{
    uint32_t d = 2166136261u;
    uint32_t i;
    if (h == NULL || h->count > HIST_MAX) {
        return 0u;
    }
    d = fnv_word(d, h->count);
    for (i = 0u; i < h->count; i++) {
        d = fnv_word(d, h->rec[i].kind);
        d = fnv_word(d, h->rec[i].subject);
        d = fnv_word(d, h->rec[i].a);
        d = fnv_word(d, h->rec[i].b);
    }
    return d;
}
