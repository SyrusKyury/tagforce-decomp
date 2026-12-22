#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_windows.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static TriggerTable t;
static PendingTrigger out[TRIG_MAX_PENDING];

static GameEvent ev(uint32_t id, EventKind k, uint32_t causes, uint32_t inst, uint32_t group)
{
    GameEvent e = {id, k, causes, inst, 0u, group};
    return e;
}

static void def(uint32_t key, uint8_t ctl, EventKind k, uint32_t all, uint32_t none)
{
    TriggerDef d = {key, ctl, k, all, none, 1u};
    CHECK(trig_define(&t, &d) == TRIG_OK);
}

static void test_t11_triggers_fire_only_on_matching_causes(void)
{
    uint32_t q, n;
    GameEvent cost, by_effect;
    trig_init(&t);
    def(1u, 0u, EV_DISCARDED, CAUSE_COST, 0u);                            /* when discarded as a cost */
    def(2u, 0u, EV_DISCARDED, CAUSE_EFFECT, CAUSE_COST);                  /* when discarded by an effect (not as a cost) */
    def(3u, 1u, EV_DISCARDED, 0u, 0u);                                    /* any discard */
    cost = ev(1u, EV_DISCARDED, CAUSE_DISCARD | CAUSE_COST, 10u, 1u);
    by_effect = ev(2u, EV_DISCARDED, CAUSE_DISCARD | CAUSE_EFFECT, 11u, 2u);
    CHECK(trig_event(&t, &cost, &q) == TRIG_OK && q == 2u);               /* 1 and 3 */
    CHECK(trig_event(&t, &by_effect, &q) == TRIG_OK && q == 2u);          /* 2 and 3 */
    CHECK(trig_open_window(&t, out, TRIG_MAX_PENDING, &n) == TRIG_OK && n == 4u);
    CHECK(out[0].key == 1u && out[1].key == 3u && out[2].key == 2u && out[3].key == 3u);
    CHECK(out[0].event_id == 1u && out[2].event_id == 2u);
    PASS("a_cost_discard_and_an_effect_discard_fire_only_the_triggers_their_causes_match");
}

static void test_the_event_can_carry_several_causes(void)
{
    uint32_t q;
    GameEvent e;
    trig_init(&t);
    def(1u, 0u, EV_DISCARDED, CAUSE_DISCARD | CAUSE_COST, 0u);
    def(2u, 0u, EV_DISCARDED, CAUSE_BATTLE, 0u);
    e = ev(1u, EV_DISCARDED, CAUSE_DISCARD | CAUSE_COST, 10u, 1u);
    CHECK(trig_event(&t, &e, &q) == TRIG_OK && q == 1u);
    PASS("a_trigger_needing_two_causes_fires_when_the_event_carries_both");
}

static void test_a_window_empties_the_queue_and_new_work_waits_for_the_next(void)
{
    uint32_t q, n;
    GameEvent a = ev(1u, EV_SUMMONED, CAUSE_RULE, 10u, 1u), b = ev(2u, EV_SUMMONED, CAUSE_RULE, 11u, 2u);
    trig_init(&t);
    def(1u, 0u, EV_SUMMONED, 0u, 0u);
    CHECK(trig_event(&t, &a, &q) == TRIG_OK && q == 1u);
    CHECK(trig_open_window(&t, out, TRIG_MAX_PENDING, &n) == TRIG_OK && n == 1u && t.pending_count == 0u);
    CHECK(trig_event(&t, &b, &q) == TRIG_OK);                              /* created while the first window is being used */
    CHECK(trig_open_window(&t, out, TRIG_MAX_PENDING, &n) == TRIG_OK && n == 1u && out[0].event_id == 2u && out[0].seq == 2u);
    CHECK(trig_open_window(&t, out, TRIG_MAX_PENDING, &n) == TRIG_OK && n == 0u);
    PASS("opening_a_window_empties_the_queue_so_later_work_waits_for_the_next_window");
}

static void test_simultaneous_events_share_a_group_and_sequential_ones_do_not(void)
{
    uint32_t n;
    GameEvent a = ev(1u, EV_DESTROYED, CAUSE_BATTLE, 10u, 7u), b = ev(2u, EV_DESTROYED, CAUSE_BATTLE, 11u, 7u), c = ev(3u, EV_DESTROYED, CAUSE_EFFECT, 12u, 8u);
    trig_init(&t);
    def(1u, 0u, EV_DESTROYED, 0u, 0u);
    def(2u, 1u, EV_DESTROYED, 0u, 0u);
    CHECK(trig_event(&t, &a, NULL) == TRIG_OK && trig_event(&t, &b, NULL) == TRIG_OK && trig_event(&t, &c, NULL) == TRIG_OK);
    CHECK(trig_open_window(&t, out, TRIG_MAX_PENDING, &n) == TRIG_OK && n == 6u);
    CHECK(out[0].group == 7u && out[1].group == 7u && out[2].group == 7u && out[3].group == 7u && out[4].group == 8u && out[5].group == 8u);
    CHECK(out[0].controller == 0u && out[1].controller == 1u);              /* both sides keep their own triggers */
    for (uint32_t i = 1u; i < n; i++) {
        CHECK(out[i].seq == out[i - 1u].seq + 1u);                           /* deterministic arrival order */
    }
    PASS("simultaneous_events_share_a_group_sequential_ones_do_not_and_the_order_is_deterministic");
}

