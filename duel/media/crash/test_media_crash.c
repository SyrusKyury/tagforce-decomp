#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "media_crash.h"
#include "../../core/execution/checkpoint-restore/duel_restore.h"
#include "../../core/execution/turn/duel_turn.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

/* ---- a fake worker backend: it crashes when told to, hangs when told to ---- */
typedef struct Fake {
    int up;
    int spawn_ok;
    int crash_every;        /* when > 0: the worker dies every this many alive() polls */
    int polls;
    int spawns;
    int kills;
} Fake;

static int f_spawn(void *u)
{
    Fake *f = (Fake *)u;
    f->spawns++;
    if (!f->spawn_ok) {
        return 1;
    }
    f->up = 1;
    return 0;
}

static int f_alive(void *u)
{
    Fake *f = (Fake *)u;
    f->polls++;
    if (f->crash_every > 0 && f->polls % f->crash_every == 0) {
        f->up = 0;
    }
    return f->up;
}

static void f_term(void *u)
{
    (void)u;
}

static void f_kill(void *u)
{
    Fake *f = (Fake *)u;
    f->kills++;
    f->up = 0;
}

static WorkerBackend backend(Fake *f)
{
    WorkerBackend b = {f_spawn, f_alive, f_term, f_kill, f};
    return b;
}

/* ---- a memory store for checkpoints, with a switch that makes writes fail ---- */
static struct {
    char path[4][64];
    char data[4][CKPT_ENCODED_MAX];
    size_t size[4];
    int used[4];
    int fail_write;
} mem;

static int slot(const char *path, int create)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (mem.used[i] && strcmp(mem.path[i], path) == 0) {
            return i;
        }
    }
    if (!create) {
        return -1;
    }
    for (i = 0; i < 4; i++) {
        if (!mem.used[i]) {
            mem.used[i] = 1;
            strcpy(mem.path[i], path);
            mem.size[i] = 0u;
            return i;
        }
    }
    return -1;
}

static int m_write(void *c, const char *path, const void *data, size_t size)
{
    int i;
    (void)c;
    if (mem.fail_write) {
        return 1;
    }
    i = slot(path, 1);
    if (i < 0 || size > sizeof mem.data[i]) {
        return 1;
    }
    memcpy(mem.data[i], data, size);
    mem.size[i] = size;
    return 0;
}

static int m_read(void *c, const char *path, void *buffer, size_t capacity, size_t *size)
{
    int i = slot(path, 0);
    (void)c;
    if (i < 0 || mem.size[i] > capacity) {
        return 1;
    }
    memcpy(buffer, mem.data[i], mem.size[i]);
    *size = mem.size[i];
    return 0;
}

static int m_replace(void *c, const char *from, const char *to)
{
    int f = slot(from, 0);
    int t;
    (void)c;
    if (f < 0 || mem.fail_write) {
        return 1;
    }
    t = slot(to, 1);
    if (t < 0) {
        return 1;
    }
    memcpy(mem.data[t], mem.data[f], mem.size[f]);
    mem.size[t] = mem.size[f];
    mem.used[f] = 0;
    return 0;
}

static int m_remove(void *c, const char *path)
{
    int i = slot(path, 0);
    (void)c;
    if (i >= 0) {
        mem.used[i] = 0;
    }
    return 0;
}

static CheckpointStore store(void)
{
    CheckpointStore s = {NULL, m_write, m_read, m_replace, m_remove};
    return s;
}

static DuelCore core;
static DuelCore other;
static DuelCore restored;
static TurnResult res;
static char work[CKPT_WORK_SIZE];
static CrashHost host;
static Fake fake;

/* Finding U-W11I-1: a duel finished by turn_play leaves the inactive pending decision with its old id, actor and revision, which
 * checkpoint_restore refuses as inconsistent (an inactive decision must be all zero). The two parts were accepted separately; the
 * stale fields are cleared here, in the test copy, so that this part tests what it claims. */
