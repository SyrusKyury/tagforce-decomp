/* The mouse in the shared menu widget. The places to click are taken from what menu_draw draws, not from a second formula. */
#include "check.h"
#include "ehsys.h"
#include "game.h"
#include "menu.h"
#include "host_pointer.h"

#define CANCEL 0x2000
#define ACCEPT 0x4000
#define MAX 40

typedef struct Place {
    int x, y, w, h, id;
} Place;

int menu_mouse(MenuWidget *w);

static Place rows[MAX], buttons[4], arrows[2];
static int n_rows, n_buttons, n_arrows, sprite_w, sprite_h;
static int sound, sounds;
static unsigned int frame = 8, now;   /* arrows are drawn at this frame number */
static PadState pad;
static MenuItem item;
static MenuWidget w;
static unsigned int list[4096];
static unsigned char *top;

/* ---- what the widget calls in the game ---- */

unsigned int *gfx_get_state(void) { return &frame; }
unsigned short region_pick_value(int flag) { return flag ? CANCEL : ACCEPT; }
void se_play(int id) { sound = id; sounds++; }
PadState *pad_get(void) { return &pad; }
int menu_cursor_y(Menu *m, MenuItemDef *def) { (void)m; return def->y + def->pad_t + 23; }
int menu_item_is_open(Menu *m, MenuItemDef *def) { (void)m; (void)def; return 1; }
int menu_item_close(Menu *m, MenuItemDef *def) { (void)m; (void)def; return 0; }
void menu_layout(void **dl, Menu *m) { (void)dl; (void)m; }
int cfg_get_language(void) { return 0; }
void *gim_set_texture(void *dl, void *gim) { (void)gim; return dl; }
void *dl_ambient_color(void *dl, unsigned int c) { (void)c; return dl; }
void *dl_set_tex_filter(void *dl, int a, int b) { (void)a; (void)b; return dl; }
void *dl_blend_func(void *dl, int a, int b, int c, unsigned int d, unsigned int e) { (void)a; (void)b; (void)c; (void)d; (void)e; return dl; }
void font_set_size(int a, int b) { (void)a; (void)b; }
void font_set_color(unsigned int c) { (void)c; }
int font_measure_wtext(int a, const unsigned short *t) { (void)a; (void)t; return 10; }
int font_measure_text(const unsigned short *t) { (void)t; return 640; }
int font_line_height(void) { return 640; }
void font_text_set(void *dl) { top = dl; }
void *font_text_clear(void) { return top; }
void font_draw_text(int x, int y, int width, const unsigned short *t) { (void)x; (void)y; (void)width; (void)t; }

void *draw_set_offsets(void *dl, int tw, int th, int width, int height)
{
    (void)tw;
    (void)th;
    sprite_w = width;
    sprite_h = height;
    return dl;
}

void *draw_sprite(void *dl, int x, int y, int z, int u, int v, int a, int b)
{
    Place p;

    (void)z;
    (void)a;
    (void)b;
    p.x = x;
    p.y = y;
    p.w = sprite_w;
    p.h = sprite_h;
    p.id = u / 12;
    if (sprite_w == 12 && v == 0x48)
        arrows[n_arrows++] = p;
    if (sprite_w == 60 && v < 48 && (n_buttons == 0 || buttons[n_buttons - 1].x != x))
        buttons[n_buttons++] = p;
    return dl;
}

static void *box(void *dl, MenuWidget *m, int x, int y, int width, int height)
{
    Place *p = &rows[n_rows - 1];

    (void)m;
    p->x = (short)x;
    p->y = (short)y;
    p->w = width;
    p->h = height;
    return dl;
}

static void *all(void *dl, int x, int y, int width, int height)
{
    (void)x;
    (void)y;
    (void)width;
    (void)height;
    return dl;
}

static void *entry(void *dl, int index, int x, int y)
{
    (void)x;
    (void)y;
    rows[n_rows - 1].id = index;
    if (n_rows < MAX)
        n_rows++;
    return dl;
}

/* ---- helpers ---- */

static void draw(void)
{
    void *dl = list;
    unsigned int selected = w.selected;

    n_rows = 1;
    n_buttons = n_arrows = 0;
    w.selected = 0xFFFFFFFF;           /* so that every row draws its box */
    w.draw_item = entry;
    w.draw_selected = w.draw_cursor = box;
    menu_draw(&dl, &w);
    n_rows--;
    w.selected = selected;
}

