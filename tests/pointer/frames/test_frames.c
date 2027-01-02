/* platform/pc/ge.c with a graphics card that only writes down what it is told (docs/features/F433): which frames are drawn and shown in fast-forward,
   that pictures for later use are always drawn, that the lists are read to their end, and a card that refuses a size. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "GL/glcorearb.h"
#include "host_sharp.h"

/* ---- what ge.c needs of the port */
static long long now;
static int speed = 1, shown, failed;
int host_speed(void) { return speed; }
long long host_now_us(void) { return now; }
int host_gfx_init(void) { return 1; }
void host_gfx_bind(void) { }
unsigned texmod_find() { return 0; }
unsigned texmod_clut_hash() { return 0; }
void texmod_dump_prepare() { }
void texmod_dump_commit() { }
extern int ge_rs;
void *sceGeEdramGetAddr(void);
int sceGeListEnQueue(const void *list, void *stall, int cbid, void *arg), sceDisplaySetFrameBuf(void *top, int bufw, int fmt, int sync);
int frame_unseen(long long now, long long last_shown, long long frame_time, int speed);

/* ---- the card: a picture is the number of the last frame drawn into it */
static struct { int alive, w, h, picture; } tex[200];
static int target_tex[200], target_alive[200], buffer_alive[200], names, bound_tex, bound[2], pending, most = 16384, limit = 1 << 30, refused, drawn[200], number_of_frame;
static int shown_picture, wrong_size;
GLenum glGetError(void) { int e = pending; pending = 0; return e; }
GLenum glCheckFramebufferStatus(GLenum t) { return GL_FRAMEBUFFER_COMPLETE; }
void glGetIntegerv(GLenum what, GLint *out) { *out = most; }
void glGetShaderiv(GLuint s, GLenum what, GLint *out) { *out = 1; }
void glGenTextures(GLsizei n, GLuint *out) { *out = ++names; tex[names].alive = 1; bound_tex = names; }
void glGenFramebuffers(GLsizei n, GLuint *out) { *out = ++names; target_alive[names] = 1; }
void glGenRenderbuffers(GLsizei n, GLuint *out) { *out = ++names; buffer_alive[names] = 1; }
static int used_texture, drawn_with, part_w, part_h;
void glBindTexture(GLenum t, GLuint id) { used_texture = id; }
void glTexSubImage2D(GLenum t, GLint l, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum b, const void *p) { part_w = w; part_h = h; }
/* a picture of 64 x 128 of the author, of which there is one three times as large */
static unsigned small_picture[64 * 128 + 4] __attribute__((aligned(16))), large_dots[4], large_one;
unsigned host_sharp_texture(const void *small, int w, int h, unsigned frame, HostSharpPut *put)
{
    if (small != small_picture || w != 64 || h != 128) return 0;
    return large_one = large_one ? large_one : put(0, large_dots, 153, 153, 252, 192, 384);
}
void glDeleteTextures(GLsizei n, const GLuint *in) { tex[*in].alive = 0; }
void glDeleteFramebuffers(GLsizei n, const GLuint *in) { target_alive[*in] = 0; }
void glDeleteRenderbuffers(GLsizei n, const GLuint *in) { buffer_alive[*in] = 0; }
void glTexImage2D(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum y, const void *p)
{
    tex[bound_tex].w = w;
    tex[bound_tex].h = h;
    if (w * h > limit) pending = GL_OUT_OF_MEMORY, refused++;
}
void glRenderbufferStorage(GLenum t, GLenum f, GLsizei w, GLsizei h) { }
void glFramebufferTexture2D(GLenum t, GLenum a, GLenum x, GLuint id, GLint l) { target_tex[bound[1]] = id; }
void glBindFramebuffer(GLenum t, GLuint f) { if (t != GL_DRAW_FRAMEBUFFER) bound[0] = f; if (t != GL_READ_FRAMEBUFFER) bound[1] = f; }
static float corner, corner_of_picture;                                   /* where the last thing drawn begins, and the last picture for later */
void glBufferData(GLenum t, long n, const void *p, GLenum u) { corner = *(const float *)p; }
void glDrawArrays(GLenum m, GLint first, GLsizei n) { int t = target_tex[bound[1]]; if (!tex[t].alive || !target_alive[bound[1]]) wrong_size++; drawn[t]++; drawn_with = used_texture; if (tex[t].w < 512) corner_of_picture = corner; tex[t].picture = number_of_frame; }
void glBlitFramebuffer(GLint a, GLint b, GLint c, GLint d, GLint e, GLint f, GLint g, GLint h, GLbitfield m, GLenum filter)
{
    int from = target_tex[bound[0]], to = target_tex[bound[1]];
    if (!tex[from].alive || c != tex[from].w || d != tex[from].h || g != tex[to].w || h != tex[to].h) wrong_size++;
    tex[to].picture = tex[from].picture;
}
void host_present(void) { shown++; shown_picture = tex[target_tex[bound[0]]].picture; }

