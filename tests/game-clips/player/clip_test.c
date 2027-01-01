/* Runs platform/pc/clip.c on files that test_clip.py writes. The clock, the pad, the screen and the speaker are of this program.
     check FILE                    each video of the list "size bytes size bytes": 1 or 0, and the pictures that can be read
     find CARD MOMENT EFFECT ...   the numbers
     play NUMBER [slow=N] [speed=N] [press=N] [held=N] [muted=1] [memory=N]      what is on the screen at each vertical blank, and the end */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host_clips.h"

/* slot n has the number 5000 + n */
int host_card_shown(int id) { return id >= 5000 && id < 5120 ? id - 5000 : -1; }
int host_card_number(int slot) { return 5000 + slot; }

static int blocks, allowed = -1;
void *__libc_malloc(size_t n) { if (allowed == 0) return 0; if (allowed > 0) allowed--; blocks++; return malloc(n); }
void *__libc_realloc(void *p, size_t n) { if (p == 0) blocks++; return realloc(p, n); }
void __libc_free(void *p) { if (p) blocks--; free(p); }

static unsigned char edram[0x200000];
static int now, slow, speed = 1, press = -1, held = -1, muted, shows, sounds, loud, reserved, threads;
static unsigned int seen;
int sceDisplayGetVcount(void) { return now; }
void *sceGeEdramGetAddr(void) { return edram; }
int host_speed(void) { return speed; }
int snd_is_muted(void) { return muted; }
int sceDmacMemcpy(void *dst, const void *src, unsigned int size)
{
    if ((unsigned char *)dst < edram + 0x88000 || (unsigned char *)dst + size > edram + 0x198000) abort();
    memcpy(dst, src, size);
    now += slow;                       /* a slow computer needs this long for a picture */
    return 0;
}
int sceDisplaySetFrameBuf(void *top, int width, int format, int sync)
{
    if (width != 512 || format != 3 || sync != 1) abort();
    seen = ((unsigned int *)top)[100 * 512 + 100];
    if (seen != ((unsigned int *)top)[479] || seen != ((unsigned int *)top)[271 * 512]) abort();
    shows++;
    return 0;
}
int sceCtrlReadBufferPositive(void *pad, int count)
{
    int t = now;

    printf("%d:%06x ", now, seen & 0xFFFFFF);
    now += speed;
    ((unsigned int *)pad)[1] = (press >= 0 && t >= press ? 0x4000 : 0) | (held >= 0 && t < held ? 0x2000 : 0);
    return count;
}

/* the thread of the sound runs when somebody waits for it, or whole at its start when the video goes to its end */
static int (*entry)(unsigned int, void *);
static void *argument;
int sceKernelCreateThread(const char *n, int (*e)(unsigned int, void *), int p, int s, unsigned int a, void *o) { (void)n; (void)p; (void)s; (void)a; (void)o; entry = e; threads++; return 7; }
int sceKernelStartThread(int uid, unsigned int size, void *argp) { static char copy[16]; memcpy(copy, argp, size); argument = copy; if (press < 0) { entry(size, copy); entry = 0; } return uid - 7; }
int sceKernelWaitThreadEnd(int uid, unsigned int *t) { (void)t; if (entry) entry(sizeof(void *), argument); return uid - 7; }
int sceKernelDeleteThread(int uid) { threads--; return uid - 7; }
int sceAudioChReserve(int c, int n, int format) { if (c != -1 || n != 1024 || format != 1) abort(); reserved++; return 3; }
int sceAudioChRelease(int c) { (void)c; reserved--; return 0; }
int sceAudioOutputPannedBlocking(int c, int l, int r, void *buf) { short *s = buf; int i; (void)c; (void)l; (void)r; for (i = 0; i < 1024; i++) { loud += s[i]; if (s[i] != s[i ^ 1]) abort(); } sounds++; return 1024; }

static int number(int argc, char **argv, const char *name, int otherwise)
{
    int i, n = (int)strlen(name);

    for (i = 3; i < argc; i++)
        if (strncmp(argv[i], name, n) == 0 && argv[i][n] == '=') return atoi(argv[i] + n + 1);
    return otherwise;
}

int main(int argc, char **argv)
{
    static unsigned int pixels[512 * 272];
    int i, r;

    if (argc > 2 && strcmp(argv[1], "check") == 0) {
        FILE *f = fopen(argv[2], "rb");
        unsigned int size;

        while (fread(&size, 4, 1, f) == 1) {
            unsigned char *data = malloc(size);          /* its own block: reading past the end is seen */
            Clip clip;

            if (fread(data, 1, size, f) != size) return 2;
            r = clip_open(data, size, &clip);
            printf("%d", r);
            for (i = 0; r && i < clip.frames; i++) printf(" %d", clip_frame(&clip, i, pixels));
            if (r && (clip_frame(&clip, -1, pixels) || clip_frame(&clip, clip.frames, pixels))) return 3;
            printf("\n");
            free(data);
        }
        return blocks != 0;
    }
    if (argc > 1 && strcmp(argv[1], "find") == 0) {
        for (i = 2; i + 2 < argc; i += 3) printf("%d ", host_clip_find(atoi(argv[i]), atoi(argv[i + 1]), atoi(argv[i + 2])));
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "character") == 0) {
        for (i = 2; i + 1 < argc; i += 2) printf("%d ", host_clip_character(atoi(argv[i]), atoi(argv[i + 1])));
        return 0;
    }
    host_clip_find(5000, 0, 0);
    slow = number(argc, argv, "slow", 0);
    speed = number(argc, argv, "speed", 1);
    press = number(argc, argv, "press", -1);
    held = number(argc, argv, "held", -1);
    muted = number(argc, argv, "muted", 0);
    allowed = number(argc, argv, "memory", -1);
    now = 1000 * (press < 0 && held < 0);
    i = blocks;
    memset(edram, 0x55, sizeof(edram));
    r = host_clip_play(atoi(argv[2]));
    printf("| %d at %d, %d pictures, %d blocks of sound %d", r, now, shows, sounds, loud);
    if (blocks != i || threads || reserved) printf(" LEFT %d %d %d", blocks - i, threads, reserved);
    for (i = 0; i < 0x110000 && edram[i] == edram[0]; i++) ;
    printf(" %s\n", i < 0x110000 ? "dirty" : edram[0] ? "untouched" : "clean");
    return 0;
}
