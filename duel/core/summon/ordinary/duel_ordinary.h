/* The ordinary summon route and its window.
 *
 * Checks whether a player may ordinary-summon a monster of a given level now:
 *   - it must be that player's turn and a Main Phase;
 *   - at most one ordinary summon per turn per player (the `used` flag, set by ordinary_commit);
 *   - tributes: level 1..4 needs 0, level 5..6 needs 1, level 7 and above needs 2 (engineering default, unknown U-W08B-1: not
 *     yet compared with TF1 captures);
 *   - there must be a free monster slot once the tributes have left: free_slots + tributes >= 1;
 *   - the number of tributes offered must be exactly the number required.
 * A successful check reports window WINDOW_ORDINARY, distinct from the special, contact and fusion windows so that history
 * and responses can tell the routes apart (T10).
 * ordinary_check changes nothing; ordinary_commit sets the per-turn flag only after a successful check.
 *
 * Threading: reentrant, no globals. No allocation.
 */
#ifndef DUEL_ORDINARY_H
#define DUEL_ORDINARY_H

#include <stdint.h>

#define WINDOW_ORDINARY 1u
#define WINDOW_SPECIAL 2u
#define WINDOW_CONTACT 3u
#define WINDOW_FUSION 4u

#define ORD_LEVEL_MAX 12u
#define ORD_SLOTS 5u

typedef enum OrdPhase { ORD_PHASE_DRAW = 1, ORD_PHASE_STANDBY, ORD_PHASE_MAIN1, ORD_PHASE_BATTLE, ORD_PHASE_MAIN2, ORD_PHASE_END } OrdPhase;

typedef struct OrdinaryState {
    uint8_t turn_player;
    OrdPhase phase;
    uint8_t used[2];            /* ordinary summon already made this turn, per player */
} OrdinaryState;

typedef enum OrdinaryVerdict {
    ORD_ALLOWED = 0,
    ORD_INVALID_ARGUMENT,
    ORD_NOT_YOUR_TURN,
    ORD_NOT_MAIN_PHASE,
    ORD_ALREADY_USED,
    ORD_WRONG_TRIBUTE_COUNT,
    ORD_NO_ZONE_SPACE
} OrdinaryVerdict;

typedef struct OrdinaryDecision {
    OrdinaryVerdict verdict;
    uint32_t tributes_required;
    uint32_t window;            /* WINDOW_ORDINARY when allowed, 0 otherwise */
} OrdinaryDecision;

uint32_t ordinary_tributes_required(uint32_t level);

/* `out` is always filled. */
OrdinaryVerdict ordinary_check(const OrdinaryState *state, uint8_t player, uint32_t level, uint32_t tributes_offered,
                               uint32_t free_slots, OrdinaryDecision *out);

/* Checks, then records the summon. Returns the same verdict; the flag changes only on ORD_ALLOWED. */
OrdinaryVerdict ordinary_commit(OrdinaryState *state, uint8_t player, uint32_t level, uint32_t tributes_offered, uint32_t free_slots,
                                OrdinaryDecision *out);

/* New turn: clears the flags and sets the turn player and phase. */
void ordinary_new_turn(OrdinaryState *state, uint8_t turn_player);

#endif
