#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_materials.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static MaterialCandidate cand(uint32_t inst, uint32_t def, uint8_t loc, uint8_t ctl, uint8_t race, uint8_t level)
{
    MaterialCandidate c = {inst, def, loc, ctl, race, level, 0u, 0u};
    return c;
}

static const MaterialSlot FLEX = {1u, 1u, 0u, (uint8_t)PROC_TO_GRAVEYARD};
static const MaterialSlot FIXED = {1u, 0u, 777u, (uint8_t)PROC_TO_GRAVEYARD};

static void test_slot_matcher_and_location(void)
{
    SlotConstraint k = {MAT_LOC_HAND | MAT_LOC_MONSTER, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
    CHECK(material_accepts(&FLEX, &k, &(MaterialCandidate){1u, 5u, 1u, 0u, 0u, 4u, 0u, 0u}, 0u) == MAT_OK);
    CHECK(material_accepts(&FLEX, &k, &(MaterialCandidate){1u, 5u, 2u, 0u, 0u, 4u, 0u, 0u}, 0u) == MAT_OK);
    CHECK(material_accepts(&FLEX, &k, &(MaterialCandidate){1u, 5u, 5u, 0u, 0u, 4u, 0u, 0u}, 0u) == MAT_REJECTED);        /* graveyard not allowed */
    CHECK(material_accepts(&FIXED, &k, &(MaterialCandidate){1u, 5u, 1u, 0u, 0u, 4u, 0u, 0u}, 0u) == MAT_REJECTED);       /* wrong definition */
    CHECK(material_accepts(&FIXED, &k, &(MaterialCandidate){1u, 777u, 1u, 0u, 0u, 4u, 0u, 0u}, 0u) == MAT_OK);
    PASS("a_flexible_slot_takes_any_card_a_constrained_one_only_its_definition_and_the_location_mask_applies");
}

static void test_level_race_and_owner(void)
{
    SlotConstraint k = {MAT_LOC_ALL, 3u, 6u, 2u, 1u, 0u, 0u, 0u, 0u};
    MaterialCandidate ok = cand(1u, 5u, 2u, 0u, 2u, 4u);
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_OK);
    CHECK(material_accepts(&FLEX, &k, &ok, 1u) == MAT_REJECTED);                            /* own_only: controlled by player 0 */
    ok.level = 2u;
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_REJECTED);
    ok.level = 7u;
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_REJECTED);
    ok.level = 6u;
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_OK);                                   /* bounds are inclusive */
    ok.race = 3u;
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_REJECTED);
    k.level_max = 0u;
    ok.race = 2u;
    ok.level = 12u;
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_OK);                                   /* no upper bound */
    k.attribute = 5u;
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_REJECTED);
    ok.attribute = 5u;
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_OK);
    ok.archetypes = 5u;
    k.archetypes = 2u;
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_REJECTED);
    k.archetypes = 6u;
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_OK);                                   /* one in common is enough */
    k.races = 1u << 2 | 1u << 24;                                                            /* one of several is enough */
    k.race = 0u;
    k.attribute = 0u;
    k.attributes = (uint8_t)(1u << 5 | 1u << 7);
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_OK);
    ok.race = 24u;
    ok.attribute = 7u;
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_OK);
    ok.race = 3u;
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_REJECTED);
    ok.race = 24u;
    ok.attribute = 1u;
    CHECK(material_accepts(&FLEX, &k, &ok, 0u) == MAT_REJECTED);
    PASS("level_range_race_and_ownership_are_checked_with_inclusive_bounds");
}

