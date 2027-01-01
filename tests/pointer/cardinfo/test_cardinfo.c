/* The mouse in the card viewer. The places to click are those that cardinfo_draw draws. */
#include "check.h"
#include "ehsys.h"
#include "host_pointer.h"
#include "host_skins.h"

#define CANCEL 0x2000

/* The variables of the viewer follow one another, and cardinfo_open clears them at once. */
__asm__(".bss\n.balign 16\nviewer: .skip 0x50\n"
        ".globl cardinfo_card_id\n.set cardinfo_card_id, viewer + 0\n"
        ".globl cardinfo_flags\n.set cardinfo_flags, viewer + 2\n"
        ".globl cardinfo_window_gim\n.set cardinfo_window_gim, viewer + 4\n"
        ".globl cardinfo_bg_gim\n.set cardinfo_bg_gim, viewer + 8\n"
        ".globl cardinfo_list_gim\n.set cardinfo_list_gim, viewer + 12\n"
        ".globl cardinfo_text_pack\n.set cardinfo_text_pack, viewer + 16\n"
        ".globl cardinfo_index\n.set cardinfo_index, viewer + 20\n"
        ".globl cardinfo_entry\n.set cardinfo_entry, viewer + 24\n"
        ".globl cardinfo_view_state\n.set cardinfo_view_state, viewer + 32\n"
        ".globl cardinfo_tab\n.set cardinfo_tab, viewer + 34\n"
        ".globl cardinfo_n_pict\n.set cardinfo_n_pict, viewer + 36\n"
        ".globl cardinfo_scroll\n.set cardinfo_scroll, viewer + 40\n"
        ".globl cardinfo_scroll_max\n.set cardinfo_scroll_max, viewer + 44\n"
        ".globl cardinfo_layer\n.set cardinfo_layer, viewer + 48\n"
        ".globl cardinfo_panel\n.set cardinfo_panel, viewer + 52\n"
        ".text");
extern unsigned short cardinfo_view_state, cardinfo_tab;
extern unsigned int cardinfo_scroll, cardinfo_scroll_max;
int cardinfo_open(int id, void *window, void *background);
int cardinfo_update(void);
void cardinfo_draw(void);
void cardinfo_set_lists(void *gim, unsigned int *text, unsigned short *index);
int cardinfo_has_alt_pict(void);

static PadState pad;
static unsigned int now, frame[2] = { 8, 32 }, list[64];
static int picture, lines = 0x9000, closing;
static int hint_y[4], hints, icon_x[4], icons, arrow_y[4], arrows, bar_y, bar_h;

