/* Videos of the player's cards (optional): reads the file named by $TAGFORCE_CLIPS and shows one over the whole screen.

   The page makes the file from the installed patches, but nothing in it is trusted. Little endian: "TFCS", version, number of videos, 0
   (u32), then 16 bytes for each: 0 slot of the card (u16), 2 moment, 3 number of the effect, 4 offset, 8 size, 12 zero (u32). Only this
   table stays in memory; a video is read when it is shown.

   A video is "TFCL", version (u16), pictures each second (u16), number of pictures, number of sound samples (u32), the place of each
   picture and the end of the last one (u32 each), the JPEG pictures one after the other, the sound (docs/features/F458/FEATURE.md, 5). */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "host_cards.h"
#include "host_clips.h"

char *getenv(const char *);        /* not <stdlib.h>: see cards.c */
void *__libc_malloc(size_t);
void *__libc_realloc(void *, size_t);
void __libc_free(void *);

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#define STBI_NO_SIMD               /* the same picture everywhere; the 32-bit build has no SSE */
#define STBI_NO_THREAD_LOCALS
#define STBI_NO_FAILURE_STRINGS
#define STBI_ASSERT(x) ((void)0)
#define STBI_MALLOC(n) __libc_malloc(n)      /* malloc is the game's own, with the memory of a PSP */
#define STBI_REALLOC(p, n) __libc_realloc(p, n)
#define STBI_FREE(p) __libc_free(p)
#pragma GCC diagnostic ignored "-Wunused-function"      /* said at the end of the file, so it stays off */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-value"
#include "../../third_party/stb/stb_image.h"
#pragma GCC diagnostic pop

int sceDisplayGetVcount(void);
int sceDisplaySetFrameBuf(void *top, int width, int format, int sync);
int sceDmacMemcpy(void *dst, const void *src, unsigned int size);
void *sceGeEdramGetAddr(void);
int sceCtrlReadBufferPositive(void *pad, int count);
int sceKernelCreateThread(const char *name, int (*entry)(unsigned int, void *), int prio, int stack, unsigned int attr, void *opt);
int sceKernelStartThread(int uid, unsigned int args, void *argp);
int sceKernelWaitThreadEnd(int uid, unsigned int *timeout);
int sceKernelDeleteThread(int uid);
int sceAudioChReserve(int channel, int samples, int format);
int sceAudioChRelease(int channel);
int sceAudioOutputPannedBlocking(int channel, int left, int right, void *samples);
int host_speed(void);
int snd_is_muted(void);

#define VERSION 1
#define CLIP_HEADER 16
#define TABLE_HEADER 16
#define RECORD_BYTES 16
#define VIDEOS_MAX (HOST_CARDS_MAX * (HOST_CLIP_EFFECT + HOST_EFFECTS) + 26 * HOST_SCENES)
#define FRAME_BYTES (CLIP_STRIDE * CLIP_H * 4)
#define SOUND_BLOCK 512            /* samples of the video in one block for the speaker, where each is there twice */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static u32 rd16(const u8 *p) { return p[0] | (u32)p[1] << 8; }

int clip_open(const u8 *data, u32 size, Clip *clip)
{
    u32 rate, frames, samples, i, at, next;

    if (size < CLIP_HEADER || size > CLIP_BYTES_MAX || memcmp(data, "TFCL", 4) != 0 || rd16(data + 4) != VERSION)
        return 0;
    rate = rd16(data + 6);
    frames = rd32(data + 8);
    samples = rd32(data + 12);
    if ((rate != 15 && rate != 30) || frames < 1 || frames > CLIP_FRAMES_MAX || frames > 5 * rate || samples > CLIP_SAMPLES_MAX)
        return 0;
    at = CLIP_HEADER + 4 * (frames + 1);
    if (size < at || rd32(data + CLIP_HEADER) != at)
        return 0;
    for (i = 0; i < frames; i++, at = next) {
        next = rd32(data + CLIP_HEADER + 4 * (i + 1));
        if (next > size || next < at + 4 || data[at] != 0xFF || data[at + 1] != 0xD8)
            return 0;
    }
    if (size - at != 2 * samples)
        return 0;
    clip->data = data;
    clip->size = size;
    clip->rate = (int)rate;
    clip->frames = (int)frames;
    clip->samples = (int)samples;
    clip->sound = data + at;
    return 1;
}

