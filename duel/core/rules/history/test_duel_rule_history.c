#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_rule_history.h"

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

/* Runs the ordering of two turn-player mandatory triggers with the given permutation and records it. */
static void run_order(History *h, uint8_t first, uint8_t second)
{
    PendingTrigger pend[2];
    PendingTrigger fin[4];
    OrderPlan plan;
    uint32_t n = 0u;
    uint8_t perm[2];
    perm[0] = first;
    perm[1] = second;
    pend[0] = p(1u, 11u, 0u, 1u, 1u);
    pend[1] = p(2u, 22u, 0u, 1u, 1u);
    CHECK(order_begin(&plan, pend, 2u, 0u, 1u) == ORDER_OK);
    CHECK(order_choose(&plan, 0u, perm, 2u) == ORDER_OK);
    CHECK(order_finish(&plan, fin, 4u, &n) == ORDER_OK);
    hist_init(h);
    CHECK(hist_from_order(h, &plan, fin, n) == HIST_OK);
}

static void test_equal_histories_report_no_divergence(void)
{
    History a, b;
    HistDivergence d;
    run_order(&a, 1u, 0u);
    run_order(&b, 1u, 0u);
    CHECK(hist_compare(&a, &b, &d) == 0);
    CHECK(hist_digest(&a) == hist_digest(&b));
    PASS("equal_histories_report_no_divergence");
}

static void test_a_different_choice_is_reported_at_the_first_step_that_differs(void)
{
    History a, b;
    HistDivergence d;
    run_order(&a, 1u, 0u);
    run_order(&b, 0u, 1u);
    CHECK(hist_compare(&a, &b, &d) == 1);
    CHECK(d.index == 0u);              /* the logged choice, not the consequences after it */
    CHECK(d.field == HF_A);
    CHECK(d.expected == 0x01u);
    CHECK(d.actual == 0x10u);
    CHECK(hist_digest(&a) != hist_digest(&b));
    PASS("a_different_choice_is_reported_at_the_first_step_that_differs");
}

static void test_the_first_difference_wins_over_later_ones(void)
{
    History a, b;
    HistDivergence d;
    hist_init(&a);
    hist_init(&b);
    CHECK(hist_add(&a, HK_RULE_STEP, 1u, 5u, 6u) == HIST_OK);
    CHECK(hist_add(&a, HK_RULE_STEP, 2u, 7u, 8u) == HIST_OK);
    CHECK(hist_add(&b, HK_RULE_STEP, 1u, 5u, 6u) == HIST_OK);
    CHECK(hist_add(&b, HK_RULE_STEP, 9u, 0u, 0u) == HIST_OK);
    CHECK(hist_compare(&a, &b, &d) == 1);
    CHECK(d.index == 1u && d.field == HF_SUBJECT && d.expected == 2u && d.actual == 9u);
    PASS("the_first_difference_wins_over_later_ones");
}

static void test_each_field_is_named(void)
{
    History a, b;
    HistDivergence d;
    hist_init(&a);
    hist_init(&b);
    CHECK(hist_add(&a, HK_RULE_STEP, 1u, 2u, 3u) == HIST_OK);
    CHECK(hist_add(&b, HK_ORDER_FINAL, 1u, 2u, 3u) == HIST_OK);
    CHECK(hist_compare(&a, &b, &d) == 1 && d.field == HF_KIND);
    hist_init(&b);
    CHECK(hist_add(&b, HK_RULE_STEP, 1u, 2u, 4u) == HIST_OK);
    CHECK(hist_compare(&a, &b, &d) == 1 && d.field == HF_B && d.expected == 3u && d.actual == 4u);
    PASS("each_field_is_named");
}

static void test_a_missing_or_extra_step_is_reported_at_the_first_absent_index(void)
{
    History a, b;
    HistDivergence d;
    hist_init(&a);
    hist_init(&b);
    CHECK(hist_add(&a, HK_RULE_STEP, 1u, 1u, 1u) == HIST_OK);
    CHECK(hist_add(&a, HK_ORDER_FINAL, 2u, 2u, 2u) == HIST_OK);
    CHECK(hist_add(&b, HK_RULE_STEP, 1u, 1u, 1u) == HIST_OK);
    CHECK(hist_compare(&a, &b, &d) == 1);
    CHECK(d.index == 1u && d.field == HF_MISSING && d.expected == (uint32_t)HK_ORDER_FINAL);
    CHECK(hist_compare(&b, &a, &d) == 1);
    CHECK(d.index == 1u && d.field == HF_EXTRA && d.actual == (uint32_t)HK_ORDER_FINAL);
    PASS("a_missing_or_extra_step_is_reported_at_the_first_absent_index");
}

static void test_empty_histories_are_equal(void)
{
    History a, b;
    HistDivergence d;
    hist_init(&a);
    hist_init(&b);
    CHECK(hist_compare(&a, &b, &d) == 0);
    PASS("empty_histories_are_equal");
}

static void test_bounds_and_bad_arguments_are_refused(void)
{
    History a, b;
    HistDivergence d;
    OrderPlan plan;
    uint32_t i;
    hist_init(&a);
    hist_init(&b);
    CHECK(hist_add(NULL, HK_RULE_STEP, 0u, 0u, 0u) == HIST_INVALID_ARGUMENT);
    for (i = 0u; i < HIST_MAX; i++) {
        CHECK(hist_add(&a, HK_RULE_STEP, i, 0u, 0u) == HIST_OK);
    }
    CHECK(hist_add(&a, HK_RULE_STEP, 99u, 0u, 0u) == HIST_FULL);
    CHECK(a.count == HIST_MAX);
    CHECK(hist_compare(NULL, &b, &d) == -1);
    CHECK(hist_compare(&a, NULL, &d) == -1);
    CHECK(hist_compare(&a, &b, NULL) == -1);
    memset(&plan, 0, sizeof plan);
    CHECK(hist_from_order(&a, &plan, NULL, 1u) == HIST_INVALID_ARGUMENT);
    CHECK(hist_from_order(&a, &plan, NULL, 0u) == HIST_OK);
    plan.log_count = 1u;
    CHECK(hist_from_order(&a, &plan, NULL, 0u) == HIST_FULL);
    CHECK(a.count == HIST_MAX);        /* a record that does not fit adds nothing */
    CHECK(hist_digest(NULL) == 0u);
    PASS("bounds_and_bad_arguments_are_refused");
}

int main(void)
{
    test_equal_histories_report_no_divergence();
    test_a_different_choice_is_reported_at_the_first_step_that_differs();
    test_the_first_difference_wins_over_later_ones();
    test_each_field_is_named();
    test_a_missing_or_extra_step_is_reported_at_the_first_absent_index();
    test_empty_histories_are_equal();
    test_bounds_and_bad_arguments_are_refused();
    return 0;
}
