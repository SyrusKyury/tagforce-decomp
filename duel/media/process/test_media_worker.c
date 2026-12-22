#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "media_worker.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

typedef struct Fake {
    int alive;
    int spawn_fails;
    int stubborn;           /* ignores terminate */
    uint32_t spawns;
    uint32_t terminates;
    uint32_t kills;
} Fake;

static int f_spawn(void *u)
{
    Fake *f = (Fake *)u;
    f->spawns++;
    if (f->spawn_fails) {
        return 1;
    }
    f->alive = 1;
    return 0;
}

static int f_alive(void *u)
{
    return ((Fake *)u)->alive;
}

static void f_terminate(void *u)
{
    Fake *f = (Fake *)u;
    f->terminates++;
    if (!f->stubborn) {
        f->alive = 0;
    }
}

static void f_kill(void *u)
{
    Fake *f = (Fake *)u;
    f->kills++;
    f->alive = 0;
}

static WorkerBackend backend(Fake *f)
{
    WorkerBackend b = {f_spawn, f_alive, f_terminate, f_kill, f};
    return b;
}

static void test_a_started_worker_runs_and_is_available(void)
{
    MediaWorker w;
    Fake f;
    WorkerBackend b;
    memset(&f, 0, sizeof f);
    b = backend(&f);
    CHECK(worker_init(&w, &b, 2u, 100u, 10u) == WORKER_OK);
    CHECK(!worker_available(&w) && w.state == WORKER_STOPPED);
    CHECK(worker_start(&w, 0u) == WORKER_OK && worker_available(&w) && f.spawns == 1u);
    worker_tick(&w, 5u);
    CHECK(worker_available(&w) && w.crash_count == 0u);
    CHECK(worker_start(&w, 6u) == WORKER_BAD_STATE && f.spawns == 1u);
    PASS("a_started_worker_runs_and_is_available");
}

static void test_a_crash_restarts_the_worker_and_never_blocks(void)
{
    MediaWorker w;
    Fake f;
    WorkerBackend b;
    memset(&f, 0, sizeof f);
    b = backend(&f);
    CHECK(worker_init(&w, &b, 2u, 100u, 10u) == WORKER_OK && worker_start(&w, 0u) == WORKER_OK);
    f.alive = 0;                       /* the worker dies */
    CHECK(!f.alive);
    worker_tick(&w, 10u);
    CHECK(worker_available(&w) && w.crash_count == 1u && w.restart_count == 1u && f.spawns == 2u);
    PASS("a_crash_restarts_the_worker_and_never_blocks");
}

static void test_too_many_crashes_in_the_window_disable_the_worker_until_reset(void)
{
    MediaWorker w;
    Fake f;
    WorkerBackend b;
    memset(&f, 0, sizeof f);
    b = backend(&f);
    CHECK(worker_init(&w, &b, 2u, 100u, 10u) == WORKER_OK && worker_start(&w, 0u) == WORKER_OK);
    f.alive = 0;
    worker_tick(&w, 10u);              /* crash 1: restart */
    f.alive = 0;
    worker_tick(&w, 20u);              /* crash 2: restart */
    CHECK(worker_available(&w) && w.restart_count == 2u);
    f.alive = 0;
    worker_tick(&w, 30u);              /* crash 3 inside the window: disabled */
    CHECK(!worker_available(&w) && w.state == WORKER_DISABLED && f.spawns == 3u);
    worker_tick(&w, 40u);
    CHECK(w.state == WORKER_DISABLED && worker_start(&w, 50u) == WORKER_BAD_STATE);
    CHECK(worker_reset(&w) == WORKER_OK && w.state == WORKER_STOPPED && w.crash_count == 0u);
    CHECK(worker_start(&w, 60u) == WORKER_OK && worker_available(&w));
    PASS("too_many_crashes_in_the_window_disable_the_worker_until_reset");
}

static void test_crashes_spread_over_time_do_not_disable_the_worker(void)
{
    MediaWorker w;
    Fake f;
    WorkerBackend b;
    uint32_t t;
    memset(&f, 0, sizeof f);
    b = backend(&f);
    CHECK(worker_init(&w, &b, 2u, 100u, 10u) == WORKER_OK && worker_start(&w, 0u) == WORKER_OK);
    for (t = 1u; t <= 6u; t++) {
        f.alive = 0;
        worker_tick(&w, t * 150u);
        CHECK(worker_available(&w));
    }
    CHECK(w.crash_count == 6u && w.restart_count == 6u);
    PASS("crashes_spread_over_time_do_not_disable_the_worker");
}

static void test_an_unresponsive_worker_is_killed_and_handled_as_a_crash(void)
{
    MediaWorker w;
    Fake f;
    WorkerBackend b;
    memset(&f, 0, sizeof f);
    b = backend(&f);
    CHECK(worker_init(&w, &b, 2u, 100u, 10u) == WORKER_OK && worker_start(&w, 0u) == WORKER_OK);
    CHECK(worker_report_unresponsive(&w, 7u) == WORKER_OK);
    CHECK(f.kills == 1u && w.crash_count == 1u && worker_available(&w) && f.spawns == 2u);
    CHECK(worker_stop(&w, 8u) == WORKER_OK && worker_report_unresponsive(&w, 9u) == WORKER_BAD_STATE);
    PASS("an_unresponsive_worker_is_killed_and_handled_as_a_crash");
}

