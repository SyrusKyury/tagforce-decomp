/* Capture of random draws without changing them.
 *
 * The host draws through its own generator (a callback). rngcap_draw calls that callback exactly once, hands its value back
 * unchanged, and only afterwards writes a record: the host RNG cursor after the draw (including rejected raw samples), the bound that was
 * asked and the value that came back. Capture never alters the value, never adds or drops a call and never reorders: with capture
 * on or off (cap == NULL) the host sees the same calls and the engine gets the same numbers.
 * A failed draw (the callback reports an error) is not a draw: nothing is recorded, the failure is
 * counted and passed on. If a failed draw consumes samples, the capture is marked lossy.
 * The buffer is bounded (RNGCAP_MAX records). When it is full the draw still happens and still returns its value; the record is
 * dropped and counted, so a lossy capture says so (`dropped`) and the cursor stays exact.
 * rngcap_format writes one record as a trace-envelope line (kind "rng") for the caller's seq, cause, revision and state hash.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_RNGCAP_H
#define DUEL_RNGCAP_H

#include <stddef.h>
#include <stdint.h>

#define RNGCAP_MAX 256u

/* Return the real cursor on success and failure. 0 = ok. */
typedef int (*HostDraw)(void *user, uint32_t bound, uint32_t *out, uint32_t *cursor_after);

typedef struct RngRecord {
    uint32_t cursor;        /* raw samples consumed after this draw */
    uint32_t bound;
    uint32_t value;
} RngRecord;

typedef struct RngCapture {
    uint32_t cursor;
    uint32_t count;         /* records kept */
    uint32_t dropped;       /* draws or cursor changes that could not be recorded */
    uint32_t failed;        /* failed draws */
    RngRecord rec[RNGCAP_MAX];
} RngCapture;

typedef enum RngCapStatus {
    RNGCAP_OK = 0,
    RNGCAP_INVALID_ARGUMENT,    /* null callback/out, zero bound */
    RNGCAP_HOST_FAILED,         /* the callback failed; nothing recorded */
    RNGCAP_BUFFER_TOO_SMALL,    /* rngcap_format: text does not fit; nothing written */
    RNGCAP_NO_SUCH_RECORD
} RngCapStatus;

void rngcap_init(RngCapture *cap);

/* `cap` may be NULL: capture off, same behavior otherwise. */
RngCapStatus rngcap_draw(RngCapture *cap, HostDraw draw, void *user, uint32_t bound, uint32_t *out);

/* One line, no trailing newline. `state_hash` is 64 lowercase hex digits supplied by the caller. */
RngCapStatus rngcap_format(const RngCapture *cap, uint32_t index, uint32_t seq, uint32_t cause, uint32_t revision,
                           const char *state_hash, char *buf, size_t buf_size);

#endif
