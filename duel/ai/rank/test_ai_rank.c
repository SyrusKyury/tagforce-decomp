#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ai_rank.h"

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

static void test_scores_follow_the_table(void)
{
    Ranking r;
    ScoreTable t = weights();
    setup(0);
    CHECK(ai_rank(&obs, &t, &r) == RANK_OK && r.count == 5u);
    CHECK(r.score[0] == 55 && r.score[1] == 50 && r.score[2] == 50 && r.score[3] == 0 && r.score[4] == -510);
    for (uint32_t i = 1u; i < r.count; i++) {
        CHECK(r.score[i - 1u] >= r.score[i]);
    }
    PASS("scores_come_from_kind_owner_and_amount_and_the_ranking_is_descending");
}

static void test_ties_keep_list_order_and_are_deterministic(void)
{
    Ranking a, b;
    ScoreTable t = weights();
    setup(0);
    CHECK(ai_rank(&obs, &t, &a) == RANK_OK && ai_rank(&obs, &t, &b) == RANK_OK && memcmp(&a, &b, sizeof a) == 0);
    /* the two attack actions tie at 50 (visible opponent card and hidden opponent card): the one earlier in the list wins */
    uint32_t first = a.index[1], second = a.index[2];
    CHECK(first < second);
    PASS("equal_scores_keep_the_list_order_so_the_ranking_is_deterministic");
}

static void test_hidden_identity_cannot_change_the_ranking(void)
{
    Ranking a, b;
    ScoreTable t = weights();
    setup(0);
    CHECK(ai_rank(&obs, &t, &a) == RANK_OK);
    setup(1);
    CHECK(ai_rank(&obs, &t, &b) == RANK_OK);
    CHECK(memcmp(&a, &b, sizeof a) == 0);
    uint32_t i1 = 9u, i2 = 9u;
    CHECK(ai_rank_best(&obs, &t, &i2) == RANK_OK);
    setup(0);
    CHECK(ai_rank_best(&obs, &t, &i1) == RANK_OK && i1 == i2);
    PASS("swapping_hidden_cards_does_not_change_the_ranking");
}

static void test_best_action_and_decline(void)
{
    uint32_t idx = 0u;
    ScoreTable t = weights();
    setup(0);
    CHECK(ai_rank_best(&obs, &t, &idx) == RANK_OK && idx < obs.action_count && obs.action[idx].kind == 1u);
    t.decline = 900;
    CHECK(ai_rank_best(&obs, &t, &idx) == RANK_OK && obs.action[idx].kind == LEGAL_KIND_DECLINE);
    t.decline = -900;
    t.base[1] = 0; t.base[2] = 0; t.base[3] = 0; t.own_card_bonus = 0; t.opponent_card_bonus = 0; t.amount_weight = 0; t.unknown_kind = 0;
    CHECK(ai_rank_best(&obs, &t, &idx) == RANK_OK && obs.action[idx].kind != LEGAL_KIND_DECLINE);
    PASS("the_best_action_is_the_top_of_the_ranking_and_decline_wins_only_with_a_high_score");
}

static void test_amount_is_capped_and_unknown_kinds_use_their_score(void)
{
    Ranking r;
    ScoreTable t = weights();
    setup(0);
    req.count = 2u;
    req.optional = false;
    req.choice[0] = (Choice){3u, 0u, 4000000000u};
    req.choice[1] = (Choice){40u, 0u, 0u};
    {
        PlayerId me = {0u};
        CHECK(ai_observe(&pending, &req, &table, &layout, me, &obs, NULL) == AIVIEW_OK);
    }
    CHECK(ai_rank(&obs, &t, &r) == RANK_OK && r.count == 2u);
    CHECK(r.score[0] == -100 && r.score[1] == -10 - (int32_t)RANK_AMOUNT_CAP);
    PASS("a_huge_amount_is_capped_and_an_unknown_kind_gets_the_default_score");
}

static void test_bad_input(void)
{
    Ranking r;
    ScoreTable t = weights();
    ScoreTable bad = weights();
    uint32_t idx = 0u;
    setup(0);
    CHECK(ai_rank(NULL, &t, &r) == RANK_INVALID_ARGUMENT);
    CHECK(ai_rank(&obs, NULL, &r) == RANK_INVALID_ARGUMENT);
    CHECK(ai_rank(&obs, &t, NULL) == RANK_INVALID_ARGUMENT);
    bad.base[7] = RANK_SCORE_LIMIT + 1;
    CHECK(ai_rank(&obs, &bad, &r) == RANK_INVALID_ARGUMENT && r.count == 0u);
    bad = weights();
    bad.decline = -RANK_SCORE_LIMIT - 1;
    CHECK(ai_rank(&obs, &bad, &r) == RANK_INVALID_ARGUMENT);
    AiObservation empty = obs;
    empty.action_count = 0u;
    CHECK(ai_rank(&empty, &t, &r) == RANK_INVALID_ARGUMENT);
    empty.action_count = LEGAL_MAX_CHOICES + 2u;
    CHECK(ai_rank(&empty, &t, &r) == RANK_INVALID_ARGUMENT);
    AiObservation damaged = obs;
    for (uint32_t i = 0u; i < damaged.action_count; i++) {
        if (damaged.action[i].token != 0u) {
            damaged.action[i].token = 0x80090000u;      /* player 9 does not exist */
            break;
        }
    }
    CHECK(ai_rank(&damaged, &t, &r) == RANK_BAD_TOKEN);
    CHECK(ai_rank_best(&obs, &t, NULL) == RANK_INVALID_ARGUMENT);
    CHECK(ai_rank_best(&obs, &t, &idx) == RANK_OK);
    PASS("bad_tables_empty_lists_and_damaged_tokens_are_refused");
}

int main(void)
{
    test_scores_follow_the_table();
    test_ties_keep_list_order_and_are_deterministic();
    test_hidden_identity_cannot_change_the_ranking();
    test_best_action_and_decline();
    test_amount_is_capped_and_unknown_kinds_use_their_score();
    test_bad_input();
    return 0;
}
