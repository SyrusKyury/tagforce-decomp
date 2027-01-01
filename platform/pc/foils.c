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
#define ROOM 12288                 /* vertices: of several frames, for the GE reads them later */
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

/* ---- the textures of a card: 0 has always the letters of the name, white */
static void letters(const u32 *from, u32 *to)
{
    Plane *room_for = &work;
    float *v = *room_for, sorted;
    int x, y, n = 0;

    for (y = 0; y < NAME_H; y++)
        for (x = 0; x < NAME_W; x++)
            v[n++] = gray_of(from[name_at(x, y)]);
    while (n < N)
        v[n++] = -1;
    /* the usual light of the strip, by counting */
    {
        int count[256] = { 0 }, sum = 0, k = 0;

        for (n = 0; n < NAME_W * NAME_H; n++)
            count[byte_of(v[n])]++;
        while (k < 255 && (sum += count[k]) < NAME_W * NAME_H / 2)
            k++;
        sorted = (float)k;
    }
    for (y = 0; y < NAME_H; y++)
        for (x = 0; x < NAME_W; x++) {
            float d = gray_of(from[name_at(x, y)]) - sorted;

            to[name_at(x, y)] = rgba(255, 255, 255, ((d < 0 ? -d : d) - 42) * 5);
        }
}

