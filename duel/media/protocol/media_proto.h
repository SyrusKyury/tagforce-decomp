/* Request and reply protocol between the host and the media worker.
 *
 * Framing: every message starts with a 16 byte header, little endian: magic "MDW1" (u32), kind (u16), flags (u16, must be 0),
 * request id (u32), payload length (u32). A header with another magic, a nonzero flag, id 0 or a length above the limit of its
 * direction is refused before any payload is read (MPROTO_BAD_FRAME / MPROTO_TOO_BIG): sizes are checked from the header, never
 * trusted from the payload.
 * Requests: mproto_request takes a slot (MPROTO_SLOTS pending at most), gives the next id (1, 2, 3 ... never reused in a session)
 * and a deadline of `timeout` ticks. A request larger than the request limit is refused and takes no slot.
 * Replies: mproto_reply matches the id of a PENDING request. A reply for an id that is unknown, already answered or already timed
 * out is IGNORED (late and foreign replies never change a result). A reply larger than the reply limit turns the request into
 * TOO_BIG; a reply whose worker status is nonzero turns it into WORKER_ERROR; otherwise DONE.
 * Timeouts: mproto_tick marks every pending request whose deadline has passed as TIMED_OUT and counts them. mproto_poll_worker does
 * that and, when something timed out, tells the worker manager the worker is unresponsive (it kills and restarts or disables it);
 * the host never waits. The slot of a finished request is freed by mproto_release; the result stays readable until then.
 *
 * Threading: host or simulation thread only. No allocation.
 */
#ifndef MEDIA_PROTO_H
#define MEDIA_PROTO_H

#include <stddef.h>
#include <stdint.h>

#include "../process/media_worker.h"

#define MPROTO_MAGIC 0x3157444Du        /* "MDW1" little endian */
#define MPROTO_HEADER_SIZE 16u
#define MPROTO_SLOTS 8u

typedef struct MprotoHeader {
    uint16_t kind;
    uint32_t id;
    uint32_t length;
} MprotoHeader;

typedef enum MprotoState {
    MPROTO_FREE = 0,
    MPROTO_PENDING,
    MPROTO_DONE,
    MPROTO_TIMED_OUT,
    MPROTO_REPLY_TOO_BIG,
    MPROTO_WORKER_ERROR
} MprotoState;

typedef struct MprotoSlot {
    uint32_t state;
    uint32_t id;
    uint32_t deadline;
    uint16_t kind;
    uint32_t reply_length;
} MprotoSlot;

typedef struct Mproto {
    uint32_t max_request;       /* bytes */
    uint32_t max_reply;
    uint32_t timeout;           /* ticks */
    uint32_t next_id;
    MprotoSlot slot[MPROTO_SLOTS];
} Mproto;

typedef enum MprotoStatus {
    MPROTO_OK = 0,
    MPROTO_INVALID_ARGUMENT,
    MPROTO_BAD_FRAME,
    MPROTO_TOO_BIG,
    MPROTO_NO_SLOT,
    MPROTO_IGNORED,             /* a late, repeated or foreign reply */
    MPROTO_NOT_FOUND
} MprotoStatus;

MprotoStatus mproto_init(Mproto *p, uint32_t max_request, uint32_t max_reply, uint32_t timeout);

/* Writes a header into out[MPROTO_HEADER_SIZE]. `limit` is the largest length allowed. */
MprotoStatus mproto_encode(const MprotoHeader *h, uint32_t limit, uint8_t *out);
MprotoStatus mproto_decode(const uint8_t *in, size_t in_size, uint32_t limit, MprotoHeader *h);

MprotoStatus mproto_request(Mproto *p, uint32_t now, uint16_t kind, uint32_t payload_length, uint32_t *id);
MprotoStatus mproto_reply(Mproto *p, uint32_t id, uint32_t worker_status, uint32_t payload_length);

/* Returns how many requests timed out in this call. */
uint32_t mproto_tick(Mproto *p, uint32_t now);
uint32_t mproto_poll_worker(Mproto *p, MediaWorker *w, uint32_t now);

MprotoStatus mproto_result(const Mproto *p, uint32_t id, MprotoState *state, uint32_t *reply_length);
MprotoStatus mproto_release(Mproto *p, uint32_t id);

#endif
