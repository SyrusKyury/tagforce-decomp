#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_damage.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static DamageOutcome run(TargetMode mode, int32_t atk, int32_t v)
{
    DamageStepState d;
    DamageOutcome o;
    CHECK(dmg_begin(&d, 0u, 1u, mode) == DMG_OK);
    CHECK(dmg_advance(&d, 0, 0) == DMG_OK);                 /* START -> BEFORE_CALC */
    CHECK(dmg_advance(&d, atk, v) == DMG_OK);               /* -> CALC: values are read here */
    CHECK(dmg_advance(&d, 0, 0) == DMG_OK);                 /* -> AFTER_CALC */
    CHECK(dmg_outcome(&d, &o) == DMG_OK);
    return o;
}

static void test_attack_position_outcomes(void)
{
    DamageOutcome o = run(TARGET_ATTACK, 2000, 1500);
    CHECK(o.target_destroyed == 1u && o.attacker_destroyed == 0u && o.damage == 500u && o.damaged_player == 1u);
    o = run(TARGET_ATTACK, 1500, 2000);
    CHECK(o.attacker_destroyed == 1u && o.target_destroyed == 0u && o.damage == 500u && o.damaged_player == 0u);
    o = run(TARGET_ATTACK, 1800, 1800);
    CHECK(o.attacker_destroyed == 1u && o.target_destroyed == 1u && o.damage == 0u);
    o = run(TARGET_ATTACK, 1, 1);
    CHECK(o.attacker_destroyed == 1u && o.target_destroyed == 1u);
    PASS("attacking_a_monster_in_attack_position_destroys_the_weaker_and_damages_its_controller_ties_destroy_both");
}

static void test_zero_against_zero(void)
{
    DamageOutcome o = run(TARGET_ATTACK, 0, 0);
    CHECK(o.attacker_destroyed == 0u && o.target_destroyed == 0u && o.damage == 0u);
    PASS("zero_attack_against_zero_attack_destroys_nobody");
}

static void test_defense_and_direct_outcomes(void)
{
    DamageOutcome o = run(TARGET_DEFENSE, 2000, 1500);
    CHECK(o.target_destroyed == 1u && o.attacker_destroyed == 0u && o.damage == 0u);
    o = run(TARGET_DEFENSE, 1000, 1500);
    CHECK(o.target_destroyed == 0u && o.attacker_destroyed == 0u && o.damage == 500u && o.damaged_player == 0u);
    o = run(TARGET_DEFENSE, 1500, 1500);
    CHECK(o.target_destroyed == 0u && o.attacker_destroyed == 0u && o.damage == 0u);
    o = run(TARGET_DIRECT, 1800, 0);
    CHECK(o.damage == 1800u && o.damaged_player == 1u && o.target_destroyed == 0u && o.attacker_destroyed == 0u);
    PASS("defense_position_pierces_nothing_and_a_direct_attack_deals_the_attack_value");
}

static void test_t20_atk_changes_before_the_calculation_count_and_after_it_do_not(void)
{
    DamageStepState d;
    DamageOutcome o;
    CHECK(dmg_begin(&d, 0u, 1u, TARGET_ATTACK) == DMG_OK);
    CHECK(dmg_window_open(&d) == 1);                         /* START */
    CHECK(dmg_advance(&d, 0, 0) == DMG_OK && d.step == DS_BEFORE_CALC && dmg_window_open(&d) == 1);
    /* a response during BEFORE_CALC raised ATK from 1800 to 2400: the value read at the calculation is the new one */
    CHECK(dmg_advance(&d, 2400, 2000) == DMG_OK && d.step == DS_CALC && dmg_window_open(&d) == 0);
    CHECK(dmg_outcome(&d, &o) == DMG_BAD_STATE);              /* not before the step is past the calculation */
    CHECK(dmg_advance(&d, 100, 9999) == DMG_OK && d.step == DS_AFTER_CALC && dmg_window_open(&d) == 1);
    CHECK(dmg_outcome(&d, &o) == DMG_OK && o.target_destroyed == 1u && o.damage == 400u);   /* values after the calculation do not matter */
    CHECK(d.frozen_atk == 2400 && d.frozen_value == 2000);
    PASS("t20_an_atk_change_in_an_earlier_window_changes_the_result_and_a_later_one_does_not");
}

static void test_the_step_order_and_the_end(void)
{
    DamageStepState d;
    DamageStep seen[6];
    int n = 0;
    CHECK(dmg_begin(&d, 1u, 0u, TARGET_ATTACK) == DMG_OK);
    seen[n++] = d.step;
    while (d.step != DS_DONE) {
        CHECK(dmg_advance(&d, 1000, 500) == DMG_OK);
        seen[n++] = d.step;
    }
    CHECK(n == 6 && seen[0] == DS_START && seen[1] == DS_BEFORE_CALC && seen[2] == DS_CALC && seen[3] == DS_AFTER_CALC && seen[4] == DS_END && seen[5] == DS_DONE);
    CHECK(dmg_advance(&d, 1, 1) == DMG_BAD_STATE && dmg_window_open(&d) == 0);
    CHECK(d.outcome.damaged_player == 0u);                    /* attacker is player 1, so the target controller is player 0 */
    PASS("the_steps_run_start_before_calc_calc_after_calc_end_done_and_nothing_follows_done");
}

static void test_arguments(void)
{
    DamageStepState d;
    DamageOutcome o;
    CHECK(dmg_begin(NULL, 0u, 1u, TARGET_ATTACK) == DMG_INVALID_ARGUMENT && dmg_begin(&d, 2u, 1u, TARGET_ATTACK) == DMG_INVALID_ARGUMENT);
    CHECK(dmg_begin(&d, 0u, 2u, TARGET_ATTACK) == DMG_INVALID_ARGUMENT && dmg_begin(&d, 0u, 0u, TARGET_ATTACK) == DMG_INVALID_ARGUMENT);
    CHECK(dmg_begin(&d, 0u, 1u, (TargetMode)9) == DMG_INVALID_ARGUMENT);
    CHECK(dmg_begin(&d, 0u, 1u, TARGET_ATTACK) == DMG_OK);
    CHECK(dmg_advance(NULL, 0, 0) == DMG_INVALID_ARGUMENT && dmg_advance(&d, -1, 0) == DMG_INVALID_ARGUMENT && dmg_advance(&d, 0, -1) == DMG_INVALID_ARGUMENT);
    CHECK(d.step == DS_START);
    CHECK(dmg_outcome(&d, &o) == DMG_BAD_STATE && dmg_outcome(NULL, &o) == DMG_INVALID_ARGUMENT && dmg_outcome(&d, NULL) == DMG_INVALID_ARGUMENT);
    CHECK(dmg_window_open(NULL) == 0);
    PASS("bad_arguments_and_an_early_outcome_request_are_refused_without_changing_the_state");
}

int main(void)
{
    test_attack_position_outcomes();
    test_zero_against_zero();
    test_defense_and_direct_outcomes();
    test_t20_atk_changes_before_the_calculation_count_and_after_it_do_not();
    test_the_step_order_and_the_end();
    test_arguments();
    return 0;
}
