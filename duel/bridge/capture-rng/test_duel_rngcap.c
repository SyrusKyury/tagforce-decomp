#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_rngcap.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

typedef struct Host {
    uint32_t state;
    uint32_t calls;
    uint32_t fail_at;       /* 1-based call number that fails, 0 = never */
    uint32_t last_bound;
} Host;

static int host_draw(void *user, uint32_t bound, uint32_t *out, uint32_t *cursor_after)
{
    Host *h = (Host *)user;
    h->calls++;
    h->last_bound = bound;
    if (h->fail_at != 0u && h->calls == h->fail_at) {
        return 1;
    }
    h->state = h->state * 1103515245u + 12345u;
    *out = (h->state >> 8) % bound;
    *cursor_after = h->calls - (h->fail_at != 0u && h->calls > h->fail_at ? 1u : 0u);
    return 0;
}

static const char *HASH = "00112233445566778899aabbccddeeff00112233445566778899aabbccddeeff";

static void test_capture_does_not_change_values_or_call_count(void)
{
    Host a = {7u, 0u, 0u, 0u}, b = {7u, 0u, 0u, 0u};
    RngCapture cap;
    uint32_t i, x, y;
    rngcap_init(&cap);
    for (i = 1u; i <= 50u; i++) {
        CHECK(rngcap_draw(&cap, host_draw, &a, 6u + i, &x) == RNGCAP_OK);
        CHECK(rngcap_draw(NULL, host_draw, &b, 6u + i, &y) == RNGCAP_OK);
        CHECK(x == y);
    }
    CHECK(a.calls == 50u && b.calls == 50u && a.state == b.state);
    CHECK(cap.cursor == 50u && cap.count == 50u && cap.dropped == 0u);
    PASS("capture_does_not_change_values_or_call_count");
}

static void test_records_keep_cursor_bound_and_value_in_order(void)
{
    Host h = {1u, 0u, 0u, 0u};
    RngCapture cap;
    uint32_t v1, v2;
    rngcap_init(&cap);
    CHECK(rngcap_draw(&cap, host_draw, &h, 40u, &v1) == RNGCAP_OK);
    CHECK(rngcap_draw(&cap, host_draw, &h, 6u, &v2) == RNGCAP_OK);
    CHECK(cap.rec[0].cursor == 1u && cap.rec[0].bound == 40u && cap.rec[0].value == v1);
    CHECK(cap.rec[1].cursor == 2u && cap.rec[1].bound == 6u && cap.rec[1].value == v2);
    PASS("records_keep_cursor_bound_and_value_in_order");
}

static void test_a_failed_draw_is_not_a_draw(void)
{
    Host h = {1u, 0u, 2u, 0u};
    RngCapture cap;
    uint32_t v = 99u;
    rngcap_init(&cap);
    CHECK(rngcap_draw(&cap, host_draw, &h, 10u, &v) == RNGCAP_OK);
    v = 99u;
    CHECK(rngcap_draw(&cap, host_draw, &h, 10u, &v) == RNGCAP_HOST_FAILED && v == 99u);
    CHECK(cap.cursor == 1u && cap.count == 1u && cap.failed == 1u);
    CHECK(rngcap_draw(&cap, host_draw, &h, 10u, &v) == RNGCAP_OK && cap.cursor == 2u && cap.rec[1].cursor == 2u);
    PASS("a_failed_draw_is_not_a_draw");
}

static void test_a_full_buffer_drops_records_but_keeps_drawing_and_counting(void)
{
    Host a = {3u, 0u, 0u, 0u}, b = {3u, 0u, 0u, 0u};
    RngCapture cap;
    uint32_t i, x, y;
    rngcap_init(&cap);
    for (i = 0u; i < RNGCAP_MAX + 5u; i++) {
        CHECK(rngcap_draw(&cap, host_draw, &a, 100u, &x) == RNGCAP_OK);
        CHECK(rngcap_draw(NULL, host_draw, &b, 100u, &y) == RNGCAP_OK && x == y);
    }
    CHECK(cap.count == RNGCAP_MAX && cap.dropped == 5u && cap.cursor == RNGCAP_MAX + 5u);
    PASS("a_full_buffer_drops_records_but_keeps_drawing_and_counting");
}

