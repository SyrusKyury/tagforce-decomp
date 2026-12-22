/* Structural validation of media files, PNG and JPEG first. Nothing is decoded: the file is only walked and checked, so it can
 * be done in the host (or the worker) cheaply and never allocates.
 *
 * media_probe looks at the bytes and says what the file claims to be and whether its structure holds:
 *   PNG   signature; IHDR first with length 13; width and height 1..MEDIA_DIM_LIMIT; a legal (color type, bit depth) pair; compression
 *         and filter 0, interlace 0 or 1; every chunk length inside the file; chunk type letters; the CRC of every chunk;
 *         PLTE only where allowed, before IDAT, a multiple of 3 bytes, at most 256 entries, and required for color type 3;
 *         IDAT chunks consecutive and at least one; IEND last, empty, and nothing after it.
 *   JPEG  SOI; markers walked by their lengths; one SOF (baseline, extended or progressive, 8 bit, 1..4 components, nonzero
 *         dimensions) before SOS; the file ends with EOI.
 * GIF, WebP and ISO base media (mp4/mov) are recognised by signature and reported as MEDIA_UNSUPPORTED (they come with later parts);
 * anything else is MEDIA_UNKNOWN. Both are normal outcomes, not crashes: the caller falls back to the default presentation.
 * On MEDIA_BAD the `fault` says what is wrong and `offset` where; the dimensions are only filled for a structurally valid file.
 * media_probe never reads beyond `size`; it does not trust any length it reads.
 *
 * Threading: pure; no allocation.
 */
#ifndef MEDIA_FORMATS_H
#define MEDIA_FORMATS_H

#include <stddef.h>
#include <stdint.h>

#define MEDIA_DIM_LIMIT 0x7FFFFFFFu     /* the largest value the PNG format allows; real bounds are W11-D */

typedef enum MediaFormat {
    MEDIA_FORMAT_NONE = 0,
    MEDIA_FORMAT_PNG,
    MEDIA_FORMAT_JPEG,
    MEDIA_FORMAT_GIF,
    MEDIA_FORMAT_WEBP,
    MEDIA_FORMAT_ISOBMFF
} MediaFormat;

typedef enum MediaVerdict {
    MEDIA_OK = 0,
    MEDIA_UNSUPPORTED,      /* recognised, not handled yet */
    MEDIA_UNKNOWN,          /* signature not recognised */
    MEDIA_BAD,              /* recognised but structurally wrong; see `fault` */
    MEDIA_INVALID_ARGUMENT
} MediaVerdict;

typedef enum MediaFault {
    FAULT_NONE = 0,
    FAULT_TRUNCATED,
    FAULT_BAD_CHUNK_ORDER,
    FAULT_BAD_HEADER,           /* IHDR / SOF content */
    FAULT_BAD_COLOR_DEPTH,
    FAULT_BAD_CRC,
    FAULT_BAD_CHUNK,            /* chunk length or type */
    FAULT_BAD_PALETTE,
    FAULT_NO_IDAT,
    FAULT_TRAILING_DATA,
    FAULT_BAD_MARKER,
    FAULT_NO_SOF,
    FAULT_UNSUPPORTED_CODING    /* JPEG arithmetic, lossless or 12 bit */
} MediaFault;

typedef struct MediaInfo {
    uint32_t format;        /* a MediaFormat; set whenever a signature was recognised */
    uint32_t width;         /* 0 unless MEDIA_OK */
    uint32_t height;
    uint32_t fault;         /* a MediaFault, with MEDIA_BAD */
    size_t offset;          /* byte offset of the fault */
} MediaInfo;

uint32_t media_crc32(const uint8_t *data, size_t length);

MediaVerdict media_probe(const uint8_t *data, size_t size, MediaInfo *info);

#endif
