/* The deck lessons with the mouse: the editor of the lessons runs with scripts written here, because those of the game are on the disc. What
   the mouse does is compared with the buttons it stands for, and with the buttons that a lesson blocks. */
#include "check.h"
#include "libdeck_tutorial.h"
#include "host_pointer_deck.h"

#define ACCEPT 0x4000
#define CANCEL 0x2000
#define DPAD 0xF0
#define ALL 0xF3F1

enum { TEXT = 1, WIN, WIN_CLOSE, BOARD, ALLOW = 7, ALLOW_OFF, PRESS, GOAL, LOOP = 13, LOOP_END, LOCK, HOLD, HOLD_OFF, KEEP, WORD, END = 23 };

extern unsigned int pad[20];
extern int sounds, last_sound;
extern int drawn, card_x[256], card_y[256], card_id[256], bars, bar_x[2], bar_y[2], bar_h[2];
extern int sprites, sprite[64][6];
extern MenuWidget dt_popup;
extern unsigned short dt_flight_last_side, dt_flight_last_list;
extern struct { unsigned short step; unsigned char focus : 2; unsigned short *order; unsigned char sort : 6, dir : 2; int base_y; MenuWidget *keys, *dirs; } *dt_sort_menu;
extern struct { unsigned short step, sstep; unsigned char focus : 2; unsigned short word[0x20], progress; MenuWidget *menu, *hist, *bar; } *dt_word;
extern struct { unsigned char step : 4, phase : 4, timer; unsigned short rest[6], full[3], dtab, x, y; } *dt_flight;
int memcmp(const void *a, const void *b, unsigned int n);
int heap_used(void);
void heap_empty(void);
void dt_editor_start(unsigned short lesson);
void dt_set_mode(unsigned short mode);
unsigned int dt_tab_pos(unsigned short i);
int dt_update(void);
void dt_draw(void);

static unsigned int now;

static int abs(int v) { return v < 0 ? -v : v; }
static unsigned char script[256];
static int length;

/* ---- the lesson ---- */

static void h(int v) { script[length++] = v; script[length++] = v >> 8; }
static void op(int k) { script[length++] = k; }
static void w(unsigned int v) { h(v); h(v >> 16); }
/* the scripts of the game are written for Circle as the accept button, and the lesson swaps the two */
static void allow(unsigned int mask) { op(ALLOW); w((mask & ~0x6000) | (mask & 0x2000) << 1 | (mask & 0x4000) >> 1); }
static void goal(int kind, int n) { op(GOAL); h(kind); h(n); }
/* the player may use `mask` from now on, without a goal to reach */
static void plays(unsigned int mask) { allow(mask); goal(4, 1000); }

static void frame_with(unsigned int down, unsigned int trig)
{
    drawn = bars = sprites = 0;
    dt_draw();
    pad[4] = pad[5] = 0x80;
    sounds = last_sound = 0;
    pad[0] = pad[1] = host_pointer_begin_frame(down | trig, CANCEL, now += 33);
    pad[0] |= down | trig;
    pad[1] |= trig;
    pad[2] = 0;
    pad[3] = trig;
    dt_update();
}

static void frame(void) { frame_with(0, 0); }

static void frames(int n)
{
    while (n-- > 0)
        frame();
}

static void start(int mode)
{
    int i;

    host_pointer_post_leave();
    host_pointer_begin_frame(0, CANCEL, now += 5000);
    heap_empty();
    memset(&dt, 0, sizeof(dt));
    memset(&dts, 0, sizeof(dts));
    memset(&dtv, 0, sizeof(dtv));
    length = 0;
    dt_flight_last_side = dt_flight_last_list = 0;
    dt_editor_start(4);
    dt.script = script;
    dt.state = 2;
    dt_set_mode(mode);
    for (i = 0; i < 6; i++)
        dts.list[i].sort = 1;
}

static void run(void)
{
    op(GOAL);
    h(4);
    h(1000);
    frames(4);
}

static void lesson(int mode, unsigned int mask)
{
    start(mode);
    plays(mask);
    run();
    CHECK(dt.show == 4 && dt.btn_mask2 == mask && dt.step == 10);
}

static void move(int x, int y) { host_pointer_post_move(x, y, 480, 272); }

static void press(int button)
{
    host_pointer_post_button(button, 1);
    host_pointer_post_button(button, 0);
}

static void click(int x, int y)
{
    now += 5000;
    move(x, y);
    frame();
    press(HOST_POINTER_LEFT);
    frame();
}

static void place(int side, int at)
{
    DtPane *p = &dtv.pane[side];

    dtv.side = side;
    p->top = 0;
    p->cx = p->list_mode ? 0 : at % p->lay.cols;
    p->cy = p->list_mode ? at : at / p->lay.cols;
}

static void to_card(int side, int at)
{
    DtPane *p = &dtv.pane[side];

    if (p->list_mode)
        move(p->lay.x + p->lay.row_x + 30, p->lay.y + p->lay.row_y + at * p->lay.row_h + 10);
    else
        move(p->lay.x + p->lay.grid_x + at % p->lay.cols * p->lay.cell_w + 10, p->lay.y + p->lay.grid_y + at / p->lay.cols * p->lay.cell_h + 10);
}

static void to_tab(int tab)
{
    unsigned int at = dt_tab_pos(tab);

    if (dtv.mode / 2 == 1 && tab > 2)                     /* these two overlap */
        move(dtv.pane[1].lay.x + (tab == 3 ? 20 : 97), 30);
    else
        move(dtv.pane[dtv.mode > 1 && tab > 2].lay.x + (at & 0xFFFF) + (at >> 16) / 2, 30);
}

