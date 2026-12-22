#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_movecap.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

typedef struct Host {
    uint32_t calls;
    uint32_t fail_at;           /* 1-based call that fails, 0 = never */
    MoveDesc last;
    uint32_t sum;               /* a running value that depends on every successful call, in order */
} Host;

static int host_move(void *user, const MoveDesc *m)
{
    Host *h = (Host *)user;
    h->calls++;
    h->last = *m;
    if (h->fail_at != 0u && h->calls == h->fail_at) {
        return 1;
    }
    h->sum = h->sum * 31u + m->instance + m->to_zone * 7u + m->to_pos;
    return 0;
}

static const char *HASH = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

static MoveDesc mv(MoveKind k, uint32_t inst, uint32_t fz, uint32_t fp, uint32_t tz, uint32_t tp)
{
    MoveDesc m = {(uint32_t)k, inst, fz, fp, tz, tp};
    return m;
}

static void test_capture_runs_the_host_once_and_changes_nothing(void)
{
    Host a, b;
    MoveCapture cap;
    MoveDesc m = mv(MOVE_MOVE, 5u, 1u, 0u, 2u, 3u);
    memset(&a, 0, sizeof a);
    memset(&b, 0, sizeof b);
    movecap_init(&cap);
    CHECK(movecap_run(&cap, host_move, &a, &m) == MOVECAP_OK);
    CHECK(movecap_run(NULL, host_move, &b, &m) == MOVECAP_OK);
    CHECK(a.calls == 1u && b.calls == 1u && a.sum == b.sum && memcmp(&a.last, &m, sizeof m) == 0);
    PASS("capture_runs_the_host_once_and_changes_nothing");
}

static void test_records_keep_kind_card_source_and_destination_in_order(void)
{
    Host h;
    MoveCapture cap;
    MoveDesc d = mv(MOVE_DRAW, 9u, 0u, 4u, 1u, 0u);
    MoveDesc s = mv(MOVE_SUMMON, 9u, 1u, 0u, 2u, 1u);
    memset(&h, 0, sizeof h);
    movecap_init(&cap);
    CHECK(movecap_run(&cap, host_move, &h, &d) == MOVECAP_OK && movecap_run(&cap, host_move, &h, &s) == MOVECAP_OK);
    CHECK(cap.count == 2u && memcmp(&cap.rec[0], &d, sizeof d) == 0 && memcmp(&cap.rec[1], &s, sizeof s) == 0);
    PASS("records_keep_kind_card_source_and_destination_in_order");
}

static void test_a_failed_operation_is_not_recorded_and_is_passed_on(void)
{
    Host h;
    MoveCapture cap;
    MoveDesc m = mv(MOVE_MOVE, 5u, 1u, 0u, 2u, 3u);
    memset(&h, 0, sizeof h);
    h.fail_at = 2u;
    movecap_init(&cap);
    CHECK(movecap_run(&cap, host_move, &h, &m) == MOVECAP_OK);
    CHECK(movecap_run(&cap, host_move, &h, &m) == MOVECAP_HOST_FAILED && cap.count == 1u && cap.failed == 1u);
    CHECK(movecap_run(&cap, host_move, &h, &m) == MOVECAP_OK && cap.count == 2u);
    PASS("a_failed_operation_is_not_recorded_and_is_passed_on");
}

static void test_a_full_buffer_drops_records_but_the_moves_still_happen(void)
{
    Host a, b;
    MoveCapture cap;
    MoveDesc m = mv(MOVE_MOVE, 5u, 1u, 0u, 2u, 3u);
    uint32_t i;
    memset(&a, 0, sizeof a);
    memset(&b, 0, sizeof b);
    movecap_init(&cap);
    for (i = 0u; i < MOVECAP_MAX + 4u; i++) {
        m.to_pos = i;
        CHECK(movecap_run(&cap, host_move, &a, &m) == MOVECAP_OK);
        CHECK(movecap_run(NULL, host_move, &b, &m) == MOVECAP_OK);
    }
    CHECK(cap.count == MOVECAP_MAX && cap.dropped == 4u && a.sum == b.sum && a.calls == MOVECAP_MAX + 4u);
    PASS("a_full_buffer_drops_records_but_the_moves_still_happen");
}

