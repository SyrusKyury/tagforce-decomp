#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_order.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static PendingTrigger p(uint32_t seq, uint32_t key, uint8_t ctl, uint8_t mand, uint32_t group)
{
    PendingTrigger t = {seq, key, ctl, mand, 100u + seq, group};
    return t;
}

static OrderPlan plan;
static PendingTrigger out[16];

static void test_t12_two_triggers_per_side_are_ordered_by_their_owners(void)
{
    PendingTrigger in[4] = {p(1u, 11u, 0u, 1u, 5u), p(2u, 12u, 0u, 1u, 5u), p(3u, 21u, 1u, 1u, 5u), p(4u, 22u, 1u, 1u, 5u)};
    uint8_t swap[2] = {1u, 0u}, keep[2] = {0u, 1u};
    uint32_t n;
    CHECK(order_begin(&plan, in, 4u, 0u, 5u) == ORDER_OK);
    CHECK(order_next_choice(&plan) == 0);                                       /* the turn player's mandatory first */
    CHECK(order_choose(&plan, 0u, swap, 2u) == ORDER_OK);
    CHECK(order_next_choice(&plan) == 1);                                       /* then the other side's */
    CHECK(order_choose(&plan, 1u, keep, 2u) == ORDER_OK && order_next_choice(&plan) == -1);
    CHECK(order_finish(&plan, out, 16u, &n) == ORDER_OK && n == 4u);
    CHECK(out[0].key == 12u && out[1].key == 11u && out[2].key == 21u && out[3].key == 22u);
    CHECK(plan.log_count == 2u && plan.log[0].segment == 0u && plan.log[0].perm[0] == 1u && plan.log[1].segment == 1u);
    PASS("t12_each_side_orders_its_own_simultaneous_triggers_and_the_choices_are_logged");
}

static void test_priority_sequence_mandatory_before_optional_turn_player_first(void)
{
    PendingTrigger in[4] = {p(1u, 1u, 1u, 0u, 5u), p(2u, 2u, 1u, 1u, 5u), p(3u, 3u, 0u, 0u, 5u), p(4u, 4u, 0u, 1u, 5u)};
    uint32_t n;
    CHECK(order_begin(&plan, in, 4u, 0u, 5u) == ORDER_OK && order_next_choice(&plan) == -1);   /* one per segment: no choice at all */
    CHECK(order_finish(&plan, out, 16u, &n) == ORDER_OK && n == 4u);
    CHECK(out[0].key == 4u && out[1].key == 2u && out[2].key == 3u && out[3].key == 1u);   /* TP mand, other mand, TP opt, other opt */
    CHECK(order_begin(&plan, in, 4u, 1u, 5u) == ORDER_OK && order_finish(&plan, out, 16u, &n) == ORDER_OK);
    CHECK(out[0].key == 2u && out[1].key == 4u && out[2].key == 1u && out[3].key == 3u);   /* player 1 as the turn player */
    PASS("the_priority_sequence_is_turn_player_mandatory_other_mandatory_turn_player_optional_other_optional");
}

static void test_only_the_requested_group_is_ordered_and_the_default_follows_arrival_order(void)
{
    PendingTrigger in[3] = {p(1u, 1u, 0u, 1u, 5u), p(2u, 2u, 0u, 1u, 6u), p(3u, 3u, 0u, 1u, 5u)};
    uint32_t n;
    CHECK(order_begin(&plan, in, 3u, 0u, 5u) == ORDER_OK && order_next_choice(&plan) == 0);
    CHECK(order_default(&plan) == ORDER_OK && order_finish(&plan, out, 16u, &n) == ORDER_OK && n == 2u);
    CHECK(out[0].key == 1u && out[1].key == 3u);                               /* arrival order, group 6 left for another call */
    CHECK(plan.log_count == 1u);                                               /* the fallback is logged like a choice */
    PASS("only_the_requested_simultaneity_group_is_ordered_and_the_default_follows_arrival_order");
}