static int index_of(int side)
{
    DtPane *p = &dtv.pane[side];

    return p->list_mode ? p->top + p->cy : p->top + p->cy * p->lay.cols + p->cx;
}

/* ---- what the player can change ---- */

typedef struct State {
    int state, popup, side, mode, tab[2], top[2], cx[2], cy[2], n[6], count[6], total[6], sort[6], undo, done, quit;
} State;

static void save(State *s)
{
    int i;

    memset(s, 0, sizeof(*s));
    s->state = dts.state;
    s->popup = dtv.popup;
    s->side = dtv.side;
    s->mode = dtv.mode;
    for (i = 0; i < 2; i++) {
        s->tab[i] = dtv.pane[i].list->tab;
        s->top[i] = dtv.pane[i].top;
        s->cx[i] = dtv.pane[i].cx;
        s->cy[i] = dtv.pane[i].cy;
    }
    for (i = 0; i < 6; i++) {
        s->n[i] = dts.list[i].n;
        s->count[i] = dts.list[i].count;
        s->total[i] = dts.list[i].total;
        s->sort[i] = dts.list[i].sort | dts.list[i].dir << 8;
    }
    s->undo = dt_undo_count;
    s->quit = dt.quit_open;
}

static int same(const State *a, const State *b) { return memcmp(a, b, sizeof(*a)) == 0; }

/* ---- the lists ---- */

static void lists(void)
{
    int mode, i, n, side, x[256], y[256], id[256];

    test_case("every card of every layout, where it is drawn");
    for (mode = 0; mode < 8; mode++) {
        lesson(mode, ALL);
        n = drawn;
        CHECK(n >= 7);
        for (i = 0; i < n; i++) {
            x[i] = card_x[i];
            y[i] = card_y[i];
            id[i] = card_id[i];
        }
        for (i = 0; i < n; i++) {
            if (y[i] + 28 >= 0xE0)
                continue;                                 /* the pictures of the buttons are on top */
            move(x[i] + 1 + 20 * (i % 2), y[i] + 2 + 26 * (i % 2));
            frame();
            CHECK(dt_cur_entry(dtv.side) && dt_cur_entry(dtv.side)->id == id[i]);
            frame();
            CHECK(sounds == 0 && host_pointer_shown() == HOST_HINT_CLICKABLE);
        }
    }
    test_case("the tabs, as often as Square is pressed");
    for (mode = 0; mode < 8; mode++) {
        static const int order[] = { 3, 1, 0, 2, 3, 0, 1, 4, 3, 3 };

        for (i = 0; i < 10; i++) {
            if (order[i] == 4 && mode < 2)
                continue;
            side = mode > 1 && order[i] > 2;
            if (i == 0 || mode < 2)
                lesson(mode, 0x8000 | DPAD);
            to_tab(order[i]);
            press(HOST_POINTER_LEFT);
            frame();
            CHECK(dtv.side == side && dtv.pane[side].list->tab == order[i]);
            CHECK(last_sound == 0x621B || last_sound == 0x6212);
        }
    }
    lesson(1, DPAD);
    to_tab(1);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(last_sound == 0x6215 && dtv.pane[0].list->tab == 3);
    lesson(3, 0x8000 | DPAD);                             /* where two tabs overlap the shown one is on top */
    for (i = 0; i < 4; i++) {
        move(dtv.pane[1].lay.x + (i % 2 ? 60 : i ? 20 : 97), 30);
        press(HOST_POINTER_LEFT);
        frame();
        EQUAL(dtv.pane[1].list->tab, i < 2 ? 4 : 3);
        CHECK(i % 2 == 0 || last_sound == 0x6212);
    }
    start(1);
    allow(0x8000);
    goal(1, 2);
    op(ALLOW_OFF);
    run();
    EQUAL(dtv.pane[0].list->tab, 3);
    to_tab(2);                                            /* three presses, and the lesson waits for two */
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(last_sound == 0x6215 && dtv.pane[0].list->tab == 3 && dt.done == 0);
    to_tab(1);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(dtv.pane[0].list->tab == 1 && dt.done == 2);
    frames(3);
    EQUAL(dt.show & 4, 0);
    test_case("the icons open the menus of R");
    for (side = 0; side < 2; side++) {
        for (i = 0; i < 3; i++) {
            lesson(5, i < 2 ? 0x8200 | DPAD : 0x1200 | DPAD);
            dtv.pane[side].list->filter = 2;
            click(dtv.pane[side].lay.x + 3 + (i ? i * 19 : 0) + 8, dtv.pane[side].lay.y + dtv.pane[side].lay.h - 18 + 8);
            CHECK(dtv.side == side && dts.state == (i < 2 ? 3 : 4) && last_sound == 0x6216);
        }
        lesson(5, 0x9200);                                /* the other pane is not to be reached */
        dtv.side = 0;
        click(dtv.pane[side].lay.x + 11, dtv.pane[side].lay.y + dtv.pane[side].lay.h - 10);
        CHECK(dts.state == (side ? 0 : 3) && (side == 0 || last_sound == 0x6215));
    }
    lesson(5, 0x9000 | DPAD);
    click(dtv.pane[0].lay.x + 11, dtv.pane[0].lay.y + dtv.pane[0].lay.h - 10);
    CHECK(dts.state == 0 && last_sound == 0x6215);
    start(5);                                             /* the lesson holds R */
    op(HOLD);
    w(0x200);
    plays(0x8000);
    run();
    frames(12);
    EQUAL(dts.state, 7);
    dtv.side = 0;
    click(dtv.pane[0].lay.x + 11, dtv.pane[0].lay.y + dtv.pane[0].lay.h - 10);
    EQUAL(dts.state, 3);
    test_case("the wheel and the scroll bar");
    for (i = 0; i < 2; i++) {
        lesson(0, i ? 0x50 : 0x40);
        move(300, 100);
        host_pointer_post_wheel(-1);
        frame();
        EQUAL(dtv.pane[0].top, i);
        move(bar_x[0] + 4, bar_y[0] + bar_h[0] - 5);
        host_pointer_post_button(HOST_POINTER_LEFT, 1);
        frame();
        n = dtv.pane[0].top;
        CHECK(i ? n > 40 : n == 0);
        move(bar_x[0] - 90, 5);
        frame();
        EQUAL(dtv.pane[0].top, 0);
        host_pointer_post_button(HOST_POINTER_LEFT, 0);
        frame();
    }
    start(0);                                             /* the lesson holds L: a page */
    op(HOLD);
    w(0x100);
    plays(0xA000);
    run();
    frames(12);
    EQUAL(dts.state, 6);
    move(300, 100);
    host_pointer_post_wheel(-1);
    frame();
    n = dtv.pane[0].top;
    EQUAL(n, dtv.pane[0].lay.rows);
    host_pointer_post_wheel(1);
    frame();
    EQUAL(dtv.pane[0].top, 0);
    test_case("the text of the card, always");
    for (mode = 0; mode < 8; mode += 5) {
        start(mode);
        run();
        dtv.cursor.scroll.max = dtv.scroll_max = 0x700;
        dtv.cursor.scroll.pos = dtv.scroll_pos = 0;
        move(60, mode < 4 ? 200 : 260);
        host_pointer_post_wheel(-1);
        frame();
        CHECK(mode < 4 ? dtv.cursor.scroll.pos == 0x400 : dtv.scroll_pos == 0x400);
    }
}

