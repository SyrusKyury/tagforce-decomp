#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "media_fallback.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

#include "test_vectors.inc"

static MediaLimits limits(void)
{
    MediaLimits l = {1024u, 1024u, 1024u * 1024u, 60u, 5000u, 16u * 1024u * 1024u};
    return l;
}

static MediaSource src(const uint8_t *d, size_t n, DecodeStep s)
{
    MediaSource m;
    m.data = d;
    m.size = n;
    m.decode = (uint32_t)s;
    return m;
}

static MediaWarnLog log_;
static MediaOutcome out;

static void test_a_valid_decoded_file_is_used_without_a_warning(void)
{
    MediaLimits l = limits();
    MediaSource s = src(PNG_2X3, sizeof PNG_2X3, DECODE_OK);
    mwarn_init(&log_);
    CHECK(media_resolve(&log_, 7u, &s, &l, 900u, &out) == MF_OK);
    CHECK(out.use == 1u && out.asset == 0u && out.width == 2u && out.height == 3u && out.reason == MREASON_NONE && out.warned == 0u);
    CHECK(log_.count == 0u);
    s = src(JPEG_REAL, sizeof JPEG_REAL, DECODE_OK);
    CHECK(media_resolve(&log_, 7u, &s, &l, 900u, &out) == MF_OK && out.use == 1u && out.width == 2u);
    PASS("a_valid_decoded_file_is_used_without_a_warning");
}

static void test_an_absent_optional_file_and_a_down_worker_are_normal_and_do_not_warn(void)
{
    MediaLimits l = limits();
    MediaSource none = src(NULL, 0u, DECODE_NOT_ATTEMPTED);
    MediaSource down = src(PNG_2X3, sizeof PNG_2X3, DECODE_WORKER_DOWN);
    MediaSource notry = src(PNG_2X3, sizeof PNG_2X3, DECODE_NOT_ATTEMPTED);
    mwarn_init(&log_);
    CHECK(media_resolve(&log_, 7u, &none, &l, 900u, &out) == MF_OK && out.use == 0u && out.asset == 900u && out.reason == MREASON_ABSENT && out.warned == 0u);
    CHECK(media_resolve(&log_, 7u, &down, &l, 900u, &out) == MF_OK && out.use == 0u && out.asset == 900u && out.reason == MREASON_WORKER_DOWN && out.warned == 0u);
    CHECK(media_resolve(&log_, 7u, &notry, &l, 900u, &out) == MF_OK && out.reason == MREASON_WORKER_DOWN && log_.count == 0u);
    PASS("an_absent_optional_file_and_a_down_worker_are_normal_and_do_not_warn");
}