static int step(void)
{
    host_pointer_begin_frame(0, CANCEL, now += 1000);
    sounds = 0;
    return menu_update(&w);
}

static int point(int x, int y)
{
    host_pointer_post_move(x, y, 480, 272);
    return step();
}

static int click(int x, int y)
{
    host_pointer_post_move(x, y, 480, 272);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    return step();
}

/* The pointer somewhere without a target, and the frame over. */
static void away(void)
{
    host_pointer_post_move(0, 271, 480, 272);
    host_pointer_begin_frame(0, CANCEL, now += 1000);
}

static void widget(int style, int count, int visible, int scroll, int set)
{
    static const MenuWidget none;

    w = none;
    pad.b.trig = pad.b.rep = 0;
    w.menu.items[0] = &item;
    item.def = &w.def;
    w.state = 3;
    w.def.visible = 1;
    w.def.x = 60;
    w.def.y = 40;
    w.def.w = 380;
    w.def.h = 200;
    w.def.pad_l = 6;
    w.def.pad_r = 8;
    w.def.pad_t = 3;
    w.def.pad_b = 5;
    w.no_cancel = 1;
    w.style = style;
    w.count = count;
    w.rows = visible;
    w.scroll = scroll;
    w.buttons = set;
    w.button = set == 0 ? 0 : set == 3 || set == 4 ? 2 : 1;
    w.item_w = style & 1 ? 40 : 150;
    w.item_h = 18;
    w.cursor_w = w.item_w;
    w.cursor_h = w.item_h;
    away();
}

static int state_is(int state, int cursor)
{
    return w.state == state && w.cursor == cursor;
}

/* ---- tests ---- */

/* Each drawn row, at its corners and past them. */
static void every_row(int style, int count, int visible, int scroll, int center, int off_x, int off_y)
{
    Place copy[MAX];
    int i, n;

    widget(style, count, visible, scroll, 0);
    w.center = center;
    w.item_x = off_x;
    w.item_y = off_y;
    draw();
    n = n_rows;
    EQUAL(n, visible && visible < count ? visible : count);
    for (i = 0; i < n; i++)
        copy[i] = rows[i];
    for (i = 0; i < n; i++) {
        Place *p = &copy[i];
        int other = i ? 0 : n > 1;

        w.cursor = other;
        EQUAL(click(p->x, p->y), -1);
        CHECK(w.accepted && state_is(4, i));
        EQUAL(sound, 0x6213);
        EQUAL(sounds, 1);
        EQUAL(w.scroll + w.cursor, p->id);
        w.accepted = 0;
        w.state = 3;
        w.cursor = other;
        point(p->x + p->w - 1, p->y + p->h - 1);
        CHECK(!w.accepted && state_is(3, i));
        away();
    }
    /* just outside, on the four sides */
    w.cursor = 0;
    click(copy[0].x - 1, copy[0].y);
    click(copy[0].x, copy[0].y - 1);
    click(copy[n - 1].x + copy[n - 1].w, copy[n - 1].y);
    click(copy[n - 1].x, copy[n - 1].y + copy[n - 1].h);
    CHECK(!w.accepted && state_is(3, 0) && w.scroll == scroll);
}

static void lists(void)
{
    int style, center, offset;

    test_case("M01 every row at its drawn place");
    for (style = 1; style <= 4; style++)
        for (center = 0; center < 2; center++)
            for (offset = 0; offset < 3; offset++) {
                int x = offset == 1 ? 28 : offset == 2 ? -4 : 0, y = offset == 1 ? 20 : offset == 2 ? -3 : 0;

                every_row(style, 1, 0, 0, center, x, y);
                every_row(style, 5, 0, 0, center, x, y);
                every_row(style, 5, 8, 0, center, x, y);
                every_row(style, 9, 4, 0, center, x, y);
                every_row(style, 9, 4, 3, center, x, y);
                every_row(style, 9, 4, 5, center, x, y);
                every_row(style, 60, 5, 41, center, x, y);
            }
}

