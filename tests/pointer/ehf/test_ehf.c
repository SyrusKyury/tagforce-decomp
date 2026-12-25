/* ehf_frame_box: the place of a part of an animation. The animation is made here, in the format that ehf.c reads. What the real ehf_draw
   sends to the graphics chip is the reference for the rectangles. */
#include "check.h"
#include "host_ehf.h"

void *ehf_draw(void *list, void *e, void *options);
int ehf_set_frame(void *e, unsigned int frame);
int ehf_set_anim(void *e, int target, int limit);
int ehf_get_frame_count(void *e);
int ehf_set_pos(void *e, short x, short y);
void *ehf_inst_init(float w, float h, void *f, void *e);

/* game.c: the rectangle of all that was drawn since it was cleared */
extern float drawn[4];
extern int meshes;
void drawn_clear(void);

/* ---- building an animation ---- */

static union { int w[8192]; float f[8192]; unsigned short h[16384]; } file;
static int end;                        /* in words */
static int chars;

static int word(int v) { file.w[end] = v; return end++; }
static void real(float v) { file.f[end++] = v; }

typedef struct Command { int chr, track, depth, clip, wait; } Command;

static void command(const Command *c)
{
    word(c->chr);
    word(c->track | c->depth << 16);
    word(c->clip | c->wait << 16);
}

/* A track with one place and scale, and an optional key with an alpha. */
static void track(float x, float y, float scale, int alpha)
{
    real(scale);
    real(0);
    real(0);
    real(scale);
    real(x);
    real(y);
    real(1);
    real(1);
    real(1);
    word((alpha >= 0 ? 8 : 0) | (alpha >= 0 ? 1 << 16 : 0));
    word(6);
    if (alpha >= 0) {
        file.h[end * 2] = 0;           /* key: frame 0, then the four factors, 0x7F = 1 */
        file.h[end * 2 + 1] = 0x7F7F;
        file.h[end * 2 + 2] = 0x7F | alpha << 8;
        end += 2;
    }
}

typedef struct Track { float x, y, scale; int alpha; } Track;

/* The table of tracks of a character: offsets from the table. */
static void tracks(const Track *t, int n)
{
    int table = end, i;

    end += n;
    for (i = 0; i < n; i++) {
        file.w[table + i] = (end - table) * 4;
        track(t[i].x, t[i].y, t[i].scale, t[i].alpha);
    }
}

static int character(void)
{
    end = (end + 3) & ~3;
    return (end - chars) / 4;
}

/* A rectangle from (0, 0) to (w, h) in twips, with the vertex format of `kind`. Returns its id. */
static int rectangle(int kind, int w, int h, const Track *t, int n)
{
    static const unsigned int formats[4] = { 0x102, 0x183, 0x11E, 0x122 | 1 << 18 };
    int id = character(), at = end, i, start;

    end += 9;
    file.w[at] = 0;
    file.f[at + 1] = 0;                /* offset, scale */
    file.f[at + 2] = 0;
    file.f[at + 3] = kind == 1 ? 1.0f / 32768.0f : 1.0f;
    file.w[at + 4] = (end - at) * 4;
    file.w[at + 5] = 6 * 4;
    word(0xFFFFFF);
    word(0xFF);
    word((int)formats[kind]);
    word(0);
    word(0);
    word(6 << 16 | 2);
    file.w[at + 6] = (end - at) * 4;
    start = end * 2;
    for (i = 0; i < 2; i++) {
        int x = i ? w : 0, y = i ? h : 0;

        switch (kind) {
        case 0:                        /* 16-bit texture and position: 10 bytes */
            start += 2;
            file.h[start++] = (unsigned short)x;
            file.h[start++] = (unsigned short)y;
            file.h[start++] = 0;
            break;
        case 1: {                      /* floats: 20 bytes */
            float *v = &file.f[start / 2];

            v[0] = v[1] = v[4] = 0;
            v[2] = (float)x;
            v[3] = (float)y;
            start += 10;
            break;
        }
        case 2:                        /* 16-bit texture, 32-bit color, 16-bit position: 16 bytes */
            file.h[start] = file.h[start + 1] = file.h[start + 2] = file.h[start + 3] = 0;
            file.h[start + 4] = (unsigned short)x;
            file.h[start + 5] = (unsigned short)y;
            file.h[start + 6] = file.h[start + 7] = 0;
            start += 8;
            break;
        default:                       /* 8-bit normals and two morph steps: 2 x 14 bytes */
            file.h[start] = file.h[start + 1] = file.h[start + 2] = file.h[start + 3] = 0;
            file.h[start + 4] = (unsigned short)x;
            file.h[start + 5] = (unsigned short)y;
            file.h[start + 6] = 0;
            for (x = 7; x < 14; x++)
                file.h[start + x] = 30000;     /* the second step is somewhere else */
            start += 14;
            break;
        }
    }
    end = (start + 1) / 2;
    file.w[at + 8] = (end - at) * 4;
    tracks(t, n);
    return id;
}

