#include "media_animated.h"

#include <string.h>

static uint32_t le16(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8);
}

static uint32_t le24(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16);
}

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static MediaVerdict bad(AnimInfo *info, AnimFault f, size_t off)
{
    info->width = 0u;
    info->height = 0u;
    info->frames = 0u;
    info->duration_ms = 0u;
    info->fault = (uint32_t)f;
    info->offset = off;
    return MEDIA_BAD;
}

/* Adds a frame duration to the running total, refusing a sum that does not fit 32 bit. */
static int add_duration(uint64_t *sum, uint64_t ms)
{
    *sum += ms;
    return *sum <= 0xFFFFFFFFu;
}

/* Skips data sub-blocks starting at pos; returns the position after the 0 terminator, or 0 on truncation. */
static size_t skip_sub_blocks(const uint8_t *d, size_t n, size_t pos)
{
    while (pos < n) {
        size_t len = d[pos];
        if (len == 0u) {
            return pos + 1u;
        }
        if (len > n - pos - 1u) {
            return 0u;
        }
        pos += 1u + len;
    }
    return 0u;
}

static MediaVerdict probe_gif(const uint8_t *d, size_t n, AnimInfo *info)
{
    size_t pos = 13u;
    uint32_t w;
    uint32_t h;
    uint32_t frames = 0u;
    uint64_t dur = 0u;
    uint32_t pending_delay = 0u;
    if (n < 14u) {
        return bad(info, AFAULT_TRUNCATED, n);
    }
    w = le16(d + 6);
    h = le16(d + 8);
    if (w == 0u || h == 0u) {
        return bad(info, AFAULT_BAD_HEADER, 6u);
    }
    if ((d[10] & 0x80u) != 0u) {
        size_t gct = 3u * ((size_t)1u << ((d[10] & 7u) + 1u));
        if (gct > n - pos) {
            return bad(info, AFAULT_TRUNCATED, pos);
        }
        pos += gct;
    }
    for (;;) {
        uint8_t b;
        if (pos >= n) {
            return bad(info, AFAULT_TRUNCATED, pos);
        }
        b = d[pos];
        if (b == 0x3Bu) {
            if (pos + 1u != n) {
                return bad(info, AFAULT_TRAILING_DATA, pos + 1u);
            }
            if (frames == 0u) {
                return bad(info, AFAULT_NO_FRAMES, pos);
            }
            info->format = MEDIA_FORMAT_GIF;
            info->width = w;
            info->height = h;
            info->frames = frames;
            info->duration_ms = (uint32_t)dur;
            info->fault = AFAULT_NONE;
            info->offset = 0u;
            return MEDIA_OK;
        }
        if (b == 0x21u) {
            uint8_t label;
            if (pos + 2u > n) {
                return bad(info, AFAULT_TRUNCATED, pos);
            }
            label = d[pos + 1u];
            if (label == 0xF9u) {
                if (pos + 8u > n || d[pos + 2u] != 4u || d[pos + 7u] != 0u) {
                    return bad(info, AFAULT_BAD_BLOCK, pos);
                }
                pending_delay = le16(d + pos + 4u) * 10u;
                pos += 8u;
            } else {
                size_t e = skip_sub_blocks(d, n, pos + 2u);
                if (e == 0u) {
                    return bad(info, AFAULT_TRUNCATED, pos);
                }
                pos = e;
            }
        } else if (b == 0x2Cu) {
            uint32_t fl;
            uint32_t ft;
            uint32_t fw;
            uint32_t fh;
            size_t e;
            if (pos + 10u > n) {
                return bad(info, AFAULT_TRUNCATED, pos);
            }
            fl = le16(d + pos + 1u);
            ft = le16(d + pos + 3u);
            fw = le16(d + pos + 5u);
            fh = le16(d + pos + 7u);
            if (fw == 0u || fh == 0u || fl + fw > w || ft + fh > h) {
                return bad(info, AFAULT_FRAME_OUTSIDE_CANVAS, pos);
            }
            if ((d[pos + 9u] & 0x80u) != 0u) {
                size_t lct = 3u * ((size_t)1u << ((d[pos + 9u] & 7u) + 1u));
                if (lct > n - pos - 10u) {
                    return bad(info, AFAULT_TRUNCATED, pos);
                }
                pos += lct;
            }
            if (pos + 11u > n) {
                return bad(info, AFAULT_TRUNCATED, pos);
            }
            e = skip_sub_blocks(d, n, pos + 11u);          /* pos + 10 is the LZW minimum code size */
            if (e == 0u) {
                return bad(info, AFAULT_TRUNCATED, pos);
            }
            if (frames >= MANIM_FRAME_SCAN) {
                return bad(info, AFAULT_TOO_MANY_FRAMES, pos);
            }
            frames++;
            if (!add_duration(&dur, pending_delay)) {
                return bad(info, AFAULT_DURATION_OVERFLOW, pos);
            }
            pending_delay = 0u;
            pos = e;
        } else {
            return bad(info, AFAULT_BAD_BLOCK, pos);
        }
    }
}