static void button_sets(void)
{
    static const unsigned char present[5][3] = { { 0, 0, 0 }, { 1, 0, 0 }, { 1, 4, 0 }, { 2, 3, 0 }, { 2, 3, 4 } };
    int set, i;

    test_case("M02 every button at its drawn place");
    for (set = 1; set <= 4; set++) {
        for (i = 0; i < 3 && present[set][i]; i++) {
            Place *p = &buttons[i];

            widget(0, 0, 0, 0, set);
            draw();
            EQUAL(n_buttons, set == 1 ? 1 : set == 4 ? 3 : 2);
            CHECK(p->w == 60 && p->h == 24);
            w.button = i ? present[set][0] : present[set][1];
            point(p->x, p->y);
            EQUAL(w.button, present[set][i]);
            EQUAL(w.state, 3);
            click(p->x + 59, p->y + 23);
            CHECK(w.accepted && w.state == 4);
            EQUAL(w.button, present[set][i]);
            EQUAL(sound, 0x6213);
            widget(0, 0, 0, 0, set);
            click(p->x - 1, p->y);
            click(p->x + 60, p->y);
            click(p->x, p->y - 1);
            click(p->x, p->y + 24);
            CHECK(!w.accepted && w.state == 3);
        }
    }
    /* as with the pad, a list answers with its rows even when the window has buttons */
    widget(2, 3, 0, 0, 2);
    draw();
    click(buttons[1].x + 5, buttons[1].y + 5);
    click(buttons[1].x + 5, rows[0].y + 12);
    CHECK(!w.accepted && state_is(3, 0) && w.button == 1);
}

static void scrolling(void)
{
    int style, i;

    test_case("M03 wheel and arrows");
    for (style = 1; style <= 2; style++) {
        widget(style, 9, 4, 0, 0);
        draw();
        EQUAL(n_arrows, 1);
        w.cursor = 2;
        point(w.def.x + 1, w.def.y + 1);
        host_pointer_post_wheel(-2);
        step();
        CHECK(w.scroll == 2 && state_is(3, 2) && !w.accepted);
        EQUAL(sound, 0x6212);
        host_pointer_post_wheel(-8);
        step();
        EQUAL(w.scroll, 5);
        host_pointer_post_wheel(-1);
        step();
        CHECK(w.scroll == 5 && sounds == 0);
        host_pointer_post_wheel(8);
        step();
        EQUAL(w.scroll, 0);
        /* the wheel outside the window is for someone else */
        point(5, 5);
        host_pointer_post_wheel(-1);
        step();
        CHECK(w.scroll == 0 && host_pointer()->wheel == -1);
        /* arrows move by one row and never accept; one that is not drawn does nothing */
        w.arrow_off = 5;
        w.scroll = 2;
        draw();
        EQUAL(n_arrows, 2);
        for (i = 0; i < 2; i++) {
            Place p = arrows[i];
            int start = p.id == (style & 1 ? 2 : 1);

            w.scroll = 2;
            click(p.x, p.y);
            EQUAL(w.scroll, start ? 1 : 3);
            w.scroll = 2;
            click(p.x + 11, p.y + 11);
            EQUAL(w.scroll, start ? 1 : 3);
            w.scroll = start ? 0 : 5;
            click(p.x + 5, p.y + 5);
            EQUAL(w.scroll, start ? 0 : 5);
            host_pointer_begin_frame(0, CANCEL, now += 1000);
            EQUAL(host_pointer_shown(), HOST_HINT_NORMAL);
            CHECK(!w.accepted && w.state == 3);
        }
    }
    widget(2, 4, 0, 0, 0);
    point(w.def.x + 1, w.def.y + 1);
    host_pointer_post_wheel(-1);
    step();
    CHECK(w.scroll == 0 && w.cursor == 0 && sounds == 0);
}