static void test_a_polite_stop_finishes_and_a_stubborn_worker_is_killed_after_the_grace(void)
{
    MediaWorker w;
    Fake f;
    WorkerBackend b;
    memset(&f, 0, sizeof f);
    b = backend(&f);
    CHECK(worker_init(&w, &b, 2u, 100u, 10u) == WORKER_OK && worker_start(&w, 0u) == WORKER_OK);
    CHECK(worker_stop(&w, 5u) == WORKER_OK && w.state == WORKER_STOPPING && !worker_available(&w));
    worker_tick(&w, 6u);
    CHECK(w.state == WORKER_STOPPED && f.kills == 0u && f.terminates == 1u);
    f.stubborn = 1;
    CHECK(worker_start(&w, 10u) == WORKER_OK && worker_stop(&w, 20u) == WORKER_OK);
    worker_tick(&w, 25u);
    CHECK(w.state == WORKER_STOPPING && f.kills == 0u);
    worker_tick(&w, 30u);              /* grace of 10 ticks used: kill */
    CHECK(f.kills == 1u && w.state == WORKER_STOPPING);
    worker_tick(&w, 31u);
    CHECK(w.state == WORKER_STOPPED && f.kills == 1u);
    PASS("a_polite_stop_finishes_and_a_stubborn_worker_is_killed_after_the_grace");
}

static void test_a_spawn_failure_disables_the_worker_without_an_error_for_the_duel(void)
{
    MediaWorker w;
    Fake f;
    WorkerBackend b;
    memset(&f, 0, sizeof f);
    f.spawn_fails = 1;
    b = backend(&f);
    CHECK(worker_init(&w, &b, 2u, 100u, 10u) == WORKER_OK);
    CHECK(worker_start(&w, 0u) == WORKER_SPAWN_FAILED && w.state == WORKER_DISABLED && !worker_available(&w));
    f.spawn_fails = 0;
    CHECK(worker_reset(&w) == WORKER_OK && worker_start(&w, 1u) == WORKER_OK);
    /* a restart that fails after a crash disables as well */
    f.alive = 0;
    f.spawn_fails = 1;
    worker_tick(&w, 5u);
    CHECK(w.state == WORKER_DISABLED && w.restart_count == 0u && w.crash_count == 1u);
    PASS("a_spawn_failure_disables_the_worker_without_an_error_for_the_duel");
}

static void test_reset_kills_a_live_worker_and_clears_history(void)
{
    MediaWorker w;
    Fake f;
    WorkerBackend b;
    memset(&f, 0, sizeof f);
    b = backend(&f);
    CHECK(worker_init(&w, &b, 2u, 100u, 10u) == WORKER_OK && worker_start(&w, 0u) == WORKER_OK);
    f.alive = 0;
    worker_tick(&w, 1u);
    CHECK(w.crash_n == 1u);
    CHECK(worker_reset(&w) == WORKER_OK && f.kills == 1u && w.crash_n == 0u && w.state == WORKER_STOPPED);
    PASS("reset_kills_a_live_worker_and_clears_history");
}

static void test_bad_arguments_are_refused(void)
{
    MediaWorker w;
    Fake f;
    WorkerBackend b;
    WorkerBackend nob;
    memset(&f, 0, sizeof f);
    b = backend(&f);
    nob = b;
    nob.kill = NULL;
    CHECK(worker_init(NULL, &b, 2u, 100u, 10u) == WORKER_INVALID_ARGUMENT);
    CHECK(worker_init(&w, NULL, 2u, 100u, 10u) == WORKER_INVALID_ARGUMENT);
    CHECK(worker_init(&w, &nob, 2u, 100u, 10u) == WORKER_INVALID_ARGUMENT);
    CHECK(worker_init(&w, &b, 0u, 100u, 10u) == WORKER_INVALID_ARGUMENT);
    CHECK(worker_init(&w, &b, WORKER_CRASH_HISTORY, 100u, 10u) == WORKER_INVALID_ARGUMENT);
    CHECK(worker_init(&w, &b, 2u, 0u, 10u) == WORKER_INVALID_ARGUMENT && worker_init(&w, &b, 2u, 100u, 0u) == WORKER_INVALID_ARGUMENT);
    CHECK(worker_start(NULL, 0u) == WORKER_INVALID_ARGUMENT && worker_stop(NULL, 0u) == WORKER_INVALID_ARGUMENT);
    CHECK(worker_report_unresponsive(NULL, 0u) == WORKER_INVALID_ARGUMENT && worker_reset(NULL) == WORKER_INVALID_ARGUMENT);
    worker_tick(NULL, 0u);
    CHECK(!worker_available(NULL));
    CHECK(worker_init(&w, &b, 2u, 100u, 10u) == WORKER_OK && worker_stop(&w, 0u) == WORKER_BAD_STATE);
    PASS("bad_arguments_are_refused");
}

int main(void)
{
    test_a_started_worker_runs_and_is_available();
    test_a_crash_restarts_the_worker_and_never_blocks();
    test_too_many_crashes_in_the_window_disable_the_worker_until_reset();
    test_crashes_spread_over_time_do_not_disable_the_worker();
    test_an_unresponsive_worker_is_killed_and_handled_as_a_crash();
    test_a_polite_stop_finishes_and_a_stubborn_worker_is_killed_after_the_grace();
    test_a_spawn_failure_disables_the_worker_without_an_error_for_the_duel();
    test_reset_kills_a_live_worker_and_clears_history();
    test_bad_arguments_are_refused();
    return 0;
}