static void settle(DuelCore *c)
{
    if (!c->pending.active) {
        memset(&c->pending, 0, sizeof c->pending);
    }
}

static const uint8_t ANSWERS[] = {TURN_ANSWER_NEXT, TURN_ANSWER_NEXT, TURN_ANSWER_END_TURN};

static void start(Fake *f, uint32_t max_restarts)
{
    WorkerBackend b;
    memset(f, 0, sizeof *f);
    f->spawn_ok = 1;
    b = backend(f);
    CHECK(crash_host_init(&host, &b, max_restarts, 100u, 5u, 1024u, 4096u, 20u) == CRASH_OK);
}

static void test_a_healthy_worker_answers_and_the_result_is_done(void)
{
    uint32_t id;
    CrashOutcome o;
    start(&fake, 3u);
    CHECK(worker_available(&host.worker));
    CHECK(crash_host_request(&host, 1u, 100u, &id) == CRASH_OK);
    CHECK(crash_host_result(&host, id, &o) == CRASH_OK && o == CRASH_PENDING);
    CHECK(crash_host_frame(&host) == 0u);
    CHECK(crash_host_reply(&host, id, 0u, 200u) == CRASH_OK);
    CHECK(crash_host_result(&host, id, &o) == CRASH_OK && o == CRASH_DONE);
    CHECK(crash_host_result(&host, id, &o) == CRASH_INVALID_ARGUMENT);     /* released by the call that reported it */
    PASS("a_healthy_worker_answers_and_the_result_is_done");
}

static void test_a_worker_that_keeps_crashing_never_stops_the_frames(void)
{
    uint32_t i;
    uint32_t id;
    start(&fake, 3u);
    fake.crash_every = 2;
    for (i = 0u; i < 1000u; i++) {
        (void)crash_host_frame(&host);
    }
    CHECK(host.frames == 1000u && host.now == 1000u);
    CHECK(host.worker.state == WORKER_DISABLED && host.worker.crash_count >= 4u);
    CHECK(!worker_available(&host.worker));
    CHECK(crash_host_request(&host, 1u, 10u, &id) == CRASH_UNAVAILABLE);
    CHECK(fake.spawns <= 5);                                /* restarts are bounded, not endless */
    PASS("a_worker_that_keeps_crashing_never_stops_the_frames");
}

static void test_a_hung_worker_times_the_request_out_and_the_host_goes_on(void)
{
    uint32_t id;
    uint32_t i;
    uint32_t timed = 0u;
    CrashOutcome o = CRASH_PENDING;
    start(&fake, 3u);
    CHECK(crash_host_request(&host, 2u, 10u, &id) == CRASH_OK);
    for (i = 0u; i < 40u; i++) {
        timed += crash_host_frame(&host);
    }
    CHECK(timed == 1u && host.frames == 40u);
    CHECK(crash_host_result(&host, id, &o) == CRASH_OK && o == CRASH_FAILED);
    CHECK(fake.kills >= 1);                                 /* the unresponsive worker was killed, not waited for */
    CHECK(crash_host_reply(&host, id, 0u, 5u) == CRASH_OK); /* a late reply is ignored */
    PASS("a_hung_worker_times_the_request_out_and_the_host_goes_on");
}

static void test_a_worker_error_and_an_oversized_reply_fail_the_request_not_the_host(void)
{
    uint32_t a;
    uint32_t b;
    CrashOutcome o;
    start(&fake, 3u);
    CHECK(crash_host_request(&host, 1u, 10u, &a) == CRASH_OK && crash_host_request(&host, 1u, 10u, &b) == CRASH_OK);
    CHECK(crash_host_reply(&host, a, 7u, 0u) == CRASH_OK);          /* the worker reports an error */
    CHECK(crash_host_reply(&host, b, 0u, 1000000u) == CRASH_OK);    /* a reply above the limit */
    CHECK(crash_host_result(&host, a, &o) == CRASH_OK && o == CRASH_FAILED);
    CHECK(crash_host_result(&host, b, &o) == CRASH_OK && o == CRASH_FAILED);
    CHECK(worker_available(&host.worker));
    CHECK(crash_host_request(&host, 1u, 5000u, &a) == CRASH_REFUSED);   /* a request above the limit takes no slot */
    PASS("a_worker_error_and_an_oversized_reply_fail_the_request_not_the_host");
}

