#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "media_proto.h"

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
    uint32_t spawns;
    uint32_t kills;
} Fake;

static int f_spawn(void *u)
{
    Fake *f = (Fake *)u;
    f->spawns++;
    f->alive = 1;
    return 0;
}

static int f_alive(void *u)
{
    return ((Fake *)u)->alive;
}

static void f_term(void *u)
{
    ((Fake *)u)->alive = 0;
}

static void f_kill(void *u)
{
    Fake *f = (Fake *)u;
    f->kills++;
    f->alive = 0;
}

static void test_a_header_round_trips_and_has_a_fixed_layout(void)
{
    MprotoHeader h = {0x0102u, 0x0A0B0C0Du, 4096u};
    MprotoHeader g;
    uint8_t buf[MPROTO_HEADER_SIZE];
    CHECK(mproto_encode(&h, 8192u, buf) == MPROTO_OK);
    CHECK(buf[0] == 'M' && buf[1] == 'D' && buf[2] == 'W' && buf[3] == '1');
    CHECK(buf[4] == 0x02u && buf[5] == 0x01u && buf[6] == 0u && buf[7] == 0u);
    CHECK(buf[8] == 0x0Du && buf[11] == 0x0Au && buf[12] == 0x00u && buf[13] == 0x10u);
    CHECK(mproto_decode(buf, sizeof buf, 8192u, &g) == MPROTO_OK && g.kind == 0x0102u && g.id == 0x0A0B0C0Du && g.length == 4096u);
    PASS("a_header_round_trips_and_has_a_fixed_layout");
}

static void test_a_bad_or_oversized_header_is_refused_before_any_payload(void)
{
    MprotoHeader h = {1u, 5u, 100u};
    MprotoHeader g;
    uint8_t buf[MPROTO_HEADER_SIZE];
    CHECK(mproto_encode(&h, 99u, buf) == MPROTO_TOO_BIG);
    CHECK(mproto_encode(&h, 100u, buf) == MPROTO_OK);
    CHECK(mproto_decode(buf, sizeof buf, 99u, &g) == MPROTO_TOO_BIG && g.id == 0u);
    CHECK(mproto_decode(buf, sizeof buf - 1u, 100u, &g) == MPROTO_BAD_FRAME);
    buf[0] ^= 1u;
    CHECK(mproto_decode(buf, sizeof buf, 100u, &g) == MPROTO_BAD_FRAME);
    buf[0] ^= 1u;
    buf[6] = 1u;
    CHECK(mproto_decode(buf, sizeof buf, 100u, &g) == MPROTO_BAD_FRAME);
    buf[6] = 0u;
    memset(buf + 8, 0, 4u);
    CHECK(mproto_decode(buf, sizeof buf, 100u, &g) == MPROTO_BAD_FRAME);
    h.id = 0u;
    CHECK(mproto_encode(&h, 100u, buf) == MPROTO_INVALID_ARGUMENT);
    PASS("a_bad_or_oversized_header_is_refused_before_any_payload");
}

static void test_a_request_gets_an_increasing_id_and_a_reply_completes_it(void)
{
    Mproto p;
    uint32_t a, b;
    uint32_t len = 0u;
    MprotoState st;
    CHECK(mproto_init(&p, 1000u, 5000u, 50u) == MPROTO_OK);
    CHECK(mproto_request(&p, 0u, 7u, 100u, &a) == MPROTO_OK && mproto_request(&p, 0u, 7u, 100u, &b) == MPROTO_OK && a == 1u && b == 2u);
    CHECK(mproto_result(&p, a, &st, &len) == MPROTO_OK && st == MPROTO_PENDING);
    CHECK(mproto_reply(&p, a, 0u, 4000u) == MPROTO_OK);
    CHECK(mproto_result(&p, a, &st, &len) == MPROTO_OK && st == MPROTO_DONE && len == 4000u);
    CHECK(mproto_release(&p, a) == MPROTO_OK && mproto_result(&p, a, &st, &len) == MPROTO_NOT_FOUND);
    CHECK(mproto_request(&p, 0u, 7u, 1u, &a) == MPROTO_OK && a == 3u);     /* ids are never reused */
    PASS("a_request_gets_an_increasing_id_and_a_reply_completes_it");
}

static void test_an_oversized_request_or_reply_is_refused(void)
{
    Mproto p;
    uint32_t a = 0u;
    MprotoState st;
    CHECK(mproto_init(&p, 1000u, 5000u, 50u) == MPROTO_OK);
    CHECK(mproto_request(&p, 0u, 1u, 1001u, &a) == MPROTO_TOO_BIG && a == 0u && p.next_id == 1u);
    CHECK(mproto_request(&p, 0u, 1u, 1000u, &a) == MPROTO_OK);
    CHECK(mproto_reply(&p, a, 0u, 5001u) == MPROTO_TOO_BIG);
    CHECK(mproto_result(&p, a, &st, NULL) == MPROTO_OK && st == MPROTO_REPLY_TOO_BIG);
    PASS("an_oversized_request_or_reply_is_refused");
}

