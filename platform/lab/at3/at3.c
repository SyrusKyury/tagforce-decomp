/* The ATRAC3+ decoder of FFmpeg as a small wasm module, for the music of the game in the event editor (tools/at3_build.py). Nothing of FFmpeg is in this repository: the tool gets its
   sources. Here is what the decoder asks of the rest of FFmpeg and of a C library, and two functions for the page:

     at3_room(size)            -> where the page writes the bytes of a RIFF file
     at3_open(size)            -> how many samples it has (at 44100 a second), 0 when it cannot be read
     at3_out(channel)          -> where the samples of a channel are, floats
     at3_next()                -> how many there are now of the next ones, 2048; 0 at the end
     at3_loop(which)           -> first (0) and last (1) sample of its loop, -1 without one                                                       */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "libavcodec/avcodec.h"
#include "libavcodec/codec_internal.h"
#include "libavutil/bprint.h"
#include "libavutil/channel_layout.h"
#include "libavutil/frame.h"
#include "libavutil/mem.h"

extern const FFCodec ff_atrac3p_decoder;
#define SAY __attribute__((visibility("default")))

/* ---- memory: taken from the end, given back all at once when another file is opened */
extern unsigned char __heap_base;
static unsigned long top, mark;
static void *take(size_t n)
{
    unsigned long at = ((top ? top : (unsigned long)&__heap_base) + 63) & ~63ul, need;

    top = at + n;
    need = (top + 65535) / 65536;
    if (need > __builtin_wasm_memory_size(0) && __builtin_wasm_memory_grow(0, need - __builtin_wasm_memory_size(0)) == (size_t)-1)
        return 0;
    return (void *)at;
}
void *av_malloc(size_t n) { return take(n); }
void *av_mallocz(size_t n) { void *p = take(n); return p ? memset(p, 0, n) : 0; }
void *av_calloc(size_t n, size_t size) { return av_mallocz(n * size); }
void *av_malloc_array(size_t n, size_t size) { return take(n * size); }
void *av_realloc_f(void *p, size_t n, size_t size) { void *to = take(n * size); return p && to ? memcpy(to, p, n * size) : to; }      /* p lies before it, and is shorter */
void av_free(void *p) { (void)p; }
void av_freep(void *p) { memset(p, 0, sizeof(void *)); }
void *memcpy(void *to, const void *from, size_t n) { unsigned char *a = to; const unsigned char *b = from; while (n--) *a++ = *b++; return to; }
void *memmove(void *to, const void *from, size_t n) { unsigned char *a = to; const unsigned char *b = from; if (a <= b) return memcpy(to, from, n); while (n--) a[n] = b[n]; return to; }
void *memset(void *to, int c, size_t n) { unsigned char *a = to; while (n--) *a++ = (unsigned char)c; return to; }
int memcmp(const void *a, const void *b, size_t n) { const unsigned char *x = a, *y = b; for (; n--; x++, y++) if (*x != *y) return *x - *y; return 0; }
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }

/* ---- mathematics, for the tables */
static double part(double x)                                  /* the sine from -pi/4 to pi/4 and on to pi/2 */
{
    double q = x * x, t = x, s = x;
    int i;

    for (i = 1; i < 12; i++) s += t *= -q / (2 * i * (2 * i + 1));
    return s;
}
double sin(double x)
{
    double n = __builtin_floor(x / M_PI + 0.5);

    x -= n * M_PI;
    return __builtin_fmod(n, 2) ? -part(x) : part(x);
}
double cos(double x) { return sin(x + M_PI / 2); }
float sinf(float x) { return (float)sin(x); }
float cosf(float x) { return (float)cos(x); }
double fmod(double a, double b) { return a - b * __builtin_trunc(a / b); }
double exp2(double x)
{
    double n = __builtin_floor(x), f = (x - n) * 0.69314718055994530942, t = 1, s = 1;
    int i;

    for (i = 1; i < 20; i++) s += t *= f / i;
    for (; n > 0; n--) s *= 2;
    for (; n < 0; n++) s /= 2;
    return s;
}
float exp2f(float x) { return (float)exp2(x); }
double pow(double a, double b)                                /* only powers of two are asked for */
{
    return a == 2 ? exp2(b) : 0;
}
float powf(float a, float b) { return (float)pow(a, b); }

