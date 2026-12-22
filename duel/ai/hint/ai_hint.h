/* Optional hints from ai.lua, applied on top of the heuristic ranking.
 *
 * A hint is a number a script attaches to one action the AI can see: `index` is the action's public index in the observation
 * (never a card id or a source index) and `delta` an integer added to that action's score. Hints can only reorder the actions
 * the observation already lists, so a hint cannot make the AI choose something that is not legal or name a hidden card.
 *
 * Hints reach C as numbers from a script (doubles), so ai_hint_number turns one into an integer and refuses NaN, infinities,
 * fractions and anything outside +-HINT_DELTA_LIMIT. ai_rank_hinted validates the whole set first: a bad index, a duplicate index,
 * a delta out of range or too many hints reject the set, and nothing is applied (the caller falls back to the plain ranking:
 * that fallback path is the next part, W10-F). Equal scores keep the order of the plain ranking.
 *
 * Threading: pure; no allocation.
 */
#ifndef AI_HINT_H
#define AI_HINT_H

#include <stdint.h>

#include "../rank/ai_rank.h"

#define HINT_MAX 32u
#define HINT_DELTA_LIMIT 100000

typedef struct AiHint {
    uint32_t index;     /* the action's public index (LegalAction.index) */
    int32_t delta;
} AiHint;

typedef enum HintStatus {
    HINT_OK = 0,
    HINT_INVALID_ARGUMENT,  /* null pointer, or the observation/table is refused by ai_rank (see `rank`) */
    HINT_BAD_HINT           /* too many hints, unknown or duplicate index, delta out of range; nothing applied */
} HintStatus;

/* Converts a script number to a delta. Returns 0 and sets *out, or -1 for NaN, infinity, a fraction or out of range. */
int ai_hint_number(double value, int32_t *out);

/* Ranking with the hints added to the scores. `rank` (may be NULL) receives the ai_rank status when it was the reason. */
HintStatus ai_rank_hinted(const AiObservation *obs, const ScoreTable *table, const AiHint *hints, uint32_t count, Ranking *out,
                          RankStatus *rank);

#endif
