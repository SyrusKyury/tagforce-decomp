/* Contract in cursor.h. */
#include "cursor.h"
#ifndef __EMSCRIPTEN__
#include <fcntl.h>
#include <png.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#ifndef O_BINARY
#define O_BINARY 0
#endif

/* The game defines malloc, free and fread itself (see texmod.c). */
#ifdef __GLIBC__
void *__libc_malloc(size_t);
void __libc_free(void *);
#define host_malloc __libc_malloc
#define host_free __libc_free
#else
#define host_malloc malloc
#define host_free free
#endif

#define MAX_BYTES (1 << 20)            /* the limits of the page */
#define MAX_SIDE 512

/* sets.json, which the page reads; the points are in pixels of a 64 x 64 image */
static const struct { const char *name; int hot_x, hot_y; } sets[] = {
    { "classic", 5, 4 }, { "night", 5, 4 }, { "glove", 18, 5 }, { "target", 28, 28 }, { "blade", 5, 5 }, { "crystal", 5, 4 }
};
static const char *const states[HOST_CURSOR_STATES] = { "normal", "busy", "clickable", "refused", "dragging" };

typedef struct {
    int w, h;
    unsigned char *pixels;             /* R G B A */
} Picture;

static int refuse(const char *name, const char *why)
{
    fprintf(stderr, "POINTER_IMAGE: %s: %s. The system arrow is used.\n", name, why);
    return 0;
}

/* The bytes of a small file, or null with the reason. Free with host_free. */
static unsigned char *whole_file(const char *path, int *size, const char **why)
{
    struct stat st;
    unsigned char *bytes = 0;
    int fd = open(path, O_RDONLY | O_BINARY), got = 0, n;

    *why = "cannot be read";
    if (fd < 0)
        return 0;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0) {
        close(fd);
        return 0;
    }
    if (st.st_size > MAX_BYTES) {
        *why = "is larger than 1 MB";
        close(fd);
        return 0;
    }
    *size = (int)st.st_size;
    bytes = host_malloc((size_t)*size);
    while (bytes && got < *size && (n = (int)read(fd, bytes + got, (size_t)(*size - got))) > 0)
        got += n;
    close(fd);
    if (bytes && got != *size) {
        host_free(bytes);
        bytes = 0;
    }
    return bytes;
}

static unsigned int big_endian(const unsigned char *p)
{
    return (unsigned int)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
}

/* Decodes a PNG. The size is checked in the first bytes: a huge picture must not be decoded. */
static int read_png(const char *path, Picture *out, const char **why)
{
    static const unsigned char signature[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };
    png_image image;
    int size = 0, ok = 0;
    unsigned char *bytes = whole_file(path, &size, why);

    memset(out, 0, sizeof *out);
    if (!bytes)
        return 0;
    if (size < 33 || memcmp(bytes, signature, 8) || memcmp(bytes + 12, "IHDR", 4)) {
        *why = "is not a PNG";
    } else if (big_endian(bytes + 16) - 1 >= MAX_SIDE || big_endian(bytes + 20) - 1 >= MAX_SIDE) {
        *why = "is not between 1 x 1 and 512 x 512 pixels";
    } else {
        *why = "is damaged";
        memset(&image, 0, sizeof image);
        image.version = PNG_IMAGE_VERSION;
        if (png_image_begin_read_from_memory(&image, bytes, (size_t)size)) {
            image.format = PNG_FORMAT_RGBA;
            out->pixels = host_malloc(PNG_IMAGE_SIZE(image));
            ok = out->pixels && png_image_finish_read(&image, 0, out->pixels, 0, 0) && !(image.warning_or_error & PNG_IMAGE_ERROR);
            out->w = (int)image.width;
            out->h = (int)image.height;
        }
        png_image_free(&image);
        if (!ok) {
            host_free(out->pixels);
            out->pixels = 0;
        }
    }
    host_free(bytes);
    return ok;
}

/* Adds the pixel that holds the point (x, y) to a sum with the alpha multiplied. Outside the picture is nothing. */
static void sample(const Picture *p, float x, float y, float sum[4])
{
    const unsigned char *at;
    int k;

    if (x < 0.0f || y < 0.0f || x >= (float)p->w || y >= (float)p->h)
        return;
    at = p->pixels + 4 * ((int)x + (int)y * p->w);
    for (k = 0; k < 3; k++)
        sum[k] += (float)(at[k] * at[3]);
    sum[3] += (float)at[3];
}

/* The picture in the middle of a square, its proportions kept. */
static unsigned char *fit(const Picture *p, int size)
{
    enum { N = 8 };                    /* samples of a pixel on each side */
    unsigned char *out = host_malloc((size_t)(size * size * 4));
    int side = p->w > p->h ? p->w : p->h, x, y, i;
    float scale = (float)side / (float)size, left = (float)(p->w - side) / 2.0f, top = (float)(p->h - side) / 2.0f;

    for (y = 0; out && y < size; y++) {
        for (x = 0; x < size; x++) {
            unsigned char *to = out + 4 * (x + y * size);
            float sum[4] = { 0 };

            for (i = 0; i < N * N; i++)
                sample(p, ((float)x + ((float)(i % N) + 0.5f) / N) * scale + left, ((float)y + ((float)(i / N) + 0.5f) / N) * scale + top, sum);
            for (i = 0; i < 3; i++)
                to[i] = sum[3] > 0.0f ? (unsigned char)(sum[i] / sum[3] + 0.5f) : 0;
            to[3] = (unsigned char)(sum[3] / (N * N) + 0.5f);
        }
    }
    return out;
}

