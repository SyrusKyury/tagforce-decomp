#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "media_cues.h"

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

static CueSet set;
static CuePlan plan;

static void test_only_summon_and_attack_stems_with_media_extensions_are_clips(void)
{
    const char *names[] = {"card.toml", "artwork.png", "summon-ritual.lua", "effect-boost.lua", "ai.lua", "summon.lua",
                           "attack.txt", "summonx.png", "xsummon.png", "summon", "attack."};
    CHECK(cue_discover(names, sizeof names / sizeof names[0], &set) == CUE_OK);
    CHECK(set.slot[CUE_SUMMON].find == CUE_ABSENT && set.slot[CUE_ATTACK].find == CUE_ABSENT);
    PASS("only_summon_and_attack_stems_with_media_extensions_are_clips");
}

static void test_each_kind_is_found_at_its_position_independently(void)
{
    const char *names[] = {"card.toml", "attack.GIF", "artwork.webp", "summon.Png"};
    CHECK(cue_discover(names, 4u, &set) == CUE_OK);
    CHECK(set.slot[CUE_SUMMON].find == CUE_FOUND && set.slot[CUE_SUMMON].index == 3u && set.slot[CUE_SUMMON].video == 0u);
    CHECK(set.slot[CUE_ATTACK].find == CUE_FOUND && set.slot[CUE_ATTACK].index == 1u);
    {
        const char *only[] = {"attack.webp"};
        CHECK(cue_discover(only, 1u, &set) == CUE_OK);
        CHECK(set.slot[CUE_SUMMON].find == CUE_ABSENT && set.slot[CUE_ATTACK].find == CUE_FOUND);
    }
    PASS("each_kind_is_found_at_its_position_independently");
}

static void test_two_candidates_are_ambiguous_in_any_order_without_touching_the_other_kind(void)
{
    const char *a[] = {"summon.png", "attack.gif", "summon.gif"};
    const char *b[] = {"summon.gif", "summon.png", "attack.gif"};
    const char *c[] = {"summon.png", "summon.mp4", "summon.webp"};
    CHECK(cue_discover(a, 3u, &set) == CUE_OK);
    CHECK(set.slot[CUE_SUMMON].find == CUE_AMBIGUOUS && set.slot[CUE_ATTACK].find == CUE_FOUND && set.slot[CUE_ATTACK].index == 1u);
    CHECK(cue_discover(b, 3u, &set) == CUE_OK);
    CHECK(set.slot[CUE_SUMMON].find == CUE_AMBIGUOUS && set.slot[CUE_ATTACK].find == CUE_FOUND && set.slot[CUE_ATTACK].index == 2u);
    CHECK(cue_discover(c, 3u, &set) == CUE_OK);
    CHECK(set.slot[CUE_SUMMON].find == CUE_AMBIGUOUS && set.slot[CUE_SUMMON].video == 0u);
    PASS("two_candidates_are_ambiguous_in_any_order_without_touching_the_other_kind");
}

static void test_video_extension_is_found_and_always_skipped(void)
{
    MediaLimits l = limits();
    const char *names[] = {"attack.MP4"};
    CHECK(cue_discover(names, 1u, &set) == CUE_OK);
    CHECK(set.slot[CUE_ATTACK].find == CUE_FOUND && set.slot[CUE_ATTACK].video == 1u);
    CHECK(cue_plan(&set.slot[CUE_ATTACK], PNG_2X3, sizeof PNG_2X3, 1, &l, &plan) == CUE_OK);
    CHECK(plan.play == 0u && plan.reason == CUE_REASON_VIDEO_UNSUPPORTED && plan.warn == 1u);
    PASS("video_extension_is_found_and_always_skipped");
}