PadState *pad_get(void) { return &pad; }
unsigned short region_pick_value(int cancel) { return cancel ? CANCEL : 0x4000; }
unsigned int *gfx_get_state(void) { return frame; }
void se_play(int id) { (void)id; }
void fade_start(int a, unsigned int b, int c) { (void)a; (void)b; (void)c; }
void fade_start_in(int a, unsigned int b, int c) { (void)a; (void)b; (void)c; closing++; }
int fade_is_done(void) { return 1; }
int inv_get_bit3(int id) { (void)id; return 1; }
int card_get_samepict(int id) { (void)id; return 3; }
int inv_get_hi(int id) { (void)id; return picture; }
void inv_set_hi(int id, int v) { (void)id; picture = v; }
/* the skins it has, a bit for each, and the one it wears: src/BOOT/inv.c */
static int skins = 1, worn;
int host_skin_worn(unsigned short id) { (void)id; return worn; }
void host_skin_wear(unsigned short id, int skin) { (void)id; worn = skin; }
int host_skin_next(unsigned short id, int skin, int step) { (void)id; do skin = (skin + step + 7) % 7; while (!(skins >> skin & 1)); return skin; }
int font_wtext_lines(int w, const unsigned short *t) { (void)w; (void)t; return lines; }
unsigned short *card_get_desc(int id) { static unsigned short none[1]; (void)id; return none; }
int card_has_genre_bit(int id, int bit) { (void)id; (void)bit; return 0; }
int font_get_flags(void) { return 0; }
void font_set_flags(int v) { (void)v; }
void font_set_flag1(int v) { (void)v; }
void font_set_flag4(int v) { (void)v; }
void font_set_flag8(int v) { (void)v; }
void font_set_flag4000(int v) { (void)v; }
void font_set_flag8000(int v) { (void)v; }
void font_set_size(int a, int b) { (void)a; (void)b; }
void font_set_color(unsigned int c) { (void)c; }
void font_set_line_extra(int v) { (void)v; }
int cfg_get_language(void) { return 1; }
/* drawing: only the parts that can be clicked are kept */
void *dl_select_layer(int a, unsigned int *b) { (void)a; (void)b; return list; }
void dl_set_list(void *l) { (void)l; }
void *dl_clear_color(void *l, unsigned int c) { (void)c; return l; }
void *dl_clear_depth(void *l, int z) { (void)z; return l; }
void *dl_clear_stencil(void *l, int s) { (void)s; return l; }
void *dl_clear(void *l, int f) { (void)f; return l; }
void *dl_enable(void *l, int s) { (void)s; return l; }
void *dl_disable(void *l, int s) { (void)s; return l; }
void *dl_tex_func(void *l, int a, int b) { (void)a; (void)b; return l; }
void *dl_set_tex_filter(void *l, int a, int b) { (void)a; (void)b; return l; }
void *dl_blend_func(void *l, int a, int b, int c, unsigned int d, unsigned int e) { (void)a; (void)b; (void)c; (void)d; (void)e; return l; }
void *dl_tex_mode(void *l, int a, int b, int c, int d) { (void)a; (void)b; (void)c; (void)d; return l; }
void *dl_ambient_color(void *l, unsigned int c) { (void)c; return l; }
void *dl_scissor(void *l, int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; return l; }
void *draw_set_offsets(void *l, int a, int b, int w, int h) { (void)a; (void)b; (void)w; (void)h; return l; }
void *gim_set_texture(void *l, void *g) { (void)g; return l; }
void *draw_sprite(void *l, int x, int y, int z, int u, int v, int a, int b)
{
    (void)z;
    (void)a;
    (void)b;
    if (u == 0x41)
        icon_x[icons++] = x;
    if (v == 0x73 && (u == 0x11 || u == 0x19) && !(hints && hint_y[hints - 1] == y - 3))   /* the arrows of a hint box */
        hint_y[hints++] = y - 3;
    return l;
}
void *ehp_find(void *a, const char *b, int c) { (void)a; (void)b; (void)c; return 0; }
unsigned char *syspack_get(void) { return 0; }
int ceil_to_int(float f) { return (int)f; }
unsigned short *sysmsg_get(int i) { static unsigned short text[64][2]; return text[i]; }
void *card_panel_draw(void *l, int x, int y, unsigned int *p) { (void)x; (void)y; (void)p; return l; }
int card_is_monster(int id) { (void)id; return 0; }
int card_get_attribute(int id) { (void)id; return 0; }
int card_attribute_to_group(int id) { (void)id; return 0; }
int card_get_type_class(int id) { (void)id; return 0; }
int card_get_prop5_hi(int id) { (void)id; return 0; }
void *card_draw_frame_special(void *l, int x, int y, int a) { (void)x; (void)y; (void)a; return l; }
void *cardlist_draw_icon(void *l, int x, int y, int a, int b) { (void)x; (void)y; (void)a; (void)b; return l; }
void *cardlist_draw_scrollbar(void *l, int x, int y, int h, int p, int s) { (void)p; (void)s; EQUAL(x, 0x1D0); bar_y = y; bar_h = h; return l; }
void *cardlist_draw_arrow(void *l, int x, int y, int d, unsigned int a, int b, int c, unsigned int e)
{
    (void)d;
    (void)a;
    (void)b;
    (void)c;
    (void)e;
    EQUAL(x, 0x1D0);
    arrow_y[arrows++] = y;
    return l;
}
unsigned short *card_get_name(int id) { (void)id; return sysmsg_get(0); }
unsigned short *card_info_fill(int id) { (void)id; return sysmsg_get(0); }
static int rarity_x, rarity_y;                             /* where the line that begins with "Rarity" ends and stands, 0: it is not there */
int font_draw_wtext(int a, int b, int c, const unsigned short *t) { (void)c; if (t != 0 && t[0] == 'R' && t[1] == 'a' && t[2] == 'r') { rarity_x = (a + 640) >> 6; rarity_y = b >> 6; } return 0; }
int font_draw_text(int a, int b, int c, const unsigned short *t) { (void)a; (void)b; (void)c; (void)t; return 0; }
int font_draw_wtext_ex(int a, int b, int c, int d, const unsigned short *t, int n) { (void)a; (void)b; (void)c; (void)d; (void)t; (void)n; return 0; }
int font_line_height(void) { return 640; }
int font_measure_wtext(int a, const unsigned short *t) { (void)a; (void)t; return 10; }
int font_measure_text(const unsigned short *t) { (void)t; return 640; }
void font_text_set(void *l) { (void)l; }
void *font_text_clear(void) { return list; }