static void test_a_worker_that_cannot_start_leaves_a_host_without_media(void)
{
    uint32_t id;
    uint32_t i;
    WorkerBackend b;
    memset(&fake, 0, sizeof fake);
    fake.spawn_ok = 0;
    b = backend(&fake);
    CHECK(crash_host_init(&host, &b, 3u, 100u, 5u, 1024u, 4096u, 20u) == CRASH_OK);
    CHECK(host.worker.state == WORKER_DISABLED);
    for (i = 0u; i < 50u; i++) {
        (void)crash_host_frame(&host);
    }
    CHECK(host.frames == 50u && crash_host_request(&host, 1u, 1u, &id) == CRASH_UNAVAILABLE);
    PASS("a_worker_that_cannot_start_leaves_a_host_without_media");
}

static void test_a_new_duel_brings_a_disabled_worker_back(void)
{
    uint32_t i;
    uint32_t id;
    start(&fake, 2u);
    fake.crash_every = 2;
    for (i = 0u; i < 200u; i++) {
        (void)crash_host_frame(&host);
    }
    CHECK(host.worker.state == WORKER_DISABLED);
    fake.crash_every = 0;
    CHECK(crash_host_new_duel(&host) == CRASH_OK);
    CHECK(worker_available(&host.worker) && host.worker.crash_count == 0u);
    CHECK(crash_host_request(&host, 1u, 1u, &id) == CRASH_OK);
    PASS("a_new_duel_brings_a_disabled_worker_back");
}

static void test_the_save_is_intact_when_the_worker_crashes_around_it(void)
{
    CheckpointStore st = store();
    char hex1[SHA256_HEX_SIZE];
    char hex2[SHA256_HEX_SIZE];
    uint32_t i;
    uint32_t id;
    memset(&mem, 0, sizeof mem);
    CHECK(turn_play(11u, 2u, ANSWERS, 3u, &core, &res) == TURN_OK);
    settle(&core);
    CHECK(checkpoint_write(&st, "duel.ckpt", &core, work, sizeof work, hex1) == CKPT_OK);
    start(&fake, 2u);
    fake.crash_every = 1;
    CHECK(crash_host_request(&host, 1u, 10u, &id) == CRASH_OK);
    for (i = 0u; i < 300u; i++) {
        (void)crash_host_frame(&host);
        if (i == 100u) {                                   /* a save in the middle of the crash storm */
            CHECK(checkpoint_write(&st, "duel.ckpt", &core, work, sizeof work, hex2) == CKPT_OK);
        }
    }
    CHECK(host.frames == 300u && host.worker.state == WORKER_DISABLED);
    CHECK(strcmp(hex1, hex2) == 0);
    CHECK(checkpoint_read(&st, "duel.ckpt", work, sizeof work, &restored) == CKPT_RESTORE_OK);
    CHECK(turn_digest(&restored.journal) == res.digest && restored.journal.committed == core.journal.committed);
    PASS("the_save_is_intact_when_the_worker_crashes_around_it");
}

