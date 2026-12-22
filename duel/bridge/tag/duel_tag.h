/* A complete Tag duel played locally: four seats on two sides, all chosen by the baseline AI.
 *
 * This is the four-seat entry of ../local; state and rules are core/board's. Side 0 is seats 0 and
 * 2, side 1 is seats 1 and 3. Partners share ONE field, ONE graveyard and their life points; each
 * keeps a private hand, deck and extra deck. The partner who plays changes at every turn of a side.
 * Static evidence in the reconstructed C, which closes the sharing part of U-W12L-1:
 *   - `Duel.players[2]` (include/duel.h): a Tag duel has two field structures, not four;
 *   - duel_piles_swap (libduel_eng/deck_setup.c): only hand, deck and zone C change hands between
 * partners;
 *   - duel_tag_slot (libduel_eng/duel_api.c): the seat of each side for each turn.
 * Still open in U-W12L-1: usage limits across a partner change, and what happens when one partner
 * cannot draw (here the side loses). No runtime capture confirms the static reading, so promotion
 * of Tag stays blocked on that evidence.
 *
 * Threading: one duel; not thread safe. No allocation. TagDuel is large: keep it in static or heap
 * memory.
 */
#ifndef DUEL_TAG_H
#define DUEL_TAG_H

#include <stdint.h>

#include "../local/duel_local.h"

#define TAG_PLAYERS 4u
#define TAG_INSTANCES (TAG_PLAYERS * LOCAL_DECK_SIZE)

typedef struct TagConfig {
    uint64_t seed;
    uint64_t ai_seed[TAG_PLAYERS];
    uint32_t max_turns; /* 1..LOCAL_MAX_TURNS_LIMIT */
    uint32_t first_ai_only;
} TagConfig;

typedef LocalDuel TagDuel;
typedef LocalResult TagResult;

LocalStatus tag_play(TagDuel *duel, const TagConfig *config, TagResult *result);

#endif
