#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_status.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static StatusStore st;

static StatusSpec spec(uint32_t src, uint32_t inst, uint32_t inc, int32_t v, uint32_t until)
{
    StatusSpec s;
    memset(&s, 0, sizeof s);
    s.source_effect = src;
    s.beneficiary.instance.value = inst;
    s.beneficiary.incarnation.value = inc;
    s.kind = STATUS_ATK;
    s.value = v;
    s.duration_anchor = until;
    return s;
}

static void test_apply_records_every_field(void)
{
    StatusSpec s = spec(7u, 3u, 1u, 300, 0u);
    StatusId id;
    StatusEntry e;
    status_init(&st);
    s.group = 5u;
    s.reset = STATUS_RESET_ON_LEAVE;
    CHECK(status_apply(&st, &s, &id) == STATUS_OK && id.value == 1u);
    CHECK(status_get(&st, id, &e) == STATUS_OK && e.state == STATUS_ACTIVE && e.created == 1u);
    CHECK(e.spec.source_effect == 7u && e.spec.value == 300 && e.spec.group == 5u && e.spec.reset == STATUS_RESET_ON_LEAVE);
    CHECK(status_count_in(&st, STATUS_ACTIVE) == 1u && status_count_in(&st, STATUS_EXPIRED) == 0u);
    PASS("apply_records_the_contribution_active_with_a_creation_sequence");
}

static void test_lifecycle_active_suspended_active_expired(void)
{
    StatusSpec s = spec(1u, 1u, 1u, 500, 9u);
    StatusId id;
    status_init(&st);
    CHECK(status_apply(&st, &s, &id) == STATUS_OK);
    CHECK(status_resume(&st, id) == STATUS_BAD_TRANSITION);                  /* active cannot resume */
    CHECK(status_suspend(&st, id) == STATUS_OK && status_count_in(&st, STATUS_SUSPENDED) == 1u);
    CHECK(status_suspend(&st, id) == STATUS_BAD_TRANSITION);
    CHECK(status_resume(&st, id) == STATUS_OK && status_count_in(&st, STATUS_ACTIVE) == 1u);
    CHECK(status_suspend(&st, id) == STATUS_OK && status_expire(&st, id) == STATUS_OK);   /* may expire while suspended */
    CHECK(status_count_in(&st, STATUS_EXPIRED) == 1u);
    PASS("a_status_goes_active_suspended_active_and_may_expire_from_either");
}

static void test_expired_is_terminal(void)
{
    StatusSpec s = spec(1u, 1u, 1u, 500, 9u);
    StatusId id;
    status_init(&st);
    CHECK(status_apply(&st, &s, &id) == STATUS_OK && status_expire(&st, id) == STATUS_OK);
    CHECK(status_expire(&st, id) == STATUS_BAD_TRANSITION);                  /* exactly one terminal transition */
    CHECK(status_resume(&st, id) == STATUS_BAD_TRANSITION && status_suspend(&st, id) == STATUS_BAD_TRANSITION);
    CHECK(status_count_in(&st, STATUS_EXPIRED) == 1u && status_count_in(&st, STATUS_ACTIVE) == 0u);
    PASS("expired_is_terminal_so_a_status_expires_once_and_never_returns");
}

static void test_continuous_key_has_no_duplicate(void)
{
    StatusSpec s = spec(7u, 3u, 1u, 300, 0u), other;
    StatusId id, id2;
    status_init(&st);
    CHECK(status_apply(&st, &s, &id) == STATUS_OK);
    CHECK(status_apply(&st, &s, NULL) == STATUS_DUPLICATE && st.count == 1u);       /* reevaluation cannot duplicate */
    other = s;
    other.position = 1u;
    CHECK(status_apply(&st, &other, NULL) == STATUS_OK);                            /* other modifier position */
    other = s;
    other.beneficiary.instance.value = 4u;
    CHECK(status_apply(&st, &other, NULL) == STATUS_OK);                            /* other card */
    other = s;
    other.beneficiary.incarnation.value = 2u;
    CHECK(status_apply(&st, &other, &id2) == STATUS_OK && id2.value != id.value);   /* new incarnation inherits nothing */
    CHECK(status_expire(&st, id) == STATUS_OK && status_apply(&st, &s, NULL) == STATUS_OK);   /* after expiry the key is free */
    PASS("the_continuous_key_refuses_duplicates_while_alive_and_a_new_incarnation_is_distinct");
}

static void test_failures_change_nothing(void)
{
    StatusSpec s = spec(1u, 1u, 1u, 1, 0u);
    StatusId id, none = {0u}, far = {999u};
    StatusEntry e;
    StatusStore before;
    status_init(&st);
    CHECK(status_apply(&st, &s, &id) == STATUS_OK);
    before = st;
    s.source_effect = 0u;
    CHECK(status_apply(&st, &s, NULL) == STATUS_INVALID_ARGUMENT);
    s = spec(1u, 0u, 1u, 1, 0u);
    CHECK(status_apply(&st, &s, NULL) == STATUS_INVALID_ARGUMENT);
    s = spec(2u, 1u, 1u, 1, 0u);
    s.kind = (StatusKind)9;
    CHECK(status_apply(&st, &s, NULL) == STATUS_INVALID_ARGUMENT);
    s.kind = STATUS_DEF;
    s.reset = (StatusReset)9;
    CHECK(status_apply(&st, &s, NULL) == STATUS_INVALID_ARGUMENT);
    CHECK(status_apply(NULL, &s, NULL) == STATUS_INVALID_ARGUMENT && status_apply(&st, NULL, NULL) == STATUS_INVALID_ARGUMENT);
    CHECK(status_suspend(&st, none) == STATUS_UNKNOWN && status_expire(&st, far) == STATUS_UNKNOWN);
    CHECK(status_get(&st, far, &e) == STATUS_UNKNOWN && status_get(&st, id, NULL) == STATUS_INVALID_ARGUMENT);
    CHECK(status_suspend(NULL, id) == STATUS_INVALID_ARGUMENT && status_count_in(NULL, STATUS_ACTIVE) == 0u);
    status_init(NULL);
    CHECK(memcmp(&st, &before, sizeof st) == 0);
    PASS("bad_input_and_unknown_ids_are_refused_without_changing_the_store");
}

static void test_store_full(void)
{
    StatusId id;
    status_init(&st);
    for (uint32_t i = 0u; i < STATUS_MAX; i++) {
        StatusSpec s = spec(i + 1u, 1u, 1u, 1, 0u);
        CHECK(status_apply(&st, &s, &id) == STATUS_OK && id.value == i + 1u);
    }
    StatusSpec s = spec(5000u, 1u, 1u, 1, 0u);
    CHECK(status_apply(&st, &s, NULL) == STATUS_FULL && st.count == STATUS_MAX);
    PASS("a_full_store_refuses_and_keeps_every_entry");
}

int main(void)
{
    test_apply_records_every_field();
    test_lifecycle_active_suspended_active_expired();
    test_expired_is_terminal();
    test_continuous_key_has_no_duplicate();
    test_failures_change_nothing();
    test_store_full();
    return 0;
}