static const char *test = "";
#define EQUAL(got, want) equal(got, want, #got, __LINE__)
static void equal(long long got, long long want, const char *what, int line) { if (got != want) failed++, printf("FAIL %s, line %d: %s is %lld, not %lld\n", test, line, what, got, want); }

/* ---- a game: each frame draws into the back buffer and, in some, a small picture for later; then the buffers change places */
static unsigned list[64], quad[64];
static long long draw_cost;                                              /* what this card needs for a frame */
static void frame(int with_picture, long long takes)
{
    static int back;
    char *edram = sceGeEdramGetAddr();
    unsigned address = (unsigned)(unsigned long)quad, *l = list;
    int before = 0, i;

    for (i = 0; i < 200; i++) before += drawn[i];
    number_of_frame++;
#define C(op, d) (*l++ = (unsigned)(op) << 24 | ((d) & 0xFFFFFF))
    C(0x10, address >> 24 << 16);                                       /* BASE */
    C(0x12, 1 << 23 | 7 << 2 | 3 << 7);                                 /* color 8888, float position, as they are */
    C(0x01, address);
    C(0xD4, 0); C(0xD5, 271 << 10 | 479);
    C(0x9C, back ? 0x88000 : 0); C(0x9D, 512);
    C(0x04, 6 << 16 | 2);
    C(0x04, 6 << 16 | 2);
    if (with_picture) {                                                 /* the third shape in the memory */
        C(0x9C, 0x180000); C(0x9D, 64);
        C(0x04, 6 << 16 | 2);
    }
    C(0x0F, 0); C(0x0C, 0);
    sceGeListEnQueue(list, 0, -1, 0);
    for (i = 0; i < 200; i++) before -= drawn[i];
    now += before && draw_cost > takes ? draw_cost : takes;
    sceDisplaySetFrameBuf(edram + (back ? 0x88000 : 0), 512, 3, 0);
    back = !back;
}
static int all_drawn(void) { int i, n = 0; for (i = 0; i < 200; i++) n += drawn[i]; return n; }

static void fast_forward(int how_fast, long long takes, int most_frames)
{
    int i, before = all_drawn(), shown_before = shown;
    long long begin = now;

    speed = how_fast;
    for (i = 0; i < 1200; i++) {
        int was = shown;
        frame(0, takes);
        if (shown != was) EQUAL(shown_picture, number_of_frame);          /* never an earlier one */
    }
    printf("%dx, %lld us a frame: %d of 1200 frames drawn, %.1f shown per second\n", speed, takes, (all_drawn() - before) / 2, (shown - shown_before) * 1e6 / (now - begin));
    if (how_fast == 1) EQUAL((all_drawn() - before) / 2 >= 1199, 1);           /* the one under way when the speed changes may be missing */
    else {
        double rate = (shown - shown_before) * 1e6 / (now - begin), frames = (15500 + takes - 1) / takes;
        if (!draw_cost) EQUAL(rate > 1e6 / (frames * takes) * 0.8 && rate < 66, 1);
        EQUAL((all_drawn() - before) / 2 <= most_frames, 1);
    }
}