/* ---- what the lesson counts ---- */

static void counting(void)
{
    static const struct { int mask, dx, dy, ok; } way[] = {
        { 0x40, 0, 2, 1 }, { 0x40, 0, 3, 1 }, { 0x40, 0, 4, 0 }, { 0x40, 0, -1, 0 }, { 0x40, 1, 1, 0 }, { 0x20, 2, 0, 1 }, { 0x20, -1, 0, 0 },
        { 0x60, 1, 2, 1 }, { 0x60, 2, 2, 0 }, { 0x50, 0, 4, 1 }, { 0xF0, 3, -1, 1 }, { 0x80, -3, 0, 1 }, { 0x80, -4, 0, 0 }, { 0x10, 0, -1, 1 },
    };
    unsigned int i;
    int kind, how, n;

    test_case("a card is as far away as the d-pad needs steps");
    for (kind = 1; kind < 3; kind++) {
        for (i = 0; i < sizeof(way) / sizeof(way[0]); i++) {
            for (how = 0; how < 2; how++) {
                start(1);
                allow(way[i].mask);
                goal(kind, 3);
                op(ALLOW_OFF);
                run();
                n = dtv.pane[0].lay.cols;
                place(0, n + 4);
                to_card(0, n * (1 + way[i].dy) + 4 + way[i].dx);
                if (how)
                    press(HOST_POINTER_LEFT);
                frame();
                if (way[i].ok) {
                    CHECK(index_of(0) == n * (1 + way[i].dy) + 4 + way[i].dx && dt.done == abs(way[i].dx) + abs(way[i].dy));
                } else {
                    CHECK(index_of(0) == n + 4 && dt.done == 0 && last_sound == (how ? 0x6215 : 0));
                    frame();
                    EQUAL(host_pointer_shown(), HOST_HINT_REFUSED);
                }
                frames(3);
                EQUAL(dt.show & 4, way[i].ok && abs(way[i].dx) + abs(way[i].dy) >= 3 ? 0 : 4);
            }
        }
    }
    test_case("without a number of steps the way is free");
    lesson(1, 0x40);
    place(0, 0);
    to_card(0, 5 * dtv.pane[0].lay.cols);
    frame();
    EQUAL(dtv.pane[0].cy, 5);
    test_case("the other pane needs the whole d-pad");
    for (how = 0; how < 2; how++) {
        lesson(5, how ? DPAD : 0xE0);
        place(0, 0);
        to_card(1, 0);
        frame();
        EQUAL(dtv.side, how);
    }
}

/* ---- the pictures of the buttons ---- */

