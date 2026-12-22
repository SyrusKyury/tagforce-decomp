/* Evaluation of modifiers that depend on each other, with cycle detection.
 *
 * A RuleSet works on up to CYC_MAX_STATS integer statistics (index 0..n-1, each with a base value). A rule says: when statistic
 * `cond_stat` compares to `threshold` as `op` (>= or <), add `delta` to statistic `target`. The effective state is a fixed point:
 * state = base + sum of the deltas of the rules whose condition holds IN that state.
 * cycle_evaluate iterates from the base state: next = f(current). It stops
 *   CYC_CONVERGED  when next == current (a fixed point; the state and the number of iterations are reported);
 *   CYC_CYCLE      when a state repeats without being a fixed point (an oscillation): the participants are the rules whose
 *                  condition value differs between states of the loop, in rule order. NO winner is picked, nothing is disabled,
 *                  and the state written is the base state (a controlled fault, never an arbitrary value);
 *   CYC_BUDGET     when `budget` iterations pass without either (no hang, ever).
 * Pure function of the inputs: same rules, same result. Complexity is O(budget * rules).
 * Unknown U-W07H-1: real TF1 precedence between interacting modifiers (spec question Q05) is not known; this module only detects
 * and reports, it does not decide a winner.
 *
 * Threading: reentrant, no globals. No allocation.
 */
#ifndef DUEL_CYCLE_H
#define DUEL_CYCLE_H

#include <stdint.h>

#define CYC_MAX_STATS 4u
#define CYC_MAX_RULES 16u
#define CYC_MAX_HISTORY 64u

typedef enum CycOp { CYC_GE = 1, CYC_LT } CycOp;

typedef struct CycRule {
    uint32_t id;                /* nonzero, reported as participant */
    uint8_t cond_stat;
    uint8_t op;                 /* a CycOp */
    int32_t threshold;
    uint8_t target;
    int32_t delta;
} CycRule;

typedef struct RuleSet {
    uint32_t stat_count;
    int32_t base[CYC_MAX_STATS];
    uint32_t rule_count;
    CycRule rule[CYC_MAX_RULES];
} RuleSet;

typedef enum CycOutcome { CYC_CONVERGED = 1, CYC_CYCLE, CYC_BUDGET } CycOutcome;

typedef struct CycResult {
    CycOutcome outcome;
    uint32_t iterations;
    int32_t state[CYC_MAX_STATS];
    uint32_t participant_count;
    uint32_t participant[CYC_MAX_RULES];
} CycResult;

typedef enum CycStatus { CYC_OK = 0, CYC_INVALID_ARGUMENT } CycStatus;

/* `budget` 1..CYC_MAX_HISTORY. `out` is zeroed first. */
CycStatus cycle_evaluate(const RuleSet *set, uint32_t budget, CycResult *out);

#endif
