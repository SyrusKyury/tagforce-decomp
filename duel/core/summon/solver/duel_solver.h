/* Material assignment: a bounded search for a complete, legal choice of cards for a procedure.
 *
 * The procedure's slots are expanded in order into positions (a slot with count 3 gives 3 positions; their candidates are taken
 * in increasing candidate order so the same set is not found in several orders). A position takes a candidate only if
 * material_accepts says so and the candidate is not already used: one physical card never serves two positions. When every
 * position is filled the group rules are checked on the whole set. The search is depth first in candidate-index order, so the
 * first solution found is deterministic.
 * A flexible slot listed before a constrained one must not "steal" the card the constrained slot needs: the search backtracks.
 * The result distinguishes three outcomes: SOLVED, NO_SOLUTION (the space was searched completely) and BUDGET_EXHAUSTED
 * (`budget` nodes were visited and the search was cut: this says NOTHING about whether a solution exists).
 * A prefix of already chosen candidates can be given to ask "does a complete assignment remain after this partial choice?",
 * which is what a player interface needs before it offers a partial pick.
 * Limits: at most SOLVER_MAX_POSITIONS positions in total, at most SOLVER_MAX_CANDIDATES candidates.
 *
 * Threading: reentrant, no globals. No allocation.
 */
#ifndef DUEL_SOLVER_H
#define DUEL_SOLVER_H

#include <stddef.h>
#include <stdint.h>

#include "../materials/duel_materials.h"

#define SOLVER_MAX_POSITIONS 8u
#define SOLVER_MAX_CANDIDATES 24u

typedef enum SolveOutcome { SOLVE_SOLVED = 1, SOLVE_NO_SOLUTION, SOLVE_BUDGET_EXHAUSTED } SolveOutcome;

typedef enum SolverStatus { SOLVER_OK = 0, SOLVER_INVALID_ARGUMENT } SolverStatus;

typedef struct SolveResult {
    SolveOutcome outcome;
    uint32_t nodes;                                 /* search nodes visited */
    uint32_t count;                                 /* positions filled (SOLVED only) */
    uint32_t chosen[SOLVER_MAX_POSITIONS];          /* candidate index per position */
} SolveResult;

/* `constraint` has one entry per slot of `proc`. `prefix` (may be NULL with prefix_count 0) fixes the first positions.
 * `budget` is the maximum number of nodes (1..1000000). `out` is zeroed first. */
SolverStatus solver_solve(const Procedure *proc, const SlotConstraint *constraint, const GroupRule *rules, size_t rule_count,
                          const MaterialCandidate *cand, size_t cand_count, uint8_t player, const uint32_t *prefix,
                          size_t prefix_count, uint32_t budget, SolveResult *out);

#endif
