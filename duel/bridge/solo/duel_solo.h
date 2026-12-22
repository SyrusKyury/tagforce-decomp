/* A complete duel between two players, played locally from the shuffle to a result with both sides
 * chosen by the baseline AI.
 *
 * "Solo" means no Tag partner (the Tag duel is ../tag). This is the two-seat entry of ../local:
 * state and rules are core/board's, the journal codes are the registered ones, and the cards are
 * synthetic. Unknown U-W12K-1: the real TF1 tribute choices, sets, position changes, Spell and Trap
 * cards and chains are not modelled; a finished duel here is not evidence about TF1.
 *
 * Threading: one duel; not thread safe. No allocation. SoloDuel is large: keep it in static or heap
 * memory.
 */
#ifndef DUEL_SOLO_H
#define DUEL_SOLO_H

#include <stdint.h>

#include "../local/duel_local.h"

#define SOLO_PLAYERS 2u

typedef struct SoloConfig {
    uint64_t seed;                  /* the duel generator */
    uint64_t ai_seed[SOLO_PLAYERS]; /* each AI's own generator */
    uint32_t max_turns;             /* 1..LOCAL_MAX_TURNS_LIMIT */
    uint32_t first_ai_only;         /* 1: both AIs use ai_choose_first */
} SoloConfig;

typedef LocalDuel SoloDuel;
typedef LocalResult SoloResult;

LocalStatus solo_play(SoloDuel *duel, const SoloConfig *config, SoloResult *result);

#endif
