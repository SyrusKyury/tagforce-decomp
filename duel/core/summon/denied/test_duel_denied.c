#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_denied.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static void test_prevented_before_payment_loses_nothing(void)
{
    SummonAttempt a;
    CHECK(attempt_init(&a, WINDOW_SPECIAL) == ATT_OK && attempt_window(&a) == SW_PRE);
    CHECK(attempt_prevent(&a, 77u) == ATT_OK);
    CHECK(a.state == ATT_PREVENTED && a.paid == 0u && a.proper == 0u && a.denied_by == 77u);
    CHECK(attempt_denial_window(&a) == SW_PRE && attempt_window(&a) == SW_NONE);
    PASS("a_summon_prevented_before_payment_pays_nothing_and_is_denied_in_the_pre_window");
}

static void test_negated_during_the_attempt_keeps_the_payment_spent(void)
{
    SummonAttempt a;
    CHECK(attempt_init(&a, WINDOW_CONTACT) == ATT_OK && attempt_pay(&a, 2u) == ATT_OK && attempt_window(&a) == SW_ATTEMPT);
    CHECK(attempt_deny(&a, 88u) == ATT_OK);
    CHECK(a.state == ATT_DENIED && a.paid == 2u && a.proper == 0u && a.denied_by == 88u);     /* no refund */
    CHECK(attempt_denial_window(&a) == SW_ATTEMPT && attempt_window(&a) == SW_NONE);
    CHECK(a.route_window == WINDOW_CONTACT);
    PASS("a_summon_negated_during_the_attempt_keeps_its_materials_spent_and_is_denied_in_the_attempt_window");
}

static void test_completion_is_the_only_way_to_a_proper_summon(void)
{
    SummonAttempt a;
    CHECK(attempt_init(&a, WINDOW_FUSION) == ATT_OK && attempt_pay(&a, 2u) == ATT_OK && attempt_complete(&a) == ATT_OK);
    CHECK(a.state == ATT_COMPLETED && a.proper == 1u && attempt_window(&a) == SW_DONE && attempt_denial_window(&a) == SW_NONE);
    PASS("only_a_completed_attempt_is_a_proper_summon_and_opens_the_done_window");
}

static void test_one_terminal_state_only(void)
{
    SummonAttempt a;
    CHECK(attempt_init(&a, WINDOW_ORDINARY) == ATT_OK && attempt_pay(&a, 0u) == ATT_OK && attempt_deny(&a, 1u) == ATT_OK);
    CHECK(attempt_deny(&a, 2u) == ATT_BAD_STATE && attempt_complete(&a) == ATT_BAD_STATE && attempt_pay(&a, 1u) == ATT_BAD_STATE && attempt_prevent(&a, 3u) == ATT_BAD_STATE);
    CHECK(a.denied_by == 1u && a.state == ATT_DENIED);
    CHECK(attempt_init(&a, WINDOW_ORDINARY) == ATT_OK && attempt_pay(&a, 0u) == ATT_OK && attempt_complete(&a) == ATT_OK);
    CHECK(attempt_deny(&a, 2u) == ATT_BAD_STATE && a.proper == 1u);                             /* a completed summon cannot be denied afterwards */
    CHECK(attempt_init(&a, WINDOW_ORDINARY) == ATT_OK && attempt_prevent(&a, 5u) == ATT_OK && attempt_deny(&a, 6u) == ATT_BAD_STATE && attempt_complete(&a) == ATT_BAD_STATE);
    CHECK(attempt_init(&a, WINDOW_ORDINARY) == ATT_OK && attempt_deny(&a, 6u) == ATT_BAD_STATE && attempt_complete(&a) == ATT_BAD_STATE);   /* nothing to negate before payment */
    PASS("an_attempt_ends_once_and_a_terminal_attempt_accepts_no_further_transition");
}

static void test_the_three_windows_are_distinct_and_arguments_are_checked(void)
{
    SummonAttempt a;
    CHECK(SW_PRE != SW_ATTEMPT && SW_ATTEMPT != SW_DONE && SW_PRE != SW_DONE && SW_NONE != SW_PRE);
    CHECK(attempt_init(NULL, WINDOW_ORDINARY) == ATT_INVALID_ARGUMENT && attempt_init(&a, 0u) == ATT_INVALID_ARGUMENT && attempt_init(&a, 9u) == ATT_INVALID_ARGUMENT);
    CHECK(attempt_init(&a, WINDOW_ORDINARY) == ATT_OK);
    CHECK(attempt_prevent(NULL, 1u) == ATT_INVALID_ARGUMENT && attempt_prevent(&a, 0u) == ATT_INVALID_ARGUMENT && a.state == ATT_NEW);
    CHECK(attempt_pay(NULL, 1u) == ATT_INVALID_ARGUMENT && attempt_pay(&a, 33u) == ATT_INVALID_ARGUMENT && a.state == ATT_NEW);
    CHECK(attempt_pay(&a, 1u) == ATT_OK);
    CHECK(attempt_deny(NULL, 1u) == ATT_INVALID_ARGUMENT && attempt_deny(&a, 0u) == ATT_INVALID_ARGUMENT && a.state == ATT_ATTEMPTING);
    CHECK(attempt_complete(NULL) == ATT_INVALID_ARGUMENT && attempt_window(NULL) == SW_NONE && attempt_denial_window(NULL) == SW_NONE);
    PASS("the_pre_attempt_and_done_windows_are_distinct_and_bad_arguments_change_nothing");
}

int main(void)
{
    test_prevented_before_payment_loses_nothing();
    test_negated_during_the_attempt_keeps_the_payment_spent();
    test_completion_is_the_only_way_to_a_proper_summon();
    test_one_terminal_state_only();
    test_the_three_windows_are_distinct_and_arguments_are_checked();
    return 0;
}
