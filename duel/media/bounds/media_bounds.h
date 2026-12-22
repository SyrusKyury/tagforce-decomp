/* Bounds on media before anything is decoded: dimensions, pixels, frames, duration, decoded memory, and a running total.
 *
 * There are no built-in limits: the exact budgets are configuration decisions to be benchmarked, so a MediaLimits with a zero
 * field is refused (MBOUNDS_UNBOUNDED) and nothing is checked against it. The caller supplies every number.
 * media_bounds_check looks at what a probe found (width, height) and what the container declares (frame count, total duration in
 * milliseconds) and answers with the FIRST limit that is broken, in this fixed order: width, height, pixels, frames, duration,
 * decoded bytes. The decoded size is width * height * 4 (RGBA8, the size of the frame the presentation layer would hold) * frames,
 * computed in 64 bit with explicit overflow tests, never in 32 bit: a file cannot make the product wrap into an allowed value.
 * A still image has frames = 1 and duration = 0.
 * MediaBudget keeps the total decoded bytes of everything admitted so far: mbudget_reserve adds the cost of one more file only if
 * the total stays within the budget, and mbudget_release gives it back. A refused reserve changes nothing.
 *
 * Threading: pure; no allocation.
 */
#ifndef MEDIA_BOUNDS_H
#define MEDIA_BOUNDS_H

#include <stdint.h>

#include "../formats/media_formats.h"

#define MBOUNDS_BYTES_PER_PIXEL 4u

typedef struct MediaLimits {
    uint32_t max_width;
    uint32_t max_height;
    uint64_t max_pixels;            /* width * height of one frame */
    uint32_t max_frames;
    uint32_t max_duration_ms;
    uint64_t max_decoded_bytes;     /* width * height * 4 * frames */
} MediaLimits;

typedef enum MediaBound {
    MBOUND_NONE = 0,
    MBOUND_WIDTH,
    MBOUND_HEIGHT,
    MBOUND_PIXELS,
    MBOUND_FRAMES,
    MBOUND_DURATION,
    MBOUND_MEMORY
} MediaBound;

typedef enum MboundsStatus {
    MBOUNDS_OK = 0,
    MBOUNDS_INVALID_ARGUMENT,
    MBOUNDS_UNBOUNDED,          /* a limit is zero: no limit is no policy */
    MBOUNDS_EXCEEDED,           /* see the report */
    MBOUNDS_BAD_MEDIA           /* zero dimensions or zero frames: not a valid input to a bound check */
} MboundsStatus;

typedef struct MediaBoundReport {
    uint32_t bound;             /* a MediaBound; MBOUND_NONE when OK */
    uint64_t observed;
    uint64_t limit;
    uint64_t decoded_bytes;     /* the computed size when it fits in 64 bit, else UINT64_MAX */
} MediaBoundReport;

typedef struct MediaBudget {
    uint64_t limit;
    uint64_t used;
} MediaBudget;

MboundsStatus media_limits_validate(const MediaLimits *limits);

MboundsStatus media_bounds_check(const MediaLimits *limits, uint32_t width, uint32_t height, uint32_t frames, uint32_t duration_ms,
                                 MediaBoundReport *report);

MboundsStatus mbudget_init(MediaBudget *b, uint64_t limit);
MboundsStatus mbudget_reserve(MediaBudget *b, uint64_t bytes);
MboundsStatus mbudget_release(MediaBudget *b, uint64_t bytes);

#endif
