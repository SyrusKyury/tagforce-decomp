#include "media_bounds.h"

#include <stddef.h>
#include <string.h>

MboundsStatus media_limits_validate(const MediaLimits *l)
{
    if (l == NULL) {
        return MBOUNDS_INVALID_ARGUMENT;
    }
    if (l->max_width == 0u || l->max_height == 0u || l->max_pixels == 0u || l->max_frames == 0u || l->max_duration_ms == 0u ||
        l->max_decoded_bytes == 0u) {
        return MBOUNDS_UNBOUNDED;
    }
    return MBOUNDS_OK;
}

static MboundsStatus exceeded(MediaBoundReport *r, MediaBound b, uint64_t observed, uint64_t limit)
{
    r->bound = (uint32_t)b;
    r->observed = observed;
    r->limit = limit;
    return MBOUNDS_EXCEEDED;
}

MboundsStatus media_bounds_check(const MediaLimits *l, uint32_t width, uint32_t height, uint32_t frames, uint32_t duration_ms,
                                 MediaBoundReport *r)
{
    uint64_t pixels;
    uint64_t per_frame;
    uint64_t total;
    MboundsStatus st;
    if (r != NULL) {
        memset(r, 0, sizeof *r);
        r->decoded_bytes = UINT64_MAX;
    }
    if (l == NULL || r == NULL) {
        return MBOUNDS_INVALID_ARGUMENT;
    }
    st = media_limits_validate(l);
    if (st != MBOUNDS_OK) {
        return st;
    }
    if (width == 0u || height == 0u || frames == 0u) {
        return MBOUNDS_BAD_MEDIA;
    }
    if (width > l->max_width) {
        return exceeded(r, MBOUND_WIDTH, width, l->max_width);
    }
    if (height > l->max_height) {
        return exceeded(r, MBOUND_HEIGHT, height, l->max_height);
    }
    pixels = (uint64_t)width * (uint64_t)height;           /* at most (2^32-1)^2 < 2^64: cannot wrap */
    if (pixels > l->max_pixels) {
        return exceeded(r, MBOUND_PIXELS, pixels, l->max_pixels);
    }
    if (frames > l->max_frames) {
        return exceeded(r, MBOUND_FRAMES, frames, l->max_frames);
    }
    if (duration_ms > l->max_duration_ms) {
        return exceeded(r, MBOUND_DURATION, duration_ms, l->max_duration_ms);
    }
    /* pixels is within max_pixels (a 64 bit number), so the products below are checked, not assumed */
    if (pixels > UINT64_MAX / MBOUNDS_BYTES_PER_PIXEL) {
        return exceeded(r, MBOUND_MEMORY, UINT64_MAX, l->max_decoded_bytes);
    }
    per_frame = pixels * MBOUNDS_BYTES_PER_PIXEL;
    if (per_frame > UINT64_MAX / frames) {
        return exceeded(r, MBOUND_MEMORY, UINT64_MAX, l->max_decoded_bytes);
    }
    total = per_frame * frames;
    r->decoded_bytes = total;
    if (total > l->max_decoded_bytes) {
        return exceeded(r, MBOUND_MEMORY, total, l->max_decoded_bytes);
    }
    return MBOUNDS_OK;
}

MboundsStatus mbudget_init(MediaBudget *b, uint64_t limit)
{
    if (b == NULL) {
        return MBOUNDS_INVALID_ARGUMENT;
    }
    if (limit == 0u) {
        return MBOUNDS_UNBOUNDED;
    }
    b->limit = limit;
    b->used = 0u;
    return MBOUNDS_OK;
}

MboundsStatus mbudget_reserve(MediaBudget *b, uint64_t bytes)
{
    if (b == NULL || b->limit == 0u || b->used > b->limit) {
        return MBOUNDS_INVALID_ARGUMENT;
    }
    if (bytes > b->limit - b->used) {
        return MBOUNDS_EXCEEDED;
    }
    b->used += bytes;
    return MBOUNDS_OK;
}

MboundsStatus mbudget_release(MediaBudget *b, uint64_t bytes)
{
    if (b == NULL || b->limit == 0u || bytes > b->used) {
        return MBOUNDS_INVALID_ARGUMENT;
    }
    b->used -= bytes;
    return MBOUNDS_OK;
}
