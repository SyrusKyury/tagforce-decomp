#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "media_animated.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

#include "test_vectors.inc"

static AnimInfo ai;

static void test_the_three_animated_vectors_report_canvas_frames_and_duration(void)
{
    CHECK(media_anim_probe(GIF_ANIM, sizeof GIF_ANIM, &ai) == MEDIA_OK);
    CHECK(ai.format == MEDIA_FORMAT_GIF && ai.width == 4u && ai.height == 3u && ai.frames == 3u && ai.duration_ms == 600u);
    CHECK(media_anim_probe(APNG_ANIM, sizeof APNG_ANIM, &ai) == MEDIA_OK);
    CHECK(ai.format == MEDIA_FORMAT_PNG && ai.width == 4u && ai.height == 3u && ai.frames == 3u && ai.duration_ms == 600u);
    CHECK(media_anim_probe(WEBP_ANIM, sizeof WEBP_ANIM, &ai) == MEDIA_OK);
    CHECK(ai.format == MEDIA_FORMAT_WEBP && ai.width == 4u && ai.height == 3u && ai.frames == 3u && ai.duration_ms == 600u);
    PASS("the_three_animated_vectors_report_canvas_frames_and_duration");
}

static void test_a_still_gif_is_one_frame_with_no_duration(void)
{
    CHECK(media_anim_probe(GIF_STILL, sizeof GIF_STILL, &ai) == MEDIA_OK);
    CHECK(ai.frames == 1u && ai.duration_ms == 0u && ai.width == 4u);
    PASS("a_still_gif_is_one_frame_with_no_duration");
}

static void test_every_truncation_of_every_vector_is_refused_never_accepted(void)
{
    const uint8_t *v[3] = {GIF_ANIM, APNG_ANIM, WEBP_ANIM};
    size_t sz[3] = {sizeof GIF_ANIM, sizeof APNG_ANIM, sizeof WEBP_ANIM};
    size_t i;
    size_t n;
    for (i = 0; i < 3u; i++) {
        for (n = 0; n < sz[i]; n++) {
            MediaVerdict r = media_anim_probe(v[i], n, &ai);
            CHECK(r != MEDIA_OK);
            if (r == MEDIA_BAD) {
                CHECK(ai.fault != AFAULT_NONE && ai.frames == 0u);
            }
        }
    }
    PASS("every_truncation_of_every_vector_is_refused_never_accepted");
}

static void test_gif_structure_faults(void)
{
    uint8_t b[sizeof GIF_ANIM];
    size_t n = sizeof GIF_ANIM;
    memcpy(b, GIF_ANIM, n);
    b[n - 1u] = 0x21u;                                     /* trailer replaced by an extension introducer */
    CHECK(media_anim_probe(b, n, &ai) == MEDIA_BAD);
    memcpy(b, GIF_ANIM, n);
    CHECK(media_anim_probe(b, n - 1u, &ai) == MEDIA_BAD && ai.fault == AFAULT_TRUNCATED);
    {
        uint8_t c[sizeof GIF_ANIM + 1u];
        memcpy(c, GIF_ANIM, n);
        c[n] = 0u;
        CHECK(media_anim_probe(c, n + 1u, &ai) == MEDIA_BAD && ai.fault == AFAULT_TRAILING_DATA);
    }
    memcpy(b, GIF_ANIM, n);
    b[6] = 0u;
    b[7] = 0u;                                             /* zero width */
    CHECK(media_anim_probe(b, n, &ai) == MEDIA_BAD && ai.fault == AFAULT_BAD_HEADER);
    memcpy(b, GIF_ANIM, n);
    b[6] = 2u;                                             /* canvas narrower than the frames */
    CHECK(media_anim_probe(b, n, &ai) == MEDIA_BAD && ai.fault == AFAULT_FRAME_OUTSIDE_CANVAS);
    PASS("gif_structure_faults");
}

static void test_gif_without_any_frame_is_refused(void)
{
    uint8_t g[] = {'G', 'I', 'F', '8', '9', 'a', 4, 0, 3, 0, 0, 0, 0, 0x3B};
    CHECK(media_anim_probe(g, sizeof g, &ai) == MEDIA_BAD && ai.fault == AFAULT_NO_FRAMES);
    PASS("gif_without_any_frame_is_refused");
}

