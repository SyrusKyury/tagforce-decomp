/* T01: the four text windows of the game (exploration, shop, duel lessons, deck lessons). They are copies of one another with the same layout. */
#include "check.h"
#include "host_pointer.h"

#define CANCEL 0x2000
#define ACCEPT 0x4000

typedef struct Window {
    const char *name;
    int *w;                            /* the structure, as words */
    void (*init)(void *heap, int x, int width, int size, int input, int style);
    void (*set)(unsigned short *text, int title);
    int (*update)(void);
} Window;

/* places in the structure, the same in all four headers */
enum { STATE = 0, INPUT = 0xEC / 4, PAGE = 0x144 / 4, ALL = 0x148 / 4, DONE = 0x14C / 4, FULL = 0x150 / 4, LOCK = 0x164 / 4 };

extern int field_msg[], shop_msg[], tut_tb[], dt_tb[];
void fmsg_init(void *, int, int, int, int, int);
void fmsg_set_text(unsigned short *, int);
int fmsg_update(void);
void shop_msgwin_init(void *, int, int, int, int, int);
void shop_msg_set(unsigned short *, int);
int shop_msgwin_update(void);
void tut_text_init(void *, int, int, int, int, int);
void tut_text_set(unsigned short *, int);
int tut_text_update(void);
void dt_text_init(void *, int, int, int, int, int);
void dt_text_set(unsigned short *, int);
int dt_text_update(void);

static const Window windows[4] = {
    { "T01 exploration", field_msg, fmsg_init, fmsg_set_text, fmsg_update },
    { "T01 shop", shop_msg, shop_msgwin_init, shop_msg_set, shop_msgwin_update },
    { "T01 duel lessons", tut_tb, tut_text_init, tut_text_set, tut_text_update },
    { "T01 deck lessons", dt_tb, dt_text_init, dt_text_set, dt_text_update },
};
static unsigned int pad[20], frame = 1, now;
static int beeps;
static unsigned short message[61];     /* two pages of three lines of ten characters */

unsigned int *pad_get(void) { return pad; }
unsigned short region_pick_value(int cancel) { return cancel ? CANCEL : ACCEPT; }
unsigned int *gfx_get_state(void) { return &frame; }
int region_get(void) { return 1; }
unsigned int cfg_get_byte0_bits4_5(void) { return 0; }
int sysflag_test(unsigned int bit) { (void)bit; return 0; }
void se_play(int id) { (void)id; beeps++; }
void vec2_lerp(float *out, const float *a, const float *b, float t) { out[0] = a[0] + t * (b[0] - a[0]); out[1] = a[1] + t * (b[1] - a[1]); }
int wcslen(const unsigned short *s) { int n = 0; while (s[n]) n++; return n; }
void menu_init(void *m, void *heap) { (void)m; (void)heap; }
int menu_add_item(void *m, void *d) { (void)m; (void)d; return 0; }
void menu_item_rect(void *m, void *d, int *x, int *y, int *w, int *h) { (void)m; (void)d; *x = 10; *y = 200; *w = 400; *h = 60; }
int font_get_flags(void) { return 0; }
int font_get_flag8000(void) { return 0; }
void font_set_flags(int v) { (void)v; }
void font_set_flag1(int v) { (void)v; }
void font_set_flag2(int v) { (void)v; }
void font_set_flag4(int v) { (void)v; }
void font_set_flag8(int v) { (void)v; }
void font_set_flag8000(int v) { (void)v; }
void font_set_color(unsigned int v) { (void)v; }
void font_set_line_extra(int v) { (void)v; }
void font_set_size(int w, int h) { (void)w; (void)h; }
int font_line_height(void) { return 14 << 6; }
int font_measure_text(const unsigned short *t) { (void)t; return 300 << 6; }
int font_draw_wtext_ex(int x, int y, int w, int h, const unsigned short *t, int n)
{
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)n;
    return wcslen(t) <= 10 ? wcslen(t) + 1 : 10;
}

static int step(const Window *t)
{
    host_pointer_begin_frame(0, CANCEL, now += 1000);
    return t->update();
}

static int click(const Window *t)
{
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    return step(t);
}

static void open(const Window *t, int input)
{
    int i;

    t->init(0, 20, 440, 14, input, 0);
    t->set(message, 0);
    for (i = 0; i < 100 && t->w[STATE] != 2; i++)
        step(t);
    EQUAL(t->w[STATE], 2);
}

static void one_window(const Window *t)
{
    int i;

    test_case(t->name);
    host_pointer_post_move(5, 5, 480, 272);
    open(t, 1);
    /* the first click only completes the page */
    click(t);
    CHECK(t->w[FULL] && t->w[PAGE] == 0 && !t->w[ALL] && !t->w[DONE]);
    /* waiting does nothing */
    for (i = 0; i < 5; i++)
        step(t);
    CHECK(t->w[FULL] && t->w[PAGE] == 0);
    beeps = 0;
    /* the next one only turns it */
    click(t);
    CHECK(!t->w[FULL] && t->w[PAGE] == 1 && !t->w[ALL]);
    EQUAL(beeps, 1);
    click(t);
    CHECK(t->w[ALL] && !t->w[DONE]);
    EQUAL(click(t), 1);
    CHECK(t->w[DONE]);
    /* a closed text leaves the click to the choices */
    click(t);
    CHECK(host_pointer_take(HOST_POINTER_LEFT));

    /* locked, or without input */
    for (i = 0; i < 2; i++) {
        open(t, i);
        t->w[LOCK] = i;
        click(t);
        CHECK(!t->w[FULL] && t->w[PAGE] == 0);
        CHECK(host_pointer_take(HOST_POINTER_LEFT));
    }
    /* while the window slides in */
    t->init(0, 20, 440, 14, 1, 0);
    t->set(message, 0);
    click(t);
    CHECK(t->w[STATE] == 1 && host_pointer_take(HOST_POINTER_LEFT));
    /* outside the picture, and with the right button */
    open(t, 1);
    host_pointer_post_move(5, 5, 1000, 272);
    click(t);
    CHECK(!t->w[FULL]);
    host_pointer_post_move(5, 5, 480, 272);
    host_pointer_post_button(HOST_POINTER_RIGHT, 1);
    host_pointer_post_button(HOST_POINTER_RIGHT, 0);
    step(t);
    CHECK(!t->w[FULL]);
    /* the pad works as before */
    pad[1] = ACCEPT;
    step(t);
    pad[1] = 0;
    CHECK(t->w[FULL] && t->w[PAGE] == 0);
}

void suite(void)
{
    int i;

    for (i = 0; i < 60; i++)
        message[i] = 'a' + i % 26;
    for (i = 0; i < 4; i++)
        one_window(&windows[i]);
}