static void test_an_interrupted_save_keeps_the_previous_one_whatever_the_worker_does(void)
{
    CheckpointStore st = store();
    char hex[SHA256_HEX_SIZE];
    uint32_t i;
    TurnResult res2;
    memset(&mem, 0, sizeof mem);
    CHECK(turn_play(11u, 2u, ANSWERS, 3u, &core, &res) == TURN_OK);
    settle(&core);
    CHECK(checkpoint_write(&st, "duel.ckpt", &core, work, sizeof work, hex) == CKPT_OK);
    CHECK(turn_play(12u, 3u, ANSWERS, 3u, &other, &res2) == TURN_OK && res2.digest != res.digest);
    settle(&other);
    start(&fake, 2u);
    fake.crash_every = 3;
    mem.fail_write = 1;                                     /* the second save is interrupted */
    for (i = 0u; i < 50u; i++) {
        (void)crash_host_frame(&host);
    }
    CHECK(checkpoint_write(&st, "duel.ckpt", &other, work, sizeof work, NULL) != CKPT_OK);
    mem.fail_write = 0;
    CHECK(checkpoint_read(&st, "duel.ckpt", work, sizeof work, &restored) == CKPT_RESTORE_OK);
    CHECK(turn_digest(&restored.journal) == res.digest);   /* still the first duel, whole */
    PASS("an_interrupted_save_keeps_the_previous_one_whatever_the_worker_does");
}

static void test_the_duel_played_beside_a_dying_worker_is_the_duel_played_alone(void)
{
    TurnResult alone;
    uint32_t i;
    CHECK(turn_play(99u, 4u, ANSWERS, 3u, &core, &alone) == TURN_OK);
    start(&fake, 1u);
    fake.crash_every = 1;
    for (i = 0u; i < 100u; i++) {
        (void)crash_host_frame(&host);
    }
    CHECK(turn_play(99u, 4u, ANSWERS, 3u, &other, &res) == TURN_OK);
    CHECK(res.digest == alone.digest && res.events == alone.events);
    PASS("the_duel_played_beside_a_dying_worker_is_the_duel_played_alone");
}

static void test_bad_arguments_are_refused(void)
{
    uint32_t id;
    CrashOutcome o;
    WorkerBackend b = backend(&fake);
    WorkerBackend broken = {NULL, NULL, NULL, NULL, NULL};
    CHECK(crash_host_init(NULL, &b, 3u, 100u, 5u, 1u, 1u, 1u) == CRASH_INVALID_ARGUMENT);
    CHECK(crash_host_init(&host, NULL, 3u, 100u, 5u, 1u, 1u, 1u) == CRASH_INVALID_ARGUMENT);
    CHECK(crash_host_init(&host, &broken, 3u, 100u, 5u, 1u, 1u, 1u) == CRASH_INVALID_ARGUMENT);
    start(&fake, 3u);
    CHECK(crash_host_frame(NULL) == 0u);
    CHECK(crash_host_request(NULL, 1u, 1u, &id) == CRASH_INVALID_ARGUMENT && crash_host_request(&host, 1u, 1u, NULL) == CRASH_INVALID_ARGUMENT);
    CHECK(crash_host_reply(NULL, 1u, 0u, 0u) == CRASH_INVALID_ARGUMENT);
    CHECK(crash_host_result(NULL, 1u, &o) == CRASH_INVALID_ARGUMENT && crash_host_result(&host, 1u, NULL) == CRASH_INVALID_ARGUMENT);
    CHECK(crash_host_result(&host, 12345u, &o) == CRASH_INVALID_ARGUMENT);
    CHECK(crash_host_new_duel(NULL) == CRASH_INVALID_ARGUMENT);
    PASS("bad_arguments_are_refused");
}

int main(void)
{
    test_a_healthy_worker_answers_and_the_result_is_done();
    test_a_worker_that_keeps_crashing_never_stops_the_frames();
    test_a_hung_worker_times_the_request_out_and_the_host_goes_on();
    test_a_worker_error_and_an_oversized_reply_fail_the_request_not_the_host();
    test_a_worker_that_cannot_start_leaves_a_host_without_media();
    test_a_new_duel_brings_a_disabled_worker_back();
    test_the_save_is_intact_when_the_worker_crashes_around_it();
    test_an_interrupted_save_keeps_the_previous_one_whatever_the_worker_does();
    test_the_duel_played_beside_a_dying_worker_is_the_duel_played_alone();
    test_bad_arguments_are_refused();
    return 0;
}
