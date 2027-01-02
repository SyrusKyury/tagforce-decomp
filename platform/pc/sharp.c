/* Pictures of the author as large as he made them, up to HOST_SHARP_MAX times those of the game (include/host_sharp.h). The dots are read from looks.bin, where they are a PNG, when the
   picture is drawn for the first time; the texture is given back when too many others have been seen since. */
#include <png.h>
#include <string.h>
#include "host_looks.h"
#define HOST_SHARP_WEAK
#include "host_sharp.h"

void *__libc_malloc(size_t);
void __libc_free(void *);

#define PLACES 200                     /* small pictures that have a large one */
#define TEXTURES 40                    /* large ones that are there at once */

typedef struct Sharp {
    const void *small;                 /* 0: this place is free */
    int w, h, part_w, part_h;
    int kind, number, face;            /* kind -1: dots */
    int times, line;
    const unsigned int *dots;
    unsigned id, seen;
    int changed, broken;
} Sharp;

static Sharp places[PLACES];
static unsigned gone[PLACES];          /* textures of forgotten ones, until ge.c can take them away */
static int count, ngone;

static Sharp *find(const void *small)
{
    int i;

    for (i = 0; i < count; i++)
        if (places[i].small == small)
            return &places[i];
    return 0;
}

static Sharp *place(const void *small)
{
    Sharp *s = find(small);

    if (s == 0 && (s = find(0)) == 0 && count < PLACES)
        s = &places[count++];
    if (s != 0)
        s->small = small;
    return s;
}

void host_sharp_forget(const void *small)
{
    Sharp *s = small != 0 ? find(small) : 0;

    if (s == 0)
        return;
    if (s->id != 0 && ngone < PLACES)
        gone[ngone++] = s->id;
    memset(s, 0, sizeof *s);
}

void host_sharp_look(const void *small, int w, int h, int part_w, int part_h, int kind, int number, int face)
{
    Sharp *s = find(small);

    if (s != 0 && s->kind == kind && s->number == number && s->face == face && s->part_w == part_w && s->part_h == part_h)
        return;
    if (!host_look_large(kind, number, face, 0, 0)) {
        host_sharp_forget(small);
        return;
    }
    if ((s = place(small)) == 0)
        return;
    s->w = w; s->h = h; s->part_w = part_w; s->part_h = part_h;
    s->kind = kind; s->number = number; s->face = face;
    s->dots = 0;
    s->changed = 1;
    s->broken = 0;
}

void host_sharp_dots(const void *small, int w, int h, int part_w, int part_h, int times, const unsigned int *dots, int line)
{
    Sharp *s = place(small);

    if (s == 0)
        return;
    s->w = w; s->h = h; s->part_w = part_w; s->part_h = part_h;
    s->kind = -1;
    s->times = times;
    s->dots = dots;
    s->line = line;
    s->changed = 1;
    s->broken = 0;
}

void *host_sharp_room(int bytes) { return __libc_malloc((size_t)bytes); }
void host_sharp_give(void *room) { __libc_free(room); }

unsigned int *host_sharp_read(int kind, int number, int face, int *w, int *h, int *times)
{
    png_image image;
    unsigned int *dots = 0;
    int size = host_look_large(kind, number, face, times, 0);
    void *file;

    if (size <= 0 || (file = __libc_malloc((size_t)size)) == 0)
        return 0;
    memset(&image, 0, sizeof image);
    image.version = PNG_IMAGE_VERSION;
    if (host_look_large(kind, number, face, times, file) == size && png_image_begin_read_from_memory(&image, file, (size_t)size)) {
        image.format = PNG_FORMAT_RGBA;
        if (image.width <= 2048 && image.height <= 2048 && (dots = __libc_malloc(PNG_IMAGE_SIZE(image))) != 0 && !png_image_finish_read(&image, 0, dots, 0, 0)) {
            __libc_free(dots);
            dots = 0;
        }
        *w = (int)image.width;
        *h = (int)image.height;
    }
    png_image_free(&image);
    __libc_free(file);
    return dots;
}

static void make(Sharp *s, HostSharpPut *put)
{
    const unsigned int *dots = s->dots;
    unsigned int *read = 0;
    int w = s->part_w * s->times, h = s->part_h * s->times, line = s->line;

    if (s->kind >= 0) {
        int had_w = 0, had_h = 0;

        dots = read = host_sharp_read(s->kind, s->number, s->face, &had_w, &had_h, &s->times);
        line = had_w;
        w = s->part_w * s->times;
        h = s->part_h * s->times;
        if (w > had_w || h > had_h) {
            __libc_free(read);
            dots = read = 0;
        }
    }
    if (dots != 0)
        s->id = put(s->id, dots, line, w, h, s->w * s->times, s->h * s->times);
    s->broken = dots == 0 || s->id == 0;
    s->changed = 0;
    __libc_free(read);
}

unsigned host_sharp_texture(const void *small, int w, int h, unsigned frame, HostSharpPut *put)
{
    Sharp *s, *oldest = 0;
    int i, there = 0;

    while (ngone > 0)
        put(gone[--ngone], 0, 0, 0, 0, 0, 0);
    if (small == 0 || (s = find(small)) == 0 || s->w != w || s->h != h || s->broken)
        return 0;
    s->seen = frame;
    if (s->id != 0 && !s->changed)
        return s->id;
    for (i = 0; i < count; i++)
        if (places[i].id != 0 && &places[i] != s) {
            there++;
            if (oldest == 0 || places[i].seen < oldest->seen)
                oldest = &places[i];
        }
    if (there >= TEXTURES && oldest->seen != frame) {
        put(oldest->id, 0, 0, 0, 0, 0, 0);
        oldest->id = 0;
    }
    make(s, put);
    return s->broken ? 0 : s->id;
}
