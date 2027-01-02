/* platform/pc/foils.c on a made-up picture. foils_test: the checks, a line for each that fails. foils_test show PICTURE FRAME: PICTURE is 108x154 RGB, one file of every skin
   is written beside it, as the GE would show it at that frame (to look at). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host_foils.h"
#include "host_skins.h"

typedef unsigned char u8;
typedef unsigned int u32;
static int failed, worn;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); failed++; } } while (0)

int host_skin_worn(unsigned short id) { return id == 4007 ? worn : 0; }
int host_card_original(int id) { return id == 7000 ? 4007 : id; }
void *__libc_malloc(size_t n) { void *p = malloc(n); return p ? memset(p, 0xA5, n) : 0; }

static int art_at(int x, int y) { return y < 60 ? y * 128 + x : x < 48 ? (y - 60) * 128 + 80 + x : (y - 40) * 128 + 32 + x; }
static int name_at(int x, int y) { return x < 48 ? (40 + y) * 128 + 80 + x : y < 8 ? (52 + y) * 128 + 32 + x : (52 + y) * 128 + x - 48; }

/* A block has the darkest and the lightest dot as its two colors. */
static void encode(const u32 *from, int w, int h, u8 *out)
{
    int bx, by, i;

    for (by = 0; by < h; by += 4)
        for (bx = 0; bx < w; bx += 4, out += 8) {
            int least = 1 << 20, most = -1, c[2];
            u32 a = 0, b = 0;

            for (i = 0; i < 16; i++) {
                u32 p = from[(by + i / 4) * w + bx + i % 4];
                int l = (p & 255) * 3 + (p >> 8 & 255) * 6 + (p >> 16 & 255);

                if (l < least) { least = l; a = p; }
                if (l > most) { most = l; b = p; }
            }
#define C565(p) (((p) & 255) >> 3 << 11 | ((p) >> 8 & 255) >> 2 << 5 | ((p) >> 16 & 255) >> 3)
            c[0] = C565(b); c[1] = C565(a);
            memset(out, 0, 4);
            for (i = 0; i < 16; i++) {
                u32 p = from[(by + i / 4) * w + bx + i % 4];
                int l = (p & 255) * 3 + (p >> 8 & 255) * 6 + (p >> 16 & 255), t = most > least ? (l - least) * 3 / (most - least) : 3;

                if (c[0] <= c[1]) { int x = c[0]; c[0] = c[1]; c[1] = x; t = 3 - t; }
                out[i / 4] |= (t == 3 ? 0 : t == 0 ? 1 : t == 2 ? 2 : 3) << i % 4 * 2;
            }
            out[4] = c[0]; out[5] = c[0] >> 8; out[6] = c[1]; out[7] = c[1] >> 8;
        }
}

static u8 gim[0x80 + 4096], small[2048];
static void put(int at, u32 v) { memcpy(gim + at, &v, 4); }
static void put16(int at, int v) { gim[at] = v; gim[at + 1] = v >> 8; }
static void make(const u32 *card)                          /* as gim() of game_cards.js; card: 108 x 154 */
{
    static u32 cut[128 * 64], half[64 * 64];
    int x, y;

    for (y = 0; y < 78; y++) for (x = 0; x < 78; x++) cut[art_at(x, y)] = card[(34 + y) * 108 + 15 + x];
    for (y = 0; y < 12; y++) for (x = 0; x < 96; x++) cut[name_at(x, y)] = card[(9 + y) * 108 + 8 + x];
    memset(gim, 0, sizeof gim);
    memcpy(gim, "MIG.00.1PSP", 11);
    put(0x10, 2); put(0x14, sizeof gim - 0x10); put(0x18, 0x10); put(0x1C, 0x10);
    put(0x20, 3); put(0x24, sizeof gim - 0x20); put(0x28, 0x10); put(0x2C, 0x10);
    put(0x30, 4); put(0x34, sizeof gim - 0x30); put(0x38, sizeof gim - 0x30); put(0x3C, 0x10);
    put16(0x40, 0x30); put16(0x44, 8); put16(0x48, 128); put16(0x4A, 64); put16(0x4C, 4); put16(0x4E, 16);
    put(0x58, 0x30); put(0x5C, 0x40); put(0x70, 0x40);
    encode(cut, 128, 64, gim + 0x80);
    for (y = 0; y < 64; y++) for (x = 0; x < 64; x++) half[y * 64 + x] = card[y * 154 / 64 * 108 + x * 108 / 64];
    encode(half, 64, 64, small);
}

