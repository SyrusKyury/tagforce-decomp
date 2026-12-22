/* Heuristic ranking of the legal actions in an observation.
 *
 * A ScoreTable gives each action kind a base score (an integer; no floating point, so there is no non-finite score). The score of
 * an action is: base[kind] + own_card_bonus when its card is visible to the AI and belongs to the AI + opponent_card_bonus when it is
 * a card of the other side (visible or not: the token holds the owner) + amount_weight * min(amount, AMOUNT_CAP). The decline
 * has its own fixed score `decline`. Ranking is a stable sort: higher score first, equal scores in list order (which is the
 * sorted, order-independent legal list), so the same observation always gives the same ranking and no hidden identity can enter.
 *
 * Threading: pure; no allocation.
 */
#ifndef AI_RANK_H
#define AI_RANK_H

#include <stdint.h>

#include "../view/ai_view.h"

#define RANK_KIND_MAX 32u
#define RANK_AMOUNT_CAP 1000u
#define RANK_SCORE_LIMIT 1000000

typedef struct ScoreTable {
    int32_t base[RANK_KIND_MAX];     /* indexed by action kind; kinds at or above RANK_KIND_MAX score `unknown_kind` */
    int32_t unknown_kind;
    int32_t own_card_bonus;
    int32_t opponent_card_bonus;
    int32_t amount_weight;
    int32_t decline;
} ScoreTable;

typedef enum RankStatus {
    RANK_OK = 0,
    RANK_INVALID_ARGUMENT,      /* null pointer, empty or oversized observation list, a table value outside +-RANK_SCORE_LIMIT */
    RANK_BAD_TOKEN              /* an action's token names a player that does not exist */
} RankStatus;

typedef struct Ranking {
    uint32_t count;
    uint32_t index[LEGAL_MAX_CHOICES + 1u];     /* action indexes, best first */
    int32_t score[LEGAL_MAX_CHOICES + 1u];      /* the score of index[i] */
} Ranking;

RankStatus ai_rank(const AiObservation *obs, const ScoreTable *table, Ranking *out);

/* The best action index; ties go to the earliest in the list. */
RankStatus ai_rank_best(const AiObservation *obs, const ScoreTable *table, uint32_t *index);

#endif
