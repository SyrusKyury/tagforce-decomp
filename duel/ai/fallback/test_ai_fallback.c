#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <math.h>

#include "ai_fallback.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static ZoneTable table;
static TeamLayout layout;
static PendingDecision pending;
static DecisionRequest req;
static AiObservation obs;

static void put(uint32_t id, uint8_t player, ZoneKind kind, uint32_t pos)
{
    InstanceId i = {id};
    ZoneId z = {player, (uint8_t)kind};
    CHECK(zones_place(&table, i, z, pos) == ZONES_OK);
}

static void setup(int swap_hidden)
{
    PlayerId me = {0u};
    CHECK(zones_init(&table, 2u) == ZONES_OK && teams_layout_init(&layout, 2u) == TEAMS_OK);
    put(4u, 0u, ZONE_HAND, 0u); put(6u, 0u, ZONE_MONSTER, 0u);
    put(swap_hidden ? 14u : 13u, 1u, ZONE_HAND, 0u); put(swap_hidden ? 13u : 14u, 1u, ZONE_HAND, 1u); put(15u, 1u, ZONE_MONSTER, 1u);
    pending.active = true;
    pending.id.value = 1u;
    pending.revision = 1u;
    pending.actor.value = 0u;
    memset(&req, 0, sizeof req);
    req.id.value = 1u;
    req.revision = 1u;
    req.actor.value = 0u;
    req.optional = true;
    req.choice[0] = (Choice){1u, 4u, 0u};       /* summon my card */
    req.choice[1] = (Choice){2u, 15u, 0u};      /* attack the visible monster */
    req.choice[2] = (Choice){2u, 13u, 0u};      /* attack a hidden card */
    req.choice[3] = (Choice){3u, 0u, 500u};     /* pay life points */
    req.count = 4u;
    CHECK(ai_observe(&pending, &req, &table, &layout, me, &obs, NULL) == AIVIEW_OK);
}

static ScoreTable weights(void)
{
    ScoreTable t;
    memset(&t, 0, sizeof t);
    t.base[1] = 50;
    t.base[2] = 30;
    t.base[3] = -10;
    t.unknown_kind = -100;
    t.own_card_bonus = 5;
    t.opponent_card_bonus = 20;
    t.amount_weight = -1;
    t.decline = 0;
    return t;
}

static int is_listed(uint32_t index)
{
    for (uint32_t i = 0u; i < obs.action_count; i++) {
        if (obs.action[i].index == index) {
            return 1;
        }
    }
    return 0;
}

static void test_valid_hints_are_used(void)
{
    AiDecision d;
    ScoreTable t = weights();
    setup(0);
    AiHint h = {obs.action[3].index, 1000};
    CHECK(ai_decide(&obs, &t, &h, 1u, &d) == AI_DECIDE_OK);
    CHECK(d.index == obs.action[3].index && d.source == AI_SRC_HINTED && d.diag == AI_DIAG_NONE);
    PASS("valid_hints_are_used");
}

static void test_no_hints_is_a_hinted_decision_equal_to_the_plain_best(void)
{
    AiDecision d;
    ScoreTable t = weights();
    uint32_t best = 0u;
    setup(0);
    CHECK(ai_rank_best(&obs, &t, &best) == RANK_OK);
    CHECK(ai_decide(&obs, &t, NULL, 0u, &d) == AI_DECIDE_OK && d.index == best && d.source == AI_SRC_HINTED);
    PASS("no_hints_is_a_hinted_decision_equal_to_the_plain_best");
}

static void test_a_bad_hint_set_is_ignored_with_a_diagnostic(void)
{
    AiDecision d;
    ScoreTable t = weights();
    uint32_t best = 0u;
    setup(0);
    CHECK(ai_rank_best(&obs, &t, &best) == RANK_OK);
    AiHint unknown = {9999u, 50};
    AiHint huge = {obs.action[3].index, HINT_DELTA_LIMIT + 1};
    CHECK(ai_decide(&obs, &t, &unknown, 1u, &d) == AI_DECIDE_OK);
    CHECK(d.index == best && d.source == AI_SRC_PLAIN && d.diag == AI_HINT_IGNORED);
    CHECK(ai_decide(&obs, &t, &huge, 1u, &d) == AI_DECIDE_OK);
    CHECK(d.index == best && d.source == AI_SRC_PLAIN && d.diag == AI_HINT_IGNORED);
    PASS("a_bad_hint_set_is_ignored_with_a_diagnostic");
}