/* ---- the rest of FFmpeg */
void av_log(void *who, int level, const char *what, ...) { (void)who; (void)level; (void)what; }
void avpriv_report_missing_feature(void *who, const char *what, ...) { (void)who; (void)what; }
void avpriv_request_sample(void *who, const char *what, ...) { (void)who; (void)what; }
int av_get_cpu_flags(void) { return 0; }
int64_t av_gcd(int64_t a, int64_t b) { while (b) { int64_t c = a % b; a = b; b = c; } return a < 0 ? -a : a; }
void *av_fast_realloc(void *p, unsigned int *size, size_t least)
{
    void *to;

    if (least <= *size) return p;
    to = take(least + least / 2);
    if (to && p) memcpy(to, p, *size);
    if (to) *size = (unsigned int)(least + least / 2);
    return to;
}
void av_bprint_init(AVBPrint *b, unsigned a, unsigned c) { (void)b; (void)a; (void)c; }          /* only for messages */
void av_bprintf(AVBPrint *b, const char *what, ...) { (void)b; (void)what; }
const void *const ff_tx_codelet_list_double_c[1] = { 0 }, *const ff_tx_codelet_list_int32_c[1] = { 0 };      /* only floats */
void abort(void) { __builtin_trap(); }
void av_channel_layout_uninit(AVChannelLayout *c) { memset(c, 0, sizeof *c); }
int ff_get_buffer(AVCodecContext *c, AVFrame *f, int flags) { (void)c; (void)f; (void)flags; return 0; }

/* ---- the file */
static AVCodecContext *codec;
static unsigned char *file;
static int at, end, block, skip, loops[2];
static float *out[2], *planes[2];

static int u32(int p) { return file[p] | file[p + 1] << 8 | file[p + 2] << 16 | (int)((unsigned)file[p + 3] << 24); }
SAY unsigned char *at3_room(int size)
{
    if (mark) top = mark;
    else { take(0); mark = top; }
    codec = 0;
    return file = av_mallocz((size_t)size + AV_INPUT_BUFFER_PADDING_SIZE);
}
SAY int at3_open(int size)
{
    int p = 12, channels = 0, samples = 0, rate = 0;

    at = end = skip = 0;
    loops[0] = loops[1] = -1;
    if (size < 44 || memcmp(file, "RIFF", 4) || memcmp(file + 8, "WAVE", 4)) return 0;
    while (p + 8 <= size && !end) {
        int n = u32(p + 4), d = p + 8;

        if (n < 0) return 0;
        if (!memcmp(file + p, "fmt ", 4) && n >= 16 && d + 16 <= size) { channels = file[d + 2]; rate = u32(d + 4); block = file[d + 12] | file[d + 13] << 8; }
        if (!memcmp(file + p, "fact", 4) && n >= 4 && d + 12 <= size) { samples = u32(d); skip = n >= 12 ? u32(d + 8) : n >= 8 ? u32(d + 4) : 0; }
        if (!memcmp(file + p, "smpl", 4) && n >= 52 && d + 52 <= size && u32(d + 28) > 0) { loops[0] = u32(d + 44) - skip; loops[1] = u32(d + 48) - skip; }
        if (!memcmp(file + p, "data", 4)) { at = d; end = n > size - d ? size : d + n; }
        p = d + n + (n & 1);
    }
    if (!end || block < 8 || rate != 44100 || channels < 1 || channels > 2) return 0;
    skip += 184 * 2;                                          /* what the decoder itself is late: as FFmpeg's own reader of these files counts it */
    codec = av_mallocz(sizeof *codec);
    codec->priv_data = av_mallocz((size_t)ff_atrac3p_decoder.priv_data_size);
    codec->block_align = block;
    codec->codec_id = AV_CODEC_ID_ATRAC3P;
    codec->ch_layout.nb_channels = channels;
    if (ff_atrac3p_decoder.init(codec) < 0) { codec = 0; return 0; }
    out[0] = av_mallocz(2048 * 4);
    out[1] = channels > 1 ? av_mallocz(2048 * 4) : out[0];
    if (samples <= 0) samples = (end - at) / block * 2048;
    return samples;
}
SAY int at3_skip(void) { return skip; }
SAY int at3_loop(int which) { return loops[which & 1]; }
SAY float *at3_out(int channel) { return out[channel & 1]; }
SAY int at3_next(void)
{
    AVFrame frame = { 0 };
    AVPacket packet = { 0 };
    int got = 0;

    if (!codec || at + block > end) return 0;
    planes[0] = out[0]; planes[1] = out[1];
    frame.extended_data = (uint8_t **)planes;
    packet.data = file + at;
    packet.size = block;
    at += block;
    if (ff_atrac3p_decoder.cb.decode(codec, &frame, &got, &packet) < 0 || !got) memset(out[0], 0, 2048 * 4), memset(out[1], 0, 2048 * 4);
    return 2048;
}
