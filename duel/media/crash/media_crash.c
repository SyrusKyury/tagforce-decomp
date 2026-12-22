#include "media_crash.h"

#include <string.h>

CrashStatus crash_host_init(CrashHost *h, const WorkerBackend *backend, uint32_t max_restarts, uint32_t window, uint32_t grace,
                            uint32_t max_request, uint32_t max_reply, uint32_t timeout)
{
    if (h == NULL || backend == NULL) {
        return CRASH_INVALID_ARGUMENT;
    }
    memset(h, 0, sizeof *h);
    if (worker_init(&h->worker, backend, max_restarts, window, grace) != WORKER_OK ||
        mproto_init(&h->proto, max_request, max_reply, timeout) != MPROTO_OK) {
        return CRASH_INVALID_ARGUMENT;
    }
    (void)worker_start(&h->worker, 0u);         /* a failed spawn disables the worker; the host goes on without media */
    return CRASH_OK;
}

uint32_t crash_host_frame(CrashHost *h)
{
    uint32_t timed_out;
    if (h == NULL) {
        return 0u;
    }
    h->now++;
    h->frames++;
    worker_tick(&h->worker, h->now);
    timed_out = mproto_poll_worker(&h->proto, &h->worker, h->now);
    h->timeouts += timed_out;
    return timed_out;
}

CrashStatus crash_host_request(CrashHost *h, uint16_t kind, uint32_t payload_length, uint32_t *id)
{
    if (h == NULL || id == NULL) {
        return CRASH_INVALID_ARGUMENT;
    }
    if (!worker_available(&h->worker)) {
        return CRASH_UNAVAILABLE;
    }
    return mproto_request(&h->proto, h->now, kind, payload_length, id) == MPROTO_OK ? CRASH_OK : CRASH_REFUSED;
}

CrashStatus crash_host_reply(CrashHost *h, uint32_t id, uint32_t worker_status, uint32_t payload_length)
{
    if (h == NULL) {
        return CRASH_INVALID_ARGUMENT;
    }
    /* A late or foreign reply is ignored by the protocol layer: not an error here. */
    (void)mproto_reply(&h->proto, id, worker_status, payload_length);
    return CRASH_OK;
}

CrashStatus crash_host_result(CrashHost *h, uint32_t id, CrashOutcome *out)
{
    MprotoState st;
    uint32_t len;
    if (h == NULL || out == NULL) {
        return CRASH_INVALID_ARGUMENT;
    }
    if (mproto_result(&h->proto, id, &st, &len) != MPROTO_OK) {
        return CRASH_INVALID_ARGUMENT;
    }
    if (st == MPROTO_PENDING) {
        *out = CRASH_PENDING;
        return CRASH_OK;
    }
    *out = (st == MPROTO_DONE) ? CRASH_DONE : CRASH_FAILED;
    (void)mproto_release(&h->proto, id);
    return CRASH_OK;
}

CrashStatus crash_host_new_duel(CrashHost *h)
{
    if (h == NULL) {
        return CRASH_INVALID_ARGUMENT;
    }
    if (worker_reset(&h->worker) != WORKER_OK) {
        return CRASH_INVALID_ARGUMENT;
    }
    (void)worker_start(&h->worker, h->now);
    return CRASH_OK;
}
