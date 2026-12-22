#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <math.h>

#include "ai_hint.h"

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

static int listed(const Ranking *r, uint32_t index)
{
    for (uint32_t i = 0u; i < r->count; i++) {
        if (r->index[i] == index) {
            return 1;
        }
    }
    return 0;
}

static void test_no_hints_give_the_plain_ranking(void)
{
    Ranking plain, hinted;
    ScoreTable t = weights();
    setup(0);
    CHECK(ai_rank(&obs, &t, &plain) == RANK_OK);
    CHECK(ai_rank_hinted(&obs, &t, NULL, 0u, &hinted, NULL) == HINT_OK);
    CHECK(memcmp(&plain, &hinted, sizeof plain) == 0);
    PASS("no_hints_give_the_plain_ranking");
}

static void test_a_hint_reorders_only_the_actions_the_observation_lists(void)
{
    Ranking plain, hinted;
    ScoreTable t = weights();
    uint32_t pay;
    setup(0);
    pay = obs.action[3].index;
    AiHint h = {pay, 1000};
    CHECK(ai_rank(&obs, &t, &plain) == RANK_OK && plain.index[0] != pay);
    CHECK(ai_rank_hinted(&obs, &t, &h, 1u, &hinted, NULL) == HINT_OK);
    CHECK(hinted.index[0] == pay && hinted.score[0] == plain.score[plain.count - 1u] + 1000);
    CHECK(hinted.count == plain.count);
    for (uint32_t i = 0u; i < plain.count; i++) {
        CHECK(listed(&hinted, plain.index[i]));
    }
    PASS("a_hint_reorders_only_the_actions_the_observation_lists");
}

static void test_a_negative_hint_demotes_the_best_action(void)
{
    Ranking hinted;
    ScoreTable t = weights();
    uint32_t best = 0u;
    setup(0);
    CHECK(ai_rank_best(&obs, &t, &best) == RANK_OK);
    AiHint h = {best, -1000};
    CHECK(ai_rank_hinted(&obs, &t, &h, 1u, &hinted, NULL) == HINT_OK);
    CHECK(hinted.index[0] != best);
    CHECK(hinted.index[hinted.count - 1u] == best);
    PASS("a_negative_hint_demotes_the_best_action");
}

static void test_a_bad_hint_rejects_the_whole_set_and_changes_nothing(void)
{
    Ranking out;
    ScoreTable t = weights();
    uint32_t a;
    uint32_t b;
    setup(0);
    a = obs.action[0].index;
    b = obs.action[1].index;
    AiHint unknown[2] = {{a, 5}, {9999u, 5}};
    AiHint dup[2] = {{a, 5}, {a, 6}};
    AiHint big[2] = {{a, 5}, {b, HINT_DELTA_LIMIT + 1}};
    AiHint neg[1] = {{b, -HINT_DELTA_LIMIT - 1}};
    AiHint many[HINT_MAX + 1u];
    CHECK(ai_rank_hinted(&obs, &t, unknown, 2u, &out, NULL) == HINT_BAD_HINT && out.count == 0u);
    CHECK(ai_rank_hinted(&obs, &t, dup, 2u, &out, NULL) == HINT_BAD_HINT && out.count == 0u);
    CHECK(ai_rank_hinted(&obs, &t, big, 2u, &out, NULL) == HINT_BAD_HINT && out.count == 0u);
    CHECK(ai_rank_hinted(&obs, &t, neg, 1u, &out, NULL) == HINT_BAD_HINT);
    for (uint32_t i = 0u; i < HINT_MAX + 1u; i++) {
        many[i].index = a;
        many[i].delta = 0;
    }
    CHECK(ai_rank_hinted(&obs, &t, many, HINT_MAX + 1u, &out, NULL) == HINT_BAD_HINT);
    PASS("a_bad_hint_rejects_the_whole_set_and_changes_nothing");
}

