/* The AI decision with a safe fallback: whatever the hints or the score table contain, the result is an action the observation lists.
 *
 * ai_decide tries, in order:
 *   1. the ranking with the hints (AI_SRC_HINTED), when the hint set is valid;
 *   2. the plain ranking (AI_SRC_PLAIN), when the hint set is invalid (non-finite numbers never get here: ai_hint_number refuses
 *      them, and a delta out of range or a bad index rejects the set); the diagnostic is AI_HINT_IGNORED;
 *   3. the first listed action (AI_SRC_FIRST), when the score table or an action token is refused by the ranking;
 *      the diagnostic is AI_RANK_REFUSED.
 * An observation with no actions or a NULL argument gives AI_DECIDE_INVALID and no index: there is nothing legal to return.
 * The diagnostic is data, not a message: the caller decides what to log. Nothing here draws from any generator.
 *
 * Threading: pure; no allocation.
 */
#ifndef AI_FALLBACK_H
#define AI_FALLBACK_H

#include <stdint.h>

#include "../hint/ai_hint.h"

typedef enum AiSource {
    AI_SRC_HINTED = 0,
    AI_SRC_PLAIN,
    AI_SRC_FIRST
} AiSource;

typedef enum AiDiag {
    AI_DIAG_NONE = 0,
    AI_HINT_IGNORED,
    AI_RANK_REFUSED
} AiDiag;

typedef enum AiDecideStatus {
    AI_DECIDE_OK = 0,
    AI_DECIDE_INVALID
} AiDecideStatus;

typedef struct AiDecision {
    uint32_t index;         /* a public action index from the observation */
    AiSource source;
    AiDiag diag;
} AiDecision;

AiDecideStatus ai_decide(const AiObservation *obs, const ScoreTable *table, const AiHint *hints, uint32_t count,
                         AiDecision *out);

#endif
