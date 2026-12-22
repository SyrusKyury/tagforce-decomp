#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_translate.h"
#include "duel_rng.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static const char *D1 = "08e4e1c34e288c718c5688a1ad59b4de4e4b92f94074e499d6960ddeba9c672d";
static const char *D2 = "73dff70e25ad51ca765a584eef93a1cd909527e2ef4860e0b12f0a7e7ae1979a";
static const char *D3 = "bfac314fefdc07451af1792a81cbaeda24a9363f7d4d4b7ff2938c4231ea7e36";
static const char *D4 = "16a0eeb0791b6c92451fd284dd9f599e0a7dbe7f6ebea6e2d2d06c7f74aec112";

static int hash_of_seq(void *user, uint32_t seq, char out[65])
{
    uint32_t i;
    (void)user;
    for (i = 0u; i < 64u; i++) {
        out[i] = "0123456789abcdef"[(seq * 7u + i * 3u) % 16u];
    }
    out[64] = '\0';
    return 0;
}

static int hash_fails(void *user, uint32_t seq, char out[65])
{
    (void)user;
    (void)seq;
    (void)out;
    return 1;
}

static int hash_bad(void *user, uint32_t seq, char out[65])
{
    (void)user;
    (void)seq;
    memcpy(out, "XYZ", 4u);
    return 0;
}

static int host_draw(void *user, uint32_t bound, uint32_t *out, uint32_t *cursor_after)
{
    DuelRng *rng = user;
    RngStatus status = rng_below(rng, bound, out);
    *cursor_after = rng->cursor;
    return status == RNG_OK ? 0 : 1;
}

static int host_move(void *user, const MoveDesc *m)
{
    (void)user;
    (void)m;
    return 0;
}

static int host_choose(void *user, const CapturedRequest *r, DecisionAnswer *a)
{
    (void)user;
    a->count = 1u;
    a->token[0] = r->choice[0];
    return 0;
}

static RngCapture rc;
static MoveCapture mc;
static DecisionCapture dc;
static Timeline tl;
static char out[8192];

/* decision, move, draw, move, decision, draw: the order the host performed them */
static void scenario(void)
{
    DuelRng rng;
    CHECK(rng_init(&rng, 3u) == RNG_OK);
    uint32_t v;
    CapturedRequest q;
    DecisionAnswer a;
    MoveDesc m1 = {MOVE_MOVE, 4u, 1u, 0u, 2u, 1u};
    MoveDesc m2 = {MOVE_SUMMON, 4u, 2u, 1u, 3u, 0u};
    rngcap_init(&rc);
    movecap_init(&mc);
    deccap_init(&dc);
    timeline_init(&tl);
    memset(&q, 0, sizeof q);
    q.decision = 1u;
    q.chooser = 0u;
    q.choice_count = 2u;
    q.choice[0] = 10u;
    q.choice[1] = 11u;
    CHECK(deccap_ask(&dc, host_choose, NULL, &q, &a) == DECCAP_OK && timeline_add(&tl, TS_DECISION, 0u, 0u, 2u, 0u) == TRANS_OK);
    CHECK(movecap_run(&mc, host_move, NULL, &m1) == MOVECAP_OK && timeline_add(&tl, TS_MOVE, 0u, 1u, 3u, 0u) == TRANS_OK);
    CHECK(rngcap_draw(&rc, host_draw, &rng, 0x80000001u, &v) == RNGCAP_OK && timeline_add(&tl, TS_RNG, 0u, 2u, 3u, rng.cursor) == TRANS_OK);
    CHECK(movecap_run(&mc, host_move, NULL, &m2) == MOVECAP_OK && timeline_add(&tl, TS_MOVE, 1u, 2u, 7u, rng.cursor) == TRANS_OK);
    q.decision = 2u;
    q.chooser = 1u;
    CHECK(deccap_ask(&dc, host_choose, NULL, &q, &a) == DECCAP_OK && timeline_add(&tl, TS_DECISION, 1u, 4u, 9u, rng.cursor) == TRANS_OK);
    CHECK(rngcap_draw(&rc, host_draw, &rng, 6u, &v) == RNGCAP_OK && timeline_add(&tl, TS_RNG, 1u, 5u, 9u, rng.cursor) == TRANS_OK);
}