/* ---- the GE: triangles of a pass over the card */
static float mix(float a, float b, float c, float u, float v) { return a + (b - a) * u + (c - a) * v; }
static void draw(float (*card)[3], const HostFoilPass *p)
{
    int t, x, y, k;

    for (t = 0; t + 2 < p->n; t += 3) {
        const HostFoilVert *a = p->v + t, *b = a + 1, *c = a + 2;
        float area = (float)((b->x - a->x) * (c->y - a->y) - (c->x - a->x) * (b->y - a->y));

        for (y = 0; y < 154; y++)
            for (x = 0; x < 108; x++) {
                float px = x + 0.5f, py = y + 0.5f, u = ((px - a->x) * (c->y - a->y) - (c->x - a->x) * (py - a->y)) / area, v = ((b->x - a->x) * (py - a->y) - (px - a->x) * (b->y - a->y)) / area, s[4];

                if (u < 0 || v < 0 || u + v >= 1) continue;
                for (k = 0; k < 4; k++) s[k] = mix(a->color >> 8 * k & 255, b->color >> 8 * k & 255, c->color >> 8 * k & 255, u, v) / 255;
                if (p->tex) {
                    int tu = (int)mix(a->u, b->u, c->u, u, v), tv = (int)mix(a->v, b->v, c->v, u, v);

                    for (k = 0; k < 4; k++) s[k] *= (p->tex[tv * p->w + tu] >> 8 * k & 255) / 255.0f;
                }
                for (k = 0; k < 3; k++) {
                    float *d = &card[y * 108 + x][k];

                    *d = p->blend == HOST_FOIL_OVER ? s[k] * s[3] + *d * (1 - s[3]) : p->blend == HOST_FOIL_ADD ? *d + s[k] * s[3] : *d + *d * s[k];
                    if (*d > 1) *d = 1;
                }
            }
    }
}

static u32 card[108 * 154];
static float seen[108 * 154][3], first[108 * 154][3];
static int paint(int skin, int frame)
{
    HostFoilPass p[HOST_FOIL_PASSES];
    int i, k, n = host_foil_big(4007, skin, gim, frame, 15, 34, 1, p);

    for (i = 0; i < 108 * 154; i++) for (k = 0; k < 3; k++) seen[i][k] = (card[i] >> 8 * k & 255) / 255.0f;
    for (i = 0; i < n; i++) draw(seen, &p[i]);
    return n;
}
static float mean(int x0, int y0, int w, int h)
{
    float s = 0;
    int x, y, k;

    for (y = y0; y < y0 + h; y++) for (x = x0; x < x0 + w; x++) for (k = 0; k < 3; k++) s += seen[y * 108 + x][k];
    return s / (w * h * 3);
}