static void test_each_media_fault_falls_back_to_the_same_default_with_one_warning(void)
{
    MediaLimits l = limits();
    static const uint8_t gif[] = {'G', 'I', 'F', '8', '9', 'a', 1, 0, 1, 0};
    static const uint8_t junk[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
    uint8_t corrupt[sizeof PNG_2X3];
    MediaSource s;
    memcpy(corrupt, PNG_2X3, sizeof corrupt);
    corrupt[30] ^= 1u;
    mwarn_init(&log_);
    s = src(gif, sizeof gif, DECODE_NOT_ATTEMPTED);
    CHECK(media_resolve(&log_, 1u, &s, &l, 900u, &out) == MF_OK && out.use == 0u && out.asset == 900u && out.reason == MREASON_UNSUPPORTED && out.warned == 1u);
    s = src(junk, sizeof junk, DECODE_NOT_ATTEMPTED);
    CHECK(media_resolve(&log_, 2u, &s, &l, 900u, &out) == MF_OK && out.asset == 900u && out.reason == MREASON_UNKNOWN_FORMAT && out.warned == 1u);
    s = src(corrupt, sizeof corrupt, DECODE_NOT_ATTEMPTED);
    CHECK(media_resolve(&log_, 3u, &s, &l, 900u, &out) == MF_OK && out.asset == 900u && out.reason == MREASON_CORRUPT && out.warned == 1u);
    s = src(PNG_2X3, sizeof PNG_2X3, DECODE_FAILED);
    CHECK(media_resolve(&log_, 4u, &s, &l, 900u, &out) == MF_OK && out.asset == 900u && out.reason == MREASON_DECODE_FAILED && out.warned == 1u);
    CHECK(log_.count == 4u && log_.entry[2].fault == FAULT_BAD_CRC && log_.entry[0].format == MEDIA_FORMAT_GIF);
    PASS("each_media_fault_falls_back_to_the_same_default_with_one_warning");
}

static void test_a_file_over_a_bound_falls_back_and_names_the_bound(void)
{
    MediaLimits l = limits();
    MediaSource s = src(PNG_HUGE, sizeof PNG_HUGE, DECODE_OK);
    mwarn_init(&log_);
    CHECK(media_resolve(&log_, 5u, &s, &l, 900u, &out) == MF_OK && out.use == 0u && out.reason == MREASON_TOO_BIG && out.warned == 1u);
    CHECK(log_.entry[0].fault == MBOUND_WIDTH);
    PASS("a_file_over_a_bound_falls_back_and_names_the_bound");
}

static void test_a_repeated_failure_warns_once_and_counts(void)
{
    MediaLimits l = limits();
    MediaSource s = src(PNG_HUGE, sizeof PNG_HUGE, DECODE_OK);
    uint32_t i;
    mwarn_init(&log_);
    for (i = 0u; i < 100u; i++) {
        CHECK(media_resolve(&log_, 5u, &s, &l, 900u, &out) == MF_OK && out.asset == 900u);
    }
    CHECK(log_.count == 1u && log_.entry[0].occurrences == 100u && log_.lost == 0u);
    CHECK(media_resolve(&log_, 6u, &s, &l, 900u, &out) == MF_OK && log_.count == 2u);       /* another definition: another warning */
    PASS("a_repeated_failure_warns_once_and_counts");
}

static void test_a_full_log_counts_lost_warnings_but_still_falls_back(void)
{
    MediaLimits l = limits();
    MediaSource s = src(PNG_HUGE, sizeof PNG_HUGE, DECODE_OK);
    uint32_t i;
    mwarn_init(&log_);
    for (i = 1u; i <= MWARN_MAX + 3u; i++) {
        CHECK(media_resolve(&log_, i, &s, &l, 900u, &out) == MF_OK && out.use == 0u && out.asset == 900u);
    }
    CHECK(log_.count == MWARN_MAX && log_.lost == 3u);
    PASS("a_full_log_counts_lost_warnings_but_still_falls_back");
}

static void test_the_fallback_is_stable_whatever_the_reason(void)
{
    MediaLimits l = limits();
    static const uint8_t junk[] = {9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9};
    MediaSource a = src(junk, sizeof junk, DECODE_NOT_ATTEMPTED);
    MediaSource b = src(PNG_HUGE, sizeof PNG_HUGE, DECODE_OK);
    MediaOutcome o1, o2;
    mwarn_init(&log_);
    CHECK(media_resolve(&log_, 1u, &a, &l, 321u, &o1) == MF_OK && media_resolve(&log_, 1u, &b, &l, 321u, &o2) == MF_OK);
    CHECK(o1.asset == 321u && o2.asset == 321u && o1.use == 0u && o2.use == 0u);
    PASS("the_fallback_is_stable_whatever_the_reason");
}

static void test_the_warning_text_uses_only_fixed_vocabulary(void)
{
    MediaLimits l = limits();
    MediaSource s = src(PNG_HUGE, sizeof PNG_HUGE, DECODE_OK);
    char text[200];
    char tiny[10];
    mwarn_init(&log_);
    CHECK(media_resolve(&log_, 12u, &s, &l, 900u, &out) == MF_OK && media_resolve(&log_, 12u, &s, &l, 900u, &out) == MF_OK);
    CHECK(media_warning_text(&log_.entry[0], text, sizeof text) == MF_OK);
    CHECK(strstr(text, "MEDIA_DECODE definition 12: over a size limit") == text && strstr(text, "(x2)") != NULL);
    CHECK(strstr(text, "seed") == NULL && strstr(text, "hand") == NULL && strstr(text, "/") == NULL);
    CHECK(media_warning_text(&log_.entry[0], tiny, sizeof tiny) == MF_BUFFER_TOO_SMALL && tiny[0] == '\0');
    log_.entry[0].reason = MREASON_ABSENT;
    CHECK(media_warning_text(&log_.entry[0], text, sizeof text) == MF_INVALID_ARGUMENT);
    PASS("the_warning_text_uses_only_fixed_vocabulary");
}

static void test_bad_arguments_and_unbounded_limits_are_refused(void)
{
    MediaLimits l = limits();
    MediaLimits zero;
    MediaSource s = src(PNG_2X3, sizeof PNG_2X3, DECODE_OK);
    memset(&zero, 0, sizeof zero);
    mwarn_init(&log_);
    mwarn_init(NULL);
    CHECK(media_resolve(NULL, 1u, &s, &l, 900u, &out) == MF_INVALID_ARGUMENT);
    CHECK(media_resolve(&log_, 0u, &s, &l, 900u, &out) == MF_INVALID_ARGUMENT);
    CHECK(media_resolve(&log_, 1u, &s, &l, 0u, &out) == MF_INVALID_ARGUMENT);
    CHECK(media_resolve(&log_, 1u, NULL, &l, 900u, &out) == MF_INVALID_ARGUMENT);
    CHECK(media_resolve(&log_, 1u, &s, &zero, 900u, &out) == MF_INVALID_ARGUMENT);
    CHECK(media_resolve(&log_, 1u, &s, &l, 900u, NULL) == MF_INVALID_ARGUMENT);
    CHECK(media_warning_text(NULL, NULL, 0u) == MF_INVALID_ARGUMENT);
    PASS("bad_arguments_and_unbounded_limits_are_refused");
}

int main(void)
{
    test_a_valid_decoded_file_is_used_without_a_warning();
    test_an_absent_optional_file_and_a_down_worker_are_normal_and_do_not_warn();
    test_each_media_fault_falls_back_to_the_same_default_with_one_warning();
    test_a_file_over_a_bound_falls_back_and_names_the_bound();
    test_a_repeated_failure_warns_once_and_counts();
    test_a_full_log_counts_lost_warnings_but_still_falls_back();
    test_the_fallback_is_stable_whatever_the_reason();
    test_the_warning_text_uses_only_fixed_vocabulary();
    test_bad_arguments_and_unbounded_limits_are_refused();
    return 0;
}