static void test_a_worker_error_reply_is_a_failed_result_not_a_success(void)
{
    Mproto p;
    uint32_t a;
    MprotoState st;
    CHECK(mproto_init(&p, 1000u, 5000u, 50u) == MPROTO_OK && mproto_request(&p, 0u, 1u, 10u, &a) == MPROTO_OK);
    CHECK(mproto_reply(&p, a, 3u, 0u) == MPROTO_OK);
    CHECK(mproto_result(&p, a, &st, NULL) == MPROTO_OK && st == MPROTO_WORKER_ERROR);
    PASS("a_worker_error_reply_is_a_failed_result_not_a_success");
}

static void test_late_repeated_and_foreign_replies_are_ignored(void)
{
    Mproto p;
    uint32_t a;
    MprotoState st;
    CHECK(mproto_init(&p, 1000u, 5000u, 50u) == MPROTO_OK && mproto_request(&p, 10u, 1u, 10u, &a) == MPROTO_OK);
    CHECK(mproto_reply(&p, 99u, 0u, 1u) == MPROTO_IGNORED && mproto_reply(&p, 0u, 0u, 1u) == MPROTO_IGNORED);
    CHECK(mproto_tick(&p, 60u) == 1u);
    CHECK(mproto_reply(&p, a, 0u, 1u) == MPROTO_IGNORED);           /* late: it already timed out */
    CHECK(mproto_result(&p, a, &st, NULL) == MPROTO_OK && st == MPROTO_TIMED_OUT);
    CHECK(mproto_request(&p, 70u, 1u, 10u, &a) == MPROTO_OK && mproto_reply(&p, a, 0u, 1u) == MPROTO_OK);
    CHECK(mproto_reply(&p, a, 3u, 1u) == MPROTO_IGNORED);           /* repeated: the first answer stands */
    CHECK(mproto_result(&p, a, &st, NULL) == MPROTO_OK && st == MPROTO_DONE);
    PASS("late_repeated_and_foreign_replies_are_ignored");
}

static void test_a_timeout_is_counted_once_and_reports_the_worker_unresponsive(void)
{
    Mproto p;
    MediaWorker w;
    Fake f;
    WorkerBackend b;
    uint32_t a, c;
    memset(&f, 0, sizeof f);
    b.spawn = f_spawn;
    b.alive = f_alive;
    b.terminate = f_term;
    b.kill = f_kill;
    b.user = &f;
    CHECK(worker_init(&w, &b, 2u, 1000u, 10u) == WORKER_OK && worker_start(&w, 0u) == WORKER_OK);
    CHECK(mproto_init(&p, 1000u, 5000u, 50u) == MPROTO_OK);
    CHECK(mproto_request(&p, 0u, 1u, 10u, &a) == MPROTO_OK && mproto_request(&p, 20u, 1u, 10u, &c) == MPROTO_OK);
    CHECK(mproto_poll_worker(&p, &w, 49u) == 0u && f.kills == 0u);
    CHECK(mproto_poll_worker(&p, &w, 50u) == 1u && f.kills == 1u && w.crash_count == 1u && worker_available(&w));
    CHECK(mproto_poll_worker(&p, &w, 51u) == 0u && f.kills == 1u);     /* not counted again */
    CHECK(mproto_poll_worker(&p, &w, 70u) == 1u && f.kills == 2u);
    CHECK(mproto_tick(&p, 70u) == 0u);
    PASS("a_timeout_is_counted_once_and_reports_the_worker_unresponsive");
}

static void test_a_stopped_worker_is_not_killed_again_by_a_timeout(void)
{
    Mproto p;
    MediaWorker w;
    Fake f;
    WorkerBackend b;
    uint32_t a;
    memset(&f, 0, sizeof f);
    b.spawn = f_spawn;
    b.alive = f_alive;
    b.terminate = f_term;
    b.kill = f_kill;
    b.user = &f;
    CHECK(worker_init(&w, &b, 2u, 1000u, 10u) == WORKER_OK);
    CHECK(mproto_init(&p, 1000u, 5000u, 5u) == MPROTO_OK && mproto_request(&p, 0u, 1u, 1u, &a) == MPROTO_OK);
    CHECK(mproto_poll_worker(&p, &w, 9u) == 1u && f.kills == 0u && w.crash_count == 0u);
    CHECK(mproto_poll_worker(&p, NULL, 9u) == 0u);
    PASS("a_stopped_worker_is_not_killed_again_by_a_timeout");
}