/* The mark that tells the states apart on an image of the player: a dot in the lower right corner, in the colors of the page. */
static void mark(unsigned char *image, int size, int state)
{
    static const unsigned char colors[HOST_CURSOR_STATES][3] = { { 0 }, { 0x46, 0x4C, 0x5C }, { 0x16, 0xA3, 0x4A }, { 0xD6, 0x30, 0x31 }, { 0x2B, 0x7D, 0xE9 } };
    float r = (float)size * 0.2f, middle = (float)size - r - (float)size * 0.02f;
    int x, y, k;

    if (state == 0)
        return;
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            float dx = (float)x + 0.5f - middle, dy = (float)y + 0.5f - middle, d = dx * dx + dy * dy;

            if (d > r * r)
                continue;
            for (k = 0; k < 3; k++)
                image[4 * (x + y * size) + k] = d > r * r * 0.7f ? 0xFF : colors[state][k];
            image[4 * (x + y * size) + 3] = 0xFF;
        }
    }
}

/* Where the sets are: next to the place the program was started from, or above the program (build/host/). */
static int bundled(const char *name, const char *state, Picture *out, const char **why)
{
    char path[1024], self[768];
    int n;

    snprintf(path, sizeof path, "platform/web/ui/cursors/%s/%s.png", name, state);
    if (read_png(path, out, why))
        return 1;
    n = (int)readlink("/proc/self/exe", self, sizeof self - 1);
    while (n > 0) {
        while (n > 0 && self[n - 1] != '/')
            n--;
        if (n <= 0)
            break;
        self[n] = 0;
        snprintf(path, sizeof path, "%splatform/web/ui/cursors/%s/%s.png", self, name, state);
        if (read_png(path, out, why))
            return 1;
        n--;
    }
    return 0;
}

static int point(int at, int side, int offset, int size)
{
    int p = (at * 2 + offset) * size / (side * 2);

    return p < 0 ? 0 : p >= size ? size - 1 : p;
}

static int load(const char *spec, int size, int hot_x, int hot_y, HostCursor *out)
{
    const char *why = "";
    Picture p;
    int i, set, side;

    memset(out, 0, sizeof *out);
    if (size < 16 || size > 128)
        return refuse("the size", "is not between 16 and 128");
    for (set = 0; set < (int)(sizeof sets / sizeof sets[0]); set++) {
        if (!strcmp(spec, sets[set].name))
            break;
    }
    if (set == (int)(sizeof sets / sizeof sets[0])) {
        if (!read_png(spec, &p, &why))
            return refuse(spec, why);
        side = p.w > p.h ? p.w : p.h;
        out->hot_x = point(hot_x < 0 ? 0 : hot_x >= p.w ? p.w - 1 : hot_x, side, side - p.w, size);
        out->hot_y = point(hot_y < 0 ? 0 : hot_y >= p.h ? p.h - 1 : hot_y, side, side - p.h, size);
        for (i = 0; i < HOST_CURSOR_STATES; i++) {
            if ((out->image[i] = fit(&p, size)))
                mark(out->image[i], size, i);
        }
        host_free(p.pixels);
    } else {
        out->hot_x = point(sets[set].hot_x, 64, 0, size);
        out->hot_y = point(sets[set].hot_y, 64, 0, size);
        for (i = 0; i < HOST_CURSOR_STATES; i++) {
            if (!bundled(spec, states[i], &p, &why)) {
                host_cursor_free(out);
                return refuse(spec, why);
            }
            out->image[i] = fit(&p, size);
            host_free(p.pixels);
        }
    }
    out->size = size;
    for (i = 0; i < HOST_CURSOR_STATES; i++) {
        if (!out->image[i]) {
            host_cursor_free(out);
            return refuse(spec, "needs more memory");
        }
    }
    return 1;
}

int host_cursor_load(const char *spec, int size, HostCursor *out)
{
    return load(spec, size, 0, 0, out);
}

/* A number at *text, which moves behind it, or -1: strtoul is the game's. */
static int number(const char **text)
{
    int n = **text >= '0' && **text <= '9' ? 0 : -1;

    while (n >= 0 && **text >= '0' && **text <= '9' && n < 100000)
        n = n * 10 + *(*text)++ - '0';
    return n;
}

int host_cursor_chosen(HostCursor *out)
{
    const char *spec = getenv("TAGFORCE_CURSOR"), *size = getenv("TAGFORCE_CURSOR_SIZE"), *hot = getenv("TAGFORCE_CURSOR_HOT");
    int x = 0, y = 0;

    if (hot && *hot) {
        x = number(&hot);
        y = *hot == ',' ? hot++, number(&hot) : -1;
        if (*hot || x < 0 || y < 0) {
            memset(out, 0, sizeof *out);
            return refuse("TAGFORCE_CURSOR_HOT", "is not two numbers with a comma");
        }
    }
    return load(spec && *spec ? spec : "classic", size && *size ? number(&size) : 32, x, y, out);
}

void host_cursor_free(HostCursor *cursor)
{
    int i;

    for (i = 0; i < HOST_CURSOR_STATES; i++)
        host_free(cursor->image[i]);
    memset(cursor, 0, sizeof *cursor);
}
#endif