static void pictures(void)
{
    static const unsigned short masks[] = { 0x40, 0x4000, 0x2000, 0xF000, 0x90F0, ALL, 0x8001, 0x3F1, 0x6050 };
    static const unsigned short face[4] = { 0x2000, 0x4000, 0x1000, 0x8000 }, arrow[4] = { 0x10, 0x40, 0x80, 0x20 };
    unsigned int i, seen;
    int k, n, s[64][6];

    test_case("every picture of a button is that button");
    for (i = 0; i < sizeof(masks) / sizeof(masks[0]); i++) {
        seen = 0;
        start(5);
        allow(masks[i]);
        goal(1, 1);
        run();
        move(10, 10);
        frames(2);
        n = sprites;
        memcpy(s, sprite, sizeof(s));
        CHECK(n > 0 && n < 60);
        for (k = 0; k < n; k++) {
            unsigned int button;

            if (s[k][1] < 0xE0 || s[k][2] == 0x10)
                continue;
            button = s[k][2] == 0x1E ? face[s[k][5] / 0x1B] : s[k][2] == 0x13 ? arrow[s[k][5] / 0x14] : s[k][2] == 0x20 ? 1 : s[k][5] == 0x50 ? 0x100 : 0x200;
            start(5);
            allow(masks[i]);
            goal(1, 1);
            run();
            move(s[k][0] + s[k][2] / 2, s[k][1] + s[k][3] / 2);
            press(HOST_POINTER_LEFT);
            frame();
            if (masks[i] & button) {
                CHECK(dt.pad.trig == button && (dt.pad.down & button) && dt.pad.rep == button && dt.done == 1);
                seen |= button;
                frame();
                EQUAL(dt.pad.trig, 0);
                EQUAL(dt.pad.down & 0x300, button & 0x300);     /* L and R stay down until the next click */
                if (button & 0x300) {
                    press(HOST_POINTER_LEFT);
                    frames(2);
                    EQUAL(dt.pad.down, 0);
                }
            } else {
                EQUAL(dt.pad.trig & button, 0);
            }
        }
        EQUAL(seen, masks[i]);
    }
}

/* ---- waiting ---- */

static void waits(void)
{
    int how, i;
    MenuItemDef *d;

    test_case("a click goes on where the accept button does");
    for (how = 0; how < 3; how++) {
        start(1);
        op(BOARD);
        h(5);
        h(2);
        op(WIN);
        h(6);
        h(10);
        h(10);
        run();
        frames(20);
        CHECK(dt.board && dt.step == 4);
        if (how == 0) {
            frame_with(0, ACCEPT);
        } else {
            move(200, 100);
            host_pointer_post_button(how == 1 ? HOST_POINTER_LEFT : HOST_POINTER_MIDDLE, 1);
            frame();
        }
        frames(30);
        EQUAL(dt.step == 4, how == 2);
        EQUAL(dt.text_on, how != 2);                      /* the middle button hides the windows */
        host_pointer_post_button(HOST_POINTER_LEFT, 0);
        host_pointer_post_button(HOST_POINTER_MIDDLE, 0);
        frame();
        EQUAL(dt.text_on, 1);
    }
    for (how = 0; how < 3; how++) {                       /* goal 6: at once, on the picture of a button, and not beside it */
        start(1);
        if (how)
            allow(ACCEPT);
        goal(6, 0);
        op(WIN);
        h(6);
        h(10);
        h(10);
        run();
        EQUAL(dt.show & 1, 0);
        if (how == 1)
            move(0x1D8 - 0x10, 0xF0);
        else
            move(20, 100);
        press(HOST_POINTER_LEFT);
        frames(4);
        EQUAL(dt.show & 1, how < 2);
    }
    for (how = 0; how < 2; how++) {                       /* a loop that runs until the player goes on */
        start(1);
        op(LOOP);
        h(0);
        op(ALLOW_OFF);
        op(LOOP_END);
        op(WIN);
        h(6);
        h(10);
        h(10);
        run();
        frames(20);
        EQUAL(dt.show, 8);
        move(20, 100);
        if (how)
            press(HOST_POINTER_LEFT);
        frames(6);
        EQUAL(dt.show, how ? 1 : 8);
    }
    test_case("the right button asks whether to leave");
    for (how = 0; how < 4; how++) {
        start(5);
        if (how == 1)
            plays(ALL);
        if (how == 2) {
            op(BOARD);
            h(5);
            h(2);
        }
        if (how == 3) {
            op(TEXT);
            for (i = 0; i < 4; i++)
                h(20);
        }
        run();
        frames(20);
        move(200, 262);
        press(HOST_POINTER_RIGHT);
        frame();
        CHECK(dt.quit_open && dtv.popup == 0);
        frames(14);
        press(HOST_POINTER_RIGHT);
        frames(30);
        CHECK(!dt.quit_open && dt.state == 2);
        press(HOST_POINTER_RIGHT);
        frames(14);
        d = &dt.quit.def;
        click(d->x + d->w / 2 + 40, menu_cursor_y(&dt.quit.menu, d) + 1 + 22);
        frames(30);
        CHECK(!dt.quit_open && dt.state == 2);
        move(200, 262);
        press(HOST_POINTER_RIGHT);
        frames(14);
        click(d->x + d->w / 2 - 40, menu_cursor_y(&dt.quit.menu, d) + 1 + 22);
        for (i = 0; i < 30 && dt.state == 2; i++)
            frame();
        EQUAL(dt.state, 3);
    }
}

/* ---- a card goes to another list ---- */

static void settle(void)
{
    int i;

    for (i = 0; i < 300 && dts.state == 1; i++)
        frame();
    frame();
}

static int at_window(void)
{
    int i;

    for (i = 0; i < 100 && dt_flight->step != 3; i++)
        frame();
    return dt_flight->step == 3;
}