static void disabled(void)
{
    test_case("M04 disabled entries");
    widget(2, 5, 0, 0, 0);
    w.disabled = 1 << 2;
    draw();
    point(rows[2].x, rows[2].y);
    EQUAL(w.cursor, 2);
    host_pointer_begin_frame(0, CANCEL, now += 1000);
    EQUAL(host_pointer_shown(), HOST_HINT_REFUSED);
    click(rows[2].x, rows[2].y);
    CHECK(!w.accepted && w.state == 3);
    EQUAL(sound, 0x6215);
    EQUAL(sounds, 1);
    point(rows[1].x, rows[1].y);
    host_pointer_begin_frame(0, CANCEL, now += 1000);
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);

    /* a list that skips them never puts the cursor there */
    widget(2, 9, 3, 0, 0);
    w.skip_disabled = 1;
    w.disabled = 1 << 1 | 1 << 4;
    draw();
    point(rows[1].x, rows[1].y);
    EQUAL(w.cursor, 0);
    click(rows[1].x, rows[1].y);
    CHECK(!w.accepted && w.cursor == 0 && sound == 0x6215);
    w.cursor = 2;
    host_pointer_post_wheel(-2);
    step();
    CHECK(w.scroll == 2 && (w.cursor == 1 || w.cursor == 3 || w.cursor == 2));
    CHECK(!((w.disabled >> (w.scroll + w.cursor)) & 1));
    w.disabled = 0x38;
    w.scroll = w.cursor = 0;
    host_pointer_post_wheel(-3);
    step();
    CHECK(w.scroll == 0 && w.cursor == 0);
    /* the disabled bit of a scrolled entry, not of its row */
    widget(2, 9, 3, 4, 0);
    w.disabled = 1 << 5;
    draw();
    click(rows[1].x, rows[1].y);
    CHECK(!w.accepted);
    click(rows[0].x, rows[0].y);
    CHECK(w.accepted);
}

static void quiet(void)
{
    int kind;
    static PadState other;

    test_case("M05 when the widget does not listen");
    for (kind = 0; kind < 9; kind++) {
        widget(2, 5, 0, 0, 0);
        draw();
        w.cursor = 3;
        switch (kind) {
        case 0: w.no_input = 1; break;
        case 1: w.pad = &other; break;
        case 2: w.draw_all = all; break;
        case 3: w.state = 4; break;
        case 4: w.def.visible = 0; break;
        case 5: w.state = 5; w.menu.count = 0; break;
        case 6: w.accept_blocked = 1; break;
        case 7: w.count = 0; break;
        case 8: w.style = 0; break;
        }
        click(rows[1].x + 3, rows[1].y + 3);
        EQUAL(w.accepted, 0);
        EQUAL(w.cursor, kind == 6 ? 1 : 3);
        CHECK(host_pointer_take(HOST_POINTER_LEFT)); /* left for the module */
    }
    widget(2, 5, 0, 0, 0);
    draw();
    w.no_input = 1;
    host_pointer_post_move(rows[2].x, rows[2].y, 480, 272);
    host_pointer_begin_frame(0, CANCEL, now += 1000);
    CHECK(!menu_mouse(&w) && w.cursor == 0);
    /* the module that replaced the pad can let the mouse in */
    widget(2, 5, 0, 0, 0);
    draw();
    w.pad = &other;
    host_pointer_post_move(rows[2].x, rows[2].y, 480, 272);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    host_pointer_begin_frame(0, CANCEL, now += 1000);
    CHECK(menu_mouse(&w) && w.accepted && w.cursor == 2);
}

static void pad_first(void)
{
    int right;

    test_case("M06 a resting pointer, the pad and the right button");
    widget(2, 5, 0, 0, 0);
    draw();
    point(rows[3].x, rows[3].y);
    EQUAL(w.cursor, 3);
    pad.b.rep = 0x10;
    host_pointer_begin_frame(0x10, CANCEL, now += 1000);
    menu_update(&w);
    pad.b.rep = 0;
    EQUAL(w.cursor, 2);
    step();
    EQUAL(w.cursor, 2);
    /* a click without a movement still means the row under the pointer */
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    step();
    CHECK(w.accepted && w.cursor == 3);

    widget(2, 5, 0, 0, 0);
    w.keep_open = 1;
    host_pointer_post_button(HOST_POINTER_RIGHT, 1);
    right = host_pointer_begin_frame(0, CANCEL, now += 1000);
    EQUAL(right, CANCEL);
    pad.b.trig = right;
    EQUAL(menu_update(&w), -2);
    pad.b.trig = 0;

    /* with the mouse off nothing changes */
    widget(2, 5, 0, 0, 0);
    draw();
    host_pointer_enable(0);
    click(rows[2].x, rows[2].y);
    CHECK(!w.accepted && w.cursor == 0 && sounds == 0);
    host_pointer_enable(1);
    /* the pad accepts as before */
    pad.b.trig = ACCEPT;
    step();
    CHECK(w.accepted && w.state == 4);
}

void suite(void)
{
    lists();
    button_sets();
    scrolling();
    disabled();
    quiet();
    pad_first();
}