static void checks(void)
{
    static const int passes[HOST_SKINS] = { 0, 1, 1, 2, 3, 5, 3 }, tiles[HOST_SKINS] = { 0, 1, 1, 1, 2, 2, 1 };
    HostFoilPass p[HOST_FOIL_PASSES];
    const HostFoilVert *v;
    const unsigned int *m;
    unsigned int dots[64 * 64];
    int i, k, s, x, y, n;
    float plain, before;

    for (y = 0; y < 154; y++)
        for (x = 0; x < 108; x++) {
            int figure = (x - 54) * (x - 54) + (y - 76) * (y - 76) < 500, letter = y >= 11 && y < 18 && x > 12 && x < 60 && x % 4 < 2;

            card[y * 108 + x] = 0xFF000000u | (letter ? 0x101010 : y >= 34 && y < 112 && x >= 15 && x < 93 ? (figure ? 0x2040C0 : 0xA06020) : 0x60A0D0);
        }
    make(card);
    CHECK(host_foil_big(4007, 0, gim, 0, 15, 34, 1, p) == 0);
    CHECK(host_foil_big(4007, HOST_SKINS, gim, 0, 15, 34, 1, p) == 0);
    CHECK(host_foil_big(4007, 3, 0, 0, 15, 34, 1, p) == 0);
    for (s = 1; s < HOST_SKINS; s++) {
        n = host_foil_big(4007, s, gim, 100, 200, 100, 1, p);
        CHECK(n == passes[s]);
        CHECK(host_foil_big(4007, s, gim, 100, 0, 0, 0, p) == passes[s] - (s != HOST_SKIN_SUPER) - (s == HOST_SKIN_SECRET));
        n = host_foil_big(4007, s, gim, 100, 200, 100, 1, p);
        for (i = 0; i < n; i++) {
            CHECK(p[i].n % 3 == 0 && p[i].n > 0);
            for (k = 0; k < p[i].n; k++) {
                v = &p[i].v[k];
                CHECK(v->u >= 0 && v->v >= 0 && (p[i].tex == 0 || (v->u <= p[i].w && v->v <= p[i].h)));
                CHECK(s == HOST_SKIN_SECRET ? v->x >= 185 && v->x <= 293 && v->y >= 66 && v->y <= 220 : v->x >= 193 && v->x <= 289 && v->y >= 75 && v->y <= 178);
            }
        }
    }
    paint(0, 0);
    plain = mean(15, 34, 78, 78);
    for (s = HOST_SKIN_SUPER; s < HOST_SKINS; s++) {                 /* the illustration changes, and from frame to frame; around it nothing */
        int other = 0, around = 0;

        paint(s, 10);
        memcpy(first, seen, sizeof seen);
        CHECK(mean(15, 34, 78, 78) != plain);
        paint(s, 130);
        for (y = 0; y < 154; y++) for (x = 0; x < 108; x++) {
            int art = y >= 34 && y < 112 && x >= 15 && x < 93, name = y >= 9 && y < 21 && x >= 8 && x < 104;

            if (memcmp(seen[y * 108 + x], first[y * 108 + x], 12) != 0) other += art;
            if (!art && !name) for (k = 0; k < 3; k++) around += seen[y * 108 + x][k] != (card[y * 108 + x] >> 8 * k & 255) / 255.0f;
        }
        CHECK(other > 1000);
        CHECK(s == HOST_SKIN_SECRET ? around > 1000 : around == 0);                 /* its frame glitters too */
    }
    paint(HOST_SKIN_SUPER, 0); before = mean(15, 34, 78, 78); CHECK(before > plain);
    paint(HOST_SKIN_ULTRA, 0); CHECK(mean(15, 34, 78, 78) > before);
    paint(HOST_SKIN_RARE, 0); CHECK(mean(15, 34, 78, 78) == plain);
    CHECK(seen[14 * 108 + 16][0] > 0.4f && seen[14 * 108 + 19][0] < 0.85f);          /* a letter is bright now, between them it is as before */
    { int kinds = 0, lit = 0, dark = 0, other = 0;                   /* the glitter of a Secret: beads that are lit and others that are not, all over the picture, in all colors, and not the same ones all the time */
      float out = 0; int on = 0, off = 0;
      static float was[108 * 154];

      float f = 0;

      paint(0, 0);
      for (y = 70; y < 84; y++) for (x = 48; x < 62; x++) for (k = 0; k < 3; k++) f += seen[y * 108 + x][k] * 0.5f / 196;
      for (i = 0; i < 1100; i += 100) {
        paint(HOST_SKIN_SECRET, i);
        for (y = 34; y < 112; y++) for (x = 15; x < 93; x++) {
            float *c = seen[y * 108 + x], more = c[0] + c[1] + c[2] - 0.5f * ((card[y * 108 + x] & 255) + (card[y * 108 + x] >> 8 & 255) + (card[y * 108 + x] >> 16 & 255)) / 255.0f;
            int figure = x >= 48 && x < 62 && y >= 70 && y < 84;

            if (figure) { on += more > f + 0.25f; off += more < f - 0.02f; }
            else if (x < 31 && y < 50) { out += more / 256; lit += more > 0.9f; dark += more < 0.3f; other += i > 0 && (more > 0.9f) != (was[y * 108 + x] > 0.9f); }
            was[y * 108 + x] = more;
            for (k = 0; k < 3; k++) if (c[k] > c[(k + 1) % 3] + 0.15f && c[k] > c[(k + 2) % 3] + 0.15f) kinds |= 1 << k;
        }
      }
      CHECK(kinds == 7); CHECK(lit > 200); CHECK(dark > 200); CHECK(other > 100); CHECK(seen[0][0] >= 0);
      CHECK(on > 200); CHECK(off > 300);            /* of 2156: the figure glitters as what is behind it, and is seen between the beads */
      (void)out; }
    { float least = 9, most = 0; for (i = 0; i < 420; i += 30) { paint(HOST_SKIN_GHOST, i); { float d = mean(50, 72, 8, 8); if (d < least) least = d; if (d > most) most = d; } } CHECK(least > 0.5f && most > least + 0.01f && most < least + 0.17f); }      /* always pale: its colors change a little, no more */
    /* the letters can be read: light ones with a dark rim, also when the strip has only the letters with their soft edges, black ones on a monster and white ones on a Spell */
    for (i = 0; i < 2; i++) {
        static u32 strip[128 * 64];
        static u8 lone[sizeof gim];

        memcpy(lone, gim, sizeof gim);
        for (k = 0; k < 128 * 64; k++) strip[k] = 0xFF808080u;
        for (y = 0; y < 12; y++) for (x = 0; x < 96; x++) { int d = x % 8; strip[name_at(x, y)] = y < 2 || y > 9 || d > 4 || d == 0 ? 0 : d == 1 || d == 4 ? 0xFF406080u : i ? 0xFFFFFFFFu : 0xFF000000u; }
        encode(strip, 128, 64, gim + 0x80);
        for (y = 0; y < 16; y++) for (x = 0; x < 32; x++) {          /* a block with nothing in it: the smaller color first, 3 says nothing */
            u8 *q = gim + 0x80 + (y * 32 + x) * 8;
            int c0 = q[4] | q[5] << 8, c1 = q[6] | q[7] << 8, t, none = 0;

            for (t = 0; t < 16; t++) none |= strip[(y * 4 + t / 4) * 128 + x * 4 + t % 4] == 0;
            if (!none) continue;
            { int least = 1 << 20, most = -1, lo = 0, hi = 0;
              for (t = 0; t < 16; t++) { u32 w = strip[(y * 4 + t / 4) * 128 + x * 4 + t % 4]; int l = w & 255; if (w == 0) continue; if (l < least) { least = l; lo = C565(w); } if (l > most) { most = l; hi = C565(w); } }
              c0 = lo < hi ? lo : hi; c1 = lo < hi ? hi : lo; memset(q, 0, 4); q[4] = c0; q[5] = c0 >> 8; q[6] = c1; q[7] = c1 >> 8;
              for (t = 0; t < 16; t++) { u32 w = strip[(y * 4 + t / 4) * 128 + x * 4 + t % 4]; q[t / 4] |= (w == 0 ? 3 : (int)C565(w) == c0 ? 0 : 1) << t % 4 * 2; } }
        }
        for (s = 1; s < HOST_SKINS; s++) {
            if (s == HOST_SKIN_SUPER) continue;
            paint(s, 40);
#define LIGHT(x, y) ((seen[(y) * 108 + (x)][0] + seen[(y) * 108 + (x)][1] + seen[(y) * 108 + (x)][2]) / 3)
            for (x = 16; x < 90; x += 8) CHECK(LIGHT(x + 2, 15) > 0.6f && LIGHT(x + 2, 15) > LIGHT(x + 4, 15) + 0.3f && LIGHT(x + 2, 15) > LIGHT(x + 1, 15) + 0.3f);
        }
        memcpy(gim, lone, sizeof gim);
    }
    for (i = 0; i < 40; i++) CHECK(host_foil_big(4100 + i, 1 + i % 6, gim, 500 + i, 15, 34, 1, p) > 0);      /* more cards than are kept */
    gim[0x44] = 5; CHECK(host_foil_big(4007, 3, gim, 0, 15, 34, 1, p) == 0);
    memset(gim + 0x10, 0xFF, 0x40); CHECK(host_foil_big(4007, 3, gim, 0, 15, 34, 1, p) == 0);

    CHECK(host_foil_medium(4007, 0, small, 0) == 0);
    for (s = 1; s < HOST_SKINS; s++) {
        static unsigned int was[64 * 64];

        m = host_foil_medium(4007, s, small, 1001);
        CHECK(m != 0 && m[0] >> 24 == 255);
        memcpy(was, m, sizeof was);
        CHECK(memcmp(was, host_foil_medium(4007, s, small, 1003), sizeof was) == 0);
        CHECK(memcmp(was, host_foil_medium(4007, s, small, 1100), sizeof was) != 0);
    }
    make(card);
    /* a medium picture changes where the big one does: nothing of its frame, and with the same colors */
    memcpy(dots, host_foil_medium(4007, HOST_SKIN_RARE, small, 0), sizeof dots);
    for (s = HOST_SKIN_SUPER; s < HOST_SKINS; s++) {
        float a[3] = { 0 }, b[3] = { 0 };

        m = host_foil_medium(4007, s, small, 2001);
        for (i = 0, y = 0; y < 64; y++) for (x = 0; x < 64; x++) i += (y < 14 || y >= 47 || x < 9 || x >= 55) && m[y * 64 + x] != dots[y * 64 + x] && y > 9;
        CHECK(i == 0);
        paint(s, 2001);
        for (y = 16; y < 45; y++) for (x = 11; x < 53; x++) for (k = 0; k < 3; k++) a[k] += (m[y * 64 + x] >> 8 * k & 255) / 255.0f / 1218;
        for (y = 38; y < 108; y++) for (x = 19; x < 89; x++) for (k = 0; k < 3; k++) b[k] += seen[y * 108 + x][k] / 4900;
        for (k = 0; k < 3; k++) CHECK(a[k] > b[k] - 0.08f && a[k] < b[k] + 0.08f);
    }
    for (s = 0; s <= HOST_SKINS; s++) {
        n = host_foil_small(s, 100, 5, 6, p);
        CHECK(n == (s < HOST_SKINS ? tiles[s] : 0));
        for (i = 0; i < n; i++) for (k = 0; k < p[i].n; k++) CHECK(p[i].tex == 0 && p[i].v[k].x >= 6 && p[i].v[k].x <= 26 && p[i].v[k].y >= 7 && p[i].v[k].y <= 29);
    }

    worn = HOST_SKIN_ULTRA;
    CHECK(host_foil_skin(4007) == HOST_SKIN_ULTRA && host_foil_skin(7000) == HOST_SKIN_ULTRA && host_foil_skin(4008) == 0 && host_foil_skin(0) == 0);
    host_foil_as = 0; CHECK(host_foil_skin(4007) == 0);
    host_foil_as = 6; CHECK(host_foil_skin(4008) == 6);
    host_foils = 0; CHECK(host_foil_skin(4008) == 0);
}

