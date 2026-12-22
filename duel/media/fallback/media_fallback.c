#include "media_fallback.h"

#include <stdio.h>
#include <string.h>

void mwarn_init(MediaWarnLog *log)
{
    if (log != NULL) {
        memset(log, 0, sizeof *log);
    }
}

static void warn(MediaWarnLog *log, uint32_t definition, MediaReason reason, uint32_t format, uint32_t fault, MediaOutcome *out)
{
    uint32_t i;
    out->warned = 1u;
    for (i = 0u; i < log->count; i++) {
        if (log->entry[i].definition == definition && log->entry[i].reason == (uint32_t)reason) {
            if (log->entry[i].occurrences != UINT32_MAX) {
                log->entry[i].occurrences++;
            }
            return;
        }
    }
    if (log->count >= MWARN_MAX) {
        log->lost++;
        return;
    }
    log->entry[log->count].definition = definition;
    log->entry[log->count].reason = (uint32_t)reason;
    log->entry[log->count].format = format;
    log->entry[log->count].fault = fault;
    log->entry[log->count].occurrences = 1u;
    log->count++;
}

static void fallback(MediaOutcome *out, uint32_t asset, MediaReason reason)
{
    out->use = 0u;
    out->asset = asset;
    out->width = 0u;
    out->height = 0u;
    out->reason = (uint32_t)reason;
}

MfStatus media_resolve(MediaWarnLog *log, uint32_t definition, const MediaSource *source, const MediaLimits *limits,
                       uint32_t default_asset, MediaOutcome *out)
{
    MediaInfo info;
    MediaBoundReport br;
    MediaVerdict v;
    MboundsStatus bs;
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (log == NULL || source == NULL || limits == NULL || out == NULL || definition == 0u || default_asset == 0u ||
        log->count > MWARN_MAX || media_limits_validate(limits) != MBOUNDS_OK) {
        return MF_INVALID_ARGUMENT;
    }
    if (source->data == NULL || source->size == 0u) {
        fallback(out, default_asset, MREASON_ABSENT);
        return MF_OK;
    }
    v = media_probe(source->data, source->size, &info);
    if (v == MEDIA_UNSUPPORTED) {
        fallback(out, default_asset, MREASON_UNSUPPORTED);
        warn(log, definition, MREASON_UNSUPPORTED, info.format, 0u, out);
        return MF_OK;
    }
    if (v == MEDIA_UNKNOWN) {
        fallback(out, default_asset, MREASON_UNKNOWN_FORMAT);
        warn(log, definition, MREASON_UNKNOWN_FORMAT, 0u, 0u, out);
        return MF_OK;
    }
    if (v != MEDIA_OK) {
        fallback(out, default_asset, MREASON_CORRUPT);
        warn(log, definition, MREASON_CORRUPT, info.format, info.fault, out);
        return MF_OK;
    }
    bs = media_bounds_check(limits, info.width, info.height, 1u, 0u, &br);
    if (bs != MBOUNDS_OK) {
        fallback(out, default_asset, MREASON_TOO_BIG);
        warn(log, definition, MREASON_TOO_BIG, info.format, br.bound, out);
        return MF_OK;
    }
    if (source->decode == DECODE_WORKER_DOWN || source->decode == DECODE_NOT_ATTEMPTED) {
        fallback(out, default_asset, MREASON_WORKER_DOWN);
        return MF_OK;
    }
    if (source->decode != DECODE_OK) {
        fallback(out, default_asset, MREASON_DECODE_FAILED);
        warn(log, definition, MREASON_DECODE_FAILED, info.format, 0u, out);
        return MF_OK;
    }
    out->use = 1u;
    out->asset = 0u;
    out->width = info.width;
    out->height = info.height;
    out->reason = MREASON_NONE;
    return MF_OK;
}

static const char *reason_text(uint32_t r)
{
    switch (r) {
    case MREASON_UNSUPPORTED:
        return "unsupported format";
    case MREASON_UNKNOWN_FORMAT:
        return "unrecognised format";
    case MREASON_CORRUPT:
        return "corrupt file";
    case MREASON_TOO_BIG:
        return "over a size limit";
    case MREASON_DECODE_FAILED:
        return "decode failed";
    default:
        return "";
    }
}

MfStatus media_warning_text(const MediaWarning *w, char *buf, size_t buf_size)
{
    int n;
    const char *why;
    if (w == NULL || buf == NULL || buf_size == 0u) {
        return MF_INVALID_ARGUMENT;
    }
    buf[0] = '\0';
    why = reason_text(w->reason);
    if (why[0] == '\0') {
        return MF_INVALID_ARGUMENT;
    }
    n = snprintf(buf, buf_size, "MEDIA_DECODE definition %u: %s; expected PNG or JPEG within the size limits; using the default presentation (x%u)",
                 (unsigned)w->definition, why, (unsigned)w->occurrences);
    if (n < 0 || (size_t)n >= buf_size) {
        buf[0] = '\0';
        return MF_BUFFER_TOO_SMALL;
    }
    return MF_OK;
}
