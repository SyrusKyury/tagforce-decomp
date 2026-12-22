/* The baseline chooser: it only ever answers with an index of the LegalList it was given.
 *
 * It sees nothing but the list (kinds, opaque tokens, amounts), so it cannot use hidden information; the list is built by
 * ../legal for the deciding player only. Two strategies:
 *   ai_choose_first   the first action that is not a decline; the decline only when nothing else is legal. No randomness.
 *   ai_choose_seeded  one of the non-decline actions picked with the AI's OWN generator (never the duel's), so a CPU can vary
 *                     without touching gameplay randomness. The same seed and the same lists give the same picks.
 * The chosen index goes through duel_submit like any player's choice; replay re-submits the recorded action and never runs
 * the AI again.
 *
 * Threading: pure on its arguments; the seeded variant advances only the generator it is given. No allocation.
 */
#ifndef AI_BASELINE_H
#define AI_BASELINE_H

#include <stdint.h>

#include "../legal/ai_legal.h"
#include "../../core/execution/rng/duel_rng.h"

typedef enum AiStatus {
    AI_OK = 0,
    AI_INVALID_ARGUMENT,    /* null pointer or an empty list */
    AI_RNG_ERROR            /* the AI generator refused; no index was chosen */
} AiStatus;

AiStatus ai_choose_first(const LegalList *list, uint32_t *index);

AiStatus ai_choose_seeded(const LegalList *list, DuelRng *ai_rng, uint32_t *index);

#endif