static void test_bad_permutations_and_undecided_segments_are_refused(void)
{
    PendingTrigger in[3] = {p(1u, 1u, 0u, 1u, 5u), p(2u, 2u, 0u, 1u, 5u), p(3u, 3u, 0u, 1u, 5u)};
    uint8_t dup[3] = {0u, 0u, 1u}, oob[3] = {0u, 1u, 3u}, ok[3] = {2u, 0u, 1u}, two[2] = {0u, 1u};
    uint32_t n;
    OrderPlan before;
    CHECK(order_begin(&plan, in, 3u, 0u, 5u) == ORDER_OK);
    before = plan;
    CHECK(order_choose(&plan, 0u, dup, 3u) == ORDER_BAD_PERMUTATION && order_choose(&plan, 0u, oob, 3u) == ORDER_BAD_PERMUTATION);
    CHECK(order_choose(&plan, 0u, two, 2u) == ORDER_BAD_PERMUTATION && memcmp(&plan, &before, sizeof plan) == 0);
    CHECK(order_finish(&plan, out, 16u, &n) == ORDER_UNDECIDED && n == 0u);
    CHECK(order_choose(&plan, 0u, ok, 3u) == ORDER_OK && order_choose(&plan, 0u, ok, 3u) == ORDER_ALREADY_DECIDED);
    CHECK(order_finish(&plan, out, 16u, &n) == ORDER_OK && out[0].key == 3u && out[1].key == 1u && out[2].key == 2u);
    PASS("a_bad_permutation_or_an_open_segment_is_refused_and_a_decided_segment_cannot_be_changed");
}

static void test_limits_and_arguments(void)
{
    PendingTrigger big[ORDER_SEG_MAX + 1u], in[1] = {p(1u, 1u, 0u, 1u, 5u)}, bad[1];
    uint8_t perm[1] = {0u};
    uint32_t n;
    for (uint32_t i = 0u; i < ORDER_SEG_MAX + 1u; i++) {
        big[i] = p(i + 1u, i + 1u, 0u, 1u, 5u);
    }
    CHECK(order_begin(&plan, big, ORDER_SEG_MAX + 1u, 0u, 5u) == ORDER_TOO_MANY && plan.group == 0u);
    CHECK(order_begin(NULL, in, 1u, 0u, 5u) == ORDER_INVALID_ARGUMENT && order_begin(&plan, NULL, 1u, 0u, 5u) == ORDER_INVALID_ARGUMENT);
    CHECK(order_begin(&plan, in, 1u, 2u, 5u) == ORDER_INVALID_ARGUMENT && order_begin(&plan, in, 1u, 0u, 0u) == ORDER_INVALID_ARGUMENT);
    bad[0] = p(1u, 1u, 3u, 1u, 5u);
    CHECK(order_begin(&plan, bad, 1u, 0u, 5u) == ORDER_INVALID_ARGUMENT);
    CHECK(order_begin(&plan, in, 0u, 0u, 5u) == ORDER_OK);
    CHECK(order_begin(&plan, NULL, 0u, 0u, 5u) == ORDER_OK && order_finish(&plan, out, 16u, &n) == ORDER_OK && n == 0u);   /* nothing pending */
    CHECK(order_begin(&plan, in, 1u, 0u, 5u) == ORDER_OK);
    CHECK(order_choose(NULL, 0u, perm, 1u) == ORDER_INVALID_ARGUMENT && order_choose(&plan, 9u, perm, 1u) == ORDER_INVALID_ARGUMENT);
    CHECK(order_choose(&plan, 0u, NULL, 1u) == ORDER_INVALID_ARGUMENT && order_choose(&plan, 0u, perm, 0u) == ORDER_INVALID_ARGUMENT);
    CHECK(order_choose(&plan, 0u, perm, 1u) == ORDER_ALREADY_DECIDED);          /* a single trigger needs no choice */
    CHECK(order_finish(&plan, out, 0u, &n) == ORDER_INVALID_ARGUMENT && order_finish(NULL, out, 16u, &n) == ORDER_INVALID_ARGUMENT);
    CHECK(order_finish(&plan, out, 16u, NULL) == ORDER_INVALID_ARGUMENT && order_default(NULL) == ORDER_INVALID_ARGUMENT && order_next_choice(NULL) == -1);
    PASS("bounds_and_bad_arguments_are_refused_and_a_lone_trigger_needs_no_choice");
}

int main(void)
{
    test_t12_two_triggers_per_side_are_ordered_by_their_owners();
    test_priority_sequence_mandatory_before_optional_turn_player_first();
    test_only_the_requested_group_is_ordered_and_the_default_follows_arrival_order();
    test_bad_permutations_and_undecided_segments_are_refused();
    test_limits_and_arguments();
    return 0;
}
