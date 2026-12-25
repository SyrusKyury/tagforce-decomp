#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_fusion.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static Procedure recipe(void)
{
    Procedure p;
    memset(&p, 0, sizeof p);
    p.key = 1u;
    p.method = (uint8_t)PROC_FUSION;
    p.origin = (uint8_t)PROC_BY_EFFECT;
    p.responsible_effect = 9u;
    p.slot_count = 2u;
    p.slot[0] = (MaterialSlot){1u, 1u, 0u, (uint8_t)PROC_TO_GRAVEYARD};
    p.slot[1] = (MaterialSlot){1u, 0u, 500u, (uint8_t)PROC_TO_GRAVEYARD};
    return p;
}

static MaterialCandidate cand(uint32_t inst, uint32_t def, uint8_t loc)
{
    MaterialCandidate c = {inst, def, loc, 0u, 0u, 4u, 0u, 0u};
    return c;
}

static FusionInput input(void)
{
    FusionInput i = {0u, ORD_PHASE_MAIN1, 0u, 1u, 0u, 10000u};
    return i;
}

static const SlotConstraint ANY2[2] = {{MAT_LOC_ALL, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u}, {MAT_LOC_ALL, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u}};

static void test_a_fusion_with_hand_and_field_materials(void)
{
    Procedure p = recipe();
    MaterialCandidate c[3] = {cand(1u, 500u, 1u), cand(2u, 600u, 2u), cand(3u, 700u, 1u)};   /* 500 in hand, 600 on field, 700 in hand */
    FusionInput in = input();
    FusionPlan plan;
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, c, 3u, &in, &plan) == FUSION_ALLOWED);
    CHECK(plan.window == WINDOW_FUSION && plan.formal == 1u && plan.count == 2u);
    CHECK(c[plan.chosen[1]].definition == 500u && c[plan.chosen[0]].instance != c[plan.chosen[1]].instance);
    PASS("a_fusion_finds_its_materials_and_reports_the_fusion_window_with_formal_set");
}

static void test_room_counts_the_field_materials_that_leave(void)
{
    Procedure p = recipe();
    MaterialCandidate hand[2] = {cand(1u, 500u, 1u), cand(2u, 600u, 1u)};
    MaterialCandidate field[2] = {cand(1u, 500u, 1u), cand(2u, 600u, 2u)};
    FusionInput in = input();
    FusionPlan plan;
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, hand, 2u, &in, &plan) == FUSION_NO_ZONE_SPACE && plan.window == 0u && plan.formal == 0u);
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, field, 2u, &in, &plan) == FUSION_ALLOWED);          /* a field material frees its slot */
    in.free_slots = 1u;
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, hand, 2u, &in, &plan) == FUSION_ALLOWED);
    PASS("room_in_the_monster_zone_counts_the_field_materials_that_leave");
}

static void test_no_solution_is_not_search_exhausted(void)
{
    Procedure p = recipe();
    MaterialCandidate c[SOLVER_MAX_CANDIDATES];
    FusionInput in = input();
    FusionPlan plan;
    for (uint32_t i = 0u; i < SOLVER_MAX_CANDIDATES; i++) {
        c[i] = cand(i + 1u, 600u, 1u);                                                       /* nobody is definition 500 */
    }
    in.free_slots = 3u;
    in.search_budget = 1000000u;
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, c, SOLVER_MAX_CANDIDATES, &in, &plan) == FUSION_NO_SOLUTION);
    in.search_budget = 4u;
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, c, SOLVER_MAX_CANDIDATES, &in, &plan) == FUSION_SEARCH_EXHAUSTED && plan.window == 0u);
    PASS("a_complete_search_without_materials_differs_from_a_search_cut_by_its_budget");
}

static void test_timing_target_and_method(void)
{
    Procedure p = recipe(), sp = recipe();
    MaterialCandidate c[2] = {cand(1u, 500u, 1u), cand(2u, 600u, 1u)};
    FusionInput in = input();
    FusionPlan plan;
    in.free_slots = 2u;
    in.player = 1u;
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, c, 2u, &in, &plan) == FUSION_NOT_YOUR_TURN);
    in = input();
    in.free_slots = 2u;
    in.phase = ORD_PHASE_BATTLE;
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, c, 2u, &in, &plan) == FUSION_NOT_MAIN_PHASE);
    in = input();
    in.free_slots = 2u;
    in.fusion_monster_in_extra = 0u;
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, c, 2u, &in, &plan) == FUSION_TARGET_NOT_IN_EXTRA);
    in = input();
    in.free_slots = 2u;
    sp.method = (uint8_t)PROC_SPECIAL;                                                       /* a Fusion type alone is not a Fusion Summon */
    CHECK(fusion_plan(&sp, ANY2, NULL, 0u, c, 2u, &in, &plan) == FUSION_WRONG_METHOD && plan.formal == 0u);
    PASS("only_the_own_turn_in_a_main_phase_with_the_target_in_the_extra_deck_and_the_fusion_method_qualifies");
}

static void test_group_rules_and_arguments(void)
{
    Procedure p = recipe();
    MaterialCandidate c[3] = {cand(1u, 500u, 1u), cand(2u, 600u, 1u), cand(3u, 700u, 1u)};
    GroupRule lv = {MAT_LEVEL_SUM_AT_LEAST, 9u};
    FusionInput in = input();
    FusionPlan plan;
    in.free_slots = 2u;
    CHECK(fusion_plan(&p, ANY2, &lv, 1u, c, 3u, &in, &plan) == FUSION_NO_SOLUTION);          /* 4 + 4 < 9 */
    lv.param = 8u;
    CHECK(fusion_plan(&p, ANY2, &lv, 1u, c, 3u, &in, &plan) == FUSION_ALLOWED);
    CHECK(fusion_plan(NULL, ANY2, NULL, 0u, c, 3u, &in, &plan) == FUSION_INVALID_ARGUMENT && fusion_plan(&p, NULL, NULL, 0u, c, 3u, &in, &plan) == FUSION_INVALID_ARGUMENT);
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, NULL, 3u, &in, &plan) == FUSION_INVALID_ARGUMENT && fusion_plan(&p, ANY2, NULL, 0u, c, 3u, NULL, &plan) == FUSION_INVALID_ARGUMENT);
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, c, 3u, &in, NULL) == FUSION_INVALID_ARGUMENT);
    in.search_budget = 0u;
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, c, 3u, &in, &plan) == FUSION_INVALID_ARGUMENT && plan.verdict == FUSION_INVALID_ARGUMENT);
    in = input();
    in.free_slots = 9u;
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, c, 3u, &in, &plan) == FUSION_INVALID_ARGUMENT);
    in = input();
    in.free_slots = 2u;
    CHECK(fusion_plan(&p, ANY2, NULL, 0u, c, 0u, &in, &plan) == FUSION_INVALID_ARGUMENT);     /* the solver refuses no candidates */
    PASS("group_rules_apply_to_the_whole_set_and_bad_input_is_an_invalid_argument");
}

int main(void)
{
    test_a_fusion_with_hand_and_field_materials();
    test_room_counts_the_field_materials_that_leave();
    test_no_solution_is_not_search_exhausted();
    test_timing_target_and_method();
    test_group_rules_and_arguments();
    return 0;
}