static void moves(void)
{
    static const unsigned char modes[] = { 0, 1, 2, 5, 7 };
    static State pad_state, mouse_state;
    int m, to, how, side, n;

    test_case("the right button on a card, and the list picked in the window");
    for (m = 0; m < 5; m++) {
        for (to = 0; to < 2; to++) {
            for (how = 0; how < 4; how++) {               /* pad, click on the tab, click on the window, the tab without waiting there */
                start(modes[m]);
                allow(ACCEPT | CANCEL | DPAD);
                goal(3, 1);
                op(WIN);
                h(6);
                h(10);
                h(10);
                goal(4, 1);
                op(ALLOW_OFF);
                run();
                side = modes[m] > 1;
                if (side)
                    dt_select_tab(1, 0, 2);
                n = dts.list[to ? 2 : 0].total;
                if (how == 0) {
                    place(side, 1);
                    frame_with(0, ACCEPT);
                } else {
                    to_card(side, 1);
                    press(HOST_POINTER_RIGHT);
                    frame();
                }
                CHECK(dts.state == 1 && last_sound == 0x6213);
                CHECK(at_window());
                CHECK(dt.show & 1);                       /* the lesson saw it */
                if (to && (how == 0 || how == 2))
                    frame_with(0, 0x20);
                if (how == 0) {
                    frame_with(0, ACCEPT);
                } else if (how == 2) {
                    click(dt_flight->x + 100, dt_flight->y + 20);
                } else {
                    to_tab(to ? 2 : 0);
                    if (how == 1)
                        frame();
                    press(HOST_POINTER_LEFT);
                    frame();
                }
                CHECK(last_sound == 0x6213 && dt_flight->step == 6);
                settle();
                frames(2);
                EQUAL(dts.list[to ? 2 : 0].total, n + 1);
                EQUAL(dt.show & 4, 0);
                save(how ? &mouse_state : &pad_state);
                CHECK(how == 0 || same(&pad_state, &mouse_state));
            }
        }
    }
    test_case("a click beside the window or the right button takes it back");
    for (how = 0; how < 3; how++) {
        lesson(5, ACCEPT | (how < 2 ? CANCEL : 0));
        place(0, 0);
        n = dts.list[0].total;
        dt_select_tab(0, 0, 2);
        to_card(0, 0);
        press(HOST_POINTER_RIGHT);
        frame();
        CHECK(at_window());
        move(20, 262);
        press(how == 0 ? HOST_POINTER_LEFT : HOST_POINTER_RIGHT);
        frame();
        if (how == 2) {
            CHECK(dt.quit_open && dt_flight->step == 3);
            continue;
        }
        EQUAL(last_sound, 0x6214);
        settle();
        CHECK(dts.state == 0 && dts.list[0].total == n && dt_undo_count == 0);
    }
    test_case("the other list only when the lesson lets the player pick");
    for (how = 0; how < 3; how++) {
        lesson(1, how == 0 ? ACCEPT : how == 1 ? ACCEPT | 0x80 : ACCEPT | 0x20);
        place(0, 0);
        to_card(0, 0);
        press(HOST_POINTER_RIGHT);
        frame();
        CHECK(at_window());
        to_tab(2);
        press(HOST_POINTER_LEFT);
        frame();
        CHECK(how ? dt_flight->step == 6 : dt_flight->step == 3 && last_sound == 0x6215);
    }
    test_case("the right button with R held moves the card at once, and with L nothing");
    for (how = 0; how < 2; how++) {
        start(1);
        op(HOLD);
        w(how ? 0x100 : 0x200);
        plays(ACCEPT | 0x1000);
        run();
        frames(12);
        place(0, 0);
        n = dts.list[0].total;
        to_card(0, 0);
        press(HOST_POINTER_RIGHT);
        frame();
        EQUAL(last_sound, how ? 0x6215 : 0x6213);
        settle();
        CHECK(how ? dts.list[0].total == n : dts.list[0].total == n + 1);
        now += 5000;
        press(HOST_POINTER_LEFT);
        frame();
        press(HOST_POINTER_LEFT);
        frame();
        EQUAL(dts.state, how ? 6 : 7);                    /* Triangle is something else there */
    }
}

/* ---- the windows ---- */

static void to_item(MenuWidget *m, int i, int *x, int *y)
{
    *x = m->def.x + m->def.pad_l + 4 + 40;
    *y = menu_cursor_y(&m->menu, &m->def) + 1 + m->item_h * i + m->item_h / 2;
}

static void item(MenuWidget *m, int i)
{
    int x, y;

    to_item(m, i, &x, &y);
    click(x, y);
}

static void pick(int k)
{
    int x, y;

    to_item(dt_action->menu, k, &x, &y);
    click(x, y + (k > 1 ? 4 : 0) + (k > 4 ? 4 : 0));
}

/* the action menu, by a double click on a card, and then another mask */
static void action_menu(unsigned int mask)
{
    lesson(5, ALL);
    place(0, 0);
    dt_select_tab(0, 0, 2);
    to_card(0, 3);
    frame();
    press(HOST_POINTER_LEFT);
    frame();
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(dts.state == 2 && last_sound == 0x6216 && dt_action->ent == dt_cur_entry(0));
    frames(14);
    dt.btn_mask2 = mask;
}

static void sub_menu(int item_of_menu, int item_of_sub, unsigned int mask)
{
    action_menu(ALL);
    pick(item_of_menu);
    frames(30);
    if (item_of_sub >= 0) {
        item(dt_action->sub, item_of_sub);
        frames(40);
    }
    dt.btn_mask2 = mask;
}

static void beside(void) { click(20, 262); }