static int step(void)
{
    pad.b.analog_y = 0x80;
    pad.b.trig = host_pointer_begin_frame(0, CANCEL, now += 1000);
    return cardinfo_update();
}

static void click(int x, int y)
{
    host_pointer_post_move(x, y, 480, 272);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    step();
    CHECK(!host_pointer_take(HOST_POINTER_LEFT));      /* nothing for the screen behind */
}

static void open(int with_lists, int with_pictures)
{
    static unsigned short index[1];
    static unsigned int text[3];

    host_pointer_post_move(300, 150, 480, 272);
    cardinfo_open(77, list, 0);
    if (with_lists)
        cardinfo_set_lists(list, text, index);
    if (with_pictures)
        cardinfo_has_alt_pict();
    picture = 0;
    step();
    EQUAL(cardinfo_view_state, 2);
    hints = icons = arrows = 0;
    cardinfo_draw();
}

static void tabs(void)
{
    test_case("tabs");
    open(0, 0);
    EQUAL(hints, 1);
    click(3, hint_y[0]);
    EQUAL(cardinfo_tab, 1);
    click(3 + 0x70, hint_y[0] + 0x13);
    EQUAL(cardinfo_tab, 0);
    click(10, 0xE8);                    /* the second box is not drawn */
    EQUAL(cardinfo_tab, 0);
    open(1, 0);
    EQUAL(hints, 2);
    click(10, hint_y[1]);
    EQUAL(cardinfo_tab, 1);
    click(10, hint_y[1]);
    EQUAL(cardinfo_tab, 2);
    click(10, hint_y[0]);
    EQUAL(cardinfo_tab, 1);
    click(10, hint_y[0] - 1);
    click(3 + 0x71, hint_y[0]);
    EQUAL(cardinfo_tab, 1);
}

static void dressing(void)
{
    test_case("skins");
    skins = 1 | 1 << 3 | 1 << 5;
    open(0, 0);                                            /* without other pictures: the arrows are there for the skins */
    EQUAL(icons, 2);
    click(icon_x[1], 3);
    CHECK(worn == 3 && picture == 0);
    click(icon_x[1], 3);
    click(icon_x[1], 3);
    CHECK(worn == 0 && picture == 0);
    click(icon_x[0], 3);
    CHECK(worn == 5 && picture == 0);
    worn = 0;
    open(0, 1);                                            /* with them: the next picture after the last skin, and back */
    click(icon_x[1], 3);
    click(icon_x[1], 3);
    CHECK(worn == 5 && picture == 0);
    click(icon_x[1], 3);
    CHECK(worn == 0 && picture == 1);
    click(icon_x[0], 3);
    CHECK(worn == 5 && picture == 0);
    rarity_x = 0;
    cardinfo_draw();
    CHECK(rarity_x > 0x140 && rarity_x < 0x1D7 && rarity_y >= 0x38 && rarity_y < 0x38 + 13);      /* in the bar of the title */
    worn = 3;
    host_skins_fixed = 1;                                  /* in a duel: no arrows, L and R do nothing, and only for this page */
    open(0, 0);
    rarity_x = 0;
    cardinfo_draw();
    CHECK(icons == 0 && rarity_x == 0 && host_skins_fixed == 0);
    click(4, 3);
    CHECK(worn == 3);
    host_skins_fixed = 1;
    open(0, 1);                                            /* the other pictures are still there */
    click(icon_x[1], 3);
    CHECK(worn == 3 && picture == 1);
    worn = 0;
    skins = 1;
}