/* A sprite with a timeline of its own. */
static int sprite(int frames, const Command *c, int n, const Track *t, int nt)
{
    int id = character(), at = end, i;

    end += 7;
    file.w[at] = 3;
    file.w[at + 1] = frames;
    file.w[at + 2] = (end - at) * 4;
    file.w[at + 3] = n * 12;
    file.w[at + 6] = 0;
    for (i = 0; i < n; i++)
        command(&c[i]);
    file.w[at + 4] = (end - at) * 4;
    tracks(t, nt);
    return id;
}

static void begin(void)
{
    int i;

    for (i = 0; i < 8192; i++)
        file.w[i] = 0;
    file.w[0] = 0x1A464845;
    end = 16;
    file.w[4] = end * 4;               /* movie: 40 frames, 480 x 272 */
    word(40);
    word(0);
    word(30);
    word(0);
    word(0);
    word(9600);
    word(0);
    word(5440);
    file.w[6] = end * 4;               /* the instance and its clips */
    file.w[7] = 0x50 + 40 * 0x28;
    end += file.w[7] / 4;
    end = (end + 3) & ~3;
    chars = end;
    file.w[10] = end * 4;
}

static void finish(const Command *c, int n)
{
    int i;

    file.w[8] = end * 4;
    file.w[9] = n * 12;
    for (i = 0; i < n; i++)
        command(&c[i]);
    ehf_inst_init(-1.0f, -1.0f, &file, 0);
}

/* ---- tests ---- */

static int options[40];

/* What the player shows at a frame, from the real drawing. */
static void look(int frame)
{
    ehf_set_anim(&file, 0, 40);
    ehf_set_frame(&file, frame);
    drawn_clear();
    options[0] = file.w[file.w[6] / 4 + 7];    /* the tick already drawn: the time stands still */
    ehf_draw(options, &file, options);
}

static void near(int got, float want) { CHECK(got >= (int)want - 1 && got <= (int)want + 1); }

static void same_box(const int *box)
{
    near(box[0], drawn[0]);
    near(box[1], drawn[1]);
    near(box[0] + box[2], drawn[2]);
    near(box[1] + box[3], drawn[3]);
}