static void test_full_queue_and_small_buffer_change_nothing(void)
{
    uint32_t q, n;
    GameEvent e = ev(1u, EV_SUMMONED, CAUSE_RULE, 10u, 1u);
    TriggerTable before;
    trig_init(&t);
    def(1u, 0u, EV_SUMMONED, 0u, 0u);
    def(2u, 0u, EV_SUMMONED, 0u, 0u);
    CHECK(trig_event(&t, &e, &q) == TRIG_OK && trig_open_window(&t, out, 1u, &n) == TRIG_FULL && n == 0u && t.pending_count == 2u);
    for (uint32_t i = 0u; i < TRIG_MAX_PENDING / 2u - 1u; i++) {
        CHECK(trig_event(&t, &e, &q) == TRIG_OK);
    }
    before = t;
    CHECK(t.pending_count == TRIG_MAX_PENDING);
    CHECK(trig_event(&t, &e, &q) == TRIG_FULL && q == 0u && memcmp(&t, &before, sizeof t) == 0);
    PASS("a_full_queue_or_a_too_small_window_buffer_leaves_everything_queued");
}

static void test_definitions_and_arguments(void)
{
    TriggerDef d = {1u, 0u, EV_SUMMONED, 0u, 0u, 1u}, bad;
    GameEvent e = ev(1u, EV_SUMMONED, CAUSE_RULE, 10u, 1u), be;
    uint32_t n, q;
    trig_init(&t);
    CHECK(trig_define(&t, &d) == TRIG_OK && trig_define(&t, &d) == TRIG_DUPLICATE);
    bad = d; bad.key = 0u;
    CHECK(trig_define(&t, &bad) == TRIG_INVALID_ARGUMENT);
    bad = d; bad.key = 2u; bad.controller = 2u;
    CHECK(trig_define(&t, &bad) == TRIG_INVALID_ARGUMENT);
    bad = d; bad.key = 2u; bad.kind = (EventKind)9;
    CHECK(trig_define(&t, &bad) == TRIG_INVALID_ARGUMENT);
    bad = d; bad.key = 2u; bad.cause_all = CAUSE_COST; bad.cause_none = CAUSE_COST;
    CHECK(trig_define(&t, &bad) == TRIG_INVALID_ARGUMENT);                    /* contradictory */
    bad = d; bad.key = 2u; bad.cause_all = CAUSE_ALL + 1u;
    CHECK(trig_define(&t, &bad) == TRIG_INVALID_ARGUMENT);
    bad = d; bad.key = 2u; bad.mandatory = 2u;
    CHECK(trig_define(&t, &bad) == TRIG_INVALID_ARGUMENT);
    CHECK(trig_define(NULL, &d) == TRIG_INVALID_ARGUMENT && trig_define(&t, NULL) == TRIG_INVALID_ARGUMENT);
    be = e; be.id = 0u;
    CHECK(trig_event(&t, &be, &q) == TRIG_INVALID_ARGUMENT);
    be = e; be.causes = 0u;
    CHECK(trig_event(&t, &be, &q) == TRIG_INVALID_ARGUMENT);
    be = e; be.group = 0u;
    CHECK(trig_event(&t, &be, &q) == TRIG_INVALID_ARGUMENT);
    be = e; be.player = 2u;
    CHECK(trig_event(&t, &be, &q) == TRIG_INVALID_ARGUMENT);
    be = e; be.kind = EV_PHASE_STARTED;                                      /* a phase is about no card */
    CHECK(trig_event(&t, &be, &q) == TRIG_INVALID_ARGUMENT);
    be.instance = 0u;
    CHECK(trig_event(&t, &be, &q) == TRIG_OK && q == 0u);
    be = e; be.instance = 0u;
    CHECK(trig_event(&t, &be, &q) == TRIG_INVALID_ARGUMENT);
    be = e; be.kind = (EventKind)0;
    CHECK(trig_event(&t, &be, &q) == TRIG_INVALID_ARGUMENT && trig_event(NULL, &e, &q) == TRIG_INVALID_ARGUMENT && trig_event(&t, NULL, &q) == TRIG_INVALID_ARGUMENT);
    CHECK(trig_open_window(NULL, out, 4u, &n) == TRIG_INVALID_ARGUMENT && trig_open_window(&t, NULL, 4u, &n) == TRIG_INVALID_ARGUMENT && trig_open_window(&t, out, 4u, NULL) == TRIG_INVALID_ARGUMENT);
    CHECK(t.pending_count == 0u);
    trig_init(NULL);
    trig_init(&t);
    for (uint32_t i = 1u; i <= TRIG_MAX_DEFS; i++) {
        d.key = i;
        CHECK(trig_define(&t, &d) == TRIG_OK);
    }
    d.key = 999u;
    CHECK(trig_define(&t, &d) == TRIG_FULL);
    PASS("bad_definitions_events_and_buffers_are_refused_without_changing_the_table");
}

int main(void)
{
    test_t11_triggers_fire_only_on_matching_causes();
    test_the_event_can_carry_several_causes();
    test_a_window_empties_the_queue_and_new_work_waits_for_the_next();
    test_simultaneous_events_share_a_group_and_sequential_ones_do_not();
    test_full_queue_and_small_buffer_change_nothing();
    test_definitions_and_arguments();
    return 0;
}