static void test_valid_still_and_animated_clips_are_played_with_their_facts(void)
{
    MediaLimits l = limits();
    CueSlot s = {CUE_FOUND, 0u, 0u};
    CHECK(cue_plan(&s, PNG_2X3, sizeof PNG_2X3, 1, &l, &plan) == CUE_OK);
    CHECK(plan.play == 1u && plan.width == 2u && plan.height == 3u && plan.frames == 1u && plan.duration_ms == 0u && plan.warn == 0u);
    CHECK(cue_plan(&s, JPEG_REAL, sizeof JPEG_REAL, 1, &l, &plan) == CUE_OK && plan.play == 1u && plan.frames == 1u);
    CHECK(cue_plan(&s, GIF_ANIM, sizeof GIF_ANIM, 1, &l, &plan) == CUE_OK);
    CHECK(plan.play == 1u && plan.width == 4u && plan.height == 3u && plan.frames == 3u && plan.duration_ms == 600u);
    CHECK(cue_plan(&s, APNG_ANIM, sizeof APNG_ANIM, 1, &l, &plan) == CUE_OK && plan.play == 1u && plan.frames == 3u);
    CHECK(cue_plan(&s, WEBP_ANIM, sizeof WEBP_ANIM, 1, &l, &plan) == CUE_OK && plan.play == 1u && plan.duration_ms == 600u);
    CHECK(cue_plan(&s, GIF_STILL, sizeof GIF_STILL, 1, &l, &plan) == CUE_OK && plan.play == 1u && plan.frames == 1u);
    PASS("valid_still_and_animated_clips_are_played_with_their_facts");
}

static void test_absent_unreadable_and_worker_down_skip_without_a_warning(void)
{
    MediaLimits l = limits();
    CueSlot absent = {CUE_ABSENT, 0u, 0u};
    CueSlot found = {CUE_FOUND, 0u, 0u};
    CHECK(cue_plan(&absent, NULL, 0u, 1, &l, &plan) == CUE_OK);
    CHECK(plan.play == 0u && plan.reason == CUE_REASON_ABSENT && plan.warn == 0u);
    CHECK(cue_plan(&found, NULL, 0u, 1, &l, &plan) == CUE_OK);
    CHECK(plan.play == 0u && plan.reason == CUE_REASON_ABSENT && plan.warn == 0u);
    CHECK(cue_plan(&found, GIF_ANIM, sizeof GIF_ANIM, 0, &l, &plan) == CUE_OK);
    CHECK(plan.play == 0u && plan.reason == CUE_REASON_WORKER_DOWN && plan.warn == 0u);
    PASS("absent_unreadable_and_worker_down_skip_without_a_warning");
}

