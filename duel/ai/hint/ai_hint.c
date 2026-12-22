#include "ai_hint.h"

#include <stddef.h>
#include <string.h>

int ai_hint_number(double value, int32_t *out)
{
    int32_t v;
    if (out == NULL) {
        return -1;
    }
    /* NaN fails every comparison, so it falls out of the range test; infinities fail the range test too */
    if (!(value >= -(double)HINT_DELTA_LIMIT && value <= (double)HINT_DELTA_LIMIT)) {
        return -1;
    }
    v = (int32_t)value;
    if ((double)v != value) {
        return -1;
    }
    *out = v;
    return 0;
}

static int index_listed(const AiObservation *obs, uint32_t index)
{
    uint32_t i;
    for (i = 0u; i < obs->action_count; i++) {
        if (obs->action[i].index == index) {
            return 1;
        }
    }
    return 0;
}

static int hints_valid(const AiObservation *obs, const AiHint *hints, uint32_t count)
{
    uint32_t i;
    uint32_t j;
    if (count > HINT_MAX) {
        return 0;
    }
    for (i = 0u; i < count; i++) {
        if (hints[i].delta < -HINT_DELTA_LIMIT || hints[i].delta > HINT_DELTA_LIMIT || !index_listed(obs, hints[i].index)) {
            return 0;
        }
        for (j = 0u; j < i; j++) {
            if (hints[j].index == hints[i].index) {
                return 0;
            }
        }
    }
    return 1;
}

HintStatus ai_rank_hinted(const AiObservation *obs, const ScoreTable *table, const AiHint *hints, uint32_t count, Ranking *out,
                          RankStatus *rank)
{
    Ranking plain;
    Ranking r;
    RankStatus st;
    uint32_t i;
    uint32_t j;
    if (rank != NULL) {
        *rank = RANK_OK;
    }
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (obs == NULL || table == NULL || out == NULL || (hints == NULL && count > 0u)) {
        return HINT_INVALID_ARGUMENT;
    }
    st = ai_rank(obs, table, &plain);
    if (st != RANK_OK) {
        if (rank != NULL) {
            *rank = st;
        }
        return HINT_INVALID_ARGUMENT;
    }
    if (!hints_valid(obs, hints, count)) {
        return HINT_BAD_HINT;
    }
    memset(&r, 0, sizeof r);
    for (i = 0u; i < plain.count; i++) {
        int32_t s = plain.score[i];
        uint32_t at;
        for (j = 0u; j < count; j++) {
            if (hints[j].index == plain.index[i]) {
                s += hints[j].delta;
            }
        }
        at = r.count;
        while (at > 0u && r.score[at - 1u] < s) {
            r.index[at] = r.index[at - 1u];
            r.score[at] = r.score[at - 1u];
            at--;
        }
        r.index[at] = plain.index[i];
        r.score[at] = s;
        r.count++;
    }
    *out = r;
    return HINT_OK;
}
