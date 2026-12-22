/* SCRIPT_BUDGET: the limits a script run must stay inside, and the classification of a run that went over.
 *
 * Limits: instructions (a count), memory (bytes the VM may hold), recursion (the VM's own call depth, reported by Lua as
 * "stack overflow"), and output (the size of the error text that is allowed to reach the host; longer text is cut, never
 * grown). A run that exceeds a limit is a diagnostic with code SCRIPT_BUDGET (content/errors), not a crash and not a hang.
 *
 * budget_run is the entry point the engine uses: it opens a fresh sandbox with the memory limit, runs the chunk, closes
 * the sandbox and classifies the outcome. A fresh state per run means one script cannot leave garbage that eats the next
 * script's budget.
 */
#ifndef SCRIPT_BUDGET_H
#define SCRIPT_BUDGET_H

#include <stddef.h>
#include <stdint.h>

#include "duel_lua.h"

typedef struct BudgetLimits {
    uint32_t instructions;      /* VM instructions, 1000 .. 100000000 */
    uint32_t memory_bytes;      /* 64 KiB .. 256 MiB */
    uint32_t output_bytes;      /* size of the error text copied out, 16 .. 4096 */
} BudgetLimits;

typedef enum BudgetOutcome {
    BUDGET_WITHIN = 0,          /* the script finished and returned its integer */
    BUDGET_INSTRUCTIONS,
    BUDGET_MEMORY,
    BUDGET_RECURSION,
    BUDGET_SCRIPT_FAULT,        /* a script error or a bad result that is not a budget problem */
    BUDGET_INVALID              /* bad arguments or bad limits */
} BudgetOutcome;

/* The default limits for a card script. */
BudgetLimits budget_defaults(void);

/* True when every limit is inside its range. */
int budget_limits_valid(const BudgetLimits *limits);

/* Maps a sandbox status and its error text to an outcome. `error` may be NULL. */
BudgetOutcome budget_classify(LuaSbStatus status, const char *error);

/* The diagnostic code name for an outcome: "SCRIPT_BUDGET" for the three budget outcomes, NULL otherwise. */
const char *budget_code(BudgetOutcome outcome);

/* Runs one chunk under the limits in a fresh sandbox. `error` receives at most limits->output_bytes - 1 characters and is
 * always terminated; its capacity `error_size` must be at least limits->output_bytes. */
BudgetOutcome budget_run(const BudgetLimits *limits, const char *chunk, size_t length, const char *chunk_name,
                         int64_t *result, char *error, size_t error_size);

#endif
