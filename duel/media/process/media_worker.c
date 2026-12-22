#include "media_worker.h"

#include <stddef.h>
#include <string.h>

static int backend_ok(const WorkerBackend *b)
{
    return b != NULL && b->spawn != NULL && b->alive != NULL && b->terminate != NULL && b->kill != NULL;
}

WorkerStatus worker_init(MediaWorker *w, const WorkerBackend *backend, uint32_t max_restarts, uint32_t window, uint32_t grace)
{
    if (w == NULL || !backend_ok(backend) || max_restarts == 0u || max_restarts >= WORKER_CRASH_HISTORY || window == 0u ||
        grace == 0u) {
        return WORKER_INVALID_ARGUMENT;
    }
    memset(w, 0, sizeof *w);
    w->backend = *backend;
    w->state = WORKER_STOPPED;
    w->max_restarts = max_restarts;
    w->window = window;
    w->grace = grace;
    return WORKER_OK;
}

WorkerStatus worker_start(MediaWorker *w, uint32_t now)
{
    (void)now;
    if (w == NULL || !backend_ok(&w->backend)) {
        return WORKER_INVALID_ARGUMENT;
    }
    if (w->state != WORKER_STOPPED) {
        return WORKER_BAD_STATE;
    }
    if (w->backend.spawn(w->backend.user) != 0) {
        w->state = WORKER_DISABLED;
        return WORKER_SPAWN_FAILED;
    }
    w->state = WORKER_RUNNING;
    return WORKER_OK;
}

/* Records a crash and restarts or disables. */
static void crashed(MediaWorker *w, uint32_t now)
{
    uint32_t i;
    uint32_t inside = 0u;
    w->crash_count++;
    if (w->crash_n == WORKER_CRASH_HISTORY) {
        memmove(w->crash_at, w->crash_at + 1, (WORKER_CRASH_HISTORY - 1u) * sizeof w->crash_at[0]);
        w->crash_n--;
    }
    w->crash_at[w->crash_n++] = now;
    for (i = 0u; i < w->crash_n; i++) {
        if (now - w->crash_at[i] < w->window) {
            inside++;
        }
    }
    if (inside > w->max_restarts) {
        w->state = WORKER_DISABLED;
        return;
    }
    if (w->backend.spawn(w->backend.user) != 0) {
        w->state = WORKER_DISABLED;
        return;
    }
    w->restart_count++;
    w->state = WORKER_RUNNING;
}

void worker_tick(MediaWorker *w, uint32_t now)
{
    if (w == NULL || !backend_ok(&w->backend)) {
        return;
    }
    if (w->state == WORKER_RUNNING) {
        if (!w->backend.alive(w->backend.user)) {
            crashed(w, now);
        }
    } else if (w->state == WORKER_STOPPING) {
        if (!w->backend.alive(w->backend.user)) {
            w->state = WORKER_STOPPED;
        } else if (!w->killed && now - w->stop_requested_at >= w->grace) {
            w->backend.kill(w->backend.user);
            w->killed = 1u;
        }
    }
}

WorkerStatus worker_stop(MediaWorker *w, uint32_t now)
{
    if (w == NULL || !backend_ok(&w->backend)) {
        return WORKER_INVALID_ARGUMENT;
    }
    if (w->state != WORKER_RUNNING) {
        return WORKER_BAD_STATE;
    }
    w->backend.terminate(w->backend.user);
    w->state = WORKER_STOPPING;
    w->stop_requested_at = now;
    w->killed = 0u;
    return WORKER_OK;
}

WorkerStatus worker_report_unresponsive(MediaWorker *w, uint32_t now)
{
    if (w == NULL || !backend_ok(&w->backend)) {
        return WORKER_INVALID_ARGUMENT;
    }
    if (w->state != WORKER_RUNNING) {
        return WORKER_BAD_STATE;
    }
    w->backend.kill(w->backend.user);
    crashed(w, now);
    return WORKER_OK;
}

WorkerStatus worker_reset(MediaWorker *w)
{
    if (w == NULL || !backend_ok(&w->backend)) {
        return WORKER_INVALID_ARGUMENT;
    }
    if (w->state == WORKER_RUNNING || w->state == WORKER_STOPPING) {
        w->backend.kill(w->backend.user);
    }
    w->state = WORKER_STOPPED;
    w->killed = 0u;
    w->stop_requested_at = 0u;
    w->crash_count = 0u;
    w->restart_count = 0u;
    w->crash_n = 0u;
    memset(w->crash_at, 0, sizeof w->crash_at);
    return WORKER_OK;
}

int worker_available(const MediaWorker *w)
{
    return w != NULL && w->state == WORKER_RUNNING;
}