static void test_the_three_captures_become_one_ordered_trace(void)
{
    size_t len = 0u;
    char *lines[8];
    uint32_t n = 0u;
    char *p;
    scenario();
    CHECK(trans_build(&tl, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_OK);
    CHECK(len == strlen(out) && len > 0u && out[len - 1u] == '\n');
    for (p = strtok(out, "\n"); p != NULL && n < 8u; p = strtok(NULL, "\n")) {
        lines[n++] = p;
    }
    CHECK(n == 6u);
    CHECK(strstr(lines[0], "\"kind\":\"decision\",\"seq\":1,\"cause\":0,\"revision\":2,\"actor\":\"p0\",\"decision\":\"d1\"") != NULL);
    CHECK(strstr(lines[1], "\"kind\":\"event\",\"seq\":2,\"cause\":1,\"revision\":3,\"event\":\"card_moved\",\"rng_cursor\":0") != NULL);
    CHECK(strstr(lines[2], "\"kind\":\"rng\",\"seq\":3,\"cause\":2,\"revision\":3,\"rng_cursor\":2") != NULL);
    CHECK(strstr(lines[3], "\"seq\":4,\"cause\":2,\"revision\":7,\"event\":\"card_summoned\",\"rng_cursor\":2") != NULL);
    CHECK(strstr(lines[4], "\"kind\":\"decision\",\"seq\":5,\"cause\":4,\"revision\":9,\"actor\":\"p1\",\"decision\":\"d2\",\"choices\":[\"choice-10\"],\"rng_cursor\":2") != NULL);
    CHECK(strstr(lines[5], "\"kind\":\"rng\",\"seq\":6,\"cause\":5,\"revision\":9,\"rng_cursor\":3") != NULL);
    PASS("the_three_captures_become_one_ordered_trace");
}

static void test_the_header_and_records_form_one_trace_text(void)
{
    HeaderParams h = {"fixture-02", "synthetic", NULL, NULL, NULL, NULL, "splitmix64", 3u};
    char text[9000];
    size_t len = 0u;
    h.logic_manifest = D1;
    h.strategy_manifest = D2;
    h.presentation_manifest = D3;
    h.initial_snapshot = D4;
    scenario();
    CHECK(trans_header(&h, text, sizeof text) == TRANS_OK);
    CHECK(strncmp(text, "{\"kind\":\"header\",\"schema\":1,\"duel\":\"fixture-02\"", 46u) == 0);
    CHECK(strstr(text, "\"rng\":{\"algorithm\":\"splitmix64\",\"seed\":\"3\"}}\n") != NULL);
    CHECK(trans_build(&tl, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_OK);
    CHECK(strlen(text) + len < sizeof text);
    memcpy(text + strlen(text), out, len + 1u);
    if (getenv("TRANSLATE_DUMP") != NULL) {
        FILE *f = fopen(getenv("TRANSLATE_DUMP"), "w");
        CHECK(f != NULL);
        fputs(text, f);
        fclose(f);
    }
    PASS("the_header_and_records_form_one_trace_text");
}

static void test_a_timeline_that_skips_repeats_or_reorders_a_record_is_refused(void)
{
    size_t len = 99u;
    Timeline t2;
    scenario();
    t2 = tl;
    t2.count = 5u;                                  /* last draw missing */
    CHECK(trans_build(&t2, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_MISMATCH && len == 0u && out[0] == '\0');
    t2 = tl;
    t2.entry[1].index = 1u;                         /* move 1 before move 0 */
    CHECK(trans_build(&t2, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_MISMATCH);
    t2 = tl;
    t2.entry[2] = t2.entry[1];                      /* a record twice */
    CHECK(trans_build(&t2, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_MISMATCH);
    t2 = tl;
    t2.entry[0].stream = 9u;
    CHECK(trans_build(&t2, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_MISMATCH);
    PASS("a_timeline_that_skips_repeats_or_reorders_a_record_is_refused");
}

static void test_a_lossy_capture_cannot_make_a_trace(void)
{
    size_t len = 99u;
    scenario();
    dc.dropped = 1u;
    CHECK(trans_build(&tl, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_LOSSY && len == 0u);
    scenario();
    rc.dropped = 2u;
    CHECK(trans_build(&tl, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_LOSSY);
    scenario();
    mc.dropped = 1u;
    CHECK(trans_build(&tl, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_LOSSY);
    PASS("a_lossy_capture_cannot_make_a_trace");
}

static void test_a_failing_or_malformed_state_hash_is_an_error(void)
{
    size_t len = 99u;
    scenario();
    CHECK(trans_build(&tl, &rc, &mc, &dc, hash_fails, NULL, out, sizeof out, &len) == TRANS_HASH_FAILED && len == 0u && out[0] == '\0');
    CHECK(trans_build(&tl, &rc, &mc, &dc, hash_bad, NULL, out, sizeof out, &len) == TRANS_HASH_FAILED);
    PASS("a_failing_or_malformed_state_hash_is_an_error");
}

static void test_a_small_output_buffer_is_refused_without_partial_text(void)
{
    char small[200];
    size_t len = 99u;
    scenario();
    CHECK(trans_build(&tl, &rc, &mc, &dc, hash_of_seq, NULL, small, sizeof small, &len) == TRANS_BUFFER_TOO_SMALL);
    CHECK(len == 0u && small[0] == '\0');
    PASS("a_small_output_buffer_is_refused_without_partial_text");
}

static void test_an_empty_timeline_makes_an_empty_trace_body(void)
{
    size_t len = 99u;
    RngCapture r0;
    MoveCapture m0;
    DecisionCapture d0;
    Timeline t0;
    rngcap_init(&r0);
    movecap_init(&m0);
    deccap_init(&d0);
    timeline_init(&t0);
    CHECK(trans_build(&t0, &r0, &m0, &d0, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_OK && len == 0u && out[0] == '\0');
    PASS("an_empty_timeline_makes_an_empty_trace_body");
}

static void test_bad_header_parameters_and_arguments_are_refused(void)
{
    HeaderParams h = {"ok-1", "rev", NULL, NULL, NULL, NULL, "lcg32", 0u};
    char text[1024];
    size_t len = 0u;
    h.logic_manifest = D1;
    h.strategy_manifest = D2;
    h.presentation_manifest = D3;
    h.initial_snapshot = D4;
    CHECK(trans_header(&h, text, sizeof text) == TRANS_OK && strstr(text, "\"seed\":\"0\"") != NULL);
    h.duel = "Bad Name";
    CHECK(trans_header(&h, text, sizeof text) == TRANS_INVALID_ARGUMENT && text[0] == '\0');
    h.duel = "ok-1";
    h.build_revision = "has\"quote";
    CHECK(trans_header(&h, text, sizeof text) == TRANS_INVALID_ARGUMENT);
    h.build_revision = "rev";
    h.logic_manifest = "short";
    CHECK(trans_header(&h, text, sizeof text) == TRANS_INVALID_ARGUMENT);
    h.logic_manifest = D1;
    h.rng_algorithm = "LCG";
    CHECK(trans_header(&h, text, sizeof text) == TRANS_INVALID_ARGUMENT);
    h.rng_algorithm = "lcg32";
    h.seed = 18446744073709551615ull;
    CHECK(trans_header(&h, text, sizeof text) == TRANS_OK && strstr(text, "\"seed\":\"18446744073709551615\"") != NULL);
    CHECK(trans_header(&h, text, 10u) == TRANS_BUFFER_TOO_SMALL && text[0] == '\0');
    CHECK(trans_header(NULL, text, sizeof text) == TRANS_INVALID_ARGUMENT);
    timeline_init(NULL);
    CHECK(timeline_add(NULL, TS_RNG, 0u, 0u, 0u, 0u) == TRANS_INVALID_ARGUMENT && timeline_add(&tl, (TransStream)7, 0u, 0u, 0u, 0u) == TRANS_INVALID_ARGUMENT);
    timeline_init(&tl);
    {
        uint32_t i;
        for (i = 0u; i < TRANS_TIMELINE_MAX; i++) {
            CHECK(timeline_add(&tl, TS_RNG, i, 0u, 0u, 0u) == TRANS_OK);
        }
        CHECK(timeline_add(&tl, TS_RNG, 0u, 0u, 0u, 0u) == TRANS_BUFFER_TOO_SMALL);
    }
    scenario();
    CHECK(trans_build(NULL, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_INVALID_ARGUMENT);
    CHECK(trans_build(&tl, &rc, &mc, &dc, NULL, NULL, out, sizeof out, &len) == TRANS_INVALID_ARGUMENT);
    CHECK(trans_build(&tl, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, NULL) == TRANS_INVALID_ARGUMENT);
    PASS("bad_header_parameters_and_arguments_are_refused");
}

static void test_inconsistent_trace_metadata_is_refused(void)
{
    size_t len = 99u;
    scenario();
    tl.entry[2].rng_cursor = 1u; /* the actual host consumed two samples */
    CHECK(trans_build(&tl, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_MISMATCH);
    CHECK(len == 0u && out[0] == '\0');
    scenario();
    tl.entry[1].cause = 2u; /* a record cannot cause itself */
    CHECK(trans_build(&tl, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_MISMATCH);
    scenario();
    tl.entry[4].revision = 6u;
    CHECK(trans_build(&tl, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_MISMATCH);
    scenario();
    tl.entry[1].rng_cursor = 1u; /* RNG consumption without a corresponding record */
    CHECK(trans_build(&tl, &rc, &mc, &dc, hash_of_seq, NULL, out, sizeof out, &len) == TRANS_MISMATCH);
    PASS("inconsistent_trace_metadata_is_refused");
}

int main(void)
{
    test_the_three_captures_become_one_ordered_trace();
    test_inconsistent_trace_metadata_is_refused();
    test_the_header_and_records_form_one_trace_text();
    test_a_timeline_that_skips_repeats_or_reorders_a_record_is_refused();
    test_a_lossy_capture_cannot_make_a_trace();
    test_a_failing_or_malformed_state_hash_is_an_error();
    test_a_small_output_buffer_is_refused_without_partial_text();
    test_an_empty_timeline_makes_an_empty_trace_body();
    test_bad_header_parameters_and_arguments_are_refused();
    return 0;
}
