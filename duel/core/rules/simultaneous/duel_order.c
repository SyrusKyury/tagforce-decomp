#include "duel_order.h"

#include <stddef.h>
#include <string.h>

static void log_choice(OrderPlan *plan, uint32_t s)
{
    OrderLogEntry *e = &plan->log[plan->log_count++];
    e->segment = (uint8_t)s;
    e->count = (uint8_t)plan->seg[s].count;
    memcpy(e->perm, plan->seg[s].perm, sizeof e->perm);
}

OrderStatus order_begin(OrderPlan *plan, const PendingTrigger *pending, uint32_t n, uint8_t turn_player, uint32_t group)
{
    if (plan != NULL) {
        memset(plan, 0, sizeof *plan);
    }
    if (plan == NULL || turn_player > 1u || group == 0u || (n > 0u && pending == NULL)) {
        return ORDER_INVALID_ARGUMENT;
    }
    plan->group = group;
    plan->seg[0].controller = turn_player;
    plan->seg[0].mandatory = 1u;
    plan->seg[1].controller = (uint8_t)(1u - turn_player);
    plan->seg[1].mandatory = 1u;
    plan->seg[2].controller = turn_player;
    plan->seg[2].mandatory = 0u;
    plan->seg[3].controller = (uint8_t)(1u - turn_player);
    plan->seg[3].mandatory = 0u;
    for (uint32_t i = 0u; i < n; i++) {
        if (pending[i].group != group) {
            continue;
        }
        if (pending[i].controller > 1u || pending[i].mandatory > 1u) {
            memset(plan, 0, sizeof *plan);
            return ORDER_INVALID_ARGUMENT;
        }
        for (uint32_t s = 0u; s < ORDER_SEGMENTS; s++) {
            OrderSegment *g = &plan->seg[s];
            if (g->controller == pending[i].controller && g->mandatory == pending[i].mandatory) {
                if (g->count >= ORDER_SEG_MAX) {
                    memset(plan, 0, sizeof *plan);
                    return ORDER_TOO_MANY;
                }
                g->item[g->count++] = pending[i];
                break;
            }
        }
    }
    for (uint32_t s = 0u; s < ORDER_SEGMENTS; s++) {
        if (plan->seg[s].count <= 1u) {
            plan->seg[s].decided = 1u;                 /* nothing to choose */
            if (plan->seg[s].count == 1u) {
                plan->seg[s].perm[0] = 0u;
            }
        }
    }
    return ORDER_OK;
}

int order_next_choice(const OrderPlan *plan)
{
    if (plan == NULL) {
        return -1;
    }
    for (uint32_t s = 0u; s < ORDER_SEGMENTS; s++) {
        if (!plan->seg[s].decided) {
            return (int)s;
        }
    }
    return -1;
}

OrderStatus order_choose(OrderPlan *plan, uint32_t segment, const uint8_t *perm, uint32_t count)
{
    if (plan == NULL || perm == NULL || segment >= ORDER_SEGMENTS || count == 0u || count > ORDER_SEG_MAX) {
        return ORDER_INVALID_ARGUMENT;
    }
    OrderSegment *g = &plan->seg[segment];
    if (g->decided) {
        return ORDER_ALREADY_DECIDED;
    }
    if (count != g->count) {
        return ORDER_BAD_PERMUTATION;
    }
    uint32_t seen = 0u;
    for (uint32_t i = 0u; i < count; i++) {
        if (perm[i] >= count || (seen & (1u << perm[i])) != 0u) {
            return ORDER_BAD_PERMUTATION;
        }
        seen |= 1u << perm[i];
    }
    memcpy(g->perm, perm, count);
    g->decided = 1u;
    log_choice(plan, segment);
    return ORDER_OK;
}

OrderStatus order_default(OrderPlan *plan)
{
    if (plan == NULL) {
        return ORDER_INVALID_ARGUMENT;
    }
    for (uint32_t s = 0u; s < ORDER_SEGMENTS; s++) {
        if (!plan->seg[s].decided) {
            for (uint32_t i = 0u; i < plan->seg[s].count; i++) {
                plan->seg[s].perm[i] = (uint8_t)i;
            }
            plan->seg[s].decided = 1u;
            log_choice(plan, s);
        }
    }
    return ORDER_OK;
}

OrderStatus order_finish(const OrderPlan *plan, PendingTrigger *out, uint32_t cap, uint32_t *n)
{
    if (n != NULL) {
        *n = 0u;
    }
    if (plan == NULL || n == NULL || (cap > 0u && out == NULL)) {
        return ORDER_INVALID_ARGUMENT;
    }
    uint32_t total = 0u;
    for (uint32_t s = 0u; s < ORDER_SEGMENTS; s++) {
        if (!plan->seg[s].decided) {
            return ORDER_UNDECIDED;
        }
        total += plan->seg[s].count;
    }
    if (total > cap) {
        return ORDER_INVALID_ARGUMENT;
    }
    uint32_t k = 0u;
    for (uint32_t s = 0u; s < ORDER_SEGMENTS; s++) {
        for (uint32_t i = 0u; i < plan->seg[s].count; i++) {
            out[k++] = plan->seg[s].item[plan->seg[s].perm[i]];
        }
    }
    *n = k;
    return ORDER_OK;
}