static void test_a_non_finite_script_number_never_becomes_a_hint(void)
{
    AiDecision d;
    ScoreTable t = weights();
    AiHint h[1];
    int32_t delta = 0;
    uint32_t best = 0u;
    setup(0);
    CHECK(ai_rank_best(&obs, &t, &best) == RANK_OK);
    CHECK(ai_hint_number(NAN, &delta) == -1);
    /* the caller drops the hint when the conversion fails: no hint is passed */
    CHECK(ai_decide(&obs, &t, h, 0u, &d) == AI_DECIDE_OK && d.index == best);
    PASS("a_non_finite_script_number_never_becomes_a_hint");
}

static void test_a_refused_table_falls_back_to_the_first_listed_action(void)
{
    AiDecision d;
    ScoreTable t = weights();
    setup(0);
    t.decline = RANK_SCORE_LIMIT + 1;
    CHECK(ai_decide(&obs, &t, NULL, 0u, &d) == AI_DECIDE_OK);
    CHECK(d.index == obs.action[0].index && d.source == AI_SRC_FIRST && d.diag == AI_RANK_REFUSED);
    CHECK(ai_decide(&obs, NULL, NULL, 0u, &d) == AI_DECIDE_OK && d.source == AI_SRC_FIRST && d.diag == AI_RANK_REFUSED);
    PASS("a_refused_table_falls_back_to_the_first_listed_action");
}

static void test_a_bad_token_falls_back_to_the_first_listed_action(void)
{
    AiDecision d;
    ScoreTable t = weights();
    setup(0);
    obs.action[1].token = 0xFF0000u | 1u;     /* names a player that does not exist */
    CHECK(ai_decide(&obs, &t, NULL, 0u, &d) == AI_DECIDE_OK);
    CHECK(d.source == AI_SRC_FIRST && d.diag == AI_RANK_REFUSED && d.index == obs.action[0].index);
    PASS("a_bad_token_falls_back_to_the_first_listed_action");
}

static void test_the_result_is_always_a_listed_action(void)
{
    AiDecision d;
    ScoreTable t = weights();
    AiHint hs[2];
    setup(0);
    hs[0].index = obs.action[0].index;
    hs[0].delta = -5000;
    hs[1].index = obs.action[2].index;
    hs[1].delta = 77;
    CHECK(ai_decide(&obs, &t, hs, 2u, &d) == AI_DECIDE_OK && is_listed(d.index));
    hs[1].index = 12345u;
    CHECK(ai_decide(&obs, &t, hs, 2u, &d) == AI_DECIDE_OK && is_listed(d.index));
    PASS("the_result_is_always_a_listed_action");
}

static void test_nothing_legal_or_null_arguments_give_no_index(void)
{
    AiDecision d;
    ScoreTable t = weights();
    AiObservation empty;
    setup(0);
    memset(&empty, 0, sizeof empty);
    d.index = 5u;
    CHECK(ai_decide(&empty, &t, NULL, 0u, &d) == AI_DECIDE_INVALID && d.index == 0u);
    CHECK(ai_decide(NULL, &t, NULL, 0u, &d) == AI_DECIDE_INVALID);
    CHECK(ai_decide(&obs, &t, NULL, 0u, NULL) == AI_DECIDE_INVALID);
    PASS("nothing_legal_or_null_arguments_give_no_index");
}

int main(void)
{
    test_valid_hints_are_used();
    test_no_hints_is_a_hinted_decision_equal_to_the_plain_best();
    test_a_bad_hint_set_is_ignored_with_a_diagnostic();
    test_a_non_finite_script_number_never_becomes_a_hint();
    test_a_refused_table_falls_back_to_the_first_listed_action();
    test_a_bad_token_falls_back_to_the_first_listed_action();
    test_the_result_is_always_a_listed_action();
    test_nothing_legal_or_null_arguments_give_no_index();
    return 0;
}
