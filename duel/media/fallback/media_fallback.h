/* Optional media: use it, or fall back to the default presentation, and say so once when something is wrong.
 *
 * media_resolve takes the bytes of one optional file (or the fact that there are none), the bounds, the result of the decode step
 * done by the worker, and the id of the default asset. It answers with one of two outcomes:
 *   USE       the file is a valid PNG or JPEG, inside every bound, and the worker decoded it: `width` and `height` are set;
 *   FALLBACK  `asset` is the default asset id given by the caller, always the same for the same call site: the fallback is the
 *             default itself, never a guess made from the failure, and it does not depend on why the media failed.
 * Why a fallback happened is a `reason`. Only reasons that mean the MEDIA ITSELF is wrong raise the MEDIA_DECODE warning:
 *   unsupported format, unknown (ambiguous) format, corrupt structure, over a bound, decode failed in the worker.
 * No file at all (an optional file that is simply absent) and a worker that is not running are normal conditions: fallback, reason
 * set, no warning. The warning is a record in a bounded log, deduplicated by (definition, reason): a repeat only counts up, so a
 * card shown a hundred times warns once. When the log is full new kinds are counted in `lost` and the fallback still happens.
 * media_warning_text writes the inspector line from fixed vocabulary only: the definition number, the reason and the expected
 * constraint. Bytes of the file, paths and anything about the duel never appear in it.
 * No outcome changes a decision, the rules or the random generator: this module has no access to them.
 *
 * Threading: host thread only. No allocation.
 */
#ifndef MEDIA_FALLBACK_H
#define MEDIA_FALLBACK_H

#include <stddef.h>
#include <stdint.h>

#include "../bounds/media_bounds.h"

#define MWARN_MAX 16u

typedef enum DecodeStep {
    DECODE_NOT_ATTEMPTED = 0,   /* the structural checks failed first, or no worker */
    DECODE_OK,
    DECODE_FAILED,              /* the worker tried and reported an error */
    DECODE_WORKER_DOWN          /* the worker is not available */
} DecodeStep;

typedef enum MediaReason {
    MREASON_NONE = 0,           /* USE */
    MREASON_ABSENT,             /* no file: normal, no warning */
    MREASON_WORKER_DOWN,        /* normal, no warning */
    MREASON_UNSUPPORTED,
    MREASON_UNKNOWN_FORMAT,
    MREASON_CORRUPT,
    MREASON_TOO_BIG,
    MREASON_DECODE_FAILED
} MediaReason;

typedef struct MediaSource {
    const uint8_t *data;        /* NULL when there is no file */
    size_t size;
    uint32_t decode;            /* a DecodeStep: what the worker said about the pixel decode */
} MediaSource;

typedef struct MediaOutcome {
    uint32_t use;               /* 1 USE, 0 FALLBACK */
    uint32_t asset;             /* the default asset id on FALLBACK, 0 on USE */
    uint32_t width;
    uint32_t height;
    uint32_t reason;            /* a MediaReason */
    uint32_t warned;            /* 1 when this call added or counted a MEDIA_DECODE warning */
} MediaOutcome;

typedef struct MediaWarning {
    uint32_t definition;
    uint32_t reason;
    uint32_t format;            /* a MediaFormat, 0 when unknown */
    uint32_t fault;             /* a MediaFault, MediaBound for TOO_BIG, else 0 */
    uint32_t occurrences;
} MediaWarning;

typedef struct MediaWarnLog {
    uint32_t count;
    uint32_t lost;              /* warnings of new kinds that did not fit */
    MediaWarning entry[MWARN_MAX];
} MediaWarnLog;

typedef enum MfStatus {
    MF_OK = 0,
    MF_INVALID_ARGUMENT,
    MF_BUFFER_TOO_SMALL
} MfStatus;

void mwarn_init(MediaWarnLog *log);

/* `definition` is the card or presentation slot the media belongs to (nonzero); `default_asset` must be nonzero. */
MfStatus media_resolve(MediaWarnLog *log, uint32_t definition, const MediaSource *source, const MediaLimits *limits,
                       uint32_t default_asset, MediaOutcome *out);

/* The inspector line for one warning. Returns MF_BUFFER_TOO_SMALL (and an empty string) if it does not fit. */
MfStatus media_warning_text(const MediaWarning *w, char *buf, size_t buf_size);

#endif
