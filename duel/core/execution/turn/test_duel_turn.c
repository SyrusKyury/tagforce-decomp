#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_turn.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static DuelCore ca, cb;

static int same_journal(const DuelCore *a, const DuelCore *b)
{
    uint32_t i;
    if (journal_count(&a->journal) != journal_count(&b->journal)) {
        return 0;
    }
    for (i = 0u; i < journal_count(&a->journal); i++) {
        JournalEvent x, y;
        CHECK(journal_get(&a->journal, i, &x) == JOURNAL_OK && journal_get(&b->journal, i, &y) == JOURNAL_OK);
        if (x.id.value != y.id.value || x.kind != y.kind || x.value[0] != y.value[0] || x.value[1] != y.value[1]) {
            return 0;
        }
    }
    return 1;
}

static void test_the_same_seed_and_answers_give_the_same_turn_twice(void)
{
    static const uint8_t answers[] = {TURN_ANSWER_NEXT, TURN_ANSWER_NEXT, TURN_ANSWER_END_TURN, TURN_ANSWER_NEXT};
    TurnResult ra, rb;
    CHECK(turn_play(77u, 3u, answers, 4u, &ca, &ra) == TURN_OK);
    CHECK(turn_play(77u, 3u, answers, 4u, &cb, &rb) == TURN_OK);
    CHECK(ra.events == rb.events && ra.digest == rb.digest && ra.turns == 3u);
    CHECK(same_journal(&ca, &cb));
    CHECK(ra.digest != 0u && ra.digest == turn_digest(&ca.journal));
    PASS("the_same_seed_and_answers_give_the_same_turn_twice");
}

static void test_a_full_turn_walks_the_phases_in_order_for_alternating_players(void)
{
    static const uint8_t answers[] = {TURN_ANSWER_NEXT, TURN_ANSWER_NEXT, TURN_ANSWER_NEXT, TURN_ANSWER_NEXT};
    TurnResult r;
    uint32_t i;
    uint32_t seen = 0u;
    CHECK(turn_play(5u, 2u, answers, 4u, &ca, &r) == TURN_OK);
    for (i = 0u; i < journal_count(&ca.journal); i++) {
        JournalEvent e;
        CHECK(journal_get(&ca.journal, i, &e) == JOURNAL_OK);
        if (e.kind == TURN_EVENT_PHASE) {
            uint32_t phase = e.value[1] & 0xFFu;
            uint32_t player = e.value[1] >> 8;
            CHECK(phase == seen % PHASE_COUNT);
            CHECK(player == (seen / PHASE_COUNT) % 2u);
            CHECK(e.value[0] == seen / PHASE_COUNT + 1u);
            seen++;
        }
    }
    CHECK(seen == 2u * PHASE_COUNT);
    PASS("a_full_turn_walks_the_phases_in_order_for_alternating_players");
}

static void test_ending_the_turn_from_main_one_skips_battle_and_main_two(void)
{
    static const uint8_t answers[] = {TURN_ANSWER_END_TURN};
    TurnResult r;
    uint32_t i;
    uint32_t phases[PHASE_COUNT] = {0u};
    CHECK(turn_play(5u, 1u, answers, 1u, &ca, &r) == TURN_OK);
    for (i = 0u; i < journal_count(&ca.journal); i++) {
        JournalEvent e;
        CHECK(journal_get(&ca.journal, i, &e) == JOURNAL_OK);
        if (e.kind == TURN_EVENT_PHASE) {
            phases[e.value[1] & 0xFFu]++;
        }
    }
    CHECK(phases[PHASE_DRAW] == 1u && phases[PHASE_MAIN1] == 1u && phases[PHASE_END] == 1u);
    CHECK(phases[PHASE_BATTLE] == 0u && phases[PHASE_MAIN2] == 0u);
    PASS("ending_the_turn_from_main_one_skips_battle_and_main_two");
}

