/* The host side of the media worker as the duel sees it: a frame step that never waits, and decode requests that either go to a
 * live worker or are refused at once so that the default presentation is used.
 *
 * crash_host_frame is the only thing a frame needs from the media layer. It advances a tick counter, lets the worker manager notice a
 * crashed worker (restart, or DISABLED after too many crashes in a window) and lets the protocol layer notice requests whose deadline
 * passed (and tell the manager the worker is unresponsive). It calls only the non blocking operations of the backend, so a crashed or
 * hung worker costs the frame a bounded, tiny amount of work and never a wait.
 *
 * crash_host_request answers CRASH_UNAVAILABLE when the worker is not RUNNING: the caller uses the default presentation and this is
 * not an error of the duel. crash_host_result turns a request into one of: still PENDING, DONE (use the decoded media), FAILED
 * (timed out, worker error or reply too big: use the default presentation). A finished request is released by the call that reports it.
 *
 * Nothing here reads or writes a duel or a save: that independence is the point of the part, and the tests exercise it together with
 * the checkpoint writer and restore (a save written, damaged by a failing store, and restored while the worker crashes and restarts).
 *
 * Threading: host or simulation thread only. No allocation.
 */
#ifndef MEDIA_CRASH_H
#define MEDIA_CRASH_H

#include <stdint.h>

#include "../protocol/media_proto.h"

typedef struct CrashHost {
    MediaWorker worker;
    Mproto proto;
    uint32_t now;           /* ticks since init */
    uint32_t frames;        /* frames stepped */
    uint32_t timeouts;      /* requests that timed out so far */
} CrashHost;

typedef enum CrashStatus {
    CRASH_OK = 0,
    CRASH_INVALID_ARGUMENT,
    CRASH_UNAVAILABLE,      /* the worker is not running: use the default presentation */
    CRASH_REFUSED           /* the protocol refused the request (too big, no slot) */
} CrashStatus;

typedef enum CrashOutcome {
    CRASH_PENDING = 0,
    CRASH_DONE,
    CRASH_FAILED
} CrashOutcome;

/* Starts the worker. A spawn failure leaves it DISABLED and still returns CRASH_OK: the host runs without media. */
CrashStatus crash_host_init(CrashHost *h, const WorkerBackend *backend, uint32_t max_restarts, uint32_t window, uint32_t grace,
                            uint32_t max_request, uint32_t max_reply, uint32_t timeout);

/* One frame. Returns the number of requests that timed out in it. */
uint32_t crash_host_frame(CrashHost *h);

CrashStatus crash_host_request(CrashHost *h, uint16_t kind, uint32_t payload_length, uint32_t *id);

/* The worker answered request `id` (the transport calls this when it reads a reply). */
CrashStatus crash_host_reply(CrashHost *h, uint32_t id, uint32_t worker_status, uint32_t payload_length);

CrashStatus crash_host_result(CrashHost *h, uint32_t id, CrashOutcome *out);

/* A new duel: forgets crash history and the disabled flag, and starts the worker again. */
CrashStatus crash_host_new_duel(CrashHost *h);

#endif