static MediaVerdict probe_apng(const uint8_t *d, size_t n, AnimInfo *info)
{
    MediaInfo pi;
    size_t pos = 8u;
    uint32_t w;
    uint32_t h;
    uint32_t declared = 0u;
    uint32_t frames = 0u;
    uint32_t next_seq = 0u;
    uint64_t dur = 0u;
    int seen_actl = 0;
    int seen_idat = 0;
    MediaVerdict v = media_probe(d, n, &pi);
    if (v != MEDIA_OK) {
        return bad(info, AFAULT_BAD_HEADER, pi.offset);
    }
    w = pi.width;
    h = pi.height;
    while (pos + 12u <= n) {
        uint32_t len = be32(d + pos);
        const uint8_t *type = d + pos + 4u;
        const uint8_t *body = d + pos + 8u;
        if (memcmp(type, "acTL", 4u) == 0) {
            if (seen_actl || seen_idat || len != 8u) {
                return bad(info, AFAULT_BAD_ORDER, pos);
            }
            declared = be32(body);
            seen_actl = 1;
        } else if (memcmp(type, "IDAT", 4u) == 0) {
            seen_idat = 1;
        } else if (memcmp(type, "fcTL", 4u) == 0) {
            uint32_t fw;
            uint32_t fh;
            uint32_t fx;
            uint32_t fy;
            uint32_t num;
            uint32_t den;
            if (!seen_actl || len != 26u) {
                return bad(info, AFAULT_BAD_ORDER, pos);
            }
            if (be32(body) != next_seq) {
                return bad(info, AFAULT_BAD_SEQUENCE, pos);
            }
            next_seq++;
            fw = be32(body + 4u);
            fh = be32(body + 8u);
            fx = be32(body + 12u);
            fy = be32(body + 16u);
            if (fw == 0u || fh == 0u || fx > w || fy > h || fw > w - fx || fh > h - fy) {
                return bad(info, AFAULT_FRAME_OUTSIDE_CANVAS, pos);
            }
            num = (uint32_t)(((uint32_t)body[20] << 8) | body[21]);
            den = (uint32_t)(((uint32_t)body[22] << 8) | body[23]);
            if (den == 0u) {
                den = 100u;
            }
            if (frames >= MANIM_FRAME_SCAN) {
                return bad(info, AFAULT_TOO_MANY_FRAMES, pos);
            }
            frames++;
            if (!add_duration(&dur, ((uint64_t)num * 1000u) / den)) {
                return bad(info, AFAULT_DURATION_OVERFLOW, pos);
            }
        } else if (memcmp(type, "fdAT", 4u) == 0) {
            if (!seen_actl || len < 4u || be32(body) != next_seq) {
                return bad(info, AFAULT_BAD_SEQUENCE, pos);
            }
            next_seq++;
        }
        pos += 12u + (size_t)len;
    }
    if (!seen_actl) {
        return bad(info, AFAULT_NOT_ANIMATED_CONTAINER, 0u);
    }
    if (frames == 0u) {
        return bad(info, AFAULT_NO_FRAMES, 0u);
    }
    if (frames != declared) {
        return bad(info, AFAULT_FRAME_COUNT_MISMATCH, 0u);
    }
    info->format = MEDIA_FORMAT_PNG;
    info->width = w;
    info->height = h;
    info->frames = frames;
    info->duration_ms = (uint32_t)dur;
    info->fault = AFAULT_NONE;
    info->offset = 0u;
    return MEDIA_OK;
}