static void test_invalid_input_is_not_a_silent_no(void)
{
    SlotConstraint k = {MAT_LOC_ALL, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u}, none = {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
                   inverted = {MAT_LOC_ALL, 5u, 3u, 0u, 0u, 0u, 0u, 0u, 0u};
    MaterialCandidate c = cand(1u, 5u, 2u, 0u, 0u, 4u), z = cand(0u, 5u, 2u, 0u, 0u, 4u);
    MaterialSlot empty = {0u, 1u, 0u, (uint8_t)PROC_KEEP};
    CHECK(material_accepts(NULL, &k, &c, 0u) == MAT_INVALID_ARGUMENT && material_accepts(&FLEX, NULL, &c, 0u) == MAT_INVALID_ARGUMENT);
    CHECK(material_accepts(&FLEX, &k, NULL, 0u) == MAT_INVALID_ARGUMENT && material_accepts(&FLEX, &k, &c, 2u) == MAT_INVALID_ARGUMENT);
    CHECK(material_accepts(&FLEX, &none, &c, 0u) == MAT_INVALID_ARGUMENT);                   /* a slot that accepts nothing is an error */
    CHECK(material_accepts(&FLEX, &inverted, &c, 0u) == MAT_INVALID_ARGUMENT);
    CHECK(material_accepts(&FLEX, &k, &z, 0u) == MAT_INVALID_ARGUMENT);
    CHECK(material_accepts(&empty, &k, &c, 0u) == MAT_INVALID_ARGUMENT);
    c.location = 9u;
    CHECK(material_accepts(&FLEX, &k, &c, 0u) == MAT_INVALID_ARGUMENT);
    PASS("invalid_candidates_constraints_and_slots_are_errors_not_a_silent_rejection");
}

static void test_group_rules(void)
{
    GroupRule same = {MAT_ALL_SAME_RACE, 0u}, lv = {MAT_LEVEL_SUM_AT_LEAST, 8u}, dist = {MAT_DISTINCT_DEFINITIONS, 0u};
    MaterialCandidate a = cand(1u, 10u, 2u, 0u, 2u, 4u), b = cand(2u, 11u, 2u, 0u, 2u, 4u), c = cand(3u, 10u, 2u, 0u, 3u, 3u);
    MaterialCandidate pair[2], trio[3];
    pair[0] = a;
    pair[1] = b;
    CHECK(group_check(&same, 1u, pair, 2u) == MAT_OK && group_check(&lv, 1u, pair, 2u) == MAT_OK && group_check(&dist, 1u, pair, 2u) == MAT_OK);
    pair[1] = c;
    CHECK(group_check(&same, 1u, pair, 2u) == MAT_REJECTED);                                 /* races differ */
    CHECK(group_check(&lv, 1u, pair, 2u) == MAT_REJECTED);                                   /* 4 + 3 < 8 */
    CHECK(group_check(&dist, 1u, pair, 2u) == MAT_REJECTED);                                 /* same definition 10 */
    trio[0] = a;
    trio[1] = b;
    trio[2] = cand(4u, 12u, 2u, 0u, 2u, 1u);
    GroupRule all[3] = {same, lv, dist};
    CHECK(group_check(all, 3u, trio, 3u) == MAT_OK);
    CHECK(group_check(NULL, 0u, trio, 3u) == MAT_OK);                                        /* no rules: any distinct set */
    PASS("group_rules_same_race_level_sum_and_distinct_definitions_accept_and_reject_correctly");
}

static void test_the_same_instance_never_passes_twice(void)
{
    MaterialCandidate twice[2];
    twice[0] = cand(1u, 10u, 2u, 0u, 2u, 4u);
    twice[1] = twice[0];
    CHECK(group_check(NULL, 0u, twice, 2u) == MAT_REJECTED);
    CHECK(group_check(NULL, 0u, twice, 1u) == MAT_OK);
    PASS("one_physical_card_named_twice_is_rejected_before_any_rule_runs");
}

static void test_group_arguments(void)
{
    GroupRule r = {MAT_ALL_SAME_RACE, 0u}, bad = {(GroupRuleKind)9, 0u};
    MaterialCandidate big[MAT_MAX_GROUP + 1u], z = cand(0u, 1u, 0u, 0u, 0u, 1u), one = cand(1u, 1u, 0u, 0u, 0u, 1u);
    for (uint32_t i = 0u; i < MAT_MAX_GROUP + 1u; i++) {
        big[i] = cand(i + 1u, 1u, 0u, 0u, 0u, 1u);
    }
    CHECK(group_check(&r, 1u, NULL, 1u) == MAT_INVALID_ARGUMENT && group_check(&r, 1u, &one, 0u) == MAT_INVALID_ARGUMENT);
    CHECK(group_check(&r, 1u, big, MAT_MAX_GROUP + 1u) == MAT_INVALID_ARGUMENT);
    CHECK(group_check(NULL, 1u, &one, 1u) == MAT_INVALID_ARGUMENT);
    CHECK(group_check(&r, 1u, &z, 1u) == MAT_INVALID_ARGUMENT);
    CHECK(group_check(&bad, 1u, &one, 1u) == MAT_INVALID_ARGUMENT);
    CHECK(group_check(&r, 1u, big, MAT_MAX_GROUP) == MAT_OK);
    PASS("bad_group_input_is_an_error_and_the_group_size_is_bounded");
}

static void test_from_field_rule(void)
{
    MaterialCandidate set[2] = {cand(1u, 5u, 1u, 0u, 0u, 4u), cand(2u, 6u, 1u, 0u, 0u, 4u)};
    GroupRule one = {MAT_FROM_FIELD_AT_LEAST, 1u};
    CHECK(group_check(&one, 1u, set, 2u) == MAT_REJECTED);
    set[1].location = 2u;
    CHECK(group_check(&one, 1u, set, 2u) == MAT_OK);
    PASS("a_set_that_must_make_room_needs_a_card_from_the_monster_zone");
}

int main(void)
{
    test_slot_matcher_and_location();
    test_level_race_and_owner();
    test_invalid_input_is_not_a_silent_no();
    test_group_rules();
    test_the_same_instance_never_passes_twice();
    test_group_arguments();
    test_from_field_rule();
    return 0;
}
