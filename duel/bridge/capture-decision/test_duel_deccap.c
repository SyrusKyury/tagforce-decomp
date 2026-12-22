#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_deccap.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

typedef struct Chooser {
    uint32_t calls;
    DecisionAnswer reply;
    int fail;
    CapturedRequest seen;
} Chooser;

static int host_choose(void *user, const CapturedRequest *request, DecisionAnswer *answer)
{
    Chooser *c = (Chooser *)user;
    c->calls++;
    c->seen = *request;
    if (c->fail) {
        return 1;
    }
    *answer = c->reply;
    return 0;
}

static const char *HASH = "ffeeddccbbaa99887766554433221100ffeeddccbbaa99887766554433221100";

static CapturedRequest req(uint32_t decision, uint32_t chooser, uint32_t n)
{
    CapturedRequest r;
    uint32_t i;
    memset(&r, 0, sizeof r);
    r.decision = decision;
    r.chooser = chooser;
    r.choice_count = n;
    for (i = 0u; i < n; i++) {
        r.choice[i] = 10u + i;
    }
    return r;
}

static Chooser picks(uint32_t a, uint32_t b, uint32_t count)
{
    Chooser c;
    memset(&c, 0, sizeof c);
    c.reply.count = count;
    c.reply.token[0] = a;
    c.reply.token[1] = b;
    return c;
}

static void test_the_chooser_sees_the_request_unchanged_and_the_answer_comes_back_unchanged(void)
{
    CapturedRequest r = req(7u, 1u, 3u);
    Chooser c = picks(12u, 10u, 2u);
    DecisionCapture cap;
    DecisionAnswer a;
    Chooser off = picks(12u, 10u, 2u);
    DecisionAnswer b;
    deccap_init(&cap);
    CHECK(deccap_ask(&cap, host_choose, &c, &r, &a) == DECCAP_OK);
    CHECK(deccap_ask(NULL, host_choose, &off, &r, &b) == DECCAP_OK);
    CHECK(c.calls == 1u && off.calls == 1u && memcmp(&c.seen, &r, sizeof r) == 0);
    CHECK(a.count == 2u && a.token[0] == 12u && a.token[1] == 10u && a.count == b.count && a.token[0] == b.token[0]);
    PASS("the_chooser_sees_the_request_unchanged_and_the_answer_comes_back_unchanged");
}

static void test_a_decision_is_recorded_with_chooser_choices_and_answer(void)
{
    CapturedRequest r = req(7u, 1u, 3u);
    Chooser c = picks(11u, 0u, 1u);
    DecisionCapture cap;
    DecisionAnswer a;
    deccap_init(&cap);
    CHECK(deccap_ask(&cap, host_choose, &c, &r, &a) == DECCAP_OK && cap.count == 1u);
    CHECK(cap.rec[0].request.chooser == 1u && cap.rec[0].request.decision == 7u && cap.rec[0].request.choice_count == 3u);
    CHECK(cap.rec[0].answer.count == 1u && cap.rec[0].answer.token[0] == 11u);
    PASS("a_decision_is_recorded_with_chooser_choices_and_answer");
}

static void test_an_illegal_answer_is_refused_and_not_recorded(void)
{
    CapturedRequest r = req(7u, 0u, 3u);
    DecisionCapture cap;
    DecisionAnswer a;
    Chooser outside = picks(99u, 0u, 1u);
    Chooser twice = picks(11u, 11u, 2u);
    Chooser empty = picks(0u, 0u, 0u);
    Chooser toomany;
    deccap_init(&cap);
    memset(&toomany, 0, sizeof toomany);
    toomany.reply.count = 4u;
    toomany.reply.token[0] = 10u;
    toomany.reply.token[1] = 11u;
    toomany.reply.token[2] = 12u;
    toomany.reply.token[3] = 10u;
    memset(&a, 0, sizeof a);
    CHECK(deccap_ask(&cap, host_choose, &outside, &r, &a) == DECCAP_ILLEGAL_ANSWER);
    CHECK(deccap_ask(&cap, host_choose, &twice, &r, &a) == DECCAP_ILLEGAL_ANSWER);
    CHECK(deccap_ask(&cap, host_choose, &empty, &r, &a) == DECCAP_ILLEGAL_ANSWER);
    CHECK(deccap_ask(&cap, host_choose, &toomany, &r, &a) == DECCAP_ILLEGAL_ANSWER);
    CHECK(deccap_ask(NULL, host_choose, &outside, &r, &a) == DECCAP_ILLEGAL_ANSWER);
    CHECK(cap.count == 0u && a.count == 0u);
    PASS("an_illegal_answer_is_refused_and_not_recorded");
}

static void test_a_chooser_failure_records_nothing(void)
{
    CapturedRequest r = req(7u, 0u, 2u);
    Chooser c = picks(10u, 0u, 1u);
    DecisionCapture cap;
    DecisionAnswer a;
    deccap_init(&cap);
    c.fail = 1;
    CHECK(deccap_ask(&cap, host_choose, &c, &r, &a) == DECCAP_CHOOSER_FAILED && cap.count == 0u && c.calls == 1u);
    PASS("a_chooser_failure_records_nothing");
}

static void test_a_full_buffer_drops_the_record_but_the_decision_goes_through(void)
{
    CapturedRequest r = req(1u, 0u, 2u);
    Chooser c = picks(10u, 0u, 1u);
    DecisionCapture cap;
    DecisionAnswer a;
    uint32_t i;
    deccap_init(&cap);
    for (i = 0u; i < DECCAP_MAX + 3u; i++) {
        CHECK(deccap_ask(&cap, host_choose, &c, &r, &a) == DECCAP_OK && a.token[0] == 10u);
    }
    CHECK(cap.count == DECCAP_MAX && cap.dropped == 3u && c.calls == DECCAP_MAX + 3u);
    PASS("a_full_buffer_drops_the_record_but_the_decision_goes_through");
}

