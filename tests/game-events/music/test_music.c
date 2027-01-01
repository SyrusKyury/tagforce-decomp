/* The music of events (platform/pc/music.c) with a file that the page makes: tests/game-events/music/make.js. argv: the file. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host_music.h"

static int (*entry_)(unsigned int, void *), blocks, loud, quiet, channels, muted;
static short heard[4][2 * MUSIC_BLOCK];
void *__libc_malloc(size_t n) { return malloc(n); }
void __libc_free(void *p) { free(p); }
int snd_is_muted(void) { return muted; }
int host_music_volume(void) { return 0x4000; }
int sceKernelCreateThread(const char *name, int (*entry)(unsigned int, void *), int prio, int stack, unsigned int attr, void *opt) { (void)name; (void)prio; (void)stack; (void)attr; (void)opt; entry_ = entry; return 7; }
int sceKernelStartThread(int uid, unsigned int args, void *argp) { (void)uid; (void)args; (void)argp; return 0; }
int sceKernelWaitThreadEnd(int uid, unsigned int *timeout) { (void)uid; (void)timeout; return entry_(0, 0); }      /* the thread runs when it is waited for: only its end is heard */
int sceKernelDeleteThread(int uid) { (void)uid; return 0; }
int sceAudioChReserve(int channel, int samples, int format) { (void)channel; channels++; return samples == MUSIC_BLOCK && format == 0 ? 3 : -1; }
int sceAudioChRelease(int channel) { (void)channel; channels--; return 0; }
int sceAudioOutputPannedBlocking(int channel, int left, int right, void *samples)
{
    (void)channel; (void)right;
    if (blocks < 4) memcpy(heard[blocks], samples, sizeof heard[0]);
    blocks++; loud += left == 0x4000; quiet += left == 0;
    return 0;
}
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main(int argc, char **argv)
{
    static unsigned char file[1 << 20];
    static short out[2 * MUSIC_BLOCK];
    FILE *f = fopen(argv[1], "rb");
    size_t n = f ? fread(file, 1, sizeof file, f) : 0;
    double noise = 0, sound = 0;
    int b, i;

    CHECK(argc == 2 && n > 48);
    fclose(f);
    for (b = 0; b < 3; b++) {                      /* the first piece: left 20 * i % 20000, right the other way round */
        host_music_decode(file + 48 + b * MUSIC_BLOCK_BYTES, out);
        for (i = 0; i < MUSIC_BLOCK; i++) {
            double l = (b * MUSIC_BLOCK + i) * 20 % 20000 - 10000, d = out[2 * i] - l, e = out[2 * i + 1] + l;
            if ((b * MUSIC_BLOCK + i) % 1000 > 60) { noise += d * d + e * e; sound += 2 * l * l; }      /* not where the wave jumps */
        }
    }
    CHECK(noise < sound / 100);
    setenv("TAGFORCE_MUSIC", argv[1], 1);
    CHECK(!host_music_play(2) && !host_music_play(-1) && host_music_play(0) && blocks == 0);
    CHECK(host_music_play(0) && blocks == 0);      /* it goes on */
    CHECK(host_music_play(1) && blocks == 24 && channels == 0 && loud == 24);      /* the one before fades out */
    for (i = 0, n = 0; i < 2 * MUSIC_BLOCK; i++) n += heard[0][i] != 0;
    CHECK(n > 100);
    muted = 1; host_music_stop(); CHECK(blocks == 48 && quiet == 24);
    host_music_stop(); CHECK(blocks == 48);
    puts("ok");
    return 0;
}