static void test_apng_structure_faults(void)
{
    uint8_t b[sizeof APNG_ANIM];
    size_t n = sizeof APNG_ANIM;
    size_t i;
    /* a corrupted CRC anywhere is caught by the PNG pass */
    memcpy(b, APNG_ANIM, n);
    b[n - 5u] ^= 1u;
    CHECK(media_anim_probe(b, n, &ai) == MEDIA_BAD);
    /* acTL declares 3 frames: change to 2 (and fix nothing: CRC catches it, so first check that) */
    memcpy(b, APNG_ANIM, n);
    b[33] = 2u;
    CHECK(media_anim_probe(b, n, &ai) == MEDIA_BAD);
    /* find the third fcTL sequence number and break it, CRC must then fail too: just assert refusal */
    for (i = 8u; i + 8u < n; i++) {
        if (memcmp(APNG_ANIM + i, "fcTL", 4u) == 0) {
            memcpy(b, APNG_ANIM, n);
            b[i + 7u] = 9u;
            CHECK(media_anim_probe(b, n, &ai) == MEDIA_BAD);
        }
    }
    PASS("apng_structure_faults");
}

static void test_a_plain_png_is_not_an_animation(void)
{
    /* the APNG vector with the animation chunks renamed is a different file; use a minimal still instead */
    static const uint8_t png[] = {137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,1,0,0,0,1,8,0,0,0,0,58,126,155,85,
        0,0,0,10,73,68,65,84,120,156,99,96,0,0,0,2,0,1,226,33,188,51,0,0,0,0,73,69,78,68,174,66,96,130};
    MediaInfo mi;
    if (media_probe(png, sizeof png, &mi) == MEDIA_OK) {
        CHECK(media_anim_probe(png, sizeof png, &ai) == MEDIA_BAD && ai.fault == AFAULT_NOT_ANIMATED_CONTAINER);
    } else {
        CHECK(media_anim_probe(png, sizeof png, &ai) == MEDIA_BAD);
    }
    PASS("a_plain_png_is_not_an_animation");
}

static void test_webp_structure_faults(void)
{
    uint8_t b[sizeof WEBP_ANIM];
    size_t n = sizeof WEBP_ANIM;
    memcpy(b, WEBP_ANIM, n);
    b[4] = 0u;                                             /* RIFF size no longer matches */
    CHECK(media_anim_probe(b, n, &ai) == MEDIA_BAD && ai.fault == AFAULT_BAD_HEADER);
    memcpy(b, WEBP_ANIM, n);
    b[20] = 0u;                                            /* animation flag cleared: still, one frame */
    CHECK(media_anim_probe(b, n, &ai) == MEDIA_BAD);       /* ANIM chunk without the flag is out of order */
    memcpy(b, WEBP_ANIM, n);
    b[24] = 1u;                                            /* canvas width 2: frames no longer fit */
    CHECK(media_anim_probe(b, n, &ai) == MEDIA_BAD && ai.fault == AFAULT_FRAME_OUTSIDE_CANVAS);
    memcpy(b, WEBP_ANIM, n);
    memcpy(b + 12, "VP8L", 4u);                            /* a simple WebP has no VP8X */
    CHECK(media_anim_probe(b, n, &ai) == MEDIA_UNSUPPORTED);
    PASS("webp_structure_faults");
}

static void test_other_bytes_and_bad_arguments(void)
{
    static const uint8_t junk[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
    CHECK(media_anim_probe(junk, sizeof junk, &ai) == MEDIA_UNKNOWN);
    CHECK(media_anim_probe(NULL, 4u, &ai) == MEDIA_INVALID_ARGUMENT);
    CHECK(media_anim_probe(junk, sizeof junk, NULL) == MEDIA_INVALID_ARGUMENT);
    CHECK(media_anim_probe(junk, 0u, &ai) == MEDIA_UNKNOWN);
    PASS("other_bytes_and_bad_arguments");
}

int main(void)
{
    test_the_three_animated_vectors_report_canvas_frames_and_duration();
    test_a_still_gif_is_one_frame_with_no_duration();
    test_every_truncation_of_every_vector_is_refused_never_accepted();
    test_gif_structure_faults();
    test_gif_without_any_frame_is_refused();
    test_apng_structure_faults();
    test_a_plain_png_is_not_an_animation();
    test_webp_structure_faults();
    test_other_bytes_and_bad_arguments();
    return 0;
}