int main(int argc, char **argv)
{
    int s, i, k;

    if (argc > 3) {
        FILE *f = fopen(argv[2], "rb");

        for (i = 0; i < 108 * 154; i++) { int r = fgetc(f), g = fgetc(f), b = fgetc(f); card[i] = r | g << 8 | b << 16 | 0xFF000000u; }
        fclose(f);
        make(card);
        for (s = 0; s < HOST_SKINS; s++) {
            char name[512];

            paint(s, atoi(argv[3]));
            snprintf(name, sizeof name, "%s.%d", argv[2], s);
            f = fopen(name, "wb");
            for (i = 0; i < 108 * 154; i++) for (k = 0; k < 3; k++) fputc((int)(seen[i][k] * 255), f);
            fclose(f);
            snprintf(name, sizeof name, "%s.m%d", argv[2], s);
            f = fopen(name, "wb");
            if (s) { const unsigned int *m = host_foil_medium(4007, s, small, atoi(argv[3])); for (i = 0; i < 4096; i++) for (k = 0; k < 3; k++) fputc(m[i] >> 8 * k & 255, f); }
            fclose(f);
            snprintf(name, sizeof name, "%s.t%d", argv[2], s);
            f = fopen(name, "wb");
            if (s) {
                HostFoilPass p[HOST_FOIL_PASSES];
                int j, n = host_foil_small(s, atoi(argv[3]), 0, 0, p);

                for (i = 0; i < 108 * 154; i++) for (k = 0; k < 3; k++) { int x = i % 108, y = i / 108; seen[i][k] = x < 22 && y < 30 ? (card[(y * 154 / 30) * 108 + x * 108 / 22] >> 8 * k & 255) / 255.0f : 0; }
                for (j = 0; j < n; j++) draw(seen, &p[j]);
                for (i = 0; i < 660; i++) for (k = 0; k < 3; k++) fputc((int)(seen[i / 22 * 108 + i % 22][k] * 255), f);
            }
            fclose(f);
        }
        return 0;
    }
    checks();
    printf("%d failed\n", failed);
    return failed != 0;
}