static void windows(void)
{
    int i, how, x, y, n;
    MenuItemDef *d;

    test_case("the action menu");
    for (i = 0; i < 7; i++) {
        action_menu(ALL);
        to_item(dt_action->menu, i, &x, &y);
        move(x, y + (i > 1 ? 4 : 0) + (i > 4 ? 4 : 0));
        frame();
        EQUAL(dt_action->menu->cursor, i);
        EQUAL(last_sound, i ? 0x6212 : 0);
        EQUAL(host_pointer_shown(), HOST_HINT_NORMAL);
        frame();
        EQUAL(host_pointer_shown(), i > 4 ? HOST_HINT_REFUSED : HOST_HINT_CLICKABLE);
        for (how = 0; how < 2; how++) {                   /* its first and its last line */
            dt_action->menu->cursor = (i + 1) % 7;
            move(x + how, y + (i > 1 ? 4 : 0) + (i > 4 ? 4 : 0) + (how ? 9 : -9));
            frame();
            EQUAL(dt_action->menu->cursor, i);
        }
        action_menu(CANCEL | 0x20);
        pick(i);                                          /* neither reached nor accepted */
        CHECK(dt_action->menu->cursor == 0 && last_sound == 0x6215 && dt_action->step == 0);
        action_menu(ACCEPT);
        pick(i);
        CHECK(i ? dt_action->menu->cursor == 0 && last_sound == 0x6215 && dt_action->step == 0 && dt_action->menu->state == 3 : last_sound == 0x6213);
        action_menu(ACCEPT | 0x40);
        pick(i);
        CHECK(dt_action->menu->cursor == i && (i > 4 ? last_sound == 0x6215 : last_sound == 0x6213));
    }
    for (how = 0; how < 4; how++) {
        action_menu(how & 1 ? CANCEL : ACCEPT);
        if (how < 2) {
            beside();
        } else {
            move(20, 262);
            press(HOST_POINTER_RIGHT);
            frame();
        }
        if (how & 1) {
            EQUAL(last_sound, 0x6214);
            frames(20);
            CHECK(dts.state == 0 && dt_action == 0);
        } else {
            CHECK(how ? dt.quit_open : last_sound == 0x6215);
            CHECK(dts.state == 2 && dt_action->menu->state == 3);
        }
    }
    test_case("clearing the deck and taking a move back");
    sub_menu(3, 3, ALL);
    frames(20);
    CHECK(dts.state == 0 && dts.list[0].n == 0);
    sub_menu(3, 3, ALL);
    test_case("the marks and their question");
    sub_menu(2, 3, ACCEPT | DPAD);
    CHECK(dt_action->step == 4);
    item(dt_action->sub, 1);
    frames(30);
    EQUAL(dt_action->step, 5);
    d = &dt_action->sub->def;
    click(d->x + d->w / 2 - 40, menu_cursor_y(&dt_action->sub->menu, d) + 1 + 22);
    frames(40);
    CHECK(dts.state == 0 && dt_action == 0);
    test_case("the layouts");
    for (how = 0; how < 3; how++) {
        sub_menu(4, -1, how == 0 ? ALL : how == 1 ? ACCEPT | 0x10 : CANCEL | 0xA0);
        EQUAL(dt_action->step, 3);
        d = &dt_action->sub->def;
        y = menu_cursor_y(&dt_action->sub->menu, d) + 1;
        for (i = 0; i < 8; i++) {                         /* it stands on 5 */
            move(d->x + d->pad_l + 4 + i % 4 * 36 + 16, y + i / 4 * 20 + 8);
            n = dtv.mode;
            frame();
            EQUAL(dtv.mode, how == 0 || (how == 1 && i % 4 == n % 4) || (how == 2 && i / 4 == n / 4) ? i : n);
        }
        if (how == 0) {
            click(d->x + d->pad_l + 4 + 2 * 36 + 16, y + 8);
            frames(50);
            CHECK(dtv.mode == 2 && dts.state == 0);
        } else {
            beside();
            EQUAL(last_sound, how == 1 ? 0x6215 : 0x6214);
            frames(30);
            CHECK(how == 1 ? dt_action->step == 3 : dt_action->step == 0 && dtv.mode == 5);
        }
    }
    test_case("the sort menu");
    for (how = 0; how < 4; how++) {
        sub_menu(2, 0, how == 0 ? ALL : how == 1 ? DPAD | CANCEL : how == 2 ? ACCEPT | 0x40 : ACCEPT);
        EQUAL(dts.state, 3);
        to_item(dt_sort_menu->keys, 5, &x, &y);
        move(x, y);
        frame();
        EQUAL(dts.list[0].sort, how < 3 ? 6 : 1);
        frame();
        to_item(dt_sort_menu->dirs, 1, &x, &y);
        click(x, y);
        if (how == 0) {
            frames(30);
            CHECK(dts.state == 0 && dts.list[0].sort == 6 && dts.list[0].dir == 1);
        } else {
            CHECK(last_sound == 0x6215 && dts.list[0].dir == (how == 1) && dt_sort_menu->focus == (how == 1));
            beside();
            frames(30);
            CHECK(how == 1 ? dts.state == 0 && dts.list[0].sort == 1 && dts.list[0].dir == 0 : dts.state == 3);
        }
    }
    sub_menu(2, 0, ALL);                                  /* while the lesson shows something the direction does not listen */
    to_item(dt_sort_menu->dirs, 0, &x, &y);
    move(x, y);
    frame();
    EQUAL(dt_sort_menu->focus, 1);
    dt.show = 0;
    memset(&dt.pad, 0, sizeof(dt.pad));
    click(x, y);
    to_item(dt_sort_menu->keys, 3, &x, &y);
    click(x, y);
    CHECK(dts.state == 3 && dt_sort_menu->focus == 1 && dt_sort_menu->step == 0);
    test_case("the filter");
    for (how = 0; how < 4; how++) {
        sub_menu(2, 1, ALL);
        EQUAL(dts.state, 4);
        item(dt_fmenu->kinds, 1);
        frames(30);
        d = &dt_fmenu->vals->def;
        dt_fmenu->vals->disabled = ~(1u << 8);            /* what the lesson asks for */
        dt.btn_mask2 = how == 1 ? ACCEPT | 0x40 : how == 3 ? DPAD | CANCEL : ALL;
        x = d->x + d->pad_l + 4 + 2 * 0x19 + 12;
        y = menu_cursor_y(&dt_fmenu->vals->menu, d) + 1 + 0x19 + 12;
        if (how == 2)
            click(x + 0x19, y);
        else
            click(x, y);
        CHECK(dt_fmenu->mask[0] == (how == 1 || how == 3 ? 0 : how == 2 ? 1u << 9 : 1u << 8) && dt_fmenu->sub == 0);
        if (how == 1)
            CHECK(last_sound == 0x6215 && dt_fmenu->col == 0);
        click(d->x + d->w / 2, d->y + d->h - d->pad_b - 5 - 12);
        frames(60);
        if (how == 0) {
            CHECK(dts.state == 0 && dtv.popup == 6 && dts.list[0].filter == 2);
            d = &dt_popup.def;
            click(d->x + d->w / 2, menu_cursor_y(&dt_popup.menu, d) + 1 + 22);
            frames(30);
            EQUAL(dtv.popup, 0);
        } else {
            CHECK(dts.state == 4 && dt_fmenu->sub == 0 && dt_fmenu->page == 0xF);
            beside();
            frames(30);
            EQUAL(dt_fmenu->step, how == 1);
            if (how > 1) {
                beside();
                frames(30);
                CHECK(dts.state == 0 && dts.list[0].filter == 0);
            }
        }
    }
    sub_menu(2, 1, ALL);
    item(dt_fmenu->kinds, 1);
    frames(30);
    d = &dt_fmenu->vals->def;
    dt.btn_mask2 = ACCEPT;
    click(d->x + d->w / 2, d->y + d->h - d->pad_b - 5 - 12);
    CHECK(dt_fmenu->page == 0 && last_sound == 0x6215);
    test_case("the search");
    for (how = 0; how < 4; how++) {
        sub_menu(2, -1, ALL);
        ((unsigned short *)((unsigned char *)&dts + 0x116))[0] = 'x';
        ((unsigned short *)((unsigned char *)&dts + 0x116))[32] = 'y';
        item(dt_action->sub, 2);
        frames(40);
        EQUAL(dts.state, 5);
        dt.btn_mask2 = how == 0 ? ALL : how == 1 ? ACCEPT | 0x20 : how == 2 ? CANCEL : ACCEPT | CANCEL | DPAD;
        d = &dt_word->menu->def;
        x = d->x + d->pad_l + 4;
        y = menu_cursor_y(&dt_word->menu->menu, d) + 1;
        if (how == 0 || how == 3) {
            int wx, wy;

            to_item(dt_word->hist, 1, &wx, &wy);
            move(wx, wy);
            frame();
            CHECK(dt_word->step == 1 && dt_word->hist->cursor == 1);
            if (how == 0) {
                press(HOST_POINTER_LEFT);
                frames(12);
                CHECK(dt_word->word[0] == 'y' && dt_word->focus == 2 && dt_word->step == 0);
            }
            move(x + 100, y + 12);
            frame();
            CHECK(dt_word->step == 0 && dt_word->focus == 0 && dt_word->hist->cursor == dt_word->hist->count);
        } else {
            item(dt_word->hist, 1);
            CHECK(dt_word->step == 0 && dt_word->word[0] == 0);
        }
        if (how < 2) {
            click(x + 0xD6 + 30, y + 12);
            frames(80);
            CHECK(dts.state == 0 && dtv.popup == 6 && dts.list[0].filter == 8);
        } else {
            click(x + 0xD6 + 30, y + 12);
            if (how == 2) {
                CHECK(dt_word->focus == 0 && last_sound == 0x6215 && dt_word->step == 0);
                beside();
                frames(40);
                EQUAL(dts.state, 0);
            }
        }
    }
}

