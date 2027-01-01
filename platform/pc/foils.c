/* The foils of the cards, include/host_foils.h. The same looks as in the card editor (duel/release/browser-solo/card_face.js, creator.css), made for the GE: a few textures for each card,
   drawn one over the other with colors that change from frame to frame.

   The picture of a card is a GIM of 128x64 in DXT1, cut up: the 78x78 illustration and the 96x12 strip of the name lie in it in three pieces each (cardlist_v_pict and cardlist_v_pict2
   of src/BOOT/cardlist.c). The textures made here are cut up in the same way, so that each has the illustration and the name. */
#include <string.h>
#include "host_cards.h"
#include "host_foils.h"
#include "host_skins.h"

void *__libc_malloc(size_t);

#define W 78                       /* the illustration */
#define N (W * W)
#define NAME_W 96
#define NAME_H 12
#define KEPT 10                    /* cards that are ready; the one not seen for the longest time goes */
#define LAYERS 3
#define KEPT_MEDIUM 48
#define ROOM 49152                 /* vertices: of several frames, for the GE reads them later */
#define CELL 12

typedef unsigned char u8;
typedef unsigned int u32;
typedef float Plane[N];

volatile int host_foils = 1;
int host_foil_as = -1;
int (*host_foil_asks)(int id);

typedef struct { int id, skin; const void *from; u32 sum, seen; u32 *tex; } Kept;      /* tex: LAYERS x 128x64 */
static Kept big[KEPT], medium[KEPT_MEDIUM];
static HostFoilVert room[ROOM];
static int room_at;

int host_foil_skin(int id)
{
    int skin = host_foil_as;

    if (!host_foils || id <= 0)
        return 0;
    if (skin < 0 && host_foil_asks != 0)
        skin = host_foil_asks(id);
    return skin >= 0 ? skin : host_skin_worn((unsigned short)host_card_original(id));      /* an edited card of the game has another number in a duel */
}