static void pictures(void)
{
    test_case("pictures");
    open(0, 1);
    EQUAL(icons, 2);
    click(icon_x[1], 3);
    EQUAL(picture, 1);
    click(icon_x[0] + 0x16, 13);
    click(icon_x[0], 3);
    EQUAL(picture, 2);
    click(icon_x[0] + 0x17, 3);
    EQUAL(picture, 2);
    open(0, 0);
    EQUAL(icons, 0);
    click(6, 5);
    EQUAL(picture, 0);
    host_pointer_begin_frame(0, CANCEL, now += 1000);
    EQUAL(host_pointer_shown(), HOST_HINT_NORMAL);
    click(0x60, 5);
    EQUAL(picture, 0);
}

static void scrolling(void)
{
    unsigned int before;

    test_case("text");
    open(0, 0);
    EQUAL(cardinfo_scroll_max, 0x6000);
    EQUAL(arrows, 2);
    host_pointer_post_wheel(-1);
    step();
    EQUAL(cardinfo_scroll, 0x800);
    host_pointer_post_wheel(2);
    step();
    EQUAL(cardinfo_scroll, 0);
    host_pointer_post_wheel(-8);
    step();
    host_pointer_post_wheel(-8);
    step();
    EQUAL(cardinfo_scroll, 0x6000);
    /* the arrows work as long as the button is down */
    host_pointer_post_move(0x1D0 + 2, arrow_y[0] + 2, 480, 272);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    step();
    step();
    EQUAL(cardinfo_scroll, 0x6000 - 2 * 0x80);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    step();
    EQUAL(cardinfo_scroll, 0x6000 - 2 * 0x80);
    click(0x1D0 + 2, arrow_y[1] + 2);
    EQUAL(cardinfo_scroll, 0x6000 - 0x80);
    /* the bar follows the pointer */
    host_pointer_post_move(0x1D2, bar_y, 480, 272);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    step();
    EQUAL(cardinfo_scroll, 0);
    host_pointer_post_move(0x1D2, bar_y + bar_h / 2, 480, 272);
    step();
    CHECK(cardinfo_scroll > 0x2F00 && cardinfo_scroll < 0x3100);
    host_pointer_post_move(0x1D2, bar_y + bar_h - 1, 480, 272);
    step();
    EQUAL(cardinfo_scroll, 0x6000);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    step();
    /* a short text does not scroll */
    before = lines;
    lines = 0x1000;
    open(0, 0);
    lines = before;
    host_pointer_post_wheel(-3);
    step();
    click(0x1D2, bar_y + 90);
    EQUAL(cardinfo_scroll, 0);
}

static void closing_it(void)
{
    test_case("closing and empty clicks");
    open(1, 1);
    closing = 0;
    click(300, 150);
    click(50, 50);
    CHECK(cardinfo_view_state == 2 && cardinfo_tab == 0 && picture == 0 && cardinfo_scroll == 0 && !closing);
    host_pointer_post_button(HOST_POINTER_RIGHT, 1);
    step();
    CHECK(closing == 1 && cardinfo_view_state == 3);
    host_pointer_post_button(HOST_POINTER_RIGHT, 0);
    /* nothing while it fades out */
    host_pointer_post_wheel(-1);
    host_pointer_post_move(10, 0xFC, 480, 272);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    step();
    CHECK(cardinfo_tab == 0 && cardinfo_scroll == 0);
    EQUAL(step(), 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
}

void suite(void)
{
    tabs();
    dressing();
    pictures();
    scrolling();
    closing_it();
}
