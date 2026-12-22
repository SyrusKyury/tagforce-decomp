#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "media_formats.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

#include "test_vectors.inc"

#define LEN(a) (sizeof(a))

static MediaInfo info;

static void test_the_crc_matches_the_standard_check_value(void)
{
    CHECK(media_crc32((const uint8_t *)"123456789", 9u) == 0xCBF43926u);
    CHECK(media_crc32((const uint8_t *)"", 0u) == 0u);
    CHECK(media_crc32(NULL, 5u) == 0u);
    PASS("the_crc_matches_the_standard_check_value");
}

static void test_valid_pngs_report_format_and_dimensions(void)
{
    CHECK(media_probe(PNG_1X1, LEN(PNG_1X1), &info) == MEDIA_OK && info.format == MEDIA_FORMAT_PNG && info.width == 1u && info.height == 1u);
    CHECK(media_probe(PNG_2X3, LEN(PNG_2X3), &info) == MEDIA_OK && info.width == 2u && info.height == 3u);
    CHECK(media_probe(PNG_PAL, LEN(PNG_PAL), &info) == MEDIA_OK && info.width == 2u);
    CHECK(media_probe(PNG_SPLIT, LEN(PNG_SPLIT), &info) == MEDIA_OK);           /* consecutive IDAT chunks and an ancillary chunk before them */
    CHECK(media_probe(PNG_HUGE, LEN(PNG_HUGE), &info) == MEDIA_OK && info.width == 0x7FFFFFFFu);    /* bounds are W11-D, not here */
    PASS("valid_pngs_report_format_and_dimensions");
}

static void test_a_corrupted_png_is_refused_with_the_fault_and_offset(void)
{
    uint8_t copy[sizeof PNG_2X3];
    memcpy(copy, PNG_2X3, sizeof copy);
    copy[30] ^= 0x01u;                  /* inside IHDR data: its CRC no longer matches */
    CHECK(media_probe(copy, sizeof copy, &info) == MEDIA_BAD && info.fault == FAULT_BAD_CRC && info.offset == 8u && info.width == 0u);
    memcpy(copy, PNG_2X3, sizeof copy);
    CHECK(media_probe(copy, sizeof copy - 5u, &info) == MEDIA_BAD && (info.fault == FAULT_TRUNCATED || info.fault == FAULT_BAD_CHUNK));
    CHECK(media_probe(copy, 20u, &info) == MEDIA_BAD && info.fault == FAULT_TRUNCATED);
    PASS("a_corrupted_png_is_refused_with_the_fault_and_offset");
}

static void test_trailing_bytes_after_iend_are_refused(void)
{
    uint8_t copy[sizeof PNG_2X3 + 1u];
    memcpy(copy, PNG_2X3, sizeof PNG_2X3);
    copy[sizeof PNG_2X3] = 0u;
    CHECK(media_probe(copy, sizeof copy, &info) == MEDIA_BAD && info.fault == FAULT_TRAILING_DATA && info.offset == sizeof PNG_2X3 - 0u);
    PASS("trailing_bytes_after_iend_are_refused");
}

static void test_structure_rules_of_the_png_are_enforced(void)
{
    CHECK(media_probe(PNG_NOIDAT, LEN(PNG_NOIDAT), &info) == MEDIA_BAD && info.fault == FAULT_NO_IDAT);
    CHECK(media_probe(PNG_GAP, LEN(PNG_GAP), &info) == MEDIA_BAD && info.fault == FAULT_BAD_CHUNK_ORDER);
    CHECK(media_probe(PNG_PAL_MISSING, LEN(PNG_PAL_MISSING), &info) == MEDIA_BAD && info.fault == FAULT_BAD_PALETTE);
    CHECK(media_probe(PNG_PLTE_GRAY, LEN(PNG_PLTE_GRAY), &info) == MEDIA_BAD && info.fault == FAULT_BAD_PALETTE);
    CHECK(media_probe(PNG_BADDEPTH, LEN(PNG_BADDEPTH), &info) == MEDIA_BAD && info.fault == FAULT_BAD_COLOR_DEPTH);
    CHECK(media_probe(PNG_ZERO, LEN(PNG_ZERO), &info) == MEDIA_BAD && info.fault == FAULT_BAD_HEADER);
    PASS("structure_rules_of_the_png_are_enforced");
}

static void test_a_bit_flip_anywhere_in_a_png_never_passes_as_valid_with_other_dimensions(void)
{
    uint8_t copy[sizeof PNG_1X1];
    size_t i;
    uint32_t bad_count = 0u;
    for (i = 0u; i < sizeof copy; i++) {
        memcpy(copy, PNG_1X1, sizeof copy);
        copy[i] ^= 0x10u;
        if (media_probe(copy, sizeof copy, &info) == MEDIA_OK) {
            CHECK(info.width == 1u && info.height == 1u);
        } else {
            bad_count++;
        }
    }
    CHECK(bad_count > sizeof copy - 12u);
    PASS("a_bit_flip_anywhere_in_a_png_never_passes_as_valid_with_other_dimensions");
}

