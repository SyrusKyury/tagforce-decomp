/* Structure of animated images: GIF, APNG and animated WebP. Only the container is walked; no pixel is decoded and nothing is
 * allocated. The result feeds media_bounds_check (canvas size, number of frames, total duration).
 *
 * GIF   header GIF87a/GIF89a; logical screen; optional global color table; blocks walked by their lengths (extensions, image
 *       descriptors with their local color table and data sub-blocks) until the trailer 0x3B, which must be the last byte. Each
 *       image descriptor is one frame and must lie inside the canvas. The duration of a frame is the delay of the graphic control
 *       extension that precedes it, in hundredths of a second times 10 (a frame with no such extension lasts 0). Delay 0 stays 0:
 *       how a player stretches it is a presentation decision, not a fact of the file.
 *   APNG  a PNG (checked with media_probe: signature, CRCs, chunk order) with an acTL chunk before the first IDAT; every fcTL is a frame
 *       (inside the canvas), sequence numbers of fcTL and fdAT run 0, 1, 2 ... without a gap, the number of frames matches acTL, and
 *       the duration of a frame is delay_num * 1000 / delay_den ms (a zero denominator means 100, as the format says).
 *   WebP  a RIFF container whose size field equals the file size minus 8, with a VP8X chunk first (canvas size); with the animation
 *       flag it needs an ANIM chunk and then ANMF chunks (each frame inside the canvas, duration in ms). VP8X without the flag is a
 *       single still frame; a WebP without VP8X (plain VP8 or VP8L) is MEDIA_UNSUPPORTED here.
 * Frame counts and durations are summed in 64 bit and refused above MANIM_FRAME_SCAN frames or when the sum exceeds 32 bit: the
 * caller's bounds are far lower, but the walker itself must not run away or wrap. A still GIF reports frames = 1, duration 0.
 *
 * Threading: pure; no allocation.
 */
#ifndef MEDIA_ANIMATED_H
#define MEDIA_ANIMATED_H

#include <stddef.h>
#include <stdint.h>

#include "../formats/media_formats.h"

#define MANIM_FRAME_SCAN 100000u

typedef enum AnimFault {
    AFAULT_NONE = 0,
    AFAULT_TRUNCATED,
    AFAULT_BAD_BLOCK,
    AFAULT_BAD_HEADER,
    AFAULT_FRAME_OUTSIDE_CANVAS,
    AFAULT_NO_FRAMES,
    AFAULT_FRAME_COUNT_MISMATCH,
    AFAULT_BAD_SEQUENCE,
    AFAULT_BAD_ORDER,
    AFAULT_TRAILING_DATA,
    AFAULT_TOO_MANY_FRAMES,
    AFAULT_DURATION_OVERFLOW,
    AFAULT_NOT_ANIMATED_CONTAINER   /* a PNG without acTL */
} AnimFault;

typedef struct AnimInfo {
    uint32_t format;        /* MediaFormat: GIF, PNG (an APNG) or WEBP */
    uint32_t width;
    uint32_t height;
    uint32_t frames;
    uint32_t duration_ms;
    uint32_t fault;         /* an AnimFault with MEDIA_BAD */
    size_t offset;
} AnimInfo;

/* MEDIA_OK with the info filled; MEDIA_BAD with a fault; MEDIA_UNSUPPORTED for formats not handled here (including a PNG that is
 * not animated: use media_probe for stills); MEDIA_UNKNOWN for other bytes. */
MediaVerdict media_anim_probe(const uint8_t *data, size_t size, AnimInfo *info);

#endif