/* A board and three keys. Key k is lit at frame 10 k + 1; the light of a key is in a sprite that grows for a while. */
static void keypad(int kind)
{
    static const Track one[1] = { { 0, 0, 1, -1 } };
    Track place[3], glow[2] = { { 100, 60, 1, -1 }, { 100, 60, 2, -1 } };
    Command c[16];
    int board, light, group, k, n = 0, box[4];
    const Command inner[2] = { { 0, 0, 1, 0, 3 }, { 0, 1, 1, 0, 0 } };
    Command timeline[2];

    test_case(kind == 0 ? "buttons, 16-bit" : kind == 1 ? "buttons, floats" : kind == 2 ? "buttons, with colors" : "buttons, morphing");
    begin();
    board = rectangle(kind, 9000, 5000, one, 1);
    light = rectangle(kind, 400, 300, glow, 2);
    timeline[0] = inner[0];
    timeline[1] = inner[1];
    timeline[0].chr = timeline[1].chr = light;
    for (k = 0; k < 3; k++) {
        place[k].x = 1000.0f + 2000.0f * k;
        place[k].y = 2000.0f;
        place[k].scale = 1;
        place[k].alpha = -1;
    }
    group = sprite(8, timeline, 2, place, 3);
    c[n].chr = board;
    c[n].track = c[n].clip = 0;
    c[n].depth = 1;
    c[n++].wait = 1;
    for (k = 0; k < 3; k++) {
        Command on = { 0, 0, 5, 0, 6 }, off = { -1, 0, 5, 0, 4 };

        on.chr = group;
        on.track = k;
        if (k == 2)
            off.wait = 0;
        c[n++] = on;
        c[n++] = off;
    }
    finish(c, n);

    for (k = 0; k < 3; k++) {
        EQUAL(ehf_frame_box(&file, 10 * k + 1, 0, box), 1);
        /* the key alone: 20 pixels x 15 at its place */
        CHECK(box[0] == 55 + 100 * k && box[1] == 103 && box[2] >= 20 && box[2] <= 21 && box[3] >= 15 && box[3] <= 17);
        /* grown to twice the size after three frames */
        EQUAL(ehf_frame_box(&file, 10 * k + 5, 0, box), 1);
        CHECK(box[2] >= 40 && box[2] <= 42);
    }
    /* everything, against the real drawing */
    look(11);
    EQUAL(meshes, 2);
    EQUAL(ehf_frame_box(&file, 11, -1, box), 1);
    same_box(box);
    /* one key against another */
    EQUAL(ehf_frame_box(&file, 21, 11, box), 1);
    EQUAL(box[0], 255);
    /* nothing different, and frames that do not exist */
    box[0] = -7;
    EQUAL(ehf_frame_box(&file, 9, 0, box), 0);
    EQUAL(ehf_frame_box(&file, 5, 5, box), 0);
    EQUAL(ehf_frame_box(&file, 40, 0, box), 0);
    EQUAL(ehf_frame_box(&file, -1, 0, box), 0);
    EQUAL(ehf_frame_box(&file, 1, 40, box), 0);
    EQUAL(ehf_frame_box(0, 1, 0, box), 0);
    EQUAL(box[0], -7);
    /* moved on the screen */
    ehf_set_pos(&file, 30, -200);
    EQUAL(ehf_frame_box(&file, 1, 0, box), 1);
    CHECK(box[0] == 85 && box[1] < -90);
    look(1);
    EQUAL(ehf_frame_box(&file, 1, -1, box), 1);
    same_box(box);
    ehf_set_pos(&file, 0, 0);
}

/* A lamp that grows on its own in every ten frames, and three keys that light up in the same rhythm. */
static void lamp(void)
{
    static const Track glow[2] = { { 0, 0, 1, -1 }, { 0, 0, 2, -1 } };
    static const Track place[4] = { { 1000, 4000, 1, -1 }, { 3000, 1000, 1, -1 }, { 5000, 1000, 1, -1 }, { 7000, 1000, 1, -1 } };
    Command blink[2] = { { 0, 0, 1, 0, 3 }, { 0, 1, 1, 0, 0 } }, c[7];
    int k, id, inner, bases[3], box[4];

    test_case("a part that moves on its own");
    begin();
    id = rectangle(0, 400, 300, glow, 2);
    blink[0].chr = blink[1].chr = id;
    inner = sprite(10, blink, 2, place, 1);
    id = rectangle(0, 600, 600, place, 4);
    c[0].chr = inner;
    c[0].track = c[0].clip = 0;
    c[0].depth = 1;
    c[0].wait = 4;
    for (k = 0; k < 3; k++) {
        c[2 * k + 1].chr = id;
        c[2 * k + 1].track = k + 1;
        c[2 * k + 2].chr = -1;
        c[2 * k + 2].track = 0;
        c[2 * k + 1].depth = c[2 * k + 2].depth = 5;
        c[2 * k + 1].clip = c[2 * k + 2].clip = 0;
        c[2 * k + 1].wait = 5;
        c[2 * k + 2].wait = k < 2 ? 5 : 0;
    }
    finish(c, 7);
    for (k = 0; k < 3; k++) {
        bases[0] = 10 * k;
        bases[1] = 10 * ((k + 1) % 3) + 5;
        bases[2] = 10 * ((k + 2) % 3) + 5;
        EQUAL(ehf_frame_box(&file, 10 * k + 5, bases[0], box), 1);
        EQUAL(box[0], 50);                          /* with the lamp */
        EQUAL(ehf_frame_own_box(&file, 10 * k + 5, bases, 3, box), 1);
        CHECK(box[0] == 150 + 100 * k && box[1] == 50 && box[2] >= 30 && box[2] <= 31 && box[3] >= 30 && box[3] <= 31);
    }
    bases[1] = 40;
    EQUAL(ehf_frame_own_box(&file, 5, bases, 3, box), 0);
    bases[1] = -1;
    EQUAL(ehf_frame_own_box(&file, 5, bases, 3, box), 0);
}