static void test_each_kind_formats_as_its_own_trace_event(void)
{
    Host h;
    MoveCapture cap;
    char line[300];
    char expected[300];
    MoveDesc d = mv(MOVE_DRAW, 1u, 0u, 0u, 1u, 0u);
    MoveDesc m = mv(MOVE_MOVE, 1u, 1u, 0u, 2u, 0u);
    MoveDesc s = mv(MOVE_SUMMON, 1u, 1u, 0u, 3u, 0u);
    memset(&h, 0, sizeof h);
    movecap_init(&cap);
    CHECK(movecap_run(&cap, host_move, &h, &d) == MOVECAP_OK && movecap_run(&cap, host_move, &h, &m) == MOVECAP_OK &&
          movecap_run(&cap, host_move, &h, &s) == MOVECAP_OK);
    CHECK(movecap_format(&cap, 0u, 2u, 1u, 3u, 6u, HASH, line, sizeof line) == MOVECAP_OK);
    snprintf(expected, sizeof expected,
             "{\"kind\":\"event\",\"seq\":2,\"cause\":1,\"revision\":3,\"event\":\"card_drawn\",\"rng_cursor\":6,\"state_hash\":\"%s\"}", HASH);
    CHECK(strcmp(line, expected) == 0);
    CHECK(movecap_format(&cap, 1u, 3u, 2u, 4u, 6u, HASH, line, sizeof line) == MOVECAP_OK && strstr(line, "\"card_moved\"") != NULL);
    CHECK(movecap_format(&cap, 2u, 4u, 3u, 5u, 6u, HASH, line, sizeof line) == MOVECAP_OK && strstr(line, "\"card_summoned\"") != NULL);
    PASS("each_kind_formats_as_its_own_trace_event");
}

static void test_format_refuses_bad_input_and_short_buffers(void)
{
    Host h;
    MoveCapture cap;
    char line[300];
    char tiny[20];
    MoveDesc m = mv(MOVE_MOVE, 1u, 1u, 0u, 2u, 0u);
    memset(&h, 0, sizeof h);
    movecap_init(&cap);
    CHECK(movecap_run(&cap, host_move, &h, &m) == MOVECAP_OK);
    CHECK(movecap_format(&cap, 1u, 2u, 1u, 1u, 0u, HASH, line, sizeof line) == MOVECAP_NO_SUCH_RECORD);
    CHECK(movecap_format(&cap, 0u, 2u, 2u, 1u, 0u, HASH, line, sizeof line) == MOVECAP_INVALID_ARGUMENT);
    CHECK(movecap_format(&cap, 0u, 0u, 0u, 1u, 0u, HASH, line, sizeof line) == MOVECAP_INVALID_ARGUMENT);
    CHECK(movecap_format(&cap, 0u, 2u, 1u, 1u, 0u, "ABC", line, sizeof line) == MOVECAP_INVALID_ARGUMENT);
    CHECK(movecap_format(&cap, 0u, 2u, 1u, 1u, 0u, HASH, tiny, sizeof tiny) == MOVECAP_BUFFER_TOO_SMALL && tiny[0] == '\0');
    CHECK(movecap_format(NULL, 0u, 2u, 1u, 1u, 0u, HASH, line, sizeof line) == MOVECAP_INVALID_ARGUMENT);
    PASS("format_refuses_bad_input_and_short_buffers");
}

static void test_bad_arguments_never_reach_the_host(void)
{
    Host h;
    MoveCapture cap;
    MoveDesc m = mv(MOVE_MOVE, 1u, 1u, 0u, 2u, 0u);
    MoveDesc bad;
    memset(&h, 0, sizeof h);
    movecap_init(&cap);
    movecap_init(NULL);
    bad = m;
    bad.instance = 0u;
    CHECK(movecap_run(&cap, host_move, &h, &bad) == MOVECAP_INVALID_ARGUMENT);
    bad = m;
    bad.kind = 0u;
    CHECK(movecap_run(&cap, host_move, &h, &bad) == MOVECAP_INVALID_ARGUMENT);
    bad.kind = 4u;
    CHECK(movecap_run(&cap, host_move, &h, &bad) == MOVECAP_INVALID_ARGUMENT);
    CHECK(movecap_run(&cap, NULL, &h, &m) == MOVECAP_INVALID_ARGUMENT);
    CHECK(movecap_run(&cap, host_move, &h, NULL) == MOVECAP_INVALID_ARGUMENT);
    CHECK(h.calls == 0u && cap.count == 0u);
    PASS("bad_arguments_never_reach_the_host");
}

int main(void)
{
    test_capture_runs_the_host_once_and_changes_nothing();
    test_records_keep_kind_card_source_and_destination_in_order();
    test_a_failed_operation_is_not_recorded_and_is_passed_on();
    test_a_full_buffer_drops_records_but_the_moves_still_happen();
    test_each_kind_formats_as_its_own_trace_event();
    test_format_refuses_bad_input_and_short_buffers();
    test_bad_arguments_never_reach_the_host();
    return 0;
}
