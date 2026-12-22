#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "media_bounds.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static MediaLimits limits(void)
{
    MediaLimits l = {1920u, 1080u, 1920u * 1080u, 120u, 10000u, 64u * 1024u * 1024u};
    return l;
}

static MediaBoundReport rep;

static void test_media_inside_every_limit_is_accepted_and_its_size_reported(void)
{
    MediaLimits l = limits();
    CHECK(media_bounds_check(&l, 640u, 480u, 1u, 0u, &rep) == MBOUNDS_OK && rep.bound == MBOUND_NONE);
    CHECK(rep.decoded_bytes == 640u * 480u * 4u);
    CHECK(media_bounds_check(&l, 100u, 100u, 30u, 3000u, &rep) == MBOUNDS_OK && rep.decoded_bytes == 100u * 100u * 4u * 30u);
    CHECK(media_bounds_check(&l, 1920u, 1080u, 1u, 0u, &rep) == MBOUNDS_OK);       /* exactly at the limits: allowed */
    PASS("media_inside_every_limit_is_accepted_and_its_size_reported");
}

static void test_each_limit_is_enforced_and_the_first_broken_one_is_reported(void)
{
    MediaLimits l = limits();
    CHECK(media_bounds_check(&l, 1921u, 10u, 1u, 0u, &rep) == MBOUNDS_EXCEEDED && rep.bound == MBOUND_WIDTH && rep.observed == 1921u && rep.limit == 1920u);
    CHECK(media_bounds_check(&l, 10u, 1081u, 1u, 0u, &rep) == MBOUNDS_EXCEEDED && rep.bound == MBOUND_HEIGHT);
    l.max_pixels = 1000u;
    CHECK(media_bounds_check(&l, 40u, 30u, 1u, 0u, &rep) == MBOUNDS_EXCEEDED && rep.bound == MBOUND_PIXELS && rep.observed == 1200u);
    l = limits();
    CHECK(media_bounds_check(&l, 10u, 10u, 121u, 0u, &rep) == MBOUNDS_EXCEEDED && rep.bound == MBOUND_FRAMES);
    CHECK(media_bounds_check(&l, 10u, 10u, 2u, 10001u, &rep) == MBOUNDS_EXCEEDED && rep.bound == MBOUND_DURATION);
    CHECK(media_bounds_check(&l, 1920u, 1080u, 20u, 100u, &rep) == MBOUNDS_EXCEEDED && rep.bound == MBOUND_MEMORY);
    CHECK(rep.observed == 1920ull * 1080ull * 4ull * 20ull && rep.limit == l.max_decoded_bytes);
    CHECK(media_bounds_check(&l, 5000u, 5000u, 500u, 99999u, &rep) == MBOUNDS_EXCEEDED && rep.bound == MBOUND_WIDTH);   /* the first in order */
    PASS("each_limit_is_enforced_and_the_first_broken_one_is_reported");
}

static void test_a_huge_size_cannot_wrap_into_an_allowed_value(void)
{
    MediaLimits l = {0xFFFFFFFFu, 0xFFFFFFFFu, UINT64_MAX, 0xFFFFFFFFu, 0xFFFFFFFFu, 1000u};
    /* 0xFFFFFFFF * 0xFFFFFFFF * 4 * 0xFFFFFFFF would wrap in 64 bit arithmetic */
    CHECK(media_bounds_check(&l, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 1u, &rep) == MBOUNDS_EXCEEDED && rep.bound == MBOUND_MEMORY);
    CHECK(rep.observed == UINT64_MAX && rep.decoded_bytes == UINT64_MAX);
    CHECK(media_bounds_check(&l, 0xFFFFFFFFu, 0xFFFFFFFFu, 1u, 1u, &rep) == MBOUNDS_EXCEEDED && rep.bound == MBOUND_MEMORY && rep.observed > 1000u);
    CHECK(media_bounds_check(&l, 65536u, 65536u, 1u, 1u, &rep) == MBOUNDS_EXCEEDED && rep.bound == MBOUND_MEMORY && rep.observed == 65536ull * 65536ull * 4ull);
    PASS("a_huge_size_cannot_wrap_into_an_allowed_value");
}

static void test_a_limit_of_zero_is_refused_not_treated_as_unlimited(void)
{
    MediaLimits l = limits();
    l.max_frames = 0u;
    CHECK(media_limits_validate(&l) == MBOUNDS_UNBOUNDED);
    CHECK(media_bounds_check(&l, 1u, 1u, 1u, 0u, &rep) == MBOUNDS_UNBOUNDED);
    l = limits();
    l.max_decoded_bytes = 0u;
    CHECK(media_bounds_check(&l, 1u, 1u, 1u, 0u, &rep) == MBOUNDS_UNBOUNDED);
    l = limits();
    l.max_pixels = 0u;
    l.max_width = 0u;
    CHECK(media_limits_validate(&l) == MBOUNDS_UNBOUNDED);
    l = limits();
    CHECK(media_limits_validate(&l) == MBOUNDS_OK);
    PASS("a_limit_of_zero_is_refused_not_treated_as_unlimited");
}

