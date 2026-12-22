/* Checkpoint of the status layer: statuses, deadlines and effect copies/grants, written and restored as one unit.
 *
 * Format (version 1): the 4 bytes "STCP", a little-endian u32 version, the body, then the SHA-256 of the body. All integers are
 * little-endian u32; there is no struct padding in the stream. The body holds the StatusStore, the Schedule (so pending
 * deadlines survive) and the EffectBook (printed keys, copies, grants).
 * Restore verifies in this order: size and magic, version (a different major is refused), hash, then every field of every record
 * (counts within their bounds, enums known, ids consecutive, deadlines pointing at statuses that exist, ...). It builds the
 * result in private temporaries and copies it into the caller's structures only when all of it is valid: all or nothing.
 * Writing is deterministic: the same state always gives the same bytes (so "restore then run" can be compared byte for byte
 * with "run uninterrupted").
 *
 * Threading: one duel; not thread safe. No allocation (temporaries are on the stack, about 40 KB).
 */
#ifndef DUEL_STATUS_CP_H
#define DUEL_STATUS_CP_H

#include <stddef.h>
#include <stdint.h>

#include "../copy/duel_copy.h"
#include "../model/duel_status.h"
#include "../time/duel_time.h"

#define STCP_VERSION 1u
#define STCP_MAX_BYTES 65536u

typedef enum StcpStatus {
    STCP_OK = 0,
    STCP_INVALID_ARGUMENT,
    STCP_BUFFER_TOO_SMALL,      /* writing: `needed` says how many bytes */
    STCP_TRUNCATED,
    STCP_BAD_MAGIC,
    STCP_BAD_VERSION,
    STCP_BAD_HASH,
    STCP_INVALID_CONTENT
} StcpStatus;

/* `len` receives the number of bytes written (or needed). */
StcpStatus stcp_write(const StatusStore *store, const Schedule *sched, const EffectBook *book, uint8_t *buf, size_t cap, size_t *len);

/* On any non-OK status the three structures are left exactly as they were. */
StcpStatus stcp_restore(StatusStore *store, Schedule *sched, EffectBook *book, const uint8_t *buf, size_t len);

#endif