static void test_different_answers_or_seeds_change_the_journal(void)
{
    static const uint8_t a1[] = {TURN_ANSWER_NEXT, TURN_ANSWER_NEXT};
    static const uint8_t a2[] = {TURN_ANSWER_END_TURN};
    TurnResult r1, r2, r3;
    CHECK(turn_play(9u, 1u, a1, 2u, &ca, &r1) == TURN_OK);
    CHECK(turn_play(9u, 1u, a2, 1u, &cb, &r2) == TURN_OK);
    CHECK(r1.digest != r2.digest && r1.events != r2.events);
    CHECK(turn_play(10u, 1u, a1, 2u, &cb, &r3) == TURN_OK);
    CHECK(r1.events == r3.events && r1.digest != r3.digest);     /* only the recorded draw differs */
    PASS("different_answers_or_seeds_change_the_journal");
}

static void test_missing_answers_default_to_ending_the_turn(void)
{
    static const uint8_t one[] = {TURN_ANSWER_END_TURN};
    TurnResult r1, r2;
    CHECK(turn_play(3u, 2u, NULL, 0u, &ca, &r1) == TURN_OK);
    CHECK(turn_play(3u, 2u, one, 1u, &cb, &r2) == TURN_OK);
    CHECK(r1.digest == r2.digest);
    PASS("missing_answers_default_to_ending_the_turn");
}

static void test_bad_arguments_and_bad_answers_are_refused(void)
{
    static const uint8_t bad[] = {9u};
    TurnResult r;
    TurnState ts;
    CHECK(turn_play(1u, 1u, NULL, 0u, NULL, &r) == TURN_INVALID_ARGUMENT);
    CHECK(turn_play(1u, 1u, NULL, 0u, &ca, NULL) == TURN_INVALID_ARGUMENT);
    CHECK(turn_play(1u, 0u, NULL, 0u, &ca, &r) == TURN_INVALID_ARGUMENT);
    CHECK(turn_play(1u, 101u, NULL, 0u, &ca, &r) == TURN_INVALID_ARGUMENT);
    CHECK(turn_play(1u, 1u, NULL, 3u, &ca, &r) == TURN_INVALID_ARGUMENT);
    CHECK(turn_play(1u, 1u, bad, 1u, &ca, &r) == TURN_INVALID_ARGUMENT);
    turn_state_init(NULL, 1u);
    turn_state_init(&ts, 4u);
    CHECK(ts.turn == 1u && ts.player == 0u && ts.phase == PHASE_DRAW && ts.max_turns == 4u);
    CHECK(turn_digest(NULL) == 0u);
    CHECK(turn_rule(NULL, NULL) == STEP_FAULT);
    PASS("bad_arguments_and_bad_answers_are_refused");
}

static void test_a_corrupt_turn_state_is_a_fault_that_leaves_the_journal_alone(void)
{
    TurnState ts;
    DuelRng rng;
    AdvanceReport rep;
    core_init(&ca);
    CHECK(rng_init(&rng, 1u) == RNG_OK);
    turn_state_init(&ts, 2u);
    ts.phase = PHASE_COUNT;
    CHECK(duel_advance(&ca, &rng, turn_rule, &ts, 5u, &rep) == ADVANCE_FAULT);
    CHECK(journal_count(&ca.journal) == 0u && rep.steps == 0u);
    ts.phase = PHASE_DRAW;
    ts.player = 2u;
    CHECK(duel_advance(&ca, &rng, turn_rule, &ts, 5u, &rep) == ADVANCE_FAULT && journal_count(&ca.journal) == 0u);
    PASS("a_corrupt_turn_state_is_a_fault_that_leaves_the_journal_alone");
}

int main(void)
{
    test_the_same_seed_and_answers_give_the_same_turn_twice();
    test_a_full_turn_walks_the_phases_in_order_for_alternating_players();
    test_ending_the_turn_from_main_one_skips_battle_and_main_two();
    test_different_answers_or_seeds_change_the_journal();
    test_missing_answers_default_to_ending_the_turn();
    test_bad_arguments_and_bad_answers_are_refused();
    test_a_corrupt_turn_state_is_a_fault_that_leaves_the_journal_alone();
    return 0;
}
