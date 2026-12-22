#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_reset.h"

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

static StatusId add(uint32_t src, CardRef who, StatusReset r)
{
    StatusSpec s;
    StatusId id;
    memset(&s, 0, sizeof s);
    s.source_effect = src;
    s.beneficiary = who;
    s.kind = STATUS_ATK;
    s.value = 100;
    s.reset = r;
    CHECK(status_apply(&st, &s, &id) == STATUS_OK);
    return id;
}

static StatusState state_of(StatusId id)
{
    StatusEntry e;
    CHECK(status_get(&st, id, &e) == STATUS_OK);
    return e.state;
}

static void setup(void)
{
    status_init(&st);
    sched_init(&sc);
}

static void test_each_event_resets_only_the_policies_that_cover_it(void)
{
    StatusId never, leave, ctl, fd;
    ResetReport r;
    setup();
    never = add(1u, A, STATUS_RESET_NEVER);
    leave = add(2u, A, STATUS_RESET_ON_LEAVE);
    ctl = add(3u, A, STATUS_RESET_ON_CONTROL_CHANGE);
    fd = add(4u, A, STATUS_RESET_ON_FACE_DOWN);
    CHECK(status_card_event(&st, &sc, A, CARD_CONTROL_CHANGED, &r) == RESET_OK && r.reset_count == 1u);
    CHECK(state_of(ctl) == STATUS_EXPIRED && state_of(leave) == STATUS_ACTIVE && state_of(fd) == STATUS_ACTIVE && state_of(never) == STATUS_ACTIVE);
    CHECK(status_card_event(&st, &sc, A, CARD_TURNED_FACE_DOWN, &r) == RESET_OK && r.reset_count == 1u && state_of(fd) == STATUS_EXPIRED);
    CHECK(state_of(leave) == STATUS_ACTIVE);
    CHECK(status_card_event(&st, &sc, A, CARD_LEFT_PLAY, &r) == RESET_OK && r.reset_count == 1u && state_of(leave) == STATUS_EXPIRED);
    CHECK(state_of(never) == STATUS_ACTIVE);
    PASS("each_event_resets_only_the_statuses_whose_policy_covers_it");
}

static void test_t04_control_change_then_face_down_then_leave(void)
{
    StatusId keep, drop;
    ResetReport r;
    setup();
    keep = add(1u, A, STATUS_RESET_ON_LEAVE);
    drop = add(2u, A, STATUS_RESET_ON_CONTROL_CHANGE);
    CHECK(status_card_event(&st, &sc, A, CARD_CONTROL_CHANGED, &r) == RESET_OK && state_of(drop) == STATUS_EXPIRED && state_of(keep) == STATUS_ACTIVE);
    CHECK(status_card_event(&st, &sc, A, CARD_TURNED_FACE_DOWN, &r) == RESET_OK && r.reset_count == 0u && state_of(keep) == STATUS_ACTIVE);
    CHECK(status_card_event(&st, &sc, A, CARD_LEFT_PLAY, &r) == RESET_OK && r.reset_count == 1u && state_of(keep) == STATUS_EXPIRED);
    PASS("t04_each_status_follows_its_own_policy_through_control_change_face_down_and_leaving");
}

static void test_facts_keep_the_prior_state(void)
{
    StatusId a, b;
    ResetReport r;
    setup();
    a = add(1u, A, STATUS_RESET_ON_LEAVE);
    b = add(2u, A, STATUS_RESET_ON_LEAVE);
    CHECK(status_suspend(&st, b) == STATUS_OK);
    CHECK(status_card_event(&st, &sc, A, CARD_LEFT_PLAY, &r) == RESET_OK && r.count == 2u && r.reset_count == 2u);
    CHECK(r.fact[0].status.value == a.value && r.fact[0].prior_state == (uint8_t)STATUS_ACTIVE && r.fact[0].reset == 1u && r.fact[0].event == (uint8_t)CARD_LEFT_PLAY);
    CHECK(r.fact[1].status.value == b.value && r.fact[1].prior_state == (uint8_t)STATUS_SUSPENDED && r.fact[1].reset == 1u);
    CHECK(status_card_event(&st, &sc, A, CARD_LEFT_PLAY, &r) == RESET_OK && r.count == 0u);           /* expired ones are not looked at again */
    PASS("the_report_keeps_the_prior_state_of_every_status_the_event_reset");
}

static void test_pending_deadline_is_cancelled_and_other_cards_untouched(void)
{
    StatusId mine, other_card, later_copy;
    CardRef B = {{2u}, {1u}};
    CardRef A2 = {{1u}, {2u}};
    ResetReport r;
    TimeEvent close = {TIME_TURN_CLOSE, 5u, 0u, 0u};
    TimeResult tr;
    setup();
    mine = add(1u, A, STATUS_RESET_ON_LEAVE);
    other_card = add(2u, B, STATUS_RESET_ON_LEAVE);
    later_copy = add(3u, A2, STATUS_RESET_ON_LEAVE);
    CHECK(sched_add(&sc, mine, SCHED_TURN_CLOSE, 0u, 0u, 1u, 5u, 1) == TIME_OK);
    CHECK(status_card_event(&st, &sc, A, CARD_LEFT_PLAY, &r) == RESET_OK && r.reset_count == 1u && sched_pending(&sc) == 0u);
    CHECK(state_of(other_card) == STATUS_ACTIVE && state_of(later_copy) == STATUS_ACTIVE);
    CHECK(time_fire(&sc, &st, &close, &tr) == TIME_OK && tr.expired == 0u && tr.stale == 0u);        /* the cancelled expiry never fires */
    PASS("leaving_cancels_the_pending_expiry_and_never_touches_other_cards_or_incarnations");
}

static void test_arguments(void)
{
    ResetReport r;
    CardRef zero = {{0u}, {0u}};
    setup();
    add(1u, A, STATUS_RESET_ON_LEAVE);
    CHECK(status_card_event(NULL, &sc, A, CARD_LEFT_PLAY, &r) == RESET_INVALID_ARGUMENT);
    CHECK(status_card_event(&st, &sc, A, CARD_LEFT_PLAY, NULL) == RESET_INVALID_ARGUMENT);
    CHECK(status_card_event(&st, &sc, zero, CARD_LEFT_PLAY, &r) == RESET_INVALID_ARGUMENT);
    CHECK(status_card_event(&st, &sc, A, (CardEvent)9, &r) == RESET_INVALID_ARGUMENT && r.count == 0u);
    CHECK(status_card_event(&st, NULL, A, CARD_LEFT_PLAY, &r) == RESET_OK && r.reset_count == 1u);   /* no schedule is fine */
    PASS("bad_arguments_are_refused_and_a_missing_schedule_is_allowed");
}

int main(void)
{
    test_each_event_resets_only_the_policies_that_cover_it();
    test_t04_control_change_then_face_down_then_leave();
    test_facts_keep_the_prior_state();
    test_pending_deadline_is_cancelled_and_other_cards_untouched();
    test_arguments();
    return 0;
}