/* ---- the lesson stays in charge ---- */

static unsigned int seed = 1;
static int any(int n) { return (int)((seed = seed * 1103515245 + 12345) >> 16 & 0x7FFF) % n; }

static void anything(void)
{
    int k = any(12);

    if (k < 5)
        move(any(480), any(272));
    if (k == 5 || k == 6)
        press(HOST_POINTER_LEFT);
    if (k == 7)
        host_pointer_post_button(HOST_POINTER_LEFT, 1);
    if (k == 8)
        host_pointer_post_button(HOST_POINTER_LEFT, 0);
    if (k == 9)
        host_pointer_post_wheel(any(7) - 3);
    if (k == 10)
        press(HOST_POINTER_MIDDLE);
    if (k == 11 && any(2)) {
        press(HOST_POINTER_LEFT);
        frame();
        press(HOST_POINTER_LEFT);
    }
    frame();
}

static void open_window(int which)
{
    if (which == 1)
        action_menu(ALL);
    else if (which == 2)
        sub_menu(4, -1, ALL);
    else if (which == 3)
        sub_menu(2, 0, ALL);
    else if (which == 4 || which == 5)
        sub_menu(2, 1, ALL);
    else if (which == 6)
        sub_menu(2, 2, ALL);
    else if (which == 8)
        sub_menu(2, 3, ALL);
    else
        lesson(which == 0 ? 5 : 1, ALL);
    if (which == 5) {
        item(dt_fmenu->kinds, 2);
        frames(30);
    }
    if (which == 8) {
        item(dt_action->sub, 1);
        frames(30);
        EQUAL(dt_action->step, 5);
    }
    if (which == 7) {
        place(0, 0);
        frame_with(0, ACCEPT);
        CHECK(at_window());
    }
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    move(5, 268);
    frames(3);
}

