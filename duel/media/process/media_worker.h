/* Lifetime of the media worker: the isolated place where untrusted media is decoded.
 *
 * The worker may be a process or a thread; this module does not care. The host gives it four operations (a backend):
 *   spawn      start the worker, 0 on success;
 *   alive      1 while the worker runs;
 *   terminate  ask it to stop (polite, never waits);
 *   kill       force it to stop (never waits).
 * Nothing here blocks or sleeps: time is a tick counter the caller passes in (a frame count or milliseconds), and the state moves
 * only when worker_tick is called, so a crash or a hang of the worker can never stall the duel or the renderer.
 *
 * States: STOPPED -> RUNNING (worker_start). RUNNING -> CRASHED when alive() says no, or when the protocol layer reports the worker
 * unresponsive (worker_report_unresponsive: the worker is killed first). A crash restarts the worker at once unless more than
 * `max_restarts` crashes fall inside the last `window` ticks: then the worker is DISABLED, and stays so until worker_reset
 * (the start of the next duel). RUNNING -> STOPPING (worker_stop, terminate asked) -> STOPPED when alive() says no; if it is still
 * alive `grace` ticks after the request it is killed and the state becomes STOPPED at the next tick.
 * worker_available is true only in RUNNING. Anything that needs media must check it and use the default presentation otherwise:
 * a missing worker is a normal condition, never a gameplay error.
 *
 * Threading: called from the simulation or host thread only. No allocation.
 */
#ifndef MEDIA_WORKER_H
#define MEDIA_WORKER_H

#include <stdint.h>

#define WORKER_CRASH_HISTORY 8u

typedef struct WorkerBackend {
    int (*spawn)(void *user);
    int (*alive)(void *user);
    void (*terminate)(void *user);
    void (*kill)(void *user);
    void *user;
} WorkerBackend;

typedef enum WorkerState {
    WORKER_STOPPED = 0,
    WORKER_RUNNING,
    WORKER_STOPPING,
    WORKER_DISABLED
} WorkerState;

typedef struct MediaWorker {
    WorkerBackend backend;
    uint32_t state;
    uint32_t max_restarts;      /* at most this many crashes per window; one more disables the worker (1..WORKER_CRASH_HISTORY-1) */
    uint32_t window;            /* ticks */
    uint32_t grace;             /* ticks a polite stop may take */
    uint32_t stop_requested_at;
    uint32_t killed;            /* 1 once kill() was issued for this stop */
    uint32_t crash_count;       /* total crashes */
    uint32_t restart_count;     /* total successful restarts */
    uint32_t crash_at[WORKER_CRASH_HISTORY];     /* tick of the latest crashes, oldest first */
    uint32_t crash_n;           /* entries used in crash_at */
} MediaWorker;

typedef enum WorkerStatus {
    WORKER_OK = 0,
    WORKER_INVALID_ARGUMENT,
    WORKER_BAD_STATE,           /* the call does not fit the state (e.g. start while running) */
    WORKER_SPAWN_FAILED         /* spawn reported failure; the worker is DISABLED for this duel */
} WorkerStatus;

WorkerStatus worker_init(MediaWorker *w, const WorkerBackend *backend, uint32_t max_restarts, uint32_t window, uint32_t grace);

/* STOPPED -> RUNNING. A spawn failure disables the worker. */
WorkerStatus worker_start(MediaWorker *w, uint32_t now);

/* The state machine step. Cheap and non blocking; call every frame. */
void worker_tick(MediaWorker *w, uint32_t now);

/* RUNNING -> STOPPING. */
WorkerStatus worker_stop(MediaWorker *w, uint32_t now);

/* The protocol layer found the worker unresponsive: kill it and treat it as a crash. */
WorkerStatus worker_report_unresponsive(MediaWorker *w, uint32_t now);

/* A new duel: forgets crash history and the disabled flag; the worker must be stopped (kills it if it is not). */
WorkerStatus worker_reset(MediaWorker *w);

int worker_available(const MediaWorker *w);

#endif
