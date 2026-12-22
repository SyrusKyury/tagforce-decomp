#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_time.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

#define STANDBY 1u
#define END 6u

static StatusStore st;
static Schedule sc;

static StatusId mk(uint32_t src)
{
    StatusSpec s;
    StatusId id;
    memset(&s, 0, sizeof s);
    s.source_effect = src;
    s.beneficiary.instance.value = 1u;
    s.beneficiary.incarnation.value = 1u;
    s.kind = STATUS_ATK;
    s.value = 500;
    CHECK(status_apply(&st, &s, &id) == STATUS_OK);
    return id;
}

static TimeResult close_turn(uint32_t turn, uint8_t player)
{
    TimeEvent ev = {TIME_TURN_CLOSE, turn, player, 0u};
    TimeResult r;
    CHECK(time_fire(&sc, &st, &ev, &r) == TIME_OK);
    return r;
}

static TimeResult enter(uint32_t turn, uint8_t player, uint8_t phase)
{
    TimeEvent ev = {TIME_PHASE_ENTER, turn, player, phase};
    TimeResult r;
    CHECK(time_fire(&sc, &st, &ev, &r) == TIME_OK);
    return r;
}

static void setup(void)
{
    status_init(&st);
    sched_init(&sc);
}

static void test_worked_example_end_phase_removes_nothing_closing_does(void)
{
    StatusId bonus, noatk;
    StatusEntry e;
    setup();
    bonus = mk(1u);
    noatk = mk(2u);
    CHECK(sched_add(&sc, bonus, SCHED_TURN_CLOSE, 0u, 0u, 1u, 12u, 1) == TIME_OK);
    CHECK(sched_add(&sc, noatk, SCHED_PHASE_ENTRY, 0u, STANDBY, 1u, 12u, 0) == TIME_OK);
    CHECK(enter(12u, 0u, END).expired == 0u && sched_pending(&sc) == 2u);
    CHECK(close_turn(12u, 0u).expired == 1u);
    CHECK(status_get(&st, bonus, &e) == STATUS_OK && e.state == STATUS_EXPIRED);
    CHECK(status_get(&st, noatk, &e) == STATUS_OK && e.state == STATUS_ACTIVE);
    /* the owner's next Standby is skipped: no ENTER event, the restriction stays through turn 13 and its close */
    CHECK(close_turn(13u, 1u).expired == 0u && sched_pending(&sc) == 1u);
    CHECK(enter(14u, 0u, STANDBY).expired == 1u);
    CHECK(status_get(&st, noatk, &e) == STATUS_OK && e.state == STATUS_EXPIRED && sched_pending(&sc) == 0u);
    PASS("end_phase_removes_nothing_closing_the_turn_does_and_a_skipped_standby_keeps_the_restriction");
}

static void test_expiry_while_suspended_is_a_single_terminal_transition(void)
{
    StatusId id;
    TimeResult r;
    StatusEntry e;
    setup();
    id = mk(1u);
    CHECK(sched_add(&sc, id, SCHED_TURN_CLOSE, 0u, 0u, 1u, 3u, 1) == TIME_OK);
    CHECK(status_suspend(&st, id) == STATUS_OK);
    r = close_turn(3u, 0u);
    CHECK(r.expired == 1u && r.stale == 0u && status_get(&st, id, &e) == STATUS_OK && e.state == STATUS_EXPIRED);
    CHECK(status_resume(&st, id) == STATUS_BAD_TRANSITION);
    r = close_turn(4u, 1u);
    CHECK(r.expired == 0u && status_count_in(&st, STATUS_EXPIRED) == 1u);
    PASS("a_suspended_status_still_ages_and_expires_exactly_once");
}

static void test_extra_turn_and_counted_closures(void)
{
    StatusId id;
    setup();
    id = mk(1u);
    CHECK(sched_add(&sc, id, SCHED_TURN_CLOSE, 0u, 0u, 3u, 5u, 0) == TIME_OK);        /* three closures after the creation turn */
    CHECK(close_turn(5u, 0u).expired == 0u);                                           /* creation turn does not count */
    CHECK(close_turn(6u, 1u).expired == 0u);
    CHECK(close_turn(7u, 0u).expired == 0u);                                           /* an extra turn is another turn id */
    CHECK(status_count_in(&st, STATUS_ACTIVE) == 1u);
    CHECK(close_turn(8u, 1u).expired == 1u);
    PASS("an_extra_turn_counts_as_its_own_closure_and_the_creation_turn_is_excluded");
}

static void test_duplicate_close_and_player_filter(void)
{
    StatusId mine, any;
    TimeResult r;
    setup();
    mine = mk(1u);
    any = mk(2u);
    CHECK(sched_add(&sc, mine, SCHED_PLAYER_TURN_CLOSE, 1u, 0u, 1u, 1u, 1) == TIME_OK);
    CHECK(sched_add(&sc, any, SCHED_TURN_CLOSE, 0u, 0u, 2u, 1u, 1) == TIME_OK);
    CHECK(close_turn(1u, 0u).expired == 0u);                                           /* opponent's turn does not close player 1's entry */
    r = close_turn(1u, 0u);
    CHECK(r.ignored_duplicate == 1u && r.expired == 0u);                               /* same turn id closed twice ages nothing */
    CHECK(close_turn(2u, 1u).expired == 2u);
    PASS("a_repeated_close_ages_nothing_and_the_player_filter_is_respected");
}