static float clamp(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static int byte_of(float v) { return v < 0 ? 0 : v > 255 ? 255 : (int)v; }
static u32 rgba(float r, float g, float b, float a) { return (u32)byte_of(r) | (u32)byte_of(g) << 8 | (u32)byte_of(b) << 16 | (u32)byte_of(a) << 24; }
static float red(u32 c) { return (float)(c & 255); }
static float green(u32 c) { return (float)(c >> 8 & 255); }
static float blue(u32 c) { return (float)(c >> 16 & 255); }
static float gray_of(u32 c) { return 0.3f * red(c) + 0.59f * green(c) + 0.11f * blue(c); }

/* 0 to 1 and back in `period` frames, slow at the ends. */
static float sway(u32 frame, u32 period)
{
    float t = (float)(frame % period) * 2 / (float)period;

    if (t > 1)
        t = 2 - t;
    return t * t * (3 - 2 * t);
}

/* ---- the picture */
static void dxt1(const u8 *src, int w, int h, u32 *out)
{
    int bx, by, i, k;

    for (by = 0; by < h / 4; by++)
        for (bx = 0; bx < w / 4; bx++, src += 8) {                  /* two bits for each dot, then the two colors: RGB565, red in the high bits */
            u32 c[2], color[4];

            c[0] = src[4] | src[5] << 8;
            c[1] = src[6] | src[7] << 8;
            for (k = 0; k < 2; k++)
                color[k] = (c[k] >> 11) * 255 / 31 | (c[k] >> 5 & 63) * 255 / 63 << 8 | (c[k] & 31) * 255 / 31 << 16 | 0xFF000000u;
            color[2] = color[3] = 0xFF000000u;
            for (i = 0; i < 24; i += 8) {
                u32 p = color[0] >> i & 255, q = color[1] >> i & 255;

                color[2] |= (c[0] > c[1] ? (2 * p + q) / 3 : (p + q) / 2) << i;
                color[3] |= (c[0] > c[1] ? (p + 2 * q) / 3 : 0) << i;
            }
            if (c[0] <= c[1])
                color[3] = 0;                                        /* nothing is there */
            for (i = 0; i < 16; i++)
                out[(by * 4 + i / 4) * w + bx * 4 + i % 4] = color[src[i / 4] >> i % 4 * 2 & 3];
        }
}

/* The dots of a GIM of the archive, 0 when it is not what is expected. */
static const u8 *pixels(const void *gim)
{
    const u8 *g = gim;
    u32 at = 0x10, size, next;
    int depth;

    if (memcmp(g, "MIG.00.1PSP", 11) != 0)
        return 0;
    for (depth = 0; depth < 8; depth++) {                            /* root, picture, image */
        u32 head[4];

        memcpy(head, g + at, sizeof head);
        if ((head[0] & 0xFFFF) == 4) {
            u32 image = at + head[3], off;

            if (image > 0x200 || (g[image + 4] | g[image + 5] << 8) != 8 || (g[image + 8] | g[image + 9] << 8) != 128 || (g[image + 10] | g[image + 11] << 8) != 64)
                return 0;
            memcpy(&size, g + image + 0x18, 4);                      /* of its list of frames */
            if (size > 0x200)
                return 0;
            memcpy(&off, g + image + size, 4);
            return off <= 0x200 ? g + image + off : 0;
        }
        next = (head[0] & 0xFFFF) == 2 || (head[0] & 0xFFFF) == 3 ? head[2] : head[1];
        if (next == 0 || next > 0x200 || (at += next) > 0x200)
            return 0;
    }
    return 0;
}

static int art_at(int x, int y) { return y < 60 ? y * 128 + x : x < 48 ? (y - 60) * 128 + 80 + x : (y - 60 + 20) * 128 + 80 + x - 48; }
static int name_at(int x, int y) { return x < 48 ? (40 + y) * 128 + 80 + x : y < 8 ? (52 + y) * 128 + 80 + x - 48 : (60 + y - 8) * 128 + x - 48; }

/* ---- what the looks are made of: as in relief() of card_face.js */
static u32 art[N];
static Plane gray, smooth, force, work, line, back;
static float low, high, strong;

static void blur(const float *from, float *to, int r)                 /* a box twice in both directions */
{
    static Plane other;
    int pass, l, k;

    memcpy(to, from, sizeof(Plane));
    for (pass = 0; pass < 4; pass++) {
        int step = pass % 2 ? W : 1, next = pass % 2 ? 1 : W;

        memcpy(other, to, sizeof other);
        for (l = 0; l < W; l++) {
            const float *o = other + l * next;
            float sum = 0;

            for (k = -r; k <= r; k++)
                sum += o[step * (k < 0 ? 0 : k)];
            for (k = 0; k < W; k++) {
                to[l * next + step * k] = sum / (float)(2 * r + 1);
                sum += o[step * (k + r + 1 >= W ? W - 1 : k + r + 1)] - o[step * (k - r < 0 ? 0 : k - r)];
            }
        }
    }
}

/* The value that `part` of all of them do not reach. */
static float part_of(const float *v, float part, float most)
{
    static int count[256];
    int i, k = 0, sum = 0;

    memset(count, 0, sizeof count);
    for (i = 0; i < N; i++)
        count[byte_of(v[i] * 255 / most)]++;
    while (k < 255 && (sum += count[k]) < (int)(part * N))
        k++;
    return (float)k * most / 255;
}

static float level(int i) { return clamp((gray[i] - low) / (high - low)); }

static void study(void)
{
    static Plane wide;
    int u, v, i;

    for (i = 0; i < N; i++)
        gray[i] = gray_of(art[i]);
    blur(gray, smooth, 1);
    memset(force, 0, sizeof force);
    for (v = 1; v < W - 1; v++)
        for (u = 1; u < W - 1; u++) {
            const float *s = smooth + v * W + u;
            float a = s[1 - W] + 2 * s[1] + s[1 + W] - s[-1 - W] - 2 * s[-1] - s[W - 1], b = s[W - 1] + 2 * s[W] + s[W + 1] - s[-W - 1] - 2 * s[-W] - s[1 - W];

            force[v * W + u] = __builtin_sqrtf(a * a + b * b);
        }
    strong = part_of(force, 0.88f, 1100);
    strong = strong < 50 ? 50 : strong;
    low = part_of(gray, 0.03f, 255);
    high = part_of(gray, 0.97f, 255);
    high = high < low + 30 ? low + 30 : high;
    /* thin lines: the ridge of each outline, and the dark strokes of the drawing where they are */
    blur(gray, wide, 1);
    memset(work, 0, sizeof work);
    for (v = 1; v < W - 1; v++)
        for (u = 1; u < W - 1; u++) {
            float gx, gy, ax, ay, ridge, dark;
            int a;

            i = v * W + u;
            gx = smooth[i + 1] - smooth[i - 1];
            gy = smooth[i + W] - smooth[i - W];
            ax = gx < 0 ? -gx : gx;
            ay = gy < 0 ? -gy : gy;
            a = ax > 2.4f * ay ? 1 : ay > 2.4f * ax ? W : gx * gy > 0 ? W + 1 : W - 1;
            ridge = force[i] > strong * 0.8f && force[i] >= force[i - a] && force[i] > force[i + a] ? clamp(0.3f + (force[i] - strong * 0.8f) / strong) : 0;
            dark = clamp((wide[i] - gray[i] - 8) / 24);
            work[i] = ridge > dark ? ridge : dark;
        }
    memset(line, 0, sizeof line);
    for (i = W + 1; i < N - W - 1; i++) {
        float beside = work[i - 1] + work[i + 1] + work[i - W] + work[i + W], corners = work[i - W - 1] + work[i - W + 1] + work[i + W - 1] + work[i + W + 1];

        line[i] = beside + corners < 0.5f ? 0 : clamp(work[i] * 0.86f + beside * 0.05f);
    }
}

/* What is behind the figure, 0 to 1: the colors of the edge of the picture go on there, and it is away from the middle. */
static void behind(void)
{
    static Plane tone[3];
    float edge[18][5];
    int i, k, n, u, v;

    for (k = 0; k < 3; k++) {
        for (i = 0; i < N; i++)
            work[i] = (float)(art[i] >> 8 * k & 255);
        blur(work, tone[k], 2);
    }
    for (n = 0; n < 18; n++) {
        float t = ((float)(n % 6) + 0.5f) / 6;

        u = n < 6 ? (int)(t * W) : n < 12 ? 4 : W - 5;
        v = n < 6 ? 4 : (int)(t * 0.8f * W);
        for (k = 0; k < 3; k++)
            edge[n][k] = tone[k][v * W + u];
        edge[n][3] = (float)u;
        edge[n][4] = (float)v;
    }
    for (v = 0; v < W; v++)
        for (u = 0; u < W; u++) {
            float x = ((float)u / W - 0.5f) * 2 / 0.95f, y = ((float)v / W - 0.56f) * 2 / 1.05f, best = 1e9f;

            i = v * W + u;
            for (n = 0; n < 18; n++) {
                float a = tone[0][i] - edge[n][0], b = tone[1][i] - edge[n][1], c = tone[2][i] - edge[n][2], p = (float)u - edge[n][3], q = (float)v - edge[n][4];
                float d = __builtin_sqrtf(a * a + b * b + c * c) + 46 * __builtin_sqrtf(p * p + q * q) / W;

                best = d < best ? d : best;
            }
            work[i] = clamp(__builtin_sqrtf(x * x + y * y) * 0.85f + 0.62f - best / 62);
        }
    blur(work, back, 1);
    for (i = 0; i < N; i++) {
        float t = clamp((back[i] - 0.3f) / 0.45f);

        back[i] = 0.1f + 0.9f * t * t * (3 - 2 * t);
    }
}

static u32 seed;
static float next(void)
{
    seed = (seed * 1103515245u + 12345u) & 0x7FFFFFFF;
    return (float)(seed >> 8) / 8388608.0f;
}

/* ---- the textures of a card: 0 has always the letters of the name: white, and dark around them, so that they can be read on every frame */
static float ink[NAME_H + 2][NAME_W + 2];                            /* how much of a letter is there; nothing around the strip */

static void letters(const u32 *from, u32 *to)
{
    static float v[NAME_H][NAME_W];
    int count[256] = { 0 };
    float least = 255, most = 0, inside = 0, edge = 0;
    int x, y, i, k, there = 0, in = 0, out = 0;

#define THERE(x, y) ((x) >= 0 && (x) < NAME_W && (y) >= 0 && (y) < NAME_H && from[name_at(x, y)] >> 24 != 0)
    memset(ink, 0, sizeof ink);
    for (y = 0; y < NAME_H; y++)
        for (x = 0; x < NAME_W; x++) {
            v[y][x] = gray_of(from[name_at(x, y)]);
            there += THERE(x, y);
        }
    if (there < NAME_W * NAME_H * 3 / 4) {                            /* only the letters are there, their edges mixed with what is behind them */
        for (y = 0; y < NAME_H; y++)
            for (x = 0; x < NAME_W; x++) {
                if (!THERE(x, y))
                    continue;
                least = v[y][x] < least ? v[y][x] : least;
                most = v[y][x] > most ? v[y][x] : most;
                if (THERE(x - 1, y) && THERE(x + 1, y) && THERE(x, y - 1) && THERE(x, y + 1))
                    inside += v[y][x], in++;
                else
                    edge += v[y][x], out++;
            }
        k = in == 0 || out == 0 || inside / (float)in <= edge / (float)out;      /* dark letters */
        for (y = 0; y < NAME_H; y++)
            for (x = 0; x < NAME_W; x++)
                if (THERE(x, y))
                    ink[y + 1][x + 1] = most < least + 24 ? 1 : clamp(0.12f + 1.1f * (k ? most - v[y][x] : v[y][x] - least) / (most - least));
    } else {                                                         /* what is far from the usual light of the strip */
        float usual;

        for (y = 0; y < NAME_H; y++)
            for (x = 0; x < NAME_W; x++)
                count[byte_of(v[y][x])]++;
        for (k = 0, i = 0; k < 255 && (i += count[k]) < NAME_W * NAME_H / 2; k++)
            ;
        usual = (float)k;
        for (y = 0; y < NAME_H; y++)
            for (x = 0; x < NAME_W; x++) {
                float d = v[y][x] - usual;

                ink[y + 1][x + 1] = clamp(((d < 0 ? -d : d) - 42) / 51);
            }
    }
#undef THERE
    for (y = 1; y <= NAME_H; y++)
        for (x = 1; x <= NAME_W; x++) {
            float own = ink[y][x], near = 0, a;

            for (i = -1; i <= 1; i++)
                for (k = -1; k <= 1; k++) {
                    float t = ink[y + i][x + k] * (i != 0 && k != 0 ? 0.7f : 0.95f);

                    near = t > near ? t : near;
                }
            near *= 0.85f * (1 - own);
            a = own + near;                                          /* the letter over its dark rim */
            to[name_at(x - 1, y - 1)] = a <= 0.01f ? 0 : rgba(255 * own / a, 255 * own / a, 255 * own / a, 255 * a);
        }
}

/* The rain of a Secret: thin slanted lines without a gap, each as bright at its lower end as a drop, 128x256. It is the same again after 64 dots to the right and 128 down. */
static u32 rain[128 * 256];
static void fall(void)
{
    static float drop[64][8];
    float v[64];
    int x, y, k;

    if (rain[0] != 0)
        return;
    seed = 23;
    for (x = 0; x < 64; x++)
        for (k = 0; k < 8; k++)
            drop[x][k] = next();
    for (y = 0; y < 128; y++) {
        for (x = 0; x < 64; x++) {
            int at = (y + x * 37 % 16 * 8 + x % 3) % 128;
            float t = (float)(at % 16) / 16, a = drop[x][at / 16];

            v[x] = 0.3f + 0.7f * a * a * t * t + 0.25f * (1 - t) * drop[x][(at / 16 + 7) % 8] * (t < 0.2f);
        }
        for (x = 0; x < 128; x++) {
            int at = 2 * x + y;
            float p = v[at / 2 % 64], q = v[(at / 2 + 1) % 64];

            rain[y * 128 + x] = rain[(y + 128) * 128 + x] = rgba(255, 255, 255, 255 * (at % 2 ? (p + q) / 2 : p));
        }
    }
}

/* From the illustration in art, at the places of art_at. */
static void bake(int skin, u32 *tex)
{
    u32 *a = tex, *b = tex + 128 * 64;
    int x, y, i;

    if (skin < HOST_SKIN_ULTIMATE)
        return;
    study();
    seed = 11;
    if (skin == HOST_SKIN_SECRET)
        behind();
    if (skin == HOST_SKIN_ULTIMATE) {                                 /* the drawing under it: where the light changes slowly */
        blur(gray, back, 2);
        for (i = 0; i < N; i++)
            work[i] = -3.0f * line[i];
    }
    for (y = 0; y < W; y++)
        for (x = 0; x < W; x++) {
            int at = art_at(x, y);
            float r, g, bl, t;

            i = y * W + x;
            r = red(art[i]);
            g = green(art[i]);
            bl = blue(art[i]);
            t = level(i);
            if (skin == HOST_SKIN_GHOST) {                            /* a: pale. b: its own colors, drawn faintly over a, a little stronger and weaker */
                float pale = 204 + 46 * t, dark = 1 - 0.1f * line[i], m = 0.38f * pale;

                a[at] = rgba(pale + 3, pale, pale - 5, 255);
                b[at] = rgba((m + 0.62f * (70 + 0.74f * (r * 1.25f - 0.25f * gray[i]))) * dark, (m + 0.62f * (70 + 0.74f * (g * 1.25f - 0.25f * gray[i]))) * dark,
                             (m + 0.62f * (70 + 0.74f * (bl * 1.25f - 0.25f * gray[i]))) * (dark + 0.04f), 255);
            } else if (skin == HOST_SKIN_SECRET) {                    /* a: darker behind the figure. b and c, 128x128: how strong the rain is there (wet) */
                float k = 0.92f - 0.38f * back[i];

                a[at] = rgba(r * k, g * k, bl * k, 255);
                b[i / W * 128 + i % W] = (u32)byte_of(255 * (0.3f + 0.7f * back[i]));
            } else {                                                  /* Ultimate, a: stamped in metal. b: where it catches the light */
                int l = x > 0 ? i - 1 : i, p = x < W - 1 ? i + 1 : i, u = y > 0 ? i - W : i, d = y < W - 1 ? i + W : i;
                float nx = work[l] - work[p] + (back[l] - back[p]) * 0.045f, ny = work[u] - work[d] + (back[u] - back[d]) * 0.045f, n = __builtin_sqrtf(nx * nx + ny * ny + 1);
                float side = (nx * 0.62f - ny * 0.7f) / n, metal = 30 + 160 * t * t * (3 - 2 * t), deep = line[i], rough = next() - 0.5f;
                float lit = (metal * (0.94f + 0.38f * side) + 60 * (side > 0 ? side : 0) + 40 * t * t * t * t) * (1 - 0.3f * deep) + 10 * rough, w = 12 / (gray[i] + 12), q = 1 / (gray[i] + 12);

                a[at] = rgba(lit * (0.5f + 0.5f * (r * q + w)), lit * (0.5f + 0.5f * (g * q + w)), lit * (0.5f + 0.5f * (bl * q + w)), 255);
                b[at] = rgba(255, 255, 255, 255 * clamp((0.1f + 0.62f * t) * (1 - deep) + 0.5f * (nx > 0 ? nx / n : 0) + (rough > 0.46f ? 0.4f : 0)));
            }
        }
}

/* ---- what is kept. sum: a few dots of the picture, for the room of the archive is used again */
static u32 sum_of(const u8 *p, int size)
{
    u32 s = 1;
    int i;

    for (i = 0; i < size; i += 61)
        s = s * 31 + p[i];
    return s;
}

static Kept *keep(Kept *all, int n, int id, int skin, const void *from, u32 sum, u32 frame, size_t size, int *fresh)
{
    Kept *k = all;
    int i;

    for (i = 0; i < n; i++) {
        if (all[i].tex != 0 && all[i].id == id && all[i].skin == skin && all[i].sum == sum) {
            all[i].seen = frame;
            *fresh = 0;
            return &all[i];
        }
        if (all[i].tex == 0 ? k->tex != 0 : k->tex != 0 && frame - all[i].seen > frame - k->seen)
            k = &all[i];
    }
    if (k->tex == 0 && (k->tex = __libc_malloc(size)) == 0)
        return 0;
    k->id = id;
    k->skin = skin;
    k->from = from;
    k->sum = sum;
    k->seen = frame;
    *fresh = 1;
    return k;
}

/* ---- the colors. at: turns of the circle of colors */
static u32 rainbow(float at, float soft, float strength, float alpha) /* soft: how much white is in it */
{
    float c[3];
    int k;

    at -= (float)(int)at;
    at += at < 0;
    for (k = 0; k < 3; k++) {
        float d = at * 3 - (float)k;                                  /* red at 0, green at 1/3, blue at 2/3 */

        d = d < 0 ? -d : d;
        d = d > 1.5f ? 3 - d : d;
        c[k] = clamp(1.5f - 1.5f * d);
        c[k] = 255 * strength * (soft + (1 - soft) * c[k]);
    }
    return rgba(c[0], c[1], c[2], 255 * alpha);
}

static u32 mixed(const u8 *a, const u8 *b, float t, float alpha) { return rgba(a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t, 255 * alpha); }

/* A band of light that runs from left to right and comes again: how bright it is at `at` (0 to 1). */
static float band(float at, u32 frame, u32 period)
{
    float d = at - ((float)(frame % period) / (float)period * 2.6f - 0.8f);

    d = d < 0 ? -d : d;
    return clamp(1 - d * 2.6f);
}

enum { C_BASE, C_RAINBOW, C_GHOST, C_SEEN, C_RAIN, C_RAIN2, C_METAL, C_NAME };

static u32 color(int what, int skin, u32 f, float x, float y)         /* x, y: 0 to 1 over the piece */
{
    static const u8 dull[HOST_SKINS][3] = { { 0 }, { 208, 215, 230 }, { 0 }, { 250, 204, 52 }, { 236, 196, 110 }, { 226, 232, 244 }, { 222, 232, 246 } };
    static const u8 bright[HOST_SKINS][3] = { { 0 }, { 255, 255, 255 }, { 0 }, { 255, 252, 214 }, { 255, 246, 214 }, { 255, 255, 255 }, { 200, 255, 246 } };
    float slant = x + 0.45f * y, turn = (float)(f % 600) / 600;

    switch (what) {
    case C_RAINBOW:
        return rainbow(slant * 0.8f - turn * 2, 0.1f, skin == HOST_SKIN_ULTRA ? 0.85f : 0.55f, 1);          /* without its alpha: it multiplies */
    case C_GHOST:
        return rainbow(y * 0.9f + 0.45f * x - turn * 2, 0.72f, 1.02f, 1);
    case C_SEEN:
        return rgba(255, 255, 255, 255 * (0.14f + 0.14f * sway(f, 420)));
    case C_RAIN:
        return rainbow(x * 1.1f - 0.5f * y - turn * 2, 0.04f, 1, 1);
    case C_RAIN2:
        return rainbow(x * 1.1f - 0.5f * y - turn * 2 + 0.14f, 0.3f, 1, 0.75f);
    case C_METAL:
        return rgba(255, 246, 226, 255 * (0.08f + 0.6f * band(slant / 1.45f, f, 420)));
    case C_NAME:
        if (skin == HOST_SKIN_SECRET)
            return rainbow(x * 1.5f - turn * 2, 0.78f, 1, 1);
        return mixed(dull[skin], bright[skin], band(x, f, 270), 1);
    }
    return 0xFFFFFFFFu;
}

/* Triangles over a piece of the picture: w x h dots at tx, ty of the texture, px, py from the corner of the whole, which is all_w x all_h. */
static int piece(HostFoilVert *v, int tx, int ty, int w, int h, int px, int py, int all_w, int all_h, int x, int y, int what, int skin, u32 f)
{
    static const u8 corner[6][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
    int a, b, k, n = 0;

    for (b = 0; b < h; b += CELL)
        for (a = 0; a < w; a += CELL)
            for (k = 0; k < 6; k++, n++) {
                int dx = corner[k][0] ? (a + CELL > w ? w : a + CELL) : a, dy = corner[k][1] ? (b + CELL > h ? h : b + CELL) : b;

                v[n].u = (short)(tx + dx);
                v[n].v = (short)(ty + dy);
                v[n].x = (short)(x + px + dx);
                v[n].y = (short)(y + py + dy);
                v[n].z = v[n].pad = 0;
                v[n].color = color(what, skin, f, (float)(px + dx) / (float)all_w, (float)(py + dy) / (float)all_h);
            }
    return n;
}

static HostFoilVert *take(int n)
{
    if (room_at + n > ROOM)
        room_at = 0;
    return room + room_at;
}

static void add(HostFoilPass *p, const u32 *tex, int blend, int what, int skin, u32 f, int x, int y)
{
    HostFoilVert *v = take(6 * 64);
    int n, i;

    p->w = 128;
    p->h = 64;
    if (what == C_RAIN || what == C_RAIN2) {                         /* tex: of the card, for its strength; the rain falls over it */
        const u32 *wet = tex;
        u32 down = what == C_RAIN ? f : f / 2 + 40;

        n = piece(v, what == C_RAIN ? 0 : 29, (int)(127 - down % 128), W, W, 0, 0, W, W, x, y, what, skin, f);
        for (i = 0; i < n; i++) {
            int px = v[i].x - x, py = v[i].y - y;

            v[i].color = (v[i].color & 0xFFFFFF) | (v[i].color >> 24) * wet[(py < W ? py : W - 1) * 128 + (px < W ? px : W - 1)] / 255 << 24;
        }
        tex = rain;
        p->h = 256;
    } else if (what == C_NAME) {
        n = piece(v, 80, 40, 48, 12, 0, 0, NAME_W, NAME_H, x, y, what, skin, f);
        n += piece(v + n, 80, 52, 48, 8, 48, 0, NAME_W, NAME_H, x, y, what, skin, f);
        n += piece(v + n, 0, 60, 48, 4, 48, 8, NAME_W, NAME_H, x, y, what, skin, f);
    } else {
        n = piece(v, 0, 0, W, 60, 0, 0, W, W, x, y, what, skin, f);
        n += piece(v + n, 80, 0, 48, 18, 0, 60, W, W, x, y, what, skin, f);
        n += piece(v + n, 80, 20, 30, 18, 48, 60, W, W, x, y, what, skin, f);
    }
    room_at += n;
    p->tex = tex;
    p->blend = blend;
    p->v = v;
    p->n = n;
}

int host_foil_big(int id, int skin, const void *gim, unsigned int frame, int ax, int ay, int name, HostFoilPass *p)
{
    const u8 *dots;
    const u32 *t[LAYERS];
    Kept *k;
    int fresh, n = 0, i;

    if (skin <= 0 || skin >= HOST_SKINS || gim == 0 || (dots = pixels(gim)) == 0)
        return 0;
    k = keep(big, KEPT, id, skin, gim, sum_of(dots, 4096), frame, LAYERS * 128 * 64 * 4, &fresh);
    if (k == 0)
        return 0;
    if (fresh) {
        static u32 whole[128 * 64];

        dxt1(dots, 128, 64, whole);
        memset(k->tex, 0, LAYERS * 128 * 64 * 4);
        letters(whole, k->tex);
        for (i = 0; i < N; i++)
            art[i] = whole[art_at(i % W, i / W)];
        bake(skin, k->tex);
    }
    for (i = 0; i < LAYERS; i++)
        t[i] = k->tex + i * 128 * 64;
    switch (skin) {
    case HOST_SKIN_SUPER:
    case HOST_SKIN_ULTRA:
        add(&p[n++], 0, HOST_FOIL_DODGE, C_RAINBOW, skin, frame, ax, ay);
        break;
    case HOST_SKIN_ULTIMATE:
        add(&p[n++], t[0], HOST_FOIL_OVER, C_BASE, skin, frame, ax, ay);
        add(&p[n++], t[1], HOST_FOIL_ADD, C_METAL, skin, frame, ax, ay);
        break;
    case HOST_SKIN_SECRET:
        add(&p[n++], t[0], HOST_FOIL_OVER, C_BASE, skin, frame, ax, ay);
        fall();
        add(&p[n++], t[1], HOST_FOIL_ADD, C_RAIN, skin, frame, ax, ay);
        add(&p[n++], t[1], HOST_FOIL_ADD, C_RAIN2, skin, frame, ax, ay);
        break;
    case HOST_SKIN_GHOST:
        add(&p[n++], t[0], HOST_FOIL_OVER, C_GHOST, skin, frame, ax, ay);
        add(&p[n++], t[1], HOST_FOIL_OVER, C_SEEN, skin, frame, ax, ay);
        break;
    }
    if (name && skin != HOST_SKIN_SUPER)
        add(&p[n++], t[0], HOST_FOIL_OVER, C_NAME, skin, frame, ax - 7, ay - 25);      /* as in card_draw_card */
    return n;
}

/* Only colors, over a part of a small picture. */
static void wash(HostFoilPass *p, int blend, int what, int skin, u32 f, int x, int y, int w, int h)
{
    p->v = take(6 * 64);
    p->n = piece((HostFoilVert *)p->v, 0, 0, w, h, 0, 0, w, h, x, y, what, skin, f);
    p->tex = 0;
    p->w = p->h = 0;
    p->blend = blend;
    room_at += p->n;
}

int host_foil_small(int skin, unsigned int frame, int x, int y, HostFoilPass *p)
{
    enum { X = 2, Y = 5, TW = 18, TH = 18 };                         /* the illustration in the 22x30 of a small picture */
    HostFoilVert *v;
    int n = 0, i, c, k;

    switch (skin) {
    case HOST_SKIN_RARE:                                             /* a light over the name, as on the big card */
        wash(&p[n++], HOST_FOIL_DODGE, C_METAL, skin, frame, x + 1, y + 1, 20, 3);
        break;
    case HOST_SKIN_SUPER:
    case HOST_SKIN_ULTRA:
        wash(&p[n++], HOST_FOIL_DODGE, C_RAINBOW, skin, frame, x + X, y + Y, TW, TH);
        break;
    case HOST_SKIN_ULTIMATE:
        wash(&p[n++], HOST_FOIL_OVER, C_METAL, skin, frame, x + X, y + Y, TW, TH);
        for (i = 0, v = (HostFoilVert *)p[0].v; i < p[0].n; i++)
            v[i].color = 0x70302C2C;
        wash(&p[n++], HOST_FOIL_DODGE, C_METAL, skin, frame, x + X, y + Y, TW, TH);
        break;
    case HOST_SKIN_GHOST:
        wash(&p[n++], HOST_FOIL_OVER, C_GHOST, skin, frame, x + X, y + Y, TW, TH);
        for (i = 0, v = (HostFoilVert *)p[0].v; i < p[0].n; i++)
            v[i].color = (v[i].color & 0xFFFFFF) | 0xA0000000;
        break;
    case HOST_SKIN_SECRET:                                           /* the lines one by one: another texture here would take the place of the list's own */
        wash(&p[n++], HOST_FOIL_OVER, C_METAL, skin, frame, x + X, y + Y, TW, TH);
        for (i = 0, v = (HostFoilVert *)p[0].v; i < p[0].n; i++)
            v[i].color = 0x38000000;
        v = take(TW * 2 * 6);
        p[n].v = v;
        for (c = 0; c < TW; c++)
            for (k = 0; k < 2; k++, v += 6) {
                float bright = 0.3f + 0.4f * sway(frame * 2 + (u32)(c * 53 + k * 97), 110);

                piece(v, 0, 0, 1, TH / 2, 0, 0, 1, TH / 2, x + X + c, y + Y + k * (TH / 2), C_RAIN, skin, frame);
                for (i = 0; i < 6; i++)                              /* it is brighter at its lower end */
                    v[i].color = rainbow((float)c / TW * 1.1f - (float)(v[i].y - y - Y) * 0.5f / TH - (float)(frame % 600) / 300, 0.1f, 1, v[i].y == y + Y + (k + 1) * (TH / 2) ? bright : bright * 0.6f);
            }
        p[n].tex = 0;
        p[n].w = p[n].h = 0;
        p[n].blend = HOST_FOIL_ADD;
        p[n].n = TW * 2 * 6;
        room_at += TW * 2 * 6;
        n++;
        break;
    default:
        return 0;
    }
    for (k = 0; k < n; k++)                                          /* the strength in the color: HOST_FOIL_DODGE does not look at the alpha */
        for (i = 0, v = (HostFoilVert *)p[k].v; i < p[k].n && p[k].blend == HOST_FOIL_DODGE; i++) {
            u32 a = v[i].color >> 24;

            if (a != 255)
                v[i].color = a | a << 8 | a << 16 | 0xFF000000u;
        }
    return n;
}

/* ---- the medium pictures: 64x64 with the whole card in it, the illustration from 15, 34 to 93, 112 of its 108x154. The looks are made as for the big card, from the picture at the
   size of that one, and the light goes over it here, again every few frames. What the picture loses on the way is given back to it, so it is as sharp as a common one. */
#define MW 46
#define MH 33
#define MX 9
#define MY 14
#define MN (MW * MH)
#define MEDIUM (64 * 64 + 1 + 3 * MN)     /* as it is now, when that was made, the two layers and the strength of the rain */

static float span(int k, int all) { return (float)k * W / (float)all; }

/* A dot of the small one from those of the big one that lie in it. what: 0 to 2 a color, 3 the alpha. */
static float shrunk(const u32 *from, int x, int y, int what, int cut)
{
    int x0 = (int)span(x, MW), x1 = (int)span(x + 1, MW), y0 = (int)span(y, MH), y1 = (int)span(y + 1, MH), i, j, n = 0;
    float sum = 0;

    for (j = y0; j < y1 || j == y0; j++)
        for (i = x0; i < x1 || i == x0; i++, n++)
            sum += (float)(from[cut ? art_at(i, j) : j * W + i] >> 8 * what & 255);
    return sum / (float)n;
}

static void medium_bake(int skin, const u32 *dots, u32 *out)
{
    static u32 layer[LAYERS * 128 * 64];
    const u32 *second = layer + 128 * 64;
    float back_again = skin == HOST_SKIN_SECRET ? 0.8f : skin == HOST_SKIN_GHOST ? 0.25f : 0.6f;
    int x, y, k;

    for (y = 0; y < W; y++)                                          /* as large as on the big card */
        for (x = 0; x < W; x++) {
            float u = ((float)x + 0.5f) * 64 / 108 + 15.0f * 64 / 108 - 0.5f, v = ((float)y + 0.5f) * 64 / 154 + 34.0f * 64 / 154 - 0.5f, c[3];
            int a = (int)u, b = (int)v;
            const u32 *p = dots + b * 64 + a;

            u -= (float)a;
            v -= (float)b;
            for (k = 0; k < 3; k++)
                c[k] = ((float)(p[0] >> 8 * k & 255) * (1 - u) + (float)(p[1] >> 8 * k & 255) * u) * (1 - v) + ((float)(p[64] >> 8 * k & 255) * (1 - u) + (float)(p[65] >> 8 * k & 255) * u) * v;
            art[y * W + x] = rgba(c[0], c[1], c[2], 255);
        }
    bake(skin, layer);
    for (y = 0; y < MH; y++)
        for (x = 0; x < MW; x++) {
            u32 own = dots[(MY + y) * 64 + MX + x];
            float c[2][3];

            for (k = 0; k < 3; k++) {
                float lost = (float)(own >> 8 * k & 255) - shrunk(art, x, y, k, 0);

                c[0][k] = shrunk(layer, x, y, k, 1) + lost * back_again;
                c[1][k] = shrunk(second, x, y, k, 1) + (skin == HOST_SKIN_GHOST ? lost * 0.6f : 0);
            }
            out[y * MW + x] = rgba(c[0][0], c[0][1], c[0][2], 255);
            out[MN + y * MW + x] = rgba(c[1][0], c[1][1], c[1][2], shrunk(second, x, y, 3, 1));
            out[2 * MN + y * MW + x] = second[(int)span(y, MH) * 128 + (int)span(x, MW)];
        }
}

const unsigned int *host_foil_medium(int id, int skin, const void *dxt, unsigned int frame)
{
    static u32 dots[64 * 64];
    u32 step = (frame + (u32)id) / 4, *a, *b, *wet;
    Kept *k;
    int fresh, x, y;

    if (skin <= 0 || skin >= HOST_SKINS)
        return 0;
    k = keep(medium, KEPT_MEDIUM, id, skin, dxt, sum_of(dxt, 2048), frame, MEDIUM * 4, &fresh);
    if (k == 0)
        return 0;
    if (!fresh && k->tex[64 * 64] == step)
        return k->tex;
    k->tex[64 * 64] = step;
    dxt1(dxt, 64, 64, dots);
    for (x = 0; x < 64 * 64; x++)
        dots[x] |= 0xFF000000u;
    a = k->tex + 64 * 64 + 1;
    b = a + MN;
    wet = b + MN;
    if (fresh && skin >= HOST_SKIN_ULTIMATE)
        medium_bake(skin, dots, a);
    fall();
    memcpy(k->tex, dots, sizeof dots);
    if (skin == HOST_SKIN_RARE) {                                    /* only its name shines */
        for (y = 4; y < 9; y++)
            for (x = 5; x < 50; x++) {
                float l = 0.5f * band((float)(x - 5) / 45, frame, 270);
                u32 c = dots[y * 64 + x];

                k->tex[y * 64 + x] = rgba(red(c) + (235 - red(c)) * l, green(c) + (240 - green(c)) * l, blue(c) + (250 - blue(c)) * l, 255);
            }
        return k->tex;
    }
    for (y = 0; y < MH; y++)
        for (x = 0; x < MW; x++) {
            int i = y * MW + x;
            float fx = ((float)x + 0.5f) / MW, fy = ((float)y + 0.5f) / MH, r, g, bl, t;
            u32 l, c = skin >= HOST_SKIN_ULTIMATE ? a[i] : dots[(MY + y) * 64 + MX + x];

            r = red(c);
            g = green(c);
            bl = blue(c);
            switch (skin) {
            case HOST_SKIN_ULTIMATE:
                l = color(C_METAL, skin, frame, fx, fy);
                t = (float)(l >> 24) * (float)(b[i] >> 24) / 65025;
                r += red(l) * t;
                g += green(l) * t;
                bl += blue(l) * t;
                break;
            case HOST_SKIN_SECRET:
                l = color(C_RAIN, skin, frame, fx, fy);
                t = (float)(rain[(127 - frame % 128 + (u32)y) * 128 + (u32)x] >> 24) * (float)wet[i] / 65025;
                r += red(l) * t;
                g += green(l) * t;
                bl += blue(l) * t;
                l = color(C_RAIN2, skin, frame, fx, fy);
                t = 0.75f * (float)(rain[(127 - (frame / 2 + 40) % 128 + (u32)y) * 128 + 29 + (u32)x] >> 24) * (float)wet[i] / 65025;
                r += red(l) * t;
                g += green(l) * t;
                bl += blue(l) * t;
                break;
            case HOST_SKIN_GHOST:
                l = color(C_GHOST, skin, frame, fx, fy);
                t = 0.14f + 0.14f * sway(frame, 420);
                r = r * red(l) / 255 * (1 - t) + red(b[i]) * t;
                g = g * green(l) / 255 * (1 - t) + green(b[i]) * t;
                bl = bl * blue(l) / 255 * (1 - t) + blue(b[i]) * t;
                break;
            default:                                                 /* Super and Ultra */
                l = color(C_RAINBOW, skin, frame, fx, fy);
                r += r * red(l) / 255;
                g += g * green(l) / 255;
                bl += bl * blue(l) / 255;
            }
            k->tex[(MY + y) * 64 + MX + x] = rgba(r, g, bl, 255);
        }
    return k->tex;
}
