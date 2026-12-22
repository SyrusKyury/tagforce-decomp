#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_ordinary.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static OrdinaryState main_phase(uint8_t tp)
{
    OrdinaryState s;
    ordinary_new_turn(&s, tp);
    s.phase = ORD_PHASE_MAIN1;
    return s;
}

static void test_tributes_follow_the_level(void)
{
    CHECK(ordinary_tributes_required(1u) == 0u && ordinary_tributes_required(4u) == 0u);
    CHECK(ordinary_tributes_required(5u) == 1u && ordinary_tributes_required(6u) == 1u);
    CHECK(ordinary_tributes_required(7u) == 2u && ordinary_tributes_required(12u) == 2u);
    PASS("tributes_required_follow_the_level_bands");
}

static void test_allowed_summon_reports_its_own_window(void)
{
    OrdinaryState s = main_phase(0u);
    OrdinaryDecision d;
    CHECK(ordinary_check(&s, 0u, 4u, 0u, 3u, &d) == ORD_ALLOWED && d.window == WINDOW_ORDINARY && d.tributes_required == 0u);
    CHECK(ordinary_check(&s, 0u, 6u, 1u, 0u, &d) == ORD_ALLOWED);                          /* the tribute frees the slot */
    CHECK(ordinary_check(&s, 0u, 8u, 2u, 0u, &d) == ORD_ALLOWED && d.tributes_required == 2u);
    CHECK(WINDOW_ORDINARY != WINDOW_SPECIAL && WINDOW_SPECIAL != WINDOW_CONTACT && WINDOW_CONTACT != WINDOW_FUSION && WINDOW_ORDINARY != WINDOW_FUSION);
    PASS("an_allowed_ordinary_summon_reports_the_ordinary_window_distinct_from_the_other_routes");
}

static void test_turn_phase_and_once_per_turn(void)
{
    OrdinaryState s = main_phase(0u);
    OrdinaryDecision d;
    CHECK(ordinary_check(&s, 1u, 4u, 0u, 3u, &d) == ORD_NOT_YOUR_TURN && d.window == 0u);
    s.phase = ORD_PHASE_BATTLE;
    CHECK(ordinary_check(&s, 0u, 4u, 0u, 3u, &d) == ORD_NOT_MAIN_PHASE);
    s.phase = ORD_PHASE_MAIN2;
    CHECK(ordinary_commit(&s, 0u, 4u, 0u, 3u, &d) == ORD_ALLOWED && s.used[0] == 1u);
    CHECK(ordinary_check(&s, 0u, 4u, 0u, 3u, &d) == ORD_ALREADY_USED);
    ordinary_new_turn(&s, 1u);
    s.phase = ORD_PHASE_MAIN1;
    CHECK(s.used[0] == 0u && s.used[1] == 0u && ordinary_check(&s, 1u, 4u, 0u, 3u, &d) == ORD_ALLOWED);
    PASS("only_the_turn_player_in_a_main_phase_once_per_turn_and_a_new_turn_resets_it");
}

static void test_tribute_count_and_zone_space(void)
{
    OrdinaryState s = main_phase(0u);
    OrdinaryDecision d;
    CHECK(ordinary_check(&s, 0u, 6u, 0u, 3u, &d) == ORD_WRONG_TRIBUTE_COUNT && d.tributes_required == 1u);
    CHECK(ordinary_check(&s, 0u, 6u, 2u, 3u, &d) == ORD_WRONG_TRIBUTE_COUNT);
    CHECK(ordinary_check(&s, 0u, 4u, 1u, 3u, &d) == ORD_WRONG_TRIBUTE_COUNT);
    CHECK(ordinary_check(&s, 0u, 4u, 0u, 0u, &d) == ORD_NO_ZONE_SPACE);
    PASS("the_tribute_count_must_match_exactly_and_a_full_zone_needs_a_tribute");
}

static void test_a_refused_commit_changes_nothing_and_bad_input_is_invalid(void)
{
    OrdinaryState s = main_phase(0u), before;
    OrdinaryDecision d;
    s.phase = ORD_PHASE_END;
    before = s;
    CHECK(ordinary_commit(&s, 0u, 4u, 0u, 3u, &d) == ORD_NOT_MAIN_PHASE && memcmp(&s, &before, sizeof s) == 0);
    s = main_phase(0u);
    CHECK(ordinary_check(NULL, 0u, 4u, 0u, 3u, &d) == ORD_INVALID_ARGUMENT && ordinary_check(&s, 0u, 4u, 0u, 3u, NULL) == ORD_INVALID_ARGUMENT);
    CHECK(ordinary_check(&s, 2u, 4u, 0u, 3u, &d) == ORD_INVALID_ARGUMENT && ordinary_check(&s, 0u, 0u, 0u, 3u, &d) == ORD_INVALID_ARGUMENT);
    CHECK(ordinary_check(&s, 0u, 13u, 0u, 3u, &d) == ORD_INVALID_ARGUMENT && ordinary_check(&s, 0u, 4u, 0u, 6u, &d) == ORD_INVALID_ARGUMENT);
    CHECK(ordinary_check(&s, 0u, 4u, 6u, 3u, &d) == ORD_INVALID_ARGUMENT && d.verdict == ORD_INVALID_ARGUMENT);
    ordinary_new_turn(NULL, 0u);
    ordinary_new_turn(&s, 5u);
    CHECK(s.phase == ORD_PHASE_MAIN1);
    PASS("a_refused_commit_leaves_the_state_alone_and_bad_input_is_an_invalid_argument");
}

int main(void)
{
    test_tributes_follow_the_level();
    test_allowed_summon_reports_its_own_window();
    test_turn_phase_and_once_per_turn();
    test_tribute_count_and_zone_space();
    test_a_refused_commit_changes_nothing_and_bad_input_is_invalid();
    return 0;
}
