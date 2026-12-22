#include "ai_fallback.h"

#include <stddef.h>
#include <string.h>

AiDecideStatus ai_decide(const AiObservation *obs, const ScoreTable *table, const AiHint *hints, uint32_t count,
                         AiDecision *out)
{
    Ranking r;
    RankStatus rs = RANK_OK;
    HintStatus hs;
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (obs == NULL || out == NULL || obs->action_count == 0u || obs->action_count > LEGAL_MAX_CHOICES + 1u) {
        return AI_DECIDE_INVALID;
    }
    if (table != NULL && (hints != NULL || count == 0u)) {
        hs = ai_rank_hinted(obs, table, hints, count, &r, &rs);
        if (hs == HINT_OK) {
            out->index = r.index[0];
            out->source = AI_SRC_HINTED;
            out->diag = AI_DIAG_NONE;
            return AI_DECIDE_OK;
        }
        if (hs == HINT_BAD_HINT && ai_rank(obs, table, &r) == RANK_OK) {
            out->index = r.index[0];
            out->source = AI_SRC_PLAIN;
            out->diag = AI_HINT_IGNORED;
            return AI_DECIDE_OK;
        }
    }
    out->index = obs->action[0].index;
    out->source = AI_SRC_FIRST;
    out->diag = AI_RANK_REFUSED;
    return AI_DECIDE_OK;
}
