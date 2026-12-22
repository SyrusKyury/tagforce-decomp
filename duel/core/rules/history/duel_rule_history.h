/* Comparison of a rules history with a recorded one: the first divergence is reported.
 *
 * A History is an append-only list of rule steps (kind, subject, two values). hist_compare walks an expected and an actual
 * history in order and stops at the first step that differs: the index, the field and both values. A history that is a strict
 * prefix of the other reports a missing or an extra step at the first absent index. Nothing after the first divergence is
 * looked at, so one early difference is never buried under later consequences.
 * hist_from_order records what duel_order decided (each logged permutation, then the final sequence), so a replayed ordering
 * can be compared with a stored one.
 *
 * Honest limit (unknown U-W09J-1): no real TF1 capture exists yet (bridge parts not done). Any "expected" history is produced by
 * this engine itself, so a match proves reproducibility (regression), not fidelity to the original game.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_RULE_HISTORY_H
#define DUEL_RULE_HISTORY_H

#include <stdint.h>

#include "../simultaneous/duel_order.h"

#define HIST_MAX 64u

typedef enum HistKind {
    HK_ORDER_CHOICE = 1,    /* subject = segment, a = permutation packed 4 bits per position, b = count */
    HK_ORDER_FINAL = 2,     /* subject = position in the final sequence, a = trigger key, b = arrival seq */
    HK_RULE_STEP = 3        /* free use by other rules: subject, a, b are the caller's */
} HistKind;

typedef struct HistRecord {
    uint32_t kind;
    uint32_t subject;
    uint32_t a;
    uint32_t b;
} HistRecord;

typedef struct History {
    uint32_t count;
    HistRecord rec[HIST_MAX];
} History;

typedef enum HistStatus {
    HIST_OK = 0,
    HIST_INVALID_ARGUMENT,
    HIST_FULL
} HistStatus;

typedef enum HistField {
    HF_NONE = 0,
    HF_KIND,
    HF_SUBJECT,
    HF_A,
    HF_B,
    HF_MISSING,     /* expected has a step the actual history lacks */
    HF_EXTRA        /* actual has a step the expected history lacks */
} HistField;

typedef struct HistDivergence {
    uint32_t index;         /* 0-based step index */
    HistField field;
    uint32_t expected;
    uint32_t actual;
} HistDivergence;

void hist_init(History *h);
HistStatus hist_add(History *h, HistKind kind, uint32_t subject, uint32_t a, uint32_t b);

/* Records the plan's logged choices then the final sequence `fin` (n entries). */
HistStatus hist_from_order(History *h, const OrderPlan *plan, const PendingTrigger *fin, uint32_t n);

/* Returns 1 and fills `out` when the histories differ, 0 when equal, -1 on NULL arguments. */
int hist_compare(const History *expected, const History *actual, HistDivergence *out);

/* Stable 32-bit digest (FNV-1a over the fields, little endian) for logs; compare with hist_compare, not by digest. */
uint32_t hist_digest(const History *h);

#endif
