/* Ordering simultaneous triggers: who chooses, in which order, and what is recorded.
 *
 * The triggers of ONE simultaneity group (from a window, see duel_windows) are split into up to four segments in a priority
 * sequence: turn player's mandatory, other side's mandatory, turn player's optional, other side's optional (engineering default,
 * unknown U-W09E-1: the verified TF1 priority sequence is still an open verification item). Inside a segment the owning side
 * chooses the order in which its triggers go on the chain; a segment with one trigger needs no choice.
 * A choice is a permutation of the segment's positions: it must name each position once. The order is never taken from a key or
 * name; if nobody chooses, the arrival order is used only when order_default is called explicitly.
 * Every choice is logged (segment and permutation) so the same decisions can be replayed. order_finish needs every segment decided
 * and then returns the final sequence: segments in priority order, each in its chosen order.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_ORDER_H
#define DUEL_ORDER_H

#include <stdint.h>

#include "../windows/duel_windows.h"

#define ORDER_SEGMENTS 4u
#define ORDER_SEG_MAX 8u

typedef struct OrderSegment {
    uint8_t controller;
    uint8_t mandatory;
    uint32_t count;
    PendingTrigger item[ORDER_SEG_MAX];     /* arrival order */
    uint8_t perm[ORDER_SEG_MAX];            /* chosen order when decided */
    uint8_t decided;
} OrderSegment;

typedef struct OrderLogEntry {
    uint8_t segment;
    uint8_t count;
    uint8_t perm[ORDER_SEG_MAX];
} OrderLogEntry;

typedef struct OrderPlan {
    uint32_t group;
    OrderSegment seg[ORDER_SEGMENTS];
    uint32_t log_count;
    OrderLogEntry log[ORDER_SEGMENTS];
} OrderPlan;

typedef enum OrderStatus {
    ORDER_OK = 0,
    ORDER_INVALID_ARGUMENT,
    ORDER_TOO_MANY,             /* a segment would exceed ORDER_SEG_MAX */
    ORDER_BAD_PERMUTATION,
    ORDER_ALREADY_DECIDED,
    ORDER_UNDECIDED             /* order_finish with a segment still open */
} OrderStatus;

/* Takes the entries of `group` from `pending` (other groups are ignored). */
OrderStatus order_begin(OrderPlan *plan, const PendingTrigger *pending, uint32_t n, uint8_t turn_player, uint32_t group);

/* The first segment (0..3) that has more than one trigger and no choice yet, or -1. */
int order_next_choice(const OrderPlan *plan);

/* Records the owning side's order for a segment. Nothing changes on a non-OK status. */
OrderStatus order_choose(OrderPlan *plan, uint32_t segment, const uint8_t *perm, uint32_t count);

/* Decides every open segment in arrival order (explicit fallback, logged like any choice). */
OrderStatus order_default(OrderPlan *plan);

/* The final sequence; `n` gets the count. */
OrderStatus order_finish(const OrderPlan *plan, PendingTrigger *out, uint32_t cap, uint32_t *n);

#endif
