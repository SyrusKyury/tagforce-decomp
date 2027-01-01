/* Music of the player's events (optional): the file named by $TAGFORCE_MUSIC, made by the page (platform/web/ui/lib/music.js). Nothing in it is trusted.

   Little endian: "TFMU", version 1, number of pieces, 0 (u32), then 16 bytes for each: 0 offset, 4 size, 8 samples of each channel, 12 zero (u32). A piece has
   blocks of MUSIC_BLOCK_BYTES (host_music.h), 44100 samples a second. Only the table stays in memory; a piece is read when it begins. */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "host_music.h"

char *getenv(const char *);        /* not <stdlib.h>: see cards.c */
void *__libc_malloc(size_t);
void __libc_free(void *);
int sceKernelCreateThread(const char *name, int (*entry)(unsigned int, void *), int prio, int stack, unsigned int attr, void *opt);
int sceKernelStartThread(int uid, unsigned int args, void *argp);
int sceKernelWaitThreadEnd(int uid, unsigned int *timeout);
int sceKernelDeleteThread(int uid);
int sceAudioChReserve(int channel, int samples, int format);
int sceAudioChRelease(int channel);
int sceAudioOutputPannedBlocking(int channel, int left, int right, void *samples);
int snd_is_muted(void);
int host_music_volume(void);       /* src/BOOT/sndapi.c: what the options of the game say, 0 to 0x8000 */

#define PIECES_MAX 200
#define PIECE_BYTES_MAX (20 << 20)
#define FADE 24                    /* blocks, about half a second */

typedef unsigned char u8;
typedef unsigned int u32;

static u8 table[16 * PIECES_MAX], *data;
static int pieces = -1, playing = -1, thread = -1;
static u32 samples;
static volatile int stop;

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }

void host_music_decode(const u8 *block, short *out)
{
    static const signed char index[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
    static const short steps[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544,
        598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385,
        24623, 27086, 29794, 32767 };
    int c, i;

    for (c = 0; c < 2; c++) {
        int at = (short)(block[4 * c] | block[4 * c + 1] << 8), k = block[4 * c + 2];

        for (i = 0; i < MUSIC_BLOCK; i++) {
            int code = block[8 + i] >> 4 * c & 15, step, diff;

            k = k > 88 ? 88 : k;
            step = steps[k];
            diff = (step >> 3) + (code & 4 ? step : 0) + (code & 2 ? step >> 1 : 0) + (code & 1 ? step >> 2 : 0);
            at += code & 8 ? -diff : diff;
            at = at < -32768 ? -32768 : at > 32767 ? 32767 : at;
            out[2 * i + c] = (short)at;
            k += index[code & 7];
            k = k < 0 ? 0 : k;
        }
    }
}

static int read_at(int fd, u32 at, u8 *to, u32 size)
{
    int got;

    if (lseek(fd, (long)at, SEEK_SET) != (long)at)
        return 0;
    for (; size > 0 && (got = (int)read(fd, to, size)) > 0; size -= (u32)got)
        to += got;
    return size == 0;
}

static int file_open(void)
{
    const char *path = getenv("TAGFORCE_MUSIC");

    return path != 0 && *path != 0 ? open(path, O_RDONLY) : -1;
}

static void load_table(void)
{
    u8 head[16];
    int fd = file_open();

    pieces = 0;
    if (fd < 0)
        return;
    if (read_at(fd, 0, head, 16) && memcmp(head, "TFMU", 4) == 0 && rd32(head + 4) == 1 && rd32(head + 8) <= PIECES_MAX && read_at(fd, 16, table, 16 * rd32(head + 8)))
        pieces = (int)rd32(head + 8);
    else
        fprintf(stderr, "music: the file cannot be read, no music added\n");
    close(fd);
}

static int play(unsigned int args, void *argp)
{
    static short out[2 * MUSIC_BLOCK];
    int channel = sceAudioChReserve(-1, MUSIC_BLOCK, 0), left = FADE, i, volume;
    u32 block = 0, blocks = (samples + MUSIC_BLOCK - 1) / MUSIC_BLOCK;

    (void)args;
    (void)argp;
    if (channel < 0)
        return 0;
    while (left > 0) {
        host_music_decode(data + block * MUSIC_BLOCK_BYTES, out);
        if (++block == blocks)
            block = 0;
        if (stop)
            left--;
        volume = snd_is_muted() ? 0 : host_music_volume();
        for (i = 0; left < FADE && i < 2 * MUSIC_BLOCK; i++)
            out[i] = (short)(out[i] * left / FADE);
        sceAudioOutputPannedBlocking(channel, volume, volume, out);
    }
    sceAudioChRelease(channel);
    return 0;
}

void host_music_stop(void)
{
    if (thread >= 0) {
        stop = 1;
        sceKernelWaitThreadEnd(thread, 0);
        sceKernelDeleteThread(thread);
    }
    if (data != 0)
        __libc_free(data);
    data = 0;
    thread = playing = -1;
}

int host_music_play(int number)
{
    const u8 *r = table + 16 * number;
    u32 size;
    int fd, ok;

    if (pieces < 0)
        load_table();
    if (number == playing && number >= 0)
        return 1;
    host_music_stop();
    if (number < 0 || number >= pieces)
        return 0;
    size = rd32(r + 4);
    samples = rd32(r + 8);
    if (size == 0 || size > PIECE_BYTES_MAX || size % MUSIC_BLOCK_BYTES != 0 || samples == 0 || samples > size / MUSIC_BLOCK_BYTES * MUSIC_BLOCK || (data = __libc_malloc(size)) == 0)
        return 0;
    fd = file_open();
    ok = fd >= 0 && read_at(fd, rd32(r), data, size);
    if (fd >= 0)
        close(fd);
    stop = 0;
    if (ok && (thread = sceKernelCreateThread("eventMusic", play, 0x3D, 0x2000, 0, 0)) >= 0 && sceKernelStartThread(thread, 0, 0) < 0) {
        sceKernelDeleteThread(thread);
        thread = -1;
    }
    if (!ok || thread < 0) {
        fprintf(stderr, "music: piece %d cannot be played\n", number);
        host_music_stop();
        return 0;
    }
    playing = number;
    return 1;
}