int clip_frame(const Clip *clip, int i, u32 *pixels)
{
    const u8 *place = clip->data + CLIP_HEADER + 4 * i, *jpeg, *from;
    int w = 0, h = 0, kind = 0, x, y;
    u8 *rgb;

    if (i < 0 || i >= clip->frames)
        return 0;
    jpeg = clip->data + rd32(place);
    x = (int)(rd32(place + 4) - rd32(place));
    /* the size first: a wrong one could ask for gigabytes */
    if (!stbi_info_from_memory(jpeg, x, &w, &h, &kind) || w != CLIP_W || h != CLIP_H)
        return 0;
    rgb = stbi_load_from_memory(jpeg, x, &w, &h, &kind, 3);
    if (rgb == 0)
        return 0;
    for (y = 0, from = rgb; y < CLIP_H; y++, pixels += CLIP_STRIDE)
        for (x = 0; x < CLIP_W; x++, from += 3)
            pixels[x] = from[0] | from[1] << 8 | from[2] << 16 | 0xFF000000u;
    __libc_free(rgb);
    return 1;
}

static u8 *table;
static int videos, table_tried;

static int read_at(int fd, u32 at, u8 *to, u32 size)
{
    int got;

    if (lseek(fd, (off_t)at, SEEK_SET) != (off_t)at)
        return 0;
    for (; size > 0 && (got = (int)read(fd, to, size)) > 0; size -= (u32)got)
        to += got;
    return size == 0;
}

static void load_table(void)
{
    const char *path = getenv("TAGFORCE_CLIPS"), *why = 0;
    u8 head[TABLE_HEADER];
    u32 n = 0;
    int fd;

    table_tried = 1;
    if (path == 0 || *path == 0 || (fd = open(path, O_RDONLY)) < 0)
        return;
    if (!read_at(fd, 0, head, TABLE_HEADER) || memcmp(head, "TFCS", 4) != 0)
        why = "not a file of videos";
    else if (rd32(head + 4) != VERSION)
        why = "made for another version";
    else if ((n = rd32(head + 8)) > VIDEOS_MAX)
        why = "too many videos";
    else if (n > 0 && ((table = __libc_malloc(n * RECORD_BYTES)) == 0 || !read_at(fd, TABLE_HEADER, table, n * RECORD_BYTES)))
        why = "cannot be read";
    close(fd);
    if (why == 0) {
        videos = (int)n;
        return;
    }
    fprintf(stderr, "clip: %s: %s, no video added\n", path, why);
    if (table != 0)
        __libc_free(table);
    table = 0;
}

static int find(int slot, int moment, int effect)
{
    const u8 *r = table;
    int i;

    for (i = 0; i < videos; i++, r += RECORD_BYTES)
        if ((int)rd16(r) == slot && r[2] == moment && (moment != HOST_CLIP_EFFECT || slot >= HOST_CLIP_CHARACTER || r[3] == effect))
            return i;
    return -1;
}

int host_clip_find(int card, int moment, int effect)
{
    int slot = host_card_shown(card), i;

    if (slot < 0)
        return -1;
    if (!table_tried)
        load_table();
    i = find(slot, moment, effect);
    return i < 0 && moment == HOST_CLIP_EFFECT ? find(slot, HOST_CLIP_ACTIVATE, 0) : i;
}

int host_clip_character(int character, int scene)
{
    int i;

    if (!table_tried)
        load_table();
    i = find(HOST_CLIP_CHARACTER + character, scene, 0);
    return i < 0 ? find(HOST_CLIP_CHARACTER + character, HOST_SCENE_OTHER, 0) : i;
}

static u8 *load_video(int number, Clip *clip)
{
    const char *path = getenv("TAGFORCE_CLIPS");
    const u8 *r = table + number * RECORD_BYTES;
    u32 size = rd32(r + 8);
    u8 *data;
    int fd, ok;

    if (path == 0 || size > CLIP_BYTES_MAX || (data = __libc_malloc(size + 1)) == 0)
        return 0;
    fd = open(path, O_RDONLY);
    ok = fd >= 0 && read_at(fd, rd32(r + 4), data, size) && clip_open(data, size, clip);
    if (fd >= 0)
        close(fd);
    if (ok)
        return data;
    __libc_free(data);
    return 0;
}