static void test_slots_are_bounded_and_freed_by_release(void)
{
    Mproto p;
    uint32_t id[MPROTO_SLOTS + 1u];
    uint32_t i;
    CHECK(mproto_init(&p, 10u, 10u, 5u) == MPROTO_OK);
    for (i = 0u; i < MPROTO_SLOTS; i++) {
        CHECK(mproto_request(&p, 0u, 1u, 1u, &id[i]) == MPROTO_OK);
    }
    CHECK(mproto_request(&p, 0u, 1u, 1u, &id[MPROTO_SLOTS]) == MPROTO_NO_SLOT);
    CHECK(mproto_release(&p, id[3]) == MPROTO_OK && mproto_release(&p, id[3]) == MPROTO_NOT_FOUND);
    CHECK(mproto_request(&p, 0u, 1u, 1u, &id[MPROTO_SLOTS]) == MPROTO_OK);
    PASS("slots_are_bounded_and_freed_by_release");
}

static void test_the_deadline_survives_a_wrap_of_the_tick_counter(void)
{
    Mproto p;
    uint32_t a;
    MprotoState st;
    CHECK(mproto_init(&p, 10u, 10u, 100u) == MPROTO_OK);
    CHECK(mproto_request(&p, 0xFFFFFFF0u, 1u, 1u, &a) == MPROTO_OK);     /* deadline wraps to 0x54 */
    CHECK(mproto_tick(&p, 0xFFFFFFFFu) == 0u);
    CHECK(mproto_tick(&p, 0x20u) == 0u);
    CHECK(mproto_tick(&p, 0x54u) == 1u);
    CHECK(mproto_result(&p, a, &st, NULL) == MPROTO_OK && st == MPROTO_TIMED_OUT);
    PASS("the_deadline_survives_a_wrap_of_the_tick_counter");
}

static void test_bad_arguments_are_refused(void)
{
    Mproto p;
    uint32_t a;
    uint8_t buf[MPROTO_HEADER_SIZE];
    MprotoHeader h = {1u, 1u, 1u};
    MprotoState st;
    CHECK(mproto_init(NULL, 1u, 1u, 1u) == MPROTO_INVALID_ARGUMENT && mproto_init(&p, 0u, 1u, 1u) == MPROTO_INVALID_ARGUMENT);
    CHECK(mproto_init(&p, 1u, 0u, 1u) == MPROTO_INVALID_ARGUMENT && mproto_init(&p, 1u, 1u, 0u) == MPROTO_INVALID_ARGUMENT);
    CHECK(mproto_init(&p, 10u, 10u, 5u) == MPROTO_OK);
    CHECK(mproto_request(NULL, 0u, 1u, 1u, &a) == MPROTO_INVALID_ARGUMENT && mproto_request(&p, 0u, 1u, 1u, NULL) == MPROTO_INVALID_ARGUMENT);
    CHECK(mproto_reply(NULL, 1u, 0u, 1u) == MPROTO_INVALID_ARGUMENT);
    CHECK(mproto_result(NULL, 1u, &st, NULL) == MPROTO_INVALID_ARGUMENT && mproto_result(&p, 0u, &st, NULL) == MPROTO_INVALID_ARGUMENT);
    CHECK(mproto_release(NULL, 1u) == MPROTO_INVALID_ARGUMENT && mproto_release(&p, 0u) == MPROTO_INVALID_ARGUMENT);
    CHECK(mproto_encode(NULL, 1u, buf) == MPROTO_INVALID_ARGUMENT && mproto_encode(&h, 1u, NULL) == MPROTO_INVALID_ARGUMENT);
    CHECK(mproto_decode(NULL, 16u, 1u, &h) == MPROTO_INVALID_ARGUMENT && mproto_decode(buf, 16u, 1u, NULL) == MPROTO_INVALID_ARGUMENT);
    CHECK(mproto_tick(NULL, 0u) == 0u);
    PASS("bad_arguments_are_refused");
}

int main(void)
{
    test_a_header_round_trips_and_has_a_fixed_layout();
    test_a_bad_or_oversized_header_is_refused_before_any_payload();
    test_a_request_gets_an_increasing_id_and_a_reply_completes_it();
    test_an_oversized_request_or_reply_is_refused();
    test_a_worker_error_reply_is_a_failed_result_not_a_success();
    test_late_repeated_and_foreign_replies_are_ignored();
    test_a_timeout_is_counted_once_and_reports_the_worker_unresponsive();
    test_a_stopped_worker_is_not_killed_again_by_a_timeout();
    test_slots_are_bounded_and_freed_by_release();
    test_the_deadline_survives_a_wrap_of_the_tick_counter();
    test_bad_arguments_are_refused();
    return 0;
}
