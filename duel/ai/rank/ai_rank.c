#include "ai_rank.h"

#include <string.h>

static int in_range(int32_t v)
{
    return v >= -RANK_SCORE_LIMIT && v <= RANK_SCORE_LIMIT;
}

static int table_valid(const ScoreTable *t)
{
    for (uint32_t i = 0u; i < RANK_KIND_MAX; i++) {
        if (!in_range(t->base[i])) {
            return 0;
        }
    }
    return in_range(t->unknown_kind) && in_range(t->own_card_bonus) && in_range(t->opponent_card_bonus) && in_range(t->amount_weight) &&
           in_range(t->decline);
}

static RankStatus score_of(const AiObservation *obs, const ScoreTable *t, const LegalAction *a, int32_t *score)
{
    if (a->kind == LEGAL_KIND_DECLINE) {
        *score = t->decline;
        return RANK_OK;
    }
    int64_t s = a->kind < RANK_KIND_MAX ? t->base[a->kind] : t->unknown_kind;
    if (a->token != 0u) {
        uint32_t owner = (a->token >> 16) & 0xFFu;
        if (owner >= ZONES_MAX_PLAYERS) {
            return RANK_BAD_TOKEN;
        }
        s += owner == obs->self ? t->own_card_bonus : t->opponent_card_bonus;
    }
    uint32_t amount = a->amount < RANK_AMOUNT_CAP ? a->amount : RANK_AMOUNT_CAP;
    s += (int64_t)t->amount_weight * (int64_t)amount;
    *score = s > RANK_SCORE_LIMIT * 2 ? RANK_SCORE_LIMIT * 2 : (s < -RANK_SCORE_LIMIT * 2 ? -RANK_SCORE_LIMIT * 2 : (int32_t)s);
    return RANK_OK;
}

RankStatus ai_rank(const AiObservation *obs, const ScoreTable *table, Ranking *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (obs == NULL || table == NULL || out == NULL || obs->action_count == 0u || obs->action_count > LEGAL_MAX_CHOICES + 1u ||
        !table_valid(table)) {
        return RANK_INVALID_ARGUMENT;
    }
    Ranking r;
    memset(&r, 0, sizeof r);
    for (uint32_t i = 0u; i < obs->action_count; i++) {
        int32_t s = 0;
        RankStatus st = score_of(obs, table, &obs->action[i], &s);
        if (st != RANK_OK) {
            return st;
        }
        /* stable insertion: a new item goes after every item with an equal or higher score */
        uint32_t at = r.count;
        while (at > 0u && r.score[at - 1u] < s) {
            r.index[at] = r.index[at - 1u];
            r.score[at] = r.score[at - 1u];
            at--;
        }
        r.index[at] = obs->action[i].index;
        r.score[at] = s;
        r.count++;
    }
    *out = r;
    return RANK_OK;
}

RankStatus ai_rank_best(const AiObservation *obs, const ScoreTable *table, uint32_t *index)
{
    Ranking r;
    if (index == NULL) {
        return RANK_INVALID_ARGUMENT;
    }
    RankStatus st = ai_rank(obs, table, &r);
    if (st == RANK_OK) {
        *index = r.index[0];
    }
    return st;
}
