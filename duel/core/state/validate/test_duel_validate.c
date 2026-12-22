#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_validate.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static PendingDecision pending(void)
{
    PendingDecision p = {true, {7u}, 12u, {1u}};
    return p;
}

static SubmittedDecision good(void)
{
    SubmittedDecision s = {{7u}, 12u, {1u}};
    return s;
}

static void test_match_is_accepted_and_read_only(void)
{
    PendingDecision p = pending(), p0 = pending();
    SubmittedDecision s = good(), s0 = good();
    CHECK(validate_submission(&p, &s) == VALIDATE_OK);
    /* field by field: a struct memcmp would compare padding bytes, which a copy of the struct is free to leave different */
    CHECK(p.active == p0.active && p.id.value == p0.id.value && p.revision == p0.revision && p.actor.value == p0.actor.value);
    CHECK(s.id.value == s0.id.value && s.revision == s0.revision && s.actor.value == s0.actor.value);
    PASS("matching_submission_is_accepted_and_nothing_changes");
}

static void test_each_mismatch_is_stale(void)
{
    PendingDecision p = pending();
    SubmittedDecision s = good();
    s.actor.value = 2u;
    CHECK(validate_submission(&p, &s) == VALIDATE_WRONG_ACTOR);
    s = good();
    s.revision = 11u;
    CHECK(validate_submission(&p, &s) == VALIDATE_WRONG_REVISION);
    s = good();
    s.id.value = 6u;
    CHECK(validate_submission(&p, &s) == VALIDATE_WRONG_DECISION);
    p.active = false;
    s = good();
    CHECK(validate_submission(&p, &s) == VALIDATE_NO_PENDING);
    PASS("each_mismatch_reports_its_own_reason");
}

static void test_reason_order_actor_first(void)
{
    PendingDecision p = pending();
    SubmittedDecision s = {{99u}, 99u, {2u}};
    CHECK(validate_submission(&p, &s) == VALIDATE_WRONG_ACTOR);
    s.actor.value = 1u;
    CHECK(validate_submission(&p, &s) == VALIDATE_WRONG_REVISION);
    PASS("actor_is_checked_before_revision_and_id");
}

static void test_invalid_arguments(void)
{
    PendingDecision p = pending();
    SubmittedDecision s = good();
    CHECK(validate_submission(NULL, &s) == VALIDATE_INVALID_ARGUMENT);
    CHECK(validate_submission(&p, NULL) == VALIDATE_INVALID_ARGUMENT);
    s.id.value = 0u;
    CHECK(validate_submission(&p, &s) == VALIDATE_INVALID_ARGUMENT);
    PASS("null_and_zero_decision_id_are_invalid_arguments");
}

static void test_stale_classification(void)
{
    CHECK(!validate_is_stale(VALIDATE_OK));
    CHECK(!validate_is_stale(VALIDATE_INVALID_ARGUMENT));
    CHECK(validate_is_stale(VALIDATE_NO_PENDING));
    CHECK(validate_is_stale(VALIDATE_WRONG_ACTOR));
    CHECK(validate_is_stale(VALIDATE_WRONG_REVISION));
    CHECK(validate_is_stale(VALIDATE_WRONG_DECISION));
    PASS("only_the_four_mismatches_are_decision_stale");
}

int main(void)
{
    test_match_is_accepted_and_read_only();
    test_each_mismatch_is_stale();
    test_reason_order_actor_first();
    test_invalid_arguments();
    test_stale_classification();
    return 0;
}
