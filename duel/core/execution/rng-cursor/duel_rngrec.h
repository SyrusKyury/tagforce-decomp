/* Random draws that are written to the journal, and the exact replay of them.
 *
 * Every draw the rules take goes through rngrec_draw_below. It takes the draw from the duel RNG and stages one journal
 * event of kind RNGREC_KIND with value[0] = the cursor AFTER the draw (as the trace kind "rng" requires) and value[1] = the
 * value drawn. If staging fails the generator is put back where it was, so a draw is never lost nor taken twice and the
 * journal and the cursor cannot disagree.
 *
 * Replay: given the seed and the sequence of bounds the rules used, rngrec_replay redraws everything and checks every
 * recorded RNG event, in order, for the same value and the same cursor. The first difference is reported with its position.
 * Bounds are not stored in the journal because the rules that re-execute the duel know them; replay therefore proves that
 * the same rules over the same seed produce the same draws.
 *
 * Threading: not thread safe; both objects belong to one duel. No allocation.
 */
#ifndef DUEL_RNGREC_H
#define DUEL_RNGREC_H

#include <stddef.h>
#include <stdint.h>

#include "../rng/duel_rng.h"
#include "../journal/duel_journal.h"

/* Journal kind code of a draw: the position of "rng" in trace/kinds/kinds.json (decision 0, event 1, rng 2, hash 3). */
#define RNGREC_KIND ((uint16_t)JOURNAL_KIND_RNG)

typedef enum RngRecStatus {
    RNGREC_OK = 0,
    RNGREC_INVALID_ARGUMENT,    /* null pointer or a bound of zero */
    RNGREC_JOURNAL_ERROR,       /* no open transaction or the journal is full; the generator is unchanged */
    RNGREC_RNG_ERROR,           /* the generator refused (exhausted or rejected); the generator is unchanged */
    RNGREC_VALUE_MISMATCH,      /* replay drew another value than the journal holds */
    RNGREC_CURSOR_MISMATCH,     /* replay reached another cursor than the journal holds */
    RNGREC_BOUND_COUNT          /* the journal has more or fewer RNG events than bounds supplied */
} RngRecStatus;

/* Draws a value below `bound`, records it, and returns it in `out`. */
RngRecStatus rngrec_draw_below(DuelRng *rng, Journal *journal, uint32_t bound, uint32_t *out);

/* Number of committed RNG events in the journal. */
uint32_t rngrec_count(const Journal *journal);

/* Replays from cursor 0 of `seed`. On a mismatch `first_bad` (may be NULL) is the 0-based index among RNG events. */
RngRecStatus rngrec_replay(uint64_t seed, const Journal *journal, const uint32_t *bounds, size_t bound_count,
                           uint32_t *first_bad);

#endif