/* The sound has a thread of its own, because the speaker takes a block only when it has room. */
typedef struct Sound {
    const Clip *clip;
    volatile int stop;
} Sound;

static int sound_thread(unsigned int args, void *argp)
{
    Sound *s = *(Sound **)argp;
    short block[SOUND_BLOCK * 2];
    int channel = sceAudioChReserve(-1, SOUND_BLOCK * 2, 1), at, k;

    (void)args;
    if (channel < 0)
        return 0;
    for (at = 0; at < s->clip->samples && !s->stop; at += SOUND_BLOCK) {
        for (k = 0; k < SOUND_BLOCK; k++)
            block[2 * k] = block[2 * k + 1] = at + k < s->clip->samples ? (short)rd16(s->clip->sound + 2 * (at + k)) : 0;
        sceAudioOutputPannedBlocking(channel, 0x8000, 0x8000, block);
    }
    sceAudioChRelease(channel);
    return 0;
}

int host_clip_play(int number)
{
    static const char *const MOMENTS[] = { "summon", "attack", "activation", "field", "effect" };
    u32 *pixels = 0, pad[4], held = ~0u;
    u8 *data = 0, *edram;
    const char *why = 0;
    int thread = -1, shown = -1, result = 1, back = 0, start, i;
    Sound sound, *argument = &sound;
    Clip clip;

    if (number < 0 || number >= videos)
        return -1;
    if ((data = load_video(number, &clip)) == 0)
        why = "cannot be read";
    else if ((pixels = __libc_malloc(FRAME_BYTES)) == 0)
        why = "no memory";
    if (why != 0) {
        result = -1;
        goto done;
    }
    memset(pixels, 0, FRAME_BYTES);
    sound.clip = &clip;
    sound.stop = 0;
    if (clip.samples > 0 && host_speed() == 1 && !snd_is_muted()) {
        thread = sceKernelCreateThread("clipSound", sound_thread, 0x3D, 0x1000, 0, 0);
        if (thread >= 0 && sceKernelStartThread(thread, sizeof(argument), &argument) < 0) {
            sceKernelDeleteThread(thread);
            thread = -1;
        }
    }
    edram = sceGeEdramGetAddr();
    start = sceDisplayGetVcount();
    /* the clock and not the number of pictures says which one is next: a slow computer shows fewer of them */
    while ((i = (sceDisplayGetVcount() - start) * clip.rate / 60) < clip.frames) {
        if (i != shown) {
            if (!clip_frame(&clip, i, pixels)) {
                why = "a picture cannot be read";
                result = -1;
                break;
            }
            shown = i;
            sceDmacMemcpy(edram + 0x88000 + back * 0x88000, pixels, FRAME_BYTES);
            sceDisplaySetFrameBuf(edram + 0x88000 + back * 0x88000, CLIP_STRIDE, 3, 1);
            back = !back;
        }
        if (host_speed() != 1)
            sound.stop = 1;
        pad[1] = 0;
        sceCtrlReadBufferPositive(pad, 1);      /* waits for the next vertical blank */
        if (pad[1] & ~held) {
            result = 0;
            break;
        }
        held = pad[1];                          /* a button that is down since before the video does not skip it */
    }
    if (thread >= 0) {
        sound.stop = 1;                         /* a sound longer than the pictures ends with them */
        sceKernelWaitThreadEnd(thread, 0);
        sceKernelDeleteThread(thread);
    }
    memset(edram, 0, 0x110000);                 /* as dd_movie_show leaves it */
done:
    if (why != 0) {
        const u8 *r = table + number * RECORD_BYTES;

        if (rd16(r) >= HOST_CLIP_CHARACTER)
            fprintf(stderr, "clip: character %d, scene %d: %s\n", (int)rd16(r) - HOST_CLIP_CHARACTER, r[2], why);
        else
            fprintf(stderr, "clip: card %d %s: %s\n", host_card_number((int)rd16(r)), r[2] < HOST_CLIP_MOMENTS ? MOMENTS[r[2]] : "?", why);
    }
    if (pixels != 0)
        __libc_free(pixels);
    if (data != 0)
        __libc_free(data);
    return result;
}