/* the parts of the state that the buttons of `mask` cannot change */
static void blocked(void)
{
    static State a, b;
    int which, how, i, changed = 0, same_all;

    test_case("nothing moves while the lesson shows something, or allows no button");
    for (which = 0; which < 9; which++) {
        for (how = 0; how < 2; how++) {
            open_window(which);
            dt.btn_mask2 = how ? ALL : 0;
            if (how) {
                dt.show = 0;
                memset(&dt.pad, 0, sizeof(dt.pad));
            }
            frame();
            save(&a);
            for (i = 0, same_all = 1; i < 400; i++) {
                anything();
                save(&b);
                same_all &= same(&a, &b) && dt.pad.trig == 0 && dt.pad.down == 0 && dt.done == 0;
            }
            CHECK(same_all);
        }
    }
    test_case("with the accept button alone no cursor moves, and with the d-pad alone nothing is accepted");
    for (which = 0; which < 9; which++) {
        open_window(which);
        dt.btn_mask2 = DPAD;
        frame();
        save(&a);
        for (i = 0, same_all = 1; i < 400; i++) {
            anything();
            save(&b);
            same_all &= a.state == b.state && a.popup == b.popup && b.undo == 0 && b.n[0] == a.n[0] && b.n[3] == a.n[3] && !(dt.pad.trig & ~DPAD);
            changed += !same(&a, &b);
        }
        CHECK(same_all);
        lesson(5, ACCEPT);
        save(&a);
        for (i = 0, same_all = 1; i < 60 && dts.state == 0; i++) {
            anything();
            save(&b);
            same_all &= a.side == b.side && a.cx[a.side] == b.cx[b.side] && a.cy[a.side] == b.cy[b.side] && a.top[0] == b.top[0] && a.top[1] == b.top[1];
        }
        CHECK(same_all);
    }
    CHECK(changed > 100);
}

/* a lesson of the kind the game has, with the mouse alone */
static void whole(void)
{
    int i;

    test_case("a whole lesson");
    start(5);
    op(BOARD);
    h(5);
    h(1);
    op(WIN);
    h(6);
    h(10);
    h(10);
    allow(DPAD);
    goal(2, 6);
    op(ALLOW_OFF);
    op(WIN_CLOSE);
    allow(ACCEPT);
    goal(3, 1);
    op(ALLOW_OFF);
    allow(ACCEPT | DPAD);
    goal(4, 1);
    goal(5, 0);
    op(ALLOW_OFF);
    allow(0x1000);
    op(LOCK);
    h(0);
    h(7);
    w(1 << 4);
    op(ALLOW_OFF);
    allow(ACCEPT | 0x40);
    goal(1, 6);
    op(ALLOW_OFF);
    op(END);
    frames(20);
    EQUAL(dt.step, 4);
    click(200, 100);
    for (i = 0; i < 30 && !(dt.show & 4); i++)
        frame();
    CHECK(dt.show == 5 && dt.step == 10);
    dtv.side = 1;
    for (i = 0; i < 6 && dt.done < 6 && dt.step == 10; i++) {
        to_card(1, i + 1);
        frame();
    }
    frames(6);
    CHECK(dt.show == 4 && dt.goal == 3 && dt.btn_mask2 == ACCEPT);
    press(HOST_POINTER_RIGHT);
    frame();
    CHECK(dts.state == 1);
    at_window();
    EQUAL(dt.goal, 4);
    to_tab(0);
    press(HOST_POINTER_LEFT);
    frame();
    settle();
    frames(5);
    EQUAL(dts.list[0].total, 41);
    CHECK(dt.btn_mask2 == 0x1000 && dt.step == 15);
    now += 5000;
    to_card(dtv.side, dtv.pane[dtv.side].cy * dtv.pane[dtv.side].lay.cols + dtv.pane[dtv.side].cx);
    press(HOST_POINTER_LEFT);
    frame();
    press(HOST_POINTER_LEFT);
    frames(16);
    CHECK(dts.state == 2 && dt.btn_mask2 == (ACCEPT | 0x40));
    pick(3);                                              /* locked, but the cursor may go there */
    CHECK(last_sound == 0x6215 && dt_action->step == 0);
    EQUAL(dt.done, 4);
    pick(4);
    for (i = 0; i < 30 && dt.state == 2; i++)
        frame();
    CHECK(dt.state == 3 && dt_action->menu->accepted && dt_action->menu->cursor == 4);
}

void suite(void)
{
    lists();
    counting();
    pictures();
    waits();
    moves();
    windows();
    blocked();
    whole();
}
