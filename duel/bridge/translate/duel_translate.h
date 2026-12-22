/* Translation of captures into one trace (trace-envelope, schema 1).
 *
 * The three captures (random draws, card moves, decisions) are separate lists. Their order relative to each other is not stored in
 * them, so the bridge keeps a Timeline: one entry per captured record, in the order the host performed them (stream and index
 * inside that stream). trans_build walks the timeline and writes one JSON line per entry:
 *   seq       1, 2, 3 ... in timeline order;
 *   cause, revision and rng_cursor are observed at capture time by the caller, never inferred from record counts.
 *   cause is zero for a root record, otherwise the sequence of an earlier causal record.
 *   rng_cursor must match the captured host cursor on RNG records.
 *   state_hash  asked from the caller's callback for that seq: the hash comes from the engine state, never from a capture.
 * The timeline must use every record of every capture exactly once, each stream in its own order; anything else is TRANS_MISMATCH.
 * A capture that dropped records (buffer full) cannot make a trace: TRANS_LOSSY. Output is bounded by the caller's buffer;
 * on any error nothing meaningful is left in it (buf[0] = 0) and `*length` is 0.
 * trans_header writes the first line (kind "header") from plain parameters.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_TRANSLATE_H
#define DUEL_TRANSLATE_H

#include <stddef.h>
#include <stdint.h>

#include "../capture-rng/duel_rngcap.h"
#include "../capture-move/duel_movecap.h"
#include "../capture-decision/duel_deccap.h"

#define TRANS_TIMELINE_MAX (RNGCAP_MAX + MOVECAP_MAX + DECCAP_MAX)

typedef enum TransStream {
    TS_RNG = 1,
    TS_MOVE = 2,
    TS_DECISION = 3
} TransStream;

typedef struct TimelineEntry {
    uint32_t stream;        /* a TransStream */
    uint32_t index;
    uint32_t cause;
    uint32_t revision;
    uint32_t rng_cursor;
} TimelineEntry;

typedef struct Timeline {
    uint32_t count;
    TimelineEntry entry[TRANS_TIMELINE_MAX];
} Timeline;

/* Writes the 64 hex digits of the state hash after record `seq` into `out` (65 bytes with the terminator). 0 = ok. */
typedef int (*StateHashFn)(void *user, uint32_t seq, char out[65]);

typedef struct HeaderParams {
    const char *duel;               /* [a-z0-9][a-z0-9._-]{0,63} */
    const char *build_revision;     /* 1..64 characters, no quote, backslash or control character */
    const char *logic_manifest;     /* 64 lowercase hex digits each */
    const char *strategy_manifest;
    const char *presentation_manifest;
    const char *initial_snapshot;
    const char *rng_algorithm;      /* [a-z0-9][a-z0-9-]{0,31} */
    uint64_t seed;
} HeaderParams;

typedef enum TransStatus {
    TRANS_OK = 0,
    TRANS_INVALID_ARGUMENT,
    TRANS_MISMATCH,         /* the timeline does not use every record exactly once, in order */
    TRANS_LOSSY,            /* a capture dropped records */
    TRANS_HASH_FAILED,      /* the state hash callback failed */
    TRANS_BUFFER_TOO_SMALL,
    TRANS_FORMAT_FAILED     /* a capture refused to format a record */
} TransStatus;

void timeline_init(Timeline *t);
TransStatus timeline_add(Timeline *t, TransStream stream, uint32_t index, uint32_t cause,
                         uint32_t revision, uint32_t rng_cursor);

TransStatus trans_header(const HeaderParams *p, char *buf, size_t buf_size);

/* Writes the trace body into an empty output buffer (use an offset to append after a header). Each line ends with '\n'. */
TransStatus trans_build(const Timeline *timeline, const RngCapture *rng, const MoveCapture *moves, const DecisionCapture *decisions,
                        StateHashFn hash, void *user, char *buf, size_t buf_size, size_t *length);

#endif
