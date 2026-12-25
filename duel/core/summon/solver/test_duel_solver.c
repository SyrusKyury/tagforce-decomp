#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_solver.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static MaterialCandidate cand(uint32_t inst, uint32_t def, uint8_t race, uint8_t level)
{
    MaterialCandidate c = {inst, def, 2u, 0u, race, level, 0u, 0u};
    return c;
}

static SlotConstraint anywhere(void)
{
    SlotConstraint k = {MAT_LOC_ALL, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
    return k;
}

static Procedure two_slots(void)
{
    Procedure p;
    memset(&p, 0, sizeof p);
    p.key = 1u;
    p.method = (uint8_t)PROC_FUSION;
    p.origin = (uint8_t)PROC_DIRECT;
    p.slot_count = 2u;
    p.slot[0] = (MaterialSlot){1u, 1u, 0u, (uint8_t)PROC_TO_GRAVEYARD};        /* flexible first */
    p.slot[1] = (MaterialSlot){1u, 0u, 500u, (uint8_t)PROC_TO_GRAVEYARD};      /* constrained second */
    return p;
}

static void test_t09_flexible_slot_must_not_steal_the_constrained_card(void)
{
    Procedure p = two_slots();
    SlotConstraint k[2] = {anywhere(), anywhere()};
    MaterialCandidate c[2] = {cand(1u, 500u, 0u, 4u), cand(2u, 600u, 0u, 4u)};   /* card 1 fits both slots, card 2 only the flexible one */
    SolveResult r;
    CHECK(solver_solve(&p, k, NULL, 0u, c, 2u, 0u, NULL, 0u, 1000u, &r) == SOLVER_OK);
    CHECK(r.outcome == SOLVE_SOLVED && r.count == 2u && r.chosen[0] == 1u && r.chosen[1] == 0u);
    CHECK(c[r.chosen[0]].instance != c[r.chosen[1]].instance);
    PASS("t09_the_flexible_slot_gives_way_so_the_constrained_slot_gets_its_only_card");
}

static void test_never_the_same_instance_twice(void)
{
    Procedure p = two_slots();
    SlotConstraint k[2] = {anywhere(), anywhere()};
    MaterialCandidate c[1] = {cand(1u, 500u, 0u, 4u)};                              /* one card cannot fill both */
    SolveResult r;
    CHECK(solver_solve(&p, k, NULL, 0u, c, 1u, 0u, NULL, 0u, 1000u, &r) == SOLVER_OK && r.outcome == SOLVE_NO_SOLUTION);
    PASS("one_physical_card_never_fills_two_positions");
}

static void test_count_slots_choose_combinations_and_group_rules_filter(void)
{
    Procedure p;
    SlotConstraint k[1] = {anywhere()};
    GroupRule rule = {MAT_LEVEL_SUM_AT_LEAST, 10u};
    MaterialCandidate c[4] = {cand(1u, 1u, 0u, 3u), cand(2u, 2u, 0u, 4u), cand(3u, 3u, 0u, 5u), cand(4u, 4u, 0u, 6u)};
    SolveResult r;
    memset(&p, 0, sizeof p);
    p.key = 2u;
    p.method = (uint8_t)PROC_SPECIAL;
    p.origin = (uint8_t)PROC_DIRECT;
    p.slot_count = 1u;
    p.slot[0] = (MaterialSlot){2u, 1u, 0u, (uint8_t)PROC_TO_GRAVEYARD};
    CHECK(solver_solve(&p, k, &rule, 1u, c, 4u, 0u, NULL, 0u, 1000u, &r) == SOLVER_OK && r.outcome == SOLVE_SOLVED);
    CHECK(r.count == 2u && r.chosen[0] == 1u && r.chosen[1] == 3u);                 /* first pair by index with level sum >= 10: 4 + 6 */
    rule.param = 12u;
    CHECK(solver_solve(&p, k, &rule, 1u, c, 4u, 0u, NULL, 0u, 1000u, &r) == SOLVER_OK && r.outcome == SOLVE_NO_SOLUTION);   /* max pair is 11 */
    PASS("a_slot_with_a_count_picks_combinations_and_group_rules_decide_the_whole_set");
}

static void test_no_solution_is_not_budget_exhaustion(void)
{
    Procedure p = two_slots();
    SlotConstraint k[2] = {anywhere(), anywhere()};
    MaterialCandidate c[SOLVER_MAX_CANDIDATES];
    SolveResult r;
    for (uint32_t i = 0u; i < SOLVER_MAX_CANDIDATES; i++) {
        c[i] = cand(i + 1u, 600u, 0u, 4u);                                          /* nobody has definition 500 */
    }
    CHECK(solver_solve(&p, k, NULL, 0u, c, SOLVER_MAX_CANDIDATES, 0u, NULL, 0u, 1000000u, &r) == SOLVER_OK && r.outcome == SOLVE_NO_SOLUTION);
    CHECK(r.nodes > 0u);
    CHECK(solver_solve(&p, k, NULL, 0u, c, SOLVER_MAX_CANDIDATES, 0u, NULL, 0u, 5u, &r) == SOLVER_OK && r.outcome == SOLVE_BUDGET_EXHAUSTED && r.nodes == 5u);
    PASS("a_complete_search_says_no_solution_while_a_cut_search_says_budget_exhausted");
}

static void test_prefix_tells_whether_a_complete_choice_remains(void)
{
    Procedure p = two_slots();
    SlotConstraint k[2] = {anywhere(), anywhere()};
    MaterialCandidate c[3] = {cand(1u, 500u, 0u, 4u), cand(2u, 600u, 0u, 4u), cand(3u, 700u, 0u, 4u)};
    SolveResult r;
    uint32_t good[1] = {1u}, bad[1] = {0u}, illegal[2] = {1u, 1u};
    CHECK(solver_solve(&p, k, NULL, 0u, c, 3u, 0u, good, 1u, 1000u, &r) == SOLVER_OK && r.outcome == SOLVE_SOLVED && r.chosen[0] == 1u && r.chosen[1] == 0u);
    CHECK(solver_solve(&p, k, NULL, 0u, c, 3u, 0u, bad, 1u, 1000u, &r) == SOLVER_OK && r.outcome == SOLVE_NO_SOLUTION);   /* using card 0 up front leaves nothing for slot 2 */
    CHECK(solver_solve(&p, k, NULL, 0u, c, 3u, 0u, illegal, 2u, 1000u, &r) == SOLVER_OK && r.outcome == SOLVE_NO_SOLUTION);   /* same instance twice */
    PASS("a_partial_choice_is_offered_only_if_a_complete_assignment_remains");
}

static void test_result_is_deterministic_and_validated_arguments(void)
{
    Procedure p = two_slots(), big;
    SlotConstraint k[2] = {anywhere(), anywhere()};
    MaterialCandidate c[3] = {cand(1u, 500u, 0u, 4u), cand(2u, 500u, 0u, 4u), cand(3u, 600u, 0u, 4u)};
    SolveResult a, b;
    uint32_t oob[1] = {9u};
    CHECK(solver_solve(&p, k, NULL, 0u, c, 3u, 0u, NULL, 0u, 1000u, &a) == SOLVER_OK && solver_solve(&p, k, NULL, 0u, c, 3u, 0u, NULL, 0u, 1000u, &b) == SOLVER_OK);
    CHECK(memcmp(&a, &b, sizeof a) == 0 && a.outcome == SOLVE_SOLVED);
    CHECK(solver_solve(NULL, k, NULL, 0u, c, 3u, 0u, NULL, 0u, 10u, &a) == SOLVER_INVALID_ARGUMENT && solver_solve(&p, NULL, NULL, 0u, c, 3u, 0u, NULL, 0u, 10u, &a) == SOLVER_INVALID_ARGUMENT);
    CHECK(solver_solve(&p, k, NULL, 0u, NULL, 3u, 0u, NULL, 0u, 10u, &a) == SOLVER_INVALID_ARGUMENT && solver_solve(&p, k, NULL, 0u, c, 0u, 0u, NULL, 0u, 10u, &a) == SOLVER_INVALID_ARGUMENT);
    CHECK(solver_solve(&p, k, NULL, 0u, c, 3u, 2u, NULL, 0u, 10u, &a) == SOLVER_INVALID_ARGUMENT && solver_solve(&p, k, NULL, 0u, c, 3u, 0u, NULL, 0u, 0u, &a) == SOLVER_INVALID_ARGUMENT);
    CHECK(solver_solve(&p, k, NULL, 0u, c, 3u, 0u, NULL, 0u, 1000001u, &a) == SOLVER_INVALID_ARGUMENT && solver_solve(&p, k, NULL, 0u, c, 3u, 0u, NULL, 0u, 10u, NULL) == SOLVER_INVALID_ARGUMENT);
    CHECK(solver_solve(&p, k, NULL, 0u, c, 3u, 0u, oob, 1u, 10u, &a) == SOLVER_INVALID_ARGUMENT);
    CHECK(solver_solve(&p, k, NULL, 1u, c, 3u, 0u, NULL, 0u, 10u, &a) == SOLVER_INVALID_ARGUMENT);
    CHECK(solver_solve(&p, k, NULL, 0u, c, 3u, 0u, NULL, 3u, 10u, &a) == SOLVER_INVALID_ARGUMENT);
    big = p;
    big.slot_count = 2u;
    big.slot[0].count = PROC_MAX_COUNT;
    big.slot[1].count = PROC_MAX_COUNT;                                              /* 10 positions > 8 */
    CHECK(solver_solve(&big, k, NULL, 0u, c, 3u, 0u, NULL, 0u, 10u, &a) == SOLVER_INVALID_ARGUMENT);
    PASS("the_same_input_gives_the_same_answer_and_bad_arguments_are_refused");
}

int main(void)
{
    test_t09_flexible_slot_must_not_steal_the_constrained_card();
    test_never_the_same_instance_twice();
    test_count_slots_choose_combinations_and_group_rules_filter();
    test_no_solution_is_not_budget_exhaustion();
    test_prefix_tells_whether_a_complete_choice_remains();
    test_result_is_deterministic_and_validated_arguments();
    return 0;
}