static void test_script_numbers_must_be_finite_whole_and_in_range(void)
{
    int32_t v = 77;
    CHECK(ai_hint_number(12.0, &v) == 0 && v == 12);
    CHECK(ai_hint_number(-0.0, &v) == 0 && v == 0);
    CHECK(ai_hint_number((double)HINT_DELTA_LIMIT, &v) == 0 && v == HINT_DELTA_LIMIT);
    v = 77;
    CHECK(ai_hint_number(NAN, &v) == -1 && v == 77);
    CHECK(ai_hint_number(INFINITY, &v) == -1 && ai_hint_number(-INFINITY, &v) == -1);
    CHECK(ai_hint_number(1.5, &v) == -1);
    CHECK(ai_hint_number((double)HINT_DELTA_LIMIT + 1.0, &v) == -1);
    CHECK(ai_hint_number(1e300, &v) == -1);
    CHECK(ai_hint_number(1.0, NULL) == -1);
    CHECK(v == 77);
    PASS("script_numbers_must_be_finite_whole_and_in_range");
}

static void test_hidden_identity_cannot_change_a_hinted_ranking(void)
{
    Ranking a, b;
    ScoreTable t = weights();
    setup(0);
    AiHint h = {obs.action[2].index, 40};
    CHECK(ai_rank_hinted(&obs, &t, &h, 1u, &a, NULL) == HINT_OK);
    setup(1);
    CHECK(ai_rank_hinted(&obs, &t, &h, 1u, &b, NULL) == HINT_OK);
    CHECK(memcmp(&a, &b, sizeof a) == 0);
    PASS("hidden_identity_cannot_change_a_hinted_ranking");
}

static void test_equal_scores_keep_the_plain_order(void)
{
    Ranking plain, hinted;
    ScoreTable t = weights();
    setup(0);
    CHECK(ai_rank(&obs, &t, &plain) == RANK_OK);
    /* the two attacks tie at 50; a hint of 0 on one of them must not move it past the other */
    AiHint h = {plain.index[1], 0};
    CHECK(ai_rank_hinted(&obs, &t, &h, 1u, &hinted, NULL) == HINT_OK);
    CHECK(memcmp(&plain, &hinted, sizeof plain) == 0);
    PASS("equal_scores_keep_the_plain_order");
}

static void test_bad_arguments_and_a_refused_observation_are_reported(void)
{
    Ranking out;
    RankStatus rs = RANK_OK;
    ScoreTable t = weights();
    AiObservation empty;
    setup(0);
    CHECK(ai_rank_hinted(NULL, &t, NULL, 0u, &out, NULL) == HINT_INVALID_ARGUMENT);
    CHECK(ai_rank_hinted(&obs, NULL, NULL, 0u, &out, NULL) == HINT_INVALID_ARGUMENT);
    CHECK(ai_rank_hinted(&obs, &t, NULL, 0u, NULL, NULL) == HINT_INVALID_ARGUMENT);
    CHECK(ai_rank_hinted(&obs, &t, NULL, 1u, &out, NULL) == HINT_INVALID_ARGUMENT);
    memset(&empty, 0, sizeof empty);
    CHECK(ai_rank_hinted(&empty, &t, NULL, 0u, &out, &rs) == HINT_INVALID_ARGUMENT && rs == RANK_INVALID_ARGUMENT);
    PASS("bad_arguments_and_a_refused_observation_are_reported");
}

int main(void)
{
    test_no_hints_give_the_plain_ranking();
    test_a_hint_reorders_only_the_actions_the_observation_lists();
    test_a_negative_hint_demotes_the_best_action();
    test_a_bad_hint_rejects_the_whole_set_and_changes_nothing();
    test_script_numbers_must_be_finite_whole_and_in_range();
    test_hidden_identity_cannot_change_a_hinted_ranking();
    test_equal_scores_keep_the_plain_order();
    test_bad_arguments_and_a_refused_observation_are_reported();
    return 0;
}
