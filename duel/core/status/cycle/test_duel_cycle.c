#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_cycle.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

/* stat 0 = ATK, stat 1 = immunity flag (0/1) */
static RuleSet make(void)
{
    RuleSet s;
    memset(&s, 0, sizeof s);
    s.stat_count = 2u;
    s.base[0] = 1800;
    s.base[1] = 0;
    return s;
}

static void add(RuleSet *s, uint32_t id, uint8_t cs, CycOp op, int32_t th, uint8_t tg, int32_t d)
{
    CycRule *r = &s->rule[s->rule_count++];
    r->id = id;
    r->cond_stat = cs;
    r->op = (uint8_t)op;
    r->threshold = th;
    r->target = tg;
    r->delta = d;
}

static void test_independent_modifiers_converge(void)
{
    RuleSet s = make();
    CycResult r;
    add(&s, 1u, 0u, CYC_GE, 0, 0u, 300);              /* always +300 */
    add(&s, 2u, 0u, CYC_GE, 2000, 1u, 1);             /* ATK >= 2000 grants immunity flag */
    CHECK(cycle_evaluate(&s, 10u, &r) == CYC_OK && r.outcome == CYC_CONVERGED);
    CHECK(r.state[0] == 2100 && r.state[1] == 1 && r.iterations >= 2u && r.participant_count == 0u);
    PASS("modifiers_with_a_fixed_point_converge_to_it");
}

static void test_t17_oscillating_immunity_and_atk_is_detected(void)
{
    RuleSet s = make();
    CycResult r;
    add(&s, 10u, 0u, CYC_GE, 1800, 1u, 1);            /* ATK >= 1800 -> immune */
    add(&s, 11u, 1u, CYC_GE, 1, 0u, -500);            /* immune -> ATK -500 */
    CHECK(cycle_evaluate(&s, 20u, &r) == CYC_OK && r.outcome == CYC_CYCLE);
    CHECK(r.participant_count == 2u && r.participant[0] == 10u && r.participant[1] == 11u);
    CHECK(r.state[0] == 1800 && r.state[1] == 0);                 /* the base state: no arbitrary winner */
    CHECK(r.iterations <= 4u);
    PASS("t17_an_oscillation_is_detected_with_its_participants_and_no_winner_is_chosen");
}

static void test_a_non_participant_rule_is_not_reported(void)
{
    RuleSet s = make();
    CycResult r;
    add(&s, 10u, 0u, CYC_GE, 1800, 1u, 1);
    add(&s, 11u, 1u, CYC_GE, 1, 0u, -500);
    add(&s, 12u, 0u, CYC_GE, -100000, 0u, 7);         /* constant: always true, outside the loop */
    CHECK(cycle_evaluate(&s, 20u, &r) == CYC_OK && r.outcome == CYC_CYCLE && r.participant_count == 2u);
    CHECK(r.participant[0] == 10u && r.participant[1] == 11u);
    PASS("a_rule_whose_condition_never_changes_is_not_a_participant");
}

static void test_budget_stops_a_long_chain(void)
{
    RuleSet s;
    CycResult r;
    memset(&s, 0, sizeof s);
    s.stat_count = 1u;
    s.base[0] = 0;
    /* a ladder: reaching k enables k+1; needs more iterations than the budget allows */
    for (uint32_t i = 0u; i < CYC_MAX_RULES; i++) {
        CycRule *c = &s.rule[s.rule_count++];
        c->id = i + 1u;
        c->cond_stat = 0u;
        c->op = (uint8_t)CYC_GE;
        c->threshold = (int32_t)i;
        c->target = 0u;
        c->delta = 1;
    }
    CHECK(cycle_evaluate(&s, 3u, &r) == CYC_OK && r.outcome == CYC_BUDGET && r.iterations == 3u && r.state[0] == 0);
    CHECK(cycle_evaluate(&s, 40u, &r) == CYC_OK && r.outcome == CYC_CONVERGED && r.state[0] == (int32_t)CYC_MAX_RULES);
    PASS("a_budget_too_small_reports_exhaustion_instead_of_a_value_and_a_larger_one_converges");
}

static void test_arguments(void)
{
    RuleSet s = make();
    CycResult r;
    CHECK(cycle_evaluate(NULL, 5u, &r) == CYC_INVALID_ARGUMENT && cycle_evaluate(&s, 5u, NULL) == CYC_INVALID_ARGUMENT);
    CHECK(cycle_evaluate(&s, 0u, &r) == CYC_INVALID_ARGUMENT && cycle_evaluate(&s, CYC_MAX_HISTORY + 1u, &r) == CYC_INVALID_ARGUMENT);
    s.stat_count = 0u;
    CHECK(cycle_evaluate(&s, 5u, &r) == CYC_INVALID_ARGUMENT);
    s = make();
    s.stat_count = CYC_MAX_STATS + 1u;
    CHECK(cycle_evaluate(&s, 5u, &r) == CYC_INVALID_ARGUMENT);
    s = make();
    add(&s, 0u, 0u, CYC_GE, 0, 0u, 1);
    CHECK(cycle_evaluate(&s, 5u, &r) == CYC_INVALID_ARGUMENT);
    s = make();
    add(&s, 1u, 5u, CYC_GE, 0, 0u, 1);
    CHECK(cycle_evaluate(&s, 5u, &r) == CYC_INVALID_ARGUMENT);
    s = make();
    add(&s, 1u, 0u, (CycOp)9, 0, 0u, 1);
    CHECK(cycle_evaluate(&s, 5u, &r) == CYC_INVALID_ARGUMENT);
    s = make();
    s.rule_count = CYC_MAX_RULES + 1u;
    CHECK(cycle_evaluate(&s, 5u, &r) == CYC_INVALID_ARGUMENT && r.iterations == 0u);
    s = make();
    CHECK(cycle_evaluate(&s, 5u, &r) == CYC_OK && r.outcome == CYC_CONVERGED && r.state[0] == 1800 && r.iterations == 1u);
    PASS("bad_rule_sets_and_budgets_are_refused_and_an_empty_set_converges_at_the_base");
}

static void test_same_input_same_result(void)
{
    RuleSet s = make();
    CycResult a, b;
    add(&s, 10u, 0u, CYC_GE, 1800, 1u, 1);
    add(&s, 11u, 1u, CYC_GE, 1, 0u, -500);
    CHECK(cycle_evaluate(&s, 20u, &a) == CYC_OK && cycle_evaluate(&s, 20u, &b) == CYC_OK && memcmp(&a, &b, sizeof a) == 0);
    PASS("the_same_rules_give_the_same_result_every_time");
}

int main(void)
{
    test_independent_modifiers_converge();
    test_t17_oscillating_immunity_and_atk_is_detected();
    test_a_non_participant_rule_is_not_reported();
    test_budget_stops_a_long_chain();
    test_arguments();
    test_same_input_same_result();
    return 0;
}