static void test_a_record_formats_as_a_trace_line(void)
{
    Host h = {1u, 0u, 0u, 0u};
    RngCapture cap;
    char line[256];
    char expected[256];
    uint32_t v;
    rngcap_init(&cap);
    CHECK(rngcap_draw(&cap, host_draw, &h, 40u, &v) == RNGCAP_OK);
    CHECK(rngcap_format(&cap, 0u, 3u, 2u, 5u, HASH, line, sizeof line) == RNGCAP_OK);
    snprintf(expected, sizeof expected,
             "{\"kind\":\"rng\",\"seq\":3,\"cause\":2,\"revision\":5,\"rng_cursor\":1,\"state_hash\":\"%s\"}", HASH);
    CHECK(strcmp(line, expected) == 0);
    PASS("a_record_formats_as_a_trace_line");
}

static void test_format_refuses_bad_input_and_short_buffers(void)
{
    Host h = {1u, 0u, 0u, 0u};
    RngCapture cap;
    char line[256];
    char tiny[10];
    uint32_t v;
    rngcap_init(&cap);
    CHECK(rngcap_draw(&cap, host_draw, &h, 40u, &v) == RNGCAP_OK);
    CHECK(rngcap_format(&cap, 1u, 3u, 2u, 5u, HASH, line, sizeof line) == RNGCAP_NO_SUCH_RECORD);
    CHECK(rngcap_format(&cap, 0u, 3u, 3u, 5u, HASH, line, sizeof line) == RNGCAP_INVALID_ARGUMENT);   /* cause must be earlier */
    CHECK(rngcap_format(&cap, 0u, 0u, 0u, 5u, HASH, line, sizeof line) == RNGCAP_INVALID_ARGUMENT);
    CHECK(rngcap_format(&cap, 0u, 3u, 2u, 5u, "XYZ", line, sizeof line) == RNGCAP_INVALID_ARGUMENT);
    CHECK(rngcap_format(&cap, 0u, 3u, 2u, 5u, HASH, tiny, sizeof tiny) == RNGCAP_BUFFER_TOO_SMALL && tiny[0] == '\0');
    CHECK(rngcap_format(NULL, 0u, 3u, 2u, 5u, HASH, line, sizeof line) == RNGCAP_INVALID_ARGUMENT);
    PASS("format_refuses_bad_input_and_short_buffers");
}

static void test_bad_arguments_are_refused_before_the_host_is_called(void)
{
    Host h = {1u, 0u, 0u, 0u};
    RngCapture cap;
    uint32_t v;
    rngcap_init(&cap);
    rngcap_init(NULL);
    CHECK(rngcap_draw(&cap, NULL, &h, 5u, &v) == RNGCAP_INVALID_ARGUMENT);
    CHECK(rngcap_draw(&cap, host_draw, &h, 0u, &v) == RNGCAP_INVALID_ARGUMENT);
    CHECK(rngcap_draw(&cap, host_draw, &h, 5u, NULL) == RNGCAP_INVALID_ARGUMENT);
    CHECK(h.calls == 0u && cap.cursor == 0u);
    PASS("bad_arguments_are_refused_before_the_host_is_called");
}

static int consuming_failure(void *user, uint32_t bound, uint32_t *out, uint32_t *cursor_after)
{
    (void)user;
    (void)bound;
    (void)out;
    *cursor_after = 2u;
    return 1;
}

static void test_failed_consumption_marks_capture_lossy(void)
{
    RngCapture cap;
    uint32_t value = 99u;
    rngcap_init(&cap);
    CHECK(rngcap_draw(&cap, consuming_failure, NULL, 6u, &value) == RNGCAP_HOST_FAILED);
    CHECK(value == 99u && cap.cursor == 2u && cap.count == 0u && cap.dropped == 1u);
    PASS("failed_consumption_marks_capture_lossy");
}

int main(void)
{
    test_capture_does_not_change_values_or_call_count();
    test_failed_consumption_marks_capture_lossy();
    test_records_keep_cursor_bound_and_value_in_order();
    test_a_failed_draw_is_not_a_draw();
    test_a_full_buffer_drops_records_but_keeps_drawing_and_counting();
    test_a_record_formats_as_a_trace_line();
    test_format_refuses_bad_input_and_short_buffers();
    test_bad_arguments_are_refused_before_the_host_is_called();
    return 0;
}
