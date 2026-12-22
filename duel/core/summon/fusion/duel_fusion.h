/* The fusion procedure: find legal materials, check room, report the fusion window.
 *
 * fusion_plan takes a PROC_FUSION procedure, the candidate cards (hand, field, ...), per-slot constraints and group rules, and
 * asks the solver (W08-F) for a complete assignment. It then checks that the fusion monster is in the Extra Deck and that there
 * will be room in the monster zone: free slots plus the chosen materials that are on the summoning player's field (they leave it).
 * Verdicts keep the cases apart:
 *   FUSION_NO_SOLUTION        the search was complete and no assignment exists;
 *   FUSION_SEARCH_EXHAUSTED   the budget ran out; this does NOT mean there is no solution (so a caller may retry with more budget).
 * On FUSION_ALLOWED the plan lists the chosen candidate indexes in position order and the window is WINDOW_FUSION. Nothing is
 * moved: the materials go to their destinations with the destination part (W08-G) when the summon commits.
 * `formal` is 1 on FUSION_ALLOWED and 0 otherwise: it states that THIS procedure was followed, not merely that the monster's
 * type is Fusion (a Fusion-type monster put on the field by another route is not a Fusion Summon).
 * Timing (own turn, Main Phase) is checked the same way as for the special route.
 *
 * Threading: reentrant, no globals. No allocation.
 */
#ifndef DUEL_FUSION_H
#define DUEL_FUSION_H

#include <stddef.h>
#include <stdint.h>

#include "../solver/duel_solver.h"
#include "../ordinary/duel_ordinary.h"

#define FUSION_LOC_MONSTER 2u   /* ZoneKind number of the monster zone (see MaterialCandidate.location) */

typedef struct FusionInput {
    uint8_t turn_player;
    OrdPhase phase;
    uint8_t player;
    uint8_t fusion_monster_in_extra;    /* the target is in the Extra Deck of `player` */
    uint32_t free_slots;
    uint32_t search_budget;             /* nodes, 1..1000000 */
} FusionInput;

typedef enum FusionVerdict {
    FUSION_ALLOWED = 0,
    FUSION_INVALID_ARGUMENT,
    FUSION_WRONG_METHOD,
    FUSION_NOT_YOUR_TURN,
    FUSION_NOT_MAIN_PHASE,
    FUSION_TARGET_NOT_IN_EXTRA,
    FUSION_NO_SOLUTION,
    FUSION_SEARCH_EXHAUSTED,
    FUSION_NO_ZONE_SPACE
} FusionVerdict;

typedef struct FusionPlan {
    FusionVerdict verdict;
    uint32_t window;                    /* WINDOW_FUSION when allowed */
    uint8_t formal;                     /* the procedure itself was followed */
    uint32_t count;                     /* materials */
    uint32_t chosen[SOLVER_MAX_POSITIONS];
    uint32_t nodes;
} FusionPlan;

/* `out` is always filled. */
FusionVerdict fusion_plan(const Procedure *proc, const SlotConstraint *constraint, const GroupRule *rules, size_t rule_count,
                          const MaterialCandidate *cand, size_t cand_count, const FusionInput *in, FusionPlan *out);

#endif