static void test_zero_dimensions_or_frames_are_bad_media(void)
{
    MediaLimits l = limits();
    CHECK(media_bounds_check(&l, 0u, 10u, 1u, 0u, &rep) == MBOUNDS_BAD_MEDIA);
    CHECK(media_bounds_check(&l, 10u, 0u, 1u, 0u, &rep) == MBOUNDS_BAD_MEDIA);
    CHECK(media_bounds_check(&l, 10u, 10u, 0u, 0u, &rep) == MBOUNDS_BAD_MEDIA);
    PASS("zero_dimensions_or_frames_are_bad_media");
}

static void test_a_probe_result_feeds_the_check(void)
{
    static const uint8_t png[] = {137, 80, 78, 71, 13, 10, 26, 10, 0, 0, 0, 13, 73, 72, 68, 82, 0, 0, 0, 1, 0, 0, 0, 1, 8, 6, 0, 0, 0, 31, 21, 196, 137, 0,
                                  0, 0, 13, 73, 68, 65, 84, 120, 156, 99, 248, 207, 192, 240, 31, 0, 5, 0, 1, 255, 137, 153, 61, 29, 0, 0, 0, 0, 73, 69,
                                  78, 68, 174, 66, 96, 130};
    MediaInfo info;
    MediaLimits l = limits();
    CHECK(media_probe(png, sizeof png, &info) == MEDIA_OK);
    CHECK(media_bounds_check(&l, info.width, info.height, 1u, 0u, &rep) == MBOUNDS_OK && rep.decoded_bytes == 4u);
    PASS("a_probe_result_feeds_the_check");
}

static void test_the_budget_admits_files_until_the_total_is_used_and_gives_bytes_back(void)
{
    MediaBudget b;
    CHECK(mbudget_init(&b, 1000u) == MBOUNDS_OK);
    CHECK(mbudget_reserve(&b, 600u) == MBOUNDS_OK && mbudget_reserve(&b, 400u) == MBOUNDS_OK && b.used == 1000u);
    CHECK(mbudget_reserve(&b, 1u) == MBOUNDS_EXCEEDED && b.used == 1000u);
    CHECK(mbudget_release(&b, 600u) == MBOUNDS_OK && b.used == 400u);
    CHECK(mbudget_reserve(&b, 601u) == MBOUNDS_EXCEEDED && b.used == 400u);
    CHECK(mbudget_reserve(&b, 600u) == MBOUNDS_OK);
    CHECK(mbudget_reserve(&b, UINT64_MAX) == MBOUNDS_EXCEEDED);
    PASS("the_budget_admits_files_until_the_total_is_used_and_gives_bytes_back");
}

static void test_the_budget_refuses_bad_use(void)
{
    MediaBudget b;
    MediaBudget raw;
    memset(&raw, 0, sizeof raw);
    CHECK(mbudget_init(NULL, 10u) == MBOUNDS_INVALID_ARGUMENT && mbudget_init(&b, 0u) == MBOUNDS_UNBOUNDED);
    CHECK(mbudget_init(&b, 10u) == MBOUNDS_OK);
    CHECK(mbudget_release(&b, 1u) == MBOUNDS_INVALID_ARGUMENT);          /* more than was reserved */
    CHECK(mbudget_reserve(NULL, 1u) == MBOUNDS_INVALID_ARGUMENT && mbudget_release(NULL, 1u) == MBOUNDS_INVALID_ARGUMENT);
    CHECK(mbudget_reserve(&raw, 1u) == MBOUNDS_INVALID_ARGUMENT);        /* never initialised: limit 0 */
    PASS("the_budget_refuses_bad_use");
}

static void test_bad_arguments_are_refused(void)
{
    MediaLimits l = limits();
    CHECK(media_limits_validate(NULL) == MBOUNDS_INVALID_ARGUMENT);
    CHECK(media_bounds_check(NULL, 1u, 1u, 1u, 0u, &rep) == MBOUNDS_INVALID_ARGUMENT);
    CHECK(media_bounds_check(&l, 1u, 1u, 1u, 0u, NULL) == MBOUNDS_INVALID_ARGUMENT);
    PASS("bad_arguments_are_refused");
}

int main(void)
{
    test_media_inside_every_limit_is_accepted_and_its_size_reported();
    test_each_limit_is_enforced_and_the_first_broken_one_is_reported();
    test_a_huge_size_cannot_wrap_into_an_allowed_value();
    test_a_limit_of_zero_is_refused_not_treated_as_unlimited();
    test_zero_dimensions_or_frames_are_bad_media();
    test_a_probe_result_feeds_the_check();
    test_the_budget_admits_files_until_the_total_is_used_and_gives_bytes_back();
    test_the_budget_refuses_bad_use();
    test_bad_arguments_are_refused();
    return 0;
}