static void bake(int skin, const u32 *from, u32 *tex)
{
    u32 *a = tex, *b = tex + 128 * 64, *c = b + 128 * 64;
    int x, y, i;

    memset(tex, 0, LAYERS * 128 * 64 * 4);
    letters(from, a);
    if (skin < HOST_SKIN_ULTIMATE)
        return;
    for (i = 0; i < N; i++)
        art[i] = from[art_at(i % W, i / W)];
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
            if (skin == HOST_SKIN_GHOST) {                            /* a: pale. b: its own colors with the lines, drawn over a by how much is to be seen */
                float pale = 204 + 46 * t, dark = 1 - 0.62f * line[i], m = 0.38f * pale;

                a[at] = rgba(pale + 3, pale, pale - 5, 255);
                b[at] = rgba((m + 0.62f * (70 + 0.74f * (r * 1.25f - 0.25f * gray[i]))) * dark, (m + 0.62f * (70 + 0.74f * (g * 1.25f - 0.25f * gray[i]))) * dark,
                             (m + 0.62f * (70 + 0.74f * (bl * 1.25f - 0.25f * gray[i]))) * (dark + 0.04f), 255);
            } else if (skin == HOST_SKIN_SECRET) {                    /* a: darker behind the figure. b, c: two sets of specks there */
                float k = 1 - 0.34f * back[i], s = next(), o = next();

                a[at] = rgba(r * k, g * k, bl * k, 255);
                b[at] = rgba(255, 255, 255, s < 0.24f ? 255 * back[i] * (0.35f + 0.65f * o) : 26 * back[i]);
                c[at] = rgba(255, 255, 255, s > 0.78f ? 255 * back[i] * (0.35f + 0.65f * o) : 26 * back[i]);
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

enum { C_BASE, C_RAINBOW, C_GHOST, C_SEEN, C_SPECKS, C_SPECKS2, C_METAL, C_NAME };

static u32 color(int what, int skin, u32 f, float x, float y)         /* x, y: 0 to 1 over the piece */
{
    static const u8 dull[HOST_SKINS][3] = { { 0 }, { 208, 215, 230 }, { 0 }, { 250, 204, 52 }, { 226, 184, 96 }, { 214, 222, 236 }, { 206, 220, 236 } };
    static const u8 bright[HOST_SKINS][3] = { { 0 }, { 255, 255, 255 }, { 0 }, { 255, 252, 214 }, { 255, 246, 214 }, { 255, 255, 255 }, { 200, 255, 246 } };
    float slant = x + 0.45f * y, turn = (float)(f % 600) / 600;

    switch (what) {
    case C_RAINBOW:
        return rainbow(slant * 0.8f - turn * 2, 0.1f, skin == HOST_SKIN_ULTRA ? 0.85f : 0.55f, 1);          /* without its alpha: it multiplies */
    case C_GHOST:
        return rainbow(y * 0.9f + 0.3f * x + sway(f, 840) * 0.6f, 0.8f, 1, 1);
    case C_SEEN:
        return rgba(255, 255, 255, 255 * (0.06f + 0.63f * sway(f, 420)));
    case C_SPECKS:
        return rainbow(slant * 0.7f + sway(f, 780) * 1.3f, 0.2f, 1, 0.35f + 0.65f * sway(f + (u32)(x * 120), 300));
    case C_SPECKS2:
        return rainbow(slant * 0.9f - sway(f, 660) * 1.1f + 0.3f, 0.45f, 1, 0.35f + 0.65f * sway(f + 150 + (u32)(y * 120), 300));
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
    int n;

    if (what == C_NAME) {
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
        bake(skin, whole, k->tex);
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
        add(&p[n++], t[1], HOST_FOIL_ADD, C_SPECKS, skin, frame, ax, ay);
        add(&p[n++], t[2], HOST_FOIL_ADD, C_SPECKS2, skin, frame, ax, ay);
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

int host_foil_small(int skin, unsigned int frame, int x, int y, int w, int h, const HostFoilVert **out)
{
    HostFoilVert *v = take(6 * 64);
    int n;

    if (skin <= 0 || skin >= HOST_SKINS || w > 96 || h > 96)
        return 0;
    n = piece(v, 0, 0, w, h, 0, 0, w, h, x, y, skin == HOST_SKIN_RARE ? C_METAL : C_RAINBOW, skin, frame);
    if (skin == HOST_SKIN_RARE) {                                    /* its strength in the color: HOST_FOIL_DODGE does not look at the alpha */
        int i;

        for (i = 0; i < n; i++) {
            u32 a = v[i].color >> 24;

            v[i].color = a | a << 8 | a << 16 | 0xFF000000u;
        }
    }
    room_at += n;
    *out = v;
    return n;
}

/* 64x64 with the whole card in it: the illustration from 5, 10 to 58, 48. Made again every few frames. */
const unsigned int *host_foil_medium(int id, int skin, const void *dxt, unsigned int frame)
{
    static u32 dots[64 * 64];
    u32 step = frame / 4;
    Kept *k;
    int fresh, x, y;

    if (skin <= 0 || skin >= HOST_SKINS)
        return 0;
    k = keep(medium, KEPT_MEDIUM, id, skin, dxt, sum_of(dxt, 2048), frame, sizeof dots + 4, &fresh);
    if (k == 0)
        return 0;
    if (!fresh && k->tex[64 * 64] == step)
        return k->tex;
    k->tex[64 * 64] = step;
    dxt1(dxt, 64, 64, dots);
    seed = 11;
    for (y = 0; y < 64; y++)
        for (x = 0; x < 64; x++) {
            u32 c = dots[y * 64 + x], l;
            float r = red(c), g = green(c), b = blue(c), fx = (float)(x - 5) / 54, fy = (float)(y - 10) / 39, a, s = next();

            if (x >= 5 && x < 59 && y >= 10 && y < 49) {
                l = color(skin == HOST_SKIN_RARE ? C_METAL : C_RAINBOW, skin, frame, fx, fy);
                a = (skin == HOST_SKIN_GHOST ? 0.3f : 0.8f) * (float)(l >> 24) / 255;
                if (skin == HOST_SKIN_SECRET)
                    a = s < 0.3f ? 1.6f : 0.15f;
                if (skin == HOST_SKIN_GHOST) {
                    float v = 0.45f + 0.35f * sway(frame, 420);

                    r = 228 + (r - 228) * v;
                    g = 228 + (g - 228) * v;
                    b = 226 + (b - 226) * v;
                }
                r += (r + 24) * a * red(l) / 255;
                g += (g + 24) * a * green(l) / 255;
                b += (b + 24) * a * blue(l) / 255;
            }
            k->tex[y * 64 + x] = rgba(r, g, b, 255);
        }
    return k->tex;
}
