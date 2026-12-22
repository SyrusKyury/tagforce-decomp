#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_recompute.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static StatusStore st;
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

static void test_t14_continuous_and_temporary(void)
{
    StatusId ca, cb, tmp;
    status_init(&st);
    CHECK(atk(A) == 1800 && atk(B) == 1800);
    ca = add(10u, A, 300, 0u);
    cb = add(10u, B, 300, 1u);
    tmp = add(20u, A, 500, 0u);
    CHECK(atk(A) == 2600 && atk(B) == 2100);
    CHECK(status_suspend(&st, ca) == STATUS_OK && status_suspend(&st, cb) == STATUS_OK);       /* the continuous source is suspended */
    CHECK(atk(A) == 2300 && atk(B) == 1800);
    CHECK(status_resume(&st, ca) == STATUS_OK && status_resume(&st, cb) == STATUS_OK);
    CHECK(atk(A) == 2600 && atk(B) == 2100);
    CHECK(status_expire(&st, tmp) == STATUS_OK);
    CHECK(atk(A) == 2100 && atk(B) == 2100);
    CHECK(status_expire(&st, ca) == STATUS_OK && status_expire(&st, cb) == STATUS_OK);
    CHECK(atk(A) == 1800 && atk(B) == 1800);                                                  /* back to the base, nothing was saved */
    PASS("t14_observes_2600_2100_then_2300_1800_then_2600_2100_and_back_to_1800");
}

static void test_only_this_incarnation_and_kind_count(void)
{
    Effective e;
    CardRef newer = {{1u}, {2u}};
    StatusSpec s;
    status_init(&st);
    add(10u, A, 300, 0u);
    CHECK(atk(newer) == 1800);                                                   /* a new incarnation inherits nothing */
    memset(&s, 0, sizeof s);
    s.source_effect = 11u;
    s.beneficiary = A;
    s.kind = STATUS_DEF;
    s.value = 999;
    CHECK(status_apply(&st, &s, NULL) == STATUS_OK);
    CHECK(status_effective(&st, A, STATUS_ATK, 1800, &e) == RECOMPUTE_OK && e.value == 2100 && e.contributions == 1u);
    CHECK(status_effective(&st, A, STATUS_DEF, 1000, &e) == RECOMPUTE_OK && e.value == 1999 && e.contributions == 1u);
    PASS("only_active_contributions_of_the_same_kind_and_incarnation_count");
}

static void test_order_does_not_matter(void)
{
    StatusStore s1, s2;
    int32_t v1, v2;
    status_init(&st);
    add(1u, A, 300, 0u);
    add(2u, A, -200, 0u);
    add(3u, A, 50, 0u);
    v1 = atk(A);
    s1 = st;
    status_init(&st);
    add(3u, A, 50, 0u);
    add(1u, A, 300, 0u);
    add(2u, A, -200, 0u);
    v2 = atk(A);
    s2 = st;
    CHECK(v1 == v2 && v1 == 1950 && s1.count == s2.count);
    PASS("creation_order_does_not_change_the_result");
}

static void test_clamping_and_no_wrap(void)
{
    Effective e;
    status_init(&st);
    add(1u, A, -5000, 0u);
    CHECK(status_effective(&st, A, STATUS_ATK, 1800, &e) == RECOMPUTE_OK && e.value == 0 && e.clamped == 1u);
    status_init(&st);
    for (uint8_t i = 0u; i < 6u; i++) {
        add(100u + i, A, 2000000000, i);
    }
    CHECK(status_effective(&st, A, STATUS_ATK, STATUS_VALUE_MAX, &e) == RECOMPUTE_OK && e.value == STATUS_VALUE_MAX && e.clamped == 1u && e.contributions == 6u);
    CHECK(status_effective(&st, A, STATUS_ATK, 1800, &e) == RECOMPUTE_OK && e.clamped == 1u);
    PASS("results_are_clamped_and_large_sums_do_not_wrap");
}

static void test_arguments(void)
{
    Effective e;
    CardRef zero = {{0u}, {0u}};
    status_init(&st);
    CHECK(status_effective(NULL, A, STATUS_ATK, 1, &e) == RECOMPUTE_INVALID_ARGUMENT && e.contributions == 0u);
    CHECK(status_effective(&st, A, STATUS_ATK, 1, NULL) == RECOMPUTE_INVALID_ARGUMENT);
    CHECK(status_effective(&st, zero, STATUS_ATK, 1, &e) == RECOMPUTE_INVALID_ARGUMENT);
    CHECK(status_effective(&st, A, STATUS_ATK, -1, &e) == RECOMPUTE_INVALID_ARGUMENT);
    CHECK(status_effective(&st, A, STATUS_ATK, STATUS_VALUE_MAX + 1, &e) == RECOMPUTE_INVALID_ARGUMENT && e.value == 0);
    CHECK(status_effective(&st, A, STATUS_ATK, 777, &e) == RECOMPUTE_OK && e.value == 777 && e.contributions == 0u && e.clamped == 0u);
    PASS("bad_arguments_are_refused_and_an_empty_store_gives_the_base");
}

int main(void)
{
    test_t14_continuous_and_temporary();
    test_only_this_incarnation_and_kind_count();
    test_order_does_not_matter();
    test_clamping_and_no_wrap();
    test_arguments();
    return 0;
}
