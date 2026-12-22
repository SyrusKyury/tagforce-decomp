#include "media_formats.h"

#include <stddef.h>
#include <string.h>

uint32_t media_crc32(const uint8_t *data, size_t length)
{
    uint32_t crc = 0xFFFFFFFFu;
    size_t i;
    uint32_t b;
    if (data == NULL) {
        return 0u;
    }
    for (i = 0u; i < length; i++) {
        crc ^= data[i];
        for (b = 0u; b < 8u; b++) {
            crc = (crc & 1u) != 0u ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static MediaVerdict bad(MediaInfo *info, MediaFault fault, size_t offset)
{
    info->width = 0u;
    info->height = 0u;
    info->fault = (uint32_t)fault;
    info->offset = offset;
    return MEDIA_BAD;
}

static int color_depth_ok(uint8_t ct, uint8_t bd)
{
    switch (ct) {
    case 0:
        return bd == 1u || bd == 2u || bd == 4u || bd == 8u || bd == 16u;
    case 2:
    case 4:
    case 6:
        return bd == 8u || bd == 16u;
    case 3:
        return bd == 1u || bd == 2u || bd == 4u || bd == 8u;
    default:
        return 0;
    }
}

static int type_letters(const uint8_t *t)
{
    uint32_t i;
    for (i = 0u; i < 4u; i++) {
        if (!((t[i] >= 'A' && t[i] <= 'Z') || (t[i] >= 'a' && t[i] <= 'z'))) {
            return 0;
        }
    }
    return 1;
}

static MediaVerdict probe_png(const uint8_t *d, size_t n, MediaInfo *info)
{
    size_t pos = 8u;
    uint32_t w = 0u;
    uint32_t h = 0u;
    uint8_t ct = 0u;
    int seen_ihdr = 0;
    int seen_plte = 0;
    int seen_idat = 0;
    int idat_closed = 0;
    for (;;) {
        uint32_t len;
        const uint8_t *type;
        if (n - pos < 12u) {
            return bad(info, FAULT_TRUNCATED, pos);
        }
        len = be32(d + pos);
        type = d + pos + 4u;
        if (len > 0x7FFFFFFFu) {
            return bad(info, FAULT_BAD_CHUNK, pos);
        }
        if ((size_t)len > n - pos - 12u) {
            return bad(info, FAULT_TRUNCATED, pos);
        }
        if (!type_letters(type)) {
            return bad(info, FAULT_BAD_CHUNK, pos + 4u);
        }
        if (media_crc32(d + pos + 4u, (size_t)len + 4u) != be32(d + pos + 8u + len)) {
            return bad(info, FAULT_BAD_CRC, pos);
        }
        if (!seen_ihdr) {
            const uint8_t *b = d + pos + 8u;
            if (memcmp(type, "IHDR", 4u) != 0 || len != 13u) {
                return bad(info, FAULT_BAD_CHUNK_ORDER, pos);
            }
            w = be32(b);
            h = be32(b + 4u);
            ct = b[9];
            if (w == 0u || h == 0u || w > MEDIA_DIM_LIMIT || h > MEDIA_DIM_LIMIT || b[10] != 0u || b[11] != 0u || b[12] > 1u) {
                return bad(info, FAULT_BAD_HEADER, pos + 8u);
            }
            if (!color_depth_ok(ct, b[8])) {
                return bad(info, FAULT_BAD_COLOR_DEPTH, pos + 8u);
            }
            seen_ihdr = 1;
        } else if (memcmp(type, "IHDR", 4u) == 0) {
            return bad(info, FAULT_BAD_CHUNK_ORDER, pos);
        } else if (memcmp(type, "PLTE", 4u) == 0) {
            if (seen_plte || seen_idat || ct == 0u || ct == 4u || len == 0u || len % 3u != 0u || len > 768u) {
                return bad(info, FAULT_BAD_PALETTE, pos);
            }
            seen_plte = 1;
        } else if (memcmp(type, "IDAT", 4u) == 0) {
            if (idat_closed || (ct == 3u && !seen_plte)) {
                return bad(info, ct == 3u && !seen_plte ? FAULT_BAD_PALETTE : FAULT_BAD_CHUNK_ORDER, pos);
            }
            seen_idat = 1;
        } else if (memcmp(type, "IEND", 4u) == 0) {
            if (len != 0u) {
                return bad(info, FAULT_BAD_CHUNK, pos);
            }
            if (!seen_idat) {
                return bad(info, FAULT_NO_IDAT, pos);
            }
            if (pos + 12u != n) {
                return bad(info, FAULT_TRAILING_DATA, pos + 12u);
            }
            info->width = w;
            info->height = h;
            info->fault = FAULT_NONE;
            info->offset = 0u;
            return MEDIA_OK;
        }
        if (seen_idat && memcmp(type, "IDAT", 4u) != 0) {
            idat_closed = 1;
        }
        pos += 12u + (size_t)len;
    }
}

static MediaVerdict probe_jpeg(const uint8_t *d, size_t n, MediaInfo *info)
{
    size_t pos = 2u;
    int sof = 0;
    uint32_t w = 0u;
    uint32_t h = 0u;
    for (;;) {
        uint8_t m;
        size_t len;
        while (pos < n && d[pos] == 0xFFu && pos + 1u < n && d[pos + 1u] == 0xFFu) {
            pos++;                              /* fill bytes */
        }
        if (pos + 2u > n) {
            return bad(info, FAULT_TRUNCATED, pos);
        }
        if (d[pos] != 0xFFu) {
            return bad(info, FAULT_BAD_MARKER, pos);
        }
        m = d[pos + 1u];
        if (m == 0x00u || (m >= 0xD0u && m <= 0xD7u) || m == 0x01u || m == 0xD8u) {
            return bad(info, FAULT_BAD_MARKER, pos);
        }
        if (m == 0xD9u) {
            return bad(info, FAULT_NO_SOF, pos);        /* EOI before any scan */
        }
        if (pos + 4u > n) {
            return bad(info, FAULT_TRUNCATED, pos);
        }
        len = ((size_t)d[pos + 2u] << 8) | (size_t)d[pos + 3u];
        if (len < 2u) {
            return bad(info, FAULT_BAD_MARKER, pos);
        }
        if (len > n - pos - 2u) {
            return bad(info, FAULT_TRUNCATED, pos);
        }
        if (m == 0xC0u || m == 0xC1u || m == 0xC2u) {
            if (sof || len < 8u) {
                return bad(info, FAULT_BAD_HEADER, pos);
            }
            if (d[pos + 4u] != 8u) {
                return bad(info, FAULT_UNSUPPORTED_CODING, pos);
            }
            h = ((uint32_t)d[pos + 5u] << 8) | d[pos + 6u];
            w = ((uint32_t)d[pos + 7u] << 8) | d[pos + 8u];
            if (w == 0u || h == 0u || d[pos + 9u] < 1u || d[pos + 9u] > 4u || len != 8u + 3u * (size_t)d[pos + 9u]) {
                return bad(info, FAULT_BAD_HEADER, pos);
            }
            sof = 1;
        } else if ((m >= 0xC3u && m <= 0xCFu && m != 0xC4u && m != 0xC8u && m != 0xCCu)) {
            return bad(info, FAULT_UNSUPPORTED_CODING, pos);
        } else if (m == 0xDAu) {
            if (!sof) {
                return bad(info, FAULT_NO_SOF, pos);
            }
            if (n < pos + 2u + len + 2u || d[n - 2u] != 0xFFu || d[n - 1u] != 0xD9u) {
                return bad(info, FAULT_TRUNCATED, n);
            }
            info->width = w;
            info->height = h;
            info->fault = FAULT_NONE;
            info->offset = 0u;
            return MEDIA_OK;
        }
        pos += 2u + len;
    }
}

MediaVerdict media_probe(const uint8_t *data, size_t size, MediaInfo *info)
{
    if (info != NULL) {
        memset(info, 0, sizeof *info);
    }
    if (data == NULL || info == NULL) {
        return MEDIA_INVALID_ARGUMENT;
    }
    if (size >= 8u && memcmp(data, "\x89PNG\r\n\x1a\n", 8u) == 0) {
        info->format = MEDIA_FORMAT_PNG;
        return probe_png(data, size, info);
    }
    if (size >= 3u && data[0] == 0xFFu && data[1] == 0xD8u && data[2] == 0xFFu) {
        info->format = MEDIA_FORMAT_JPEG;
        return probe_jpeg(data, size, info);
    }
    if (size >= 6u && (memcmp(data, "GIF87a", 6u) == 0 || memcmp(data, "GIF89a", 6u) == 0)) {
        info->format = MEDIA_FORMAT_GIF;
        return MEDIA_UNSUPPORTED;
    }
    if (size >= 12u && memcmp(data, "RIFF", 4u) == 0 && memcmp(data + 8, "WEBP", 4u) == 0) {
        info->format = MEDIA_FORMAT_WEBP;
        return MEDIA_UNSUPPORTED;
    }
    if (size >= 12u && memcmp(data + 4, "ftyp", 4u) == 0) {
        info->format = MEDIA_FORMAT_ISOBMFF;
        return MEDIA_UNSUPPORTED;
    }
    return MEDIA_UNKNOWN;
}