static void test_valid_jpegs_report_dimensions(void)
{
    CHECK(media_probe(JPEG_2X3, LEN(JPEG_2X3), &info) == MEDIA_OK && info.format == MEDIA_FORMAT_JPEG && info.width == 2u && info.height == 3u);
    CHECK(media_probe(JPEG_PROG, LEN(JPEG_PROG), &info) == MEDIA_OK && info.width == 2u);
    CHECK(media_probe(JPEG_REAL, LEN(JPEG_REAL), &info) == MEDIA_OK && info.width == 2u && info.height == 3u);   /* written by an independent encoder */
    PASS("valid_jpegs_report_dimensions");
}

static void test_broken_or_unsupported_jpegs_are_refused(void)
{
    uint8_t copy[sizeof JPEG_2X3];
    CHECK(media_probe(JPEG_NOSOF, LEN(JPEG_NOSOF), &info) == MEDIA_BAD && info.fault == FAULT_NO_SOF);
    CHECK(media_probe(JPEG_ARITH, LEN(JPEG_ARITH), &info) == MEDIA_BAD && info.fault == FAULT_UNSUPPORTED_CODING);
    CHECK(media_probe(JPEG_12BIT, LEN(JPEG_12BIT), &info) == MEDIA_BAD && info.fault == FAULT_UNSUPPORTED_CODING);
    CHECK(media_probe(JPEG_ZERO, LEN(JPEG_ZERO), &info) == MEDIA_BAD && info.fault == FAULT_BAD_HEADER);
    memcpy(copy, JPEG_2X3, sizeof copy);
    CHECK(media_probe(copy, sizeof copy - 1u, &info) == MEDIA_BAD && info.fault == FAULT_TRUNCATED);      /* no EOI */
    CHECK(media_probe(copy, 6u, &info) == MEDIA_BAD && info.fault == FAULT_TRUNCATED);
    copy[20] = 0xFFu;                                                                                       /* inside the APP0 length */
    copy[4] = 0xFFu;
    CHECK(media_probe(copy, sizeof copy, &info) == MEDIA_BAD);
    PASS("broken_or_unsupported_jpegs_are_refused");
}

static void test_other_known_formats_are_unsupported_and_garbage_is_unknown(void)
{
    static const uint8_t gif[] = {'G', 'I', 'F', '8', '9', 'a', 1, 0, 1, 0};
    static const uint8_t webp[] = {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'E', 'B', 'P', 'V', 'P', '8', ' '};
    static const uint8_t mp4[] = {0, 0, 0, 24, 'f', 't', 'y', 'p', 'i', 's', 'o', 'm', 0, 0, 0, 0};
    static const uint8_t junk[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
    CHECK(media_probe(gif, sizeof gif, &info) == MEDIA_UNSUPPORTED && info.format == MEDIA_FORMAT_GIF);
    CHECK(media_probe(webp, sizeof webp, &info) == MEDIA_UNSUPPORTED && info.format == MEDIA_FORMAT_WEBP);
    CHECK(media_probe(mp4, sizeof mp4, &info) == MEDIA_UNSUPPORTED && info.format == MEDIA_FORMAT_ISOBMFF);
    CHECK(media_probe(junk, sizeof junk, &info) == MEDIA_UNKNOWN && info.format == MEDIA_FORMAT_NONE);
    CHECK(media_probe(junk, 0u, &info) == MEDIA_UNKNOWN);
    PASS("other_known_formats_are_unsupported_and_garbage_is_unknown");
}

static void test_bad_arguments_are_refused(void)
{
    CHECK(media_probe(NULL, 10u, &info) == MEDIA_INVALID_ARGUMENT);
    CHECK(media_probe(PNG_1X1, LEN(PNG_1X1), NULL) == MEDIA_INVALID_ARGUMENT);
    PASS("bad_arguments_are_refused");
}

int main(void)
{
    test_the_crc_matches_the_standard_check_value();
    test_valid_pngs_report_format_and_dimensions();
    test_a_corrupted_png_is_refused_with_the_fault_and_offset();
    test_trailing_bytes_after_iend_are_refused();
    test_structure_rules_of_the_png_are_enforced();
    test_a_bit_flip_anywhere_in_a_png_never_passes_as_valid_with_other_dimensions();
    test_valid_jpegs_report_dimensions();
    test_broken_or_unsupported_jpegs_are_refused();
    test_other_known_formats_are_unsupported_and_garbage_is_unknown();
    test_bad_arguments_are_refused();
    return 0;
}