static void hidden(void)
{
    static const Track see[4] = { { 0, 0, 1, -1 }, { 2000, 2000, 1, 0 }, { 4000, 2000, 1, 0x40 }, { 6000, 2000, 1, -1 } };
    int id, box[4];
    Command c[4] = { { 0, 0, 1, 0, 1 }, { 0, 1, 2, 0, 1 }, { 0, 2, 4, 0, 1 }, { 0, 3, 6, 9, 0 } };

    test_case("invisible parts and masks");
    begin();
    id = rectangle(0, 400, 400, see, 4);
    c[0].chr = c[1].chr = c[2].chr = c[3].chr = id;
    finish(c, 4);
    EQUAL(ehf_frame_box(&file, 1, 0, box), 0);         /* alpha 0 */
    EQUAL(ehf_frame_box(&file, 2, 1, box), 1);         /* half transparent */
    EQUAL(box[0], 200);
    EQUAL(ehf_frame_box(&file, 3, 2, box), 0);         /* a mask */
}

/* The animation does not notice. */
static void untouched(void)
{
    static const Track one[1] = { { 0, 0, 1, -1 } };
    static int before[sizeof(file) / 4];
    int id, i, frame, box[4], changed;
    Command c[2] = { { 0, 0, 1, 0, 5 }, { 0, 0, 2, 0, 0 } };

    test_case("the animation goes on where it was");
    begin();
    id = rectangle(0, 400, 400, one, 1);
    c[0].chr = c[1].chr = id;
    finish(c, 2);
    for (frame = 0; frame < 30; frame += 7) {
        ehf_set_anim(&file, frame / 2, 35);
        ehf_set_frame(&file, frame);
        EQUAL(ehf_get_frame_count(&file), frame);
        file.w[file.w[6] / 4 + 3] = 1;                  /* one tick left in this frame */
        for (i = 0; i < 8192; i++)
            before[i] = file.w[i];
        ehf_frame_box(&file, 20, 3, box);
        for (i = 0, changed = 0; i < 8192; i++)
            changed += before[i] != file.w[i];
        EQUAL(changed, 0);
    }
}

static void crowded(void)
{
    static Track place[1] = { { 0, 0, 1, -1 } };
    static Command inner[30];
    int id, group, all, i, box[4];
    Command c[1] = { { 0, 0, 1, 0, 0 } };

    /* 520 meshes would need as many clips; a shape with many meshes is cheaper: the same mesh table read 520 times */
    test_case("too many parts");
    begin();
    id = rectangle(0, 400, 400, place, 1);
    (void)inner;
    (void)group;
    (void)all;
    i = chars + id * 4;
    /* a mesh table of 520 entries behind the rest */
    end = (end + 3) & ~3;
    {
        int k, w, table = end;

        for (k = 0; k < 520; k++) {
            for (w = 0; w < 6; w++)
                word(file.w[i + file.w[i + 4] / 4 + w]);
        }
        file.w[i + 4] = (table - i) * 4;
        file.w[i + 5] = 520 * 24;
    }
    c[0].chr = id;
    finish(c, 1);
    EQUAL(ehf_frame_box(&file, 1, -1, box), 0);
    file.w[i + 5] = 512 * 24;
    EQUAL(ehf_frame_box(&file, 1, -1, box), 1);
}

void suite(void)
{
    int kind;

    for (kind = 0; kind < 4; kind++)
        keypad(kind);
    lamp();
    hidden();
    untouched();
    crowded();
}