int main(int argc, char **argv)
{
    int i;

    setenv("TAGFORCE_RENDER_SCALE", argc > 2 ? argv[2] : "4", 1);
    quad[1] = quad[5] = 0; quad[2] = 0x3F800000; quad[6] = quad[7] = 0x42C80000;
    memcpy(quad + 8, quad, 32); memcpy(quad + 16, quad, 32);
    quad[17] = 0x42200000;                                                /* the third one begins at x = 40 */
    if (!strcmp(argv[1], "speed")) {
        frame(0, 16667); frame(0, 16667);                                 /* both buffers were on the screen */
        test = "normal speed";
        fast_forward(1, 16667, 1200);
        test = "fast-forward";
        fast_forward(2, 8333, 610);
        fast_forward(4, 4167, 310);
        fast_forward(8, 2083, 170);
        fast_forward(4, 12000, 1200);                                     /* a slow computer */
        fast_forward(4, 30000, 1200);
        test = "a slow graphics card";
        draw_cost = 25000;
        now += 1000000;
        for (i = 1; i <= 4; i *= 4) {
            long long begin;
            int drawn_before;

            speed = i;
            for (int k = 0; k < 40; k++) frame(0, k > 20 && k < 26 ? 400000 : 16667 / i);     /* with a few slow frames */
            begin = now;
            drawn_before = all_drawn();
            for (int k = 0; k < 1000; k++) frame(0, 16667 / i);
            printf("%dx with 25 ms for a drawn frame: %.0f frames of the game per second, %d drawn\n", i, 1000 * 1e6 / (now - begin), (all_drawn() - drawn_before) / 2);
            EQUAL(1000 * 1e6 / (now - begin) > (i == 1 ? 39 : 100), 1);
        }
        draw_cost = 0;
        test = "after one slow frame";
        frame(0, 400000);
        fast_forward(4, 4167, 320);
        test = "back to normal";
        fast_forward(1, 16667, 1200);
        test = "one rule";
        EQUAL(frame_unseen(10000, 0, 4000, 4), 1);
        EQUAL(frame_unseen(10000, 0, 6000, 4), 0);
        EQUAL(frame_unseen(10000, 0, 4000, 1), 0);
    } else if (!strcmp(argv[1], "picture")) {
        int before, small;

        test = "pictures for later";
        frame(1, 16667); frame(1, 16667);
        for (small = 0, i = 1; i < 200; i++) if (tex[i].alive && tex[i].w == 64 * ge_rs) small = i;
        speed = 8;
        before = drawn[small];
        for (i = 0; i < 400; i++) {
            frame(1, 2083);
            EQUAL(tex[small].picture, number_of_frame);
            EQUAL(corner_of_picture > 0.2f && corner_of_picture < 0.3f, 1);   /* 40 of 64, from -1 to 1 */
        }
        EQUAL(drawn[small] - before, 400);
    } else if (!strcmp(argv[1], "all")) {
        test = "TAGFORCE_DRAW_ALL";
        setenv("TAGFORCE_DRAW_ALL", "1", 1);
        speed = 8;
        for (i = 0; i < 400; i++) frame(0, 2083);
        EQUAL(all_drawn(), 800);
    } else if (!strcmp(argv[1], "refuse")) {                              /* the card holds a buffer of this scale, from the second one on */
        int alive = 0, holds = atoi(argv[3]);

        test = "a size that is refused";
        frame(1, 16667);
        limit = 512 * 512 * holds * holds;
        frame(1, 16667);
        EQUAL(ge_rs, holds);
        EQUAL(refused > 0, 1);
        EQUAL(shown_picture, number_of_frame);
        for (i = 1; i < 200; i++) if (tex[i].alive) {
            alive++;
            EQUAL(tex[i].h, 512 * holds);
            EQUAL(tex[i].picture >= number_of_frame - 1, 1);              /* the first screen has kept its picture */
        }
        EQUAL(alive, 3);
        for (i = 0; i < 10; i++) frame(1, 16667);
        EQUAL(shown_picture, number_of_frame);
    } else if (!strcmp(argv[1], "largest")) {
        test = "the largest texture of the card";
        most = 1024;
        frame(0, 16667);
        EQUAL(ge_rs, 2);
        EQUAL(refused, 0);
    }
    else if (!strcmp(argv[1], "sharp")) {
        unsigned *l = list, at = (unsigned)(unsigned long)small_picture, address = (unsigned)(unsigned long)quad;

        test = "a large picture in the place of a small one";
        frame(0, 16667);
        for (i = 0; i < 2; i++) {
            l = list;
            at += i * 16;                                                 /* then another one, which has none */
            C(0x10, address >> 24 << 16); C(0x12, 1 << 23 | 3 | 7 << 2 | 3 << 7); C(0x01, address);
            C(0x9C, 0); C(0x9D, 512); C(0x1E, 1);
            C(0xA0, at); C(0xA8, at >> 24 << 16 | 64); C(0xB8, 7 << 8 | 6); C(0xC2, 0); C(0xC3, 3);
            C(0x04, 6 << 16 | 2); C(0x0F, 0); C(0x0C, 0);
            sceGeListEnQueue(list, 0, -1, 0);
            sceDisplaySetFrameBuf(sceGeEdramGetAddr(), 512, 3, 0);
            if (i == 0) { EQUAL(large_one != 0, 1); EQUAL(drawn_with, large_one); EQUAL(tex[large_one].w, 192); EQUAL(tex[large_one].h, 384); EQUAL(part_w, 153); EQUAL(part_h, 252); }
            else EQUAL(drawn_with != large_one && drawn_with != 0, 1);
        }
    }
    EQUAL(wrong_size, 0);
    return failed != 0;
}