static void test_a_record_formats_as_a_trace_decision_line(void)
{
    CapturedRequest r = req(7u, 1u, 3u);
    Chooser c = picks(12u, 10u, 2u);
    DecisionCapture cap;
    DecisionAnswer a;
    char line[512];
    char expected[512];
    deccap_init(&cap);
    CHECK(deccap_ask(&cap, host_choose, &c, &r, &a) == DECCAP_OK);
    CHECK(deccap_format(&cap, 0u, 1u, 0u, 1u, 4u, HASH, line, sizeof line) == DECCAP_OK);
    snprintf(expected, sizeof expected,
             "{\"kind\":\"decision\",\"seq\":1,\"cause\":0,\"revision\":1,\"actor\":\"p1\",\"decision\":\"d7\",\"choices\":[\"choice-12\",\"choice-10\"],"
             "\"rng_cursor\":4,\"state_hash\":\"%s\"}", HASH);
    CHECK(strcmp(line, expected) == 0);
    PASS("a_record_formats_as_a_trace_decision_line");
}

static void test_format_refuses_bad_input_and_short_buffers(void)
{
    CapturedRequest r = req(7u, 1u, 3u);
    Chooser c = picks(12u, 10u, 2u);
    DecisionCapture cap;
    DecisionAnswer a;
    char line[512];
    char tiny[40];
    size_t n;
    char exact[512];
    deccap_init(&cap);
    CHECK(deccap_ask(&cap, host_choose, &c, &r, &a) == DECCAP_OK);
    CHECK(deccap_format(&cap, 1u, 1u, 0u, 1u, 4u, HASH, line, sizeof line) == DECCAP_NO_SUCH_RECORD);
    CHECK(deccap_format(&cap, 0u, 0u, 0u, 1u, 4u, HASH, line, sizeof line) == DECCAP_INVALID_ARGUMENT);
    CHECK(deccap_format(&cap, 0u, 1u, 0u, 1u, 4u, "nothex", line, sizeof line) == DECCAP_INVALID_ARGUMENT);
    CHECK(deccap_format(&cap, 0u, 1u, 0u, 1u, 4u, HASH, tiny, sizeof tiny) == DECCAP_BUFFER_TOO_SMALL && tiny[0] == '\0');
    CHECK(deccap_format(&cap, 0u, 1u, 0u, 1u, 4u, HASH, line, sizeof line) == DECCAP_OK);
    n = strlen(line);
    CHECK(deccap_format(&cap, 0u, 1u, 0u, 1u, 4u, HASH, exact, n + 1u) == DECCAP_OK);
    CHECK(deccap_format(&cap, 0u, 1u, 0u, 1u, 4u, HASH, exact, n) == DECCAP_BUFFER_TOO_SMALL);
    CHECK(deccap_format(NULL, 0u, 1u, 0u, 1u, 4u, HASH, line, sizeof line) == DECCAP_INVALID_ARGUMENT);
    PASS("format_refuses_bad_input_and_short_buffers");
}

static void test_bad_requests_never_reach_the_chooser(void)
{
    CapturedRequest r = req(7u, 1u, 3u);
    Chooser c = picks(10u, 0u, 1u);
    DecisionAnswer a;
    CapturedRequest bad;
    deccap_init(NULL);
    bad = r;
    bad.decision = 0u;
    CHECK(deccap_ask(NULL, host_choose, &c, &bad, &a) == DECCAP_INVALID_ARGUMENT);
    bad = r;
    bad.chooser = 10u;
    CHECK(deccap_ask(NULL, host_choose, &c, &bad, &a) == DECCAP_INVALID_ARGUMENT);
    bad = r;
    bad.choice_count = 0u;
    CHECK(deccap_ask(NULL, host_choose, &c, &bad, &a) == DECCAP_INVALID_ARGUMENT);
    bad = r;
    bad.choice_count = DECCAP_CHOICES_MAX + 1u;
    CHECK(deccap_ask(NULL, host_choose, &c, &bad, &a) == DECCAP_INVALID_ARGUMENT);
    bad = r;
    bad.choice[1] = bad.choice[0];
    CHECK(deccap_ask(NULL, host_choose, &c, &bad, &a) == DECCAP_INVALID_ARGUMENT);
    CHECK(deccap_ask(NULL, NULL, &c, &r, &a) == DECCAP_INVALID_ARGUMENT);
    CHECK(deccap_ask(NULL, host_choose, &c, NULL, &a) == DECCAP_INVALID_ARGUMENT);
    CHECK(deccap_ask(NULL, host_choose, &c, &r, NULL) == DECCAP_INVALID_ARGUMENT);
    CHECK(c.calls == 0u);
    PASS("bad_requests_never_reach_the_chooser");
}

int main(void)
{
    test_the_chooser_sees_the_request_unchanged_and_the_answer_comes_back_unchanged();
    test_a_decision_is_recorded_with_chooser_choices_and_answer();
    test_an_illegal_answer_is_refused_and_not_recorded();
    test_a_chooser_failure_records_nothing();
    test_a_full_buffer_drops_the_record_but_the_decision_goes_through();
    test_a_record_formats_as_a_trace_decision_line();
    test_format_refuses_bad_input_and_short_buffers();
    test_bad_requests_never_reach_the_chooser();
    return 0;
}