static void test_cancel_and_stale_entries(void)
{
    StatusId a, b;
    TimeResult r;
    setup();
    a = mk(1u);
    b = mk(2u);
    CHECK(sched_add(&sc, a, SCHED_TURN_CLOSE, 0u, 0u, 1u, 1u, 1) == TIME_OK);
    CHECK(sched_add(&sc, b, SCHED_TURN_CLOSE, 0u, 0u, 1u, 1u, 1) == TIME_OK);
    CHECK(sched_cancel(&sc, a) == 1u && sched_cancel(&sc, a) == 0u && sched_pending(&sc) == 1u);   /* left play: expiry cancelled */
    CHECK(status_expire(&st, b) == STATUS_OK);                                         /* already gone by another reason */
    r = close_turn(1u, 0u);
    CHECK(r.expired == 0u && r.stale == 1u && sched_pending(&sc) == 0u);
    CHECK(status_count_in(&st, STATUS_ACTIVE) == 1u);                                  /* a stays active: its schedule was cancelled */
    PASS("a_cancelled_deadline_never_fires_and_an_already_expired_status_is_dropped_as_stale");
}

static void test_bad_input_and_limits(void)
{
    StatusId id;
    TimeEvent ev = {TIME_TURN_CLOSE, 1u, 0u, 0u};
    TimeResult r;
    StatusId none = {0u};
    setup();
    id = mk(1u);
    CHECK(sched_add(NULL, id, SCHED_TURN_CLOSE, 0u, 0u, 1u, 1u, 1) == TIME_INVALID_ARGUMENT);
    CHECK(sched_add(&sc, none, SCHED_TURN_CLOSE, 0u, 0u, 1u, 1u, 1) == TIME_INVALID_ARGUMENT);
    CHECK(sched_add(&sc, id, (SchedKind)9, 0u, 0u, 1u, 1u, 1) == TIME_INVALID_ARGUMENT);
    CHECK(sched_add(&sc, id, SCHED_TURN_CLOSE, 2u, 0u, 1u, 1u, 1) == TIME_INVALID_ARGUMENT);
    CHECK(sched_add(&sc, id, SCHED_TURN_CLOSE, 0u, 0u, 0u, 1u, 1) == TIME_INVALID_ARGUMENT);
    CHECK(sched_add(&sc, id, SCHED_TURN_CLOSE, 0u, 0u, 1001u, 1u, 1) == TIME_INVALID_ARGUMENT);
    CHECK(sched_add(&sc, id, SCHED_TURN_CLOSE, 0u, 0u, 1u, 0u, 1) == TIME_INVALID_ARGUMENT && sc.count == 0u);
    CHECK(time_fire(NULL, &st, &ev, &r) == TIME_INVALID_ARGUMENT && time_fire(&sc, NULL, &ev, &r) == TIME_INVALID_ARGUMENT);
    CHECK(time_fire(&sc, &st, NULL, &r) == TIME_INVALID_ARGUMENT && time_fire(&sc, &st, &ev, NULL) == TIME_INVALID_ARGUMENT);
    ev.turn_id = 0u;
    CHECK(time_fire(&sc, &st, &ev, &r) == TIME_INVALID_ARGUMENT);
    ev.turn_id = 1u;
    ev.player = 2u;
    CHECK(time_fire(&sc, &st, &ev, &r) == TIME_INVALID_ARGUMENT);
    ev.player = 0u;
    ev.kind = (TimeEventKind)7;
    CHECK(time_fire(&sc, &st, &ev, &r) == TIME_INVALID_ARGUMENT);
    CHECK(sched_cancel(NULL, id) == 0u && sched_pending(NULL) == 0u);
    sched_init(NULL);
    for (uint32_t i = 0u; i < SCHED_MAX; i++) {
        CHECK(sched_add(&sc, id, SCHED_TURN_CLOSE, 0u, 0u, 1u, 1u, 1) == TIME_OK);
    }
    CHECK(sched_add(&sc, id, SCHED_TURN_CLOSE, 0u, 0u, 1u, 1u, 1) == TIME_FULL && sc.count == SCHED_MAX);
    PASS("bad_arguments_and_a_full_schedule_are_refused_without_changes");
}

static void test_compaction(void)
{
    StatusId a, b, c;
    StatusEntry e;
    setup();
    a = mk(1u);
    b = mk(2u);
    c = mk(3u);
    CHECK(sched_add(&sc, a, SCHED_TURN_CLOSE, 0u, 0u, 1u, 1u, 1) == TIME_OK);
    CHECK(sched_add(&sc, c, SCHED_TURN_CLOSE, 0u, 0u, 2u, 1u, 1) == TIME_OK);
    CHECK(status_suspend(&st, b) == STATUS_OK && close_turn(1u, 0u).expired == 1u);
    CHECK(time_compact(&sc, &st) == TIME_OK && st.count == 2u && sc.count == 1u && sched_pending(&sc) == 1u);
    CHECK(status_get(&st, (StatusId){1u}, &e) == STATUS_OK && e.spec.source_effect == 2u && e.state == STATUS_SUSPENDED && e.id.value == 1u);
    CHECK(close_turn(2u, 1u).expired == 1u);                                   /* the deadline still finds its status */
    CHECK(status_get(&st, (StatusId){2u}, &e) == STATUS_OK && e.spec.source_effect == 3u && e.state == STATUS_EXPIRED);
    CHECK(time_compact(NULL, &st) == TIME_INVALID_ARGUMENT && time_compact(&sc, NULL) == TIME_INVALID_ARGUMENT);
    PASS("compaction_drops_what_is_over_and_keeps_every_deadline_on_its_status");
}

int main(void)
{
    test_worked_example_end_phase_removes_nothing_closing_does();
    test_expiry_while_suspended_is_a_single_terminal_transition();
    test_extra_turn_and_counted_closures();
    test_duplicate_close_and_player_filter();
    test_cancel_and_stale_entries();
    test_bad_input_and_limits();
    test_compaction();
    return 0;
}