static void test_ambiguous_corrupt_unknown_and_oversized_media_skip_with_a_warning(void)
{
    MediaLimits l = limits();
    CueSlot amb = {CUE_AMBIGUOUS, 0u, 0u};
    CueSlot found = {CUE_FOUND, 0u, 0u};
    static const uint8_t junk[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    uint8_t bad[sizeof GIF_ANIM];
    CHECK(cue_plan(&amb, GIF_ANIM, sizeof GIF_ANIM, 1, &l, &plan) == CUE_OK);
    CHECK(plan.play == 0u && plan.reason == CUE_REASON_AMBIGUOUS && plan.warn == 1u);
    memcpy(bad, GIF_ANIM, sizeof bad);
    CHECK(cue_plan(&found, bad, sizeof bad - 3u, 1, &l, &plan) == CUE_OK);
    CHECK(plan.play == 0u && plan.reason == CUE_REASON_CORRUPT && plan.warn == 1u);
    CHECK(cue_plan(&found, junk, sizeof junk, 1, &l, &plan) == CUE_OK);
    CHECK(plan.play == 0u && plan.reason == CUE_REASON_UNKNOWN_FORMAT && plan.warn == 1u);
    l.max_frames = 2u;
    CHECK(cue_plan(&found, GIF_ANIM, sizeof GIF_ANIM, 1, &l, &plan) == CUE_OK);
    CHECK(plan.play == 0u && plan.reason == CUE_REASON_TOO_BIG && plan.bound == MBOUND_FRAMES && plan.warn == 1u);
    l = limits();
    l.max_width = 1u;
    CHECK(cue_plan(&found, PNG_2X3, sizeof PNG_2X3, 1, &l, &plan) == CUE_OK);
    CHECK(plan.reason == CUE_REASON_TOO_BIG && plan.bound == MBOUND_WIDTH);
    PASS("ambiguous_corrupt_unknown_and_oversized_media_skip_with_a_warning");
}

static void test_a_skipped_clip_never_hides_the_other_kind_and_plans_do_not_depend_on_history(void)
{
    MediaLimits l = limits();
    const char *names[] = {"summon.gif", "summon.png", "attack.png"};
    CuePlan p1;
    CuePlan p2;
    CHECK(cue_discover(names, 3u, &set) == CUE_OK);
    CHECK(cue_plan(&set.slot[CUE_SUMMON], NULL, 0u, 1, &l, &p1) == CUE_OK && p1.play == 0u);
    CHECK(cue_plan(&set.slot[CUE_ATTACK], PNG_2X3, sizeof PNG_2X3, 1, &l, &p1) == CUE_OK);
    CHECK(cue_plan(&set.slot[CUE_ATTACK], PNG_2X3, sizeof PNG_2X3, 1, &l, &p2) == CUE_OK);
    CHECK(p1.play == 1u && memcmp(&p1, &p2, sizeof p1) == 0);
    PASS("a_skipped_clip_never_hides_the_other_kind_and_plans_do_not_depend_on_history");
}

static void test_bad_arguments_are_refused(void)
{
    MediaLimits l = limits();
    MediaLimits zero = {0u, 0u, 0u, 0u, 0u, 0u};
    CueSlot s = {CUE_FOUND, 0u, 0u};
    CueSlot weird = {7u, 0u, 0u};
    const char *none[] = {NULL, "summon.png"};
    CHECK(cue_discover(NULL, 1u, &set) == CUE_INVALID_ARGUMENT);
    CHECK(cue_discover(none, 2u, NULL) == CUE_INVALID_ARGUMENT);
    CHECK(cue_discover(NULL, 0u, &set) == CUE_OK && set.slot[CUE_SUMMON].find == CUE_ABSENT);
    CHECK(cue_discover(none, 2u, &set) == CUE_OK && set.slot[CUE_SUMMON].find == CUE_FOUND && set.slot[CUE_SUMMON].index == 1u);
    CHECK(cue_plan(NULL, PNG_2X3, sizeof PNG_2X3, 1, &l, &plan) == CUE_INVALID_ARGUMENT);
    CHECK(cue_plan(&s, PNG_2X3, sizeof PNG_2X3, 1, NULL, &plan) == CUE_INVALID_ARGUMENT);
    CHECK(cue_plan(&s, PNG_2X3, sizeof PNG_2X3, 1, &l, NULL) == CUE_INVALID_ARGUMENT);
    CHECK(cue_plan(&s, PNG_2X3, sizeof PNG_2X3, 1, &zero, &plan) == CUE_INVALID_ARGUMENT);
    CHECK(cue_plan(&weird, PNG_2X3, sizeof PNG_2X3, 1, &l, &plan) == CUE_INVALID_ARGUMENT);
    PASS("bad_arguments_are_refused");
}

int main(void)
{
    test_only_summon_and_attack_stems_with_media_extensions_are_clips();
    test_each_kind_is_found_at_its_position_independently();
    test_two_candidates_are_ambiguous_in_any_order_without_touching_the_other_kind();
    test_video_extension_is_found_and_always_skipped();
    test_valid_still_and_animated_clips_are_played_with_their_facts();
    test_absent_unreadable_and_worker_down_skip_without_a_warning();
    test_ambiguous_corrupt_unknown_and_oversized_media_skip_with_a_warning();
    test_a_skipped_clip_never_hides_the_other_kind_and_plans_do_not_depend_on_history();
    test_bad_arguments_are_refused();
    return 0;
}
