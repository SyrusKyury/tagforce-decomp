/* Shadow comparison: the first difference between an expected and an actual trace.
 *
 * Same contract as duel/trace/diff/first_difference.py, for C hosts. Both inputs are JSON Lines text (trace-envelope). They are
 * compared line by line, in this order, stopping at the first difference:
 *   1. a line that exists on one side only: reason SHADOW_MISSING (expected has it) or SHADOW_EXTRA (actual has it);
 *   2. inside a line, fields in sorted key order, depth first: an object is walked key by key (path "rng.seed"), an array element
 *      by element (path "choices[0]"); a key present on one side only is reported with the value "<absent>" on the other.
 * Values are compared as text with the whitespace outside strings removed, so formatting that does not change meaning is not a
 * difference. Numbers are NOT normalised ("1" and "1.0" differ): the traces are written by canonical writers.
 * Blank lines are skipped. A line that is not a JSON object (or is nested deeper than SHADOW_DEPTH, or has more than SHADOW_ITEMS
 * members) is SHADOW_BAD_JSON with the line number; no partial report.
 * The report says where (line, seq of the expected record, 0 for the header, path), what was expected and what the shadow produced.
 *
 * Threading: pure; no allocation (bounded recursion and stack arrays).
 */
#ifndef DUEL_SHADOW_H
#define DUEL_SHADOW_H

#include <stddef.h>
#include <stdint.h>

#define SHADOW_TEXT_MAX 320u
#define SHADOW_PATH_MAX 96u
#define SHADOW_ITEMS 32u
#define SHADOW_DEPTH 6u

typedef enum ShadowReason {
    SHADOW_SAME = 0,
    SHADOW_FIELD,
    SHADOW_MISSING,
    SHADOW_EXTRA
} ShadowReason;

typedef enum ShadowStatus {
    SHADOW_OK = 0,              /* compared; see the report reason (SHADOW_SAME when equal) */
    SHADOW_INVALID_ARGUMENT,
    SHADOW_BAD_JSON             /* `bad_line` of the report says which line (1-based) and on which side */
} ShadowStatus;

typedef struct ShadowReport {
    ShadowReason reason;
    uint32_t line;              /* 1-based */
    uint32_t seq;               /* seq of the expected record (of the actual one for SHADOW_EXTRA); 0 for the header */
    char path[SHADOW_PATH_MAX]; /* "" when a whole record is missing or extra */
    char expected[SHADOW_TEXT_MAX];
    char actual[SHADOW_TEXT_MAX];
    uint32_t bad_line;          /* with SHADOW_BAD_JSON */
    uint32_t bad_side;          /* 1 expected, 2 actual */
} ShadowReport;

ShadowStatus shadow_compare(const char *expected, const char *actual, ShadowReport *report);

/* One line of text for a log: "line 4 (seq 3), field rng_cursor: expected 1, got 2" or "no difference". */
size_t shadow_describe(const ShadowReport *report, char *buf, size_t buf_size);

#endif
