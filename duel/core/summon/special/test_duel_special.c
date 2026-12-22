#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_special.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static Procedure proc(ProcMethod m, uint8_t slots)
{
    Procedure p;
    memset(&p, 0, sizeof p);
    p.key = 1u;
    p.method = (uint8_t)m;
    p.origin = (uint8_t)PROC_DIRECT;
    p.slot_count = slots;
    for (uint8_t i = 0u; i < slots; i++) {
        p.slot[i] = (MaterialSlot){1u, 1u, 0u, (uint8_t)PROC_TO_GRAVEYARD};
    }
    return p;
}

static SpecialInput input(uint32_t chosen, uint32_t on_field, uint32_t free_slots)
{
    SpecialInput i = {0u, ORD_PHASE_MAIN1, 0u, chosen, on_field, free_slots};
    return i;
}

static void test_each_route_reports_its_own_window(void)
{
    Procedure sp = proc(PROC_SPECIAL, 1u), ct = proc(PROC_CONTACT, 2u);
    SpecialInput a = input(1u, 0u, 2u), b = input(2u, 2u, 0u);
    SpecialDecision d;
    CHECK(special_check(&sp, &a, &d) == SPECIAL_ALLOWED && d.window == WINDOW_SPECIAL && d.materials_required == 1u);
    CHECK(special_check(&ct, &b, &d) == SPECIAL_ALLOWED && d.window == WINDOW_CONTACT && d.materials_required == 2u);
    CHECK(d.window != WINDOW_ORDINARY && d.window != WINDOW_FUSION);
    PASS("special_and_contact_each_report_their_own_window_never_the_ordinary_one");
}

static void test_contact_needs_every_material_on_the_field_special_does_not(void)
{
    Procedure sp = proc(PROC_SPECIAL, 2u), ct = proc(PROC_CONTACT, 2u);
    SpecialInput in = input(2u, 1u, 3u);
    SpecialDecision d;
    CHECK(special_check(&ct, &in, &d) == SPECIAL_MATERIALS_NOT_ON_FIELD && d.window == 0u);
    CHECK(special_check(&sp, &in, &d) == SPECIAL_ALLOWED);                                    /* materials may come from elsewhere */
    PASS("a_contact_summon_needs_all_materials_on_the_field_while_a_special_one_does_not");
}

static void test_zone_space_counts_the_contact_materials_that_leave(void)
{
    Procedure sp = proc(PROC_SPECIAL, 1u), ct = proc(PROC_CONTACT, 1u);
    SpecialInput in = input(1u, 1u, 0u);
    SpecialDecision d;
    CHECK(special_check(&ct, &in, &d) == SPECIAL_ALLOWED);                                    /* the leaving material frees a slot */
    CHECK(special_check(&sp, &in, &d) == SPECIAL_NO_ZONE_SPACE);                              /* a special summon does not free one */
    PASS("a_contact_material_leaving_the_field_makes_room_a_special_summon_needs_free_space");
}

static void test_no_once_per_turn_cap_and_turn_phase_rules(void)
{
    Procedure sp = proc(PROC_SPECIAL, 1u);
    SpecialInput in = input(1u, 0u, 3u);
    SpecialDecision d;
    CHECK(special_check(&sp, &in, &d) == SPECIAL_ALLOWED && special_check(&sp, &in, &d) == SPECIAL_ALLOWED);   /* no flag consumed */
    in.player = 1u;
    CHECK(special_check(&sp, &in, &d) == SPECIAL_NOT_YOUR_TURN);
    in.player = 0u;
    in.phase = ORD_PHASE_BATTLE;
    CHECK(special_check(&sp, &in, &d) == SPECIAL_NOT_MAIN_PHASE);
    in.phase = ORD_PHASE_MAIN2;
    CHECK(special_check(&sp, &in, &d) == SPECIAL_ALLOWED);
    PASS("the_special_check_consumes_no_per_turn_flag_and_needs_the_own_turn_and_a_main_phase");
}

static void test_material_count_method_and_arguments(void)
{
    Procedure sp = proc(PROC_SPECIAL, 2u), ord = proc(PROC_ORDINARY, 1u), fus = proc(PROC_FUSION, 2u);
    SpecialInput in = input(1u, 0u, 3u);
    SpecialDecision d;
    CHECK(special_check(&sp, &in, &d) == SPECIAL_WRONG_MATERIAL_COUNT && d.materials_required == 2u);
    in = input(1u, 0u, 3u);
    CHECK(special_check(&ord, &in, &d) == SPECIAL_WRONG_METHOD && special_check(&fus, &in, &d) == SPECIAL_WRONG_METHOD);
    CHECK(special_check(NULL, &in, &d) == SPECIAL_INVALID_ARGUMENT && special_check(&sp, NULL, &d) == SPECIAL_INVALID_ARGUMENT);
    CHECK(special_check(&sp, &in, NULL) == SPECIAL_INVALID_ARGUMENT);
    in = input(1u, 2u, 3u);                                                                   /* more on the field than chosen */
    CHECK(special_check(&sp, &in, &d) == SPECIAL_INVALID_ARGUMENT && d.verdict == SPECIAL_INVALID_ARGUMENT);
    in = input(1u, 0u, 9u);
    CHECK(special_check(&sp, &in, &d) == SPECIAL_INVALID_ARGUMENT);
    in = input(99u, 0u, 3u);
    CHECK(special_check(&sp, &in, &d) == SPECIAL_INVALID_ARGUMENT);
    in = input(2u, 0u, 3u);
    in.turn_player = 2u;
    CHECK(special_check(&sp, &in, &d) == SPECIAL_INVALID_ARGUMENT);
    PASS("the_material_count_must_match_other_methods_are_refused_and_bad_input_is_invalid");
}

int main(void)
{
    test_each_route_reports_its_own_window();
    test_contact_needs_every_material_on_the_field_special_does_not();
    test_zone_space_counts_the_contact_materials_that_leave();
    test_no_once_per_turn_cap_and_turn_phase_rules();
    test_material_count_method_and_arguments();
    return 0;
}