static MediaVerdict probe_webp(const uint8_t *d, size_t n, AnimInfo *info)
{
    size_t pos = 12u;
    uint32_t cw = 0u;
    uint32_t ch = 0u;
    int animated = 0;
    int seen_vp8x = 0;
    int seen_anim = 0;
    uint32_t frames = 0u;
    uint64_t dur = 0u;
    if (n < 20u || (size_t)le32(d + 4) + 8u != n) {
        return bad(info, AFAULT_BAD_HEADER, 4u);
    }
    if (memcmp(d + 12, "VP8X", 4u) != 0) {
        return MEDIA_UNSUPPORTED;
    }
    while (pos < n) {
        uint32_t len;
        size_t padded;
        const uint8_t *body;
        if (n - pos < 8u) {
            return bad(info, AFAULT_TRUNCATED, pos);
        }
        len = le32(d + pos + 4u);
        body = d + pos + 8u;
        padded = (size_t)len + (size_t)(len & 1u);
        if (padded > n - pos - 8u) {
            return bad(info, AFAULT_TRUNCATED, pos);
        }
        if (memcmp(d + pos, "VP8X", 4u) == 0) {
            if (seen_vp8x || pos != 12u || len != 10u) {
                return bad(info, AFAULT_BAD_ORDER, pos);
            }
            animated = (body[0] & 0x02u) != 0u;
            cw = le24(body + 4u) + 1u;
            ch = le24(body + 7u) + 1u;
            seen_vp8x = 1;
        } else if (memcmp(d + pos, "ANIM", 4u) == 0) {
            if (!seen_vp8x || !animated || seen_anim || frames != 0u || len != 6u) {
                return bad(info, AFAULT_BAD_ORDER, pos);
            }
            seen_anim = 1;
        } else if (memcmp(d + pos, "ANMF", 4u) == 0) {
            uint32_t fx;
            uint32_t fy;
            uint32_t fw;
            uint32_t fh;
            if (!seen_anim || len < 16u) {
                return bad(info, AFAULT_BAD_ORDER, pos);
            }
            fx = le24(body) * 2u;
            fy = le24(body + 3u) * 2u;
            fw = le24(body + 6u) + 1u;
            fh = le24(body + 9u) + 1u;
            if (fx > cw || fy > ch || fw > cw - fx || fh > ch - fy) {
                return bad(info, AFAULT_FRAME_OUTSIDE_CANVAS, pos);
            }
            if (frames >= MANIM_FRAME_SCAN) {
                return bad(info, AFAULT_TOO_MANY_FRAMES, pos);
            }
            frames++;
            if (!add_duration(&dur, le24(body + 12u))) {
                return bad(info, AFAULT_DURATION_OVERFLOW, pos);
            }
        }
        pos += 8u + padded;
    }
    if (!seen_vp8x) {
        return bad(info, AFAULT_BAD_ORDER, 12u);
    }
    if (animated) {
        if (!seen_anim || frames == 0u) {
            return bad(info, AFAULT_NO_FRAMES, 0u);
        }
    } else {
        frames = 1u;
    }
    info->format = MEDIA_FORMAT_WEBP;
    info->width = cw;
    info->height = ch;
    info->frames = frames;
    info->duration_ms = (uint32_t)dur;
    info->fault = AFAULT_NONE;
    info->offset = 0u;
    return MEDIA_OK;
}

MediaVerdict media_anim_probe(const uint8_t *data, size_t size, AnimInfo *info)
{
    if (info != NULL) {
        memset(info, 0, sizeof *info);
    }
    if (data == NULL || info == NULL) {
        return MEDIA_INVALID_ARGUMENT;
    }
    if (size >= 6u && (memcmp(data, "GIF87a", 6u) == 0 || memcmp(data, "GIF89a", 6u) == 0)) {
        info->format = MEDIA_FORMAT_GIF;
        return probe_gif(data, size, info);
    }
    if (size >= 8u && memcmp(data, "\x89PNG\r\n\x1a\n", 8u) == 0) {
        info->format = MEDIA_FORMAT_PNG;
        return probe_apng(data, size, info);
    }
    if (size >= 12u && memcmp(data, "RIFF", 4u) == 0 && memcmp(data + 8, "WEBP", 4u) == 0) {
        info->format = MEDIA_FORMAT_WEBP;
        return probe_webp(data, size, info);
    }
    return MEDIA_UNKNOWN;
}
