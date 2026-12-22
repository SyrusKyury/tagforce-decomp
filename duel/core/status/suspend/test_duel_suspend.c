#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../recompute/duel_recompute.h"
#include "../time/duel_time.h"
#include "duel_suspend.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static StatusStore st;
static Schedule sc;
static const CardRef A = {{1u}, {1u}};
static const CardRef B = {{2u}, {1u}};

static StatusId add(uint32_t src, CardRef who, int32_t v, uint8_t pos)
{
    StatusSpec s;
    StatusId id;
    memset(&s, 0, sizeof s);
    s.source_effect = src;
    s.beneficiary = who;
    s.kind = STATUS_ATK;
    s.value = v;
    s.position = pos;
    CHECK(status_apply(&st, &s, &id) == STATUS_OK);
    return id;
}

static int32_t atk(CardRef c)
{
    Effective e;
    CHECK(status_effective(&st, c, STATUS_ATK, 1800, &e) == RECOMPUTE_OK);
    return e.value;
}

static void setup(void)
{
    status_init(&st);
    sched_init(&sc);
}

static void test_source_suspend_and_resume_move_all_its_contributions(void)
{
    uint32_t n;
    setup();
    add(10u, A, 300, 0u);
    add(10u, B, 300, 1u);
    add(20u, A, 500, 0u);
    CHECK(status_suspend_source(&st, 10u, &n) == SUSPEND_OK && n == 2u);
    CHECK(atk(A) == 2300 && atk(B) == 1800 && status_count_in(&st, STATUS_SUSPENDED) == 2u);
    CHECK(status_suspend_source(&st, 10u, &n) == SUSPEND_OK && n == 0u);                    /* idempotent */
    CHECK(status_resume_source(&st, 10u, &n) == SUSPEND_OK && n == 2u && atk(A) == 2600 && atk(B) == 2100);
    CHECK(status_resume_source(&st, 10u, &n) == SUSPEND_OK && n == 0u);
    CHECK(status_suspend_source(&st, 99u, &n) == SUSPEND_OK && n == 0u);                    /* unknown source: nothing */
    PASS("suspending_a_source_withdraws_all_its_contributions_and_resume_restores_them_once");
}

static void test_t15_expiry_during_suspension_is_not_undone_by_resume(void)
{
    StatusId tmp;
    uint32_t n;
    TimeEvent close7 = {TIME_TURN_CLOSE, 7u, 0u, 0u};
    TimeEvent close8 = {TIME_TURN_CLOSE, 8u, 1u, 0u};
    TimeResult r;
    StatusEntry e;
    setup();
    tmp = add(30u, A, 500, 0u);
    CHECK(sched_add(&sc, tmp, SCHED_TURN_CLOSE, 0u, 0u, 1u, 7u, 1) == TIME_OK);
    CHECK(status_suspend_source(&st, 30u, &n) == SUSPEND_OK && n == 1u && atk(A) == 1800);
    CHECK(time_fire(&sc, &st, &close7, &r) == TIME_OK && r.expired == 1u);                  /* expires while suspended */
    CHECK(status_resume_source(&st, 30u, &n) == SUSPEND_OK && n == 0u);                      /* nothing to resume */
    CHECK(status_get(&st, tmp, &e) == STATUS_OK && e.state == STATUS_EXPIRED && atk(A) == 1800);
    CHECK(time_fire(&sc, &st, &close8, &r) == TIME_OK && r.expired == 0u && r.stale == 0u);   /* no second terminal transition */
    PASS("a_status_that_expired_while_suspended_stays_expired_after_the_resume");
}

static void test_t14_with_a_removed_source_ends_at_the_base(void)
{
    StatusId c1, c2;
    uint32_t n;
    setup();
    c1 = add(10u, A, 300, 0u);
    c2 = add(10u, B, 300, 1u);
    add(20u, A, 500, 0u);
    CHECK(atk(A) == 2600 && atk(B) == 2100);
    CHECK(status_suspend_source(&st, 10u, &n) == SUSPEND_OK && n == 2u && atk(A) == 2300 && atk(B) == 1800);
    CHECK(status_resume_source(&st, 10u, &n) == SUSPEND_OK && n == 2u && atk(A) == 2600 && atk(B) == 2100);
    CHECK(status_expire(&st, c1) == STATUS_OK && status_expire(&st, c2) == STATUS_OK);       /* the source is removed */
    CHECK(status_resume_source(&st, 10u, &n) == SUSPEND_OK && n == 0u);
    CHECK(atk(A) == 2300 && atk(B) == 1800);                                                  /* the independent temporary one stays */
    PASS("removing_the_continuous_source_leaves_only_the_independent_temporary_status");
}

static void test_arguments(void)
{
    uint32_t n = 5u;
    setup();
    CHECK(status_suspend_source(NULL, 1u, &n) == SUSPEND_INVALID_ARGUMENT && n == 0u);
    n = 5u;
    CHECK(status_suspend_source(&st, 0u, &n) == SUSPEND_INVALID_ARGUMENT && n == 0u);
    CHECK(status_suspend_source(&st, 1u, NULL) == SUSPEND_INVALID_ARGUMENT);
    CHECK(status_resume_source(&st, 1u, NULL) == SUSPEND_INVALID_ARGUMENT);
    CHECK(status_resume_source(NULL, 1u, &n) == SUSPEND_INVALID_ARGUMENT);
    PASS("bad_arguments_are_refused_and_the_counter_is_zeroed");
}

int main(void)
{
    test_source_suspend_and_resume_move_all_its_contributions();
    test_t15_expiry_during_suspension_is_not_undone_by_resume();
    test_t14_with_a_removed_source_ends_at_the_base();
    test_arguments();
    return 0;
}
