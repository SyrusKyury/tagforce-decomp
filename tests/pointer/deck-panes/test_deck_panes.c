/* The panes of the deck editor with the mouse: every card, tab, icon and scroll bar where the editor's own drawing code puts it. */
#include "check.h"
#include "libdeck.h"
#include "host_pointer_deck.h"

#define CANCEL 0x2000

extern unsigned int pad[20];
extern int sounds, last_sound, partner, drawn, bars, sorted, sorted_dir, opened, opened_on;
extern int card_x[128], card_y[128], card_id[128], bar_x[2], bar_y[2], bar_h[2], bar_pos[2], bar_first[2], bar_total[2];
extern int icon_x[3][2], icon_y[3][2], icons[3];
void dk_set_mode(unsigned short mode);
int dk_input(PadBits *pad);
void *dk_draw_panes(void *l);
void *dk_draw_headers(void *l);
unsigned int dk_tab_pos(unsigned short i);

static DkEnt ents[6][200];
static unsigned short order[6][200];
static unsigned int now;
static int list[64];

static void draw(void)
{
    drawn = bars = icons[0] = icons[1] = icons[2] = 0;
    dk_draw_headers(list);
    dk_draw_panes(list);
}

static void frame_with(unsigned int buttons)
{
    draw();
    pad[2] = 0;
    pad[4] = pad[5] = 0x80;
    sounds = last_sound = 0;
    pad[0] = pad[1] = pad[3] = host_pointer_begin_frame(buttons, CANCEL, now += 33) | buttons;
    dk_input((PadBits *)pad);
}

static void frame(void)
{
    frame_with(0);
}

static void move(int x, int y)
{
    host_pointer_post_move(x, y, 480, 272);
}

static void press(void)
{
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
}

static void later(void)
{
    now += 5000;                       /* so that two clicks are not a double click */
}

static void editor(int mode, int main, int trunk)
{
    static const int sizes[6] = { 0, 7, 0, 0, 0, 3 };
    int i, k;

    memset(&dkv, 0, sizeof(dkv));
    for (i = 0; i < 6; i++) {
        DkList *l = &dk_lists[i];

        memset(l, 0, sizeof(*l));
        l->tab = i;
        l->ents = ents[i];
        l->order = order[i];
        l->n = l->count = i == 0 ? main : i == 3 ? trunk : sizes[i];
        l->sort = 1;
        for (k = 0; k < 200; k++) {
            ents[i][k].id = 1000 * (i + 1) + k;
            ents[i][k].count = 1;
            order[i][k] = k;
        }
    }
    partner = 1;
    dkv.pane[0].list = &dk_lists[0];
    dkv.pane[1].list = &dk_lists[3];
    dkv.side = 0;
    dk_set_mode(mode);
    dk_state = 0;
    opened = opened_on = sorted = 0;
    host_pointer_post_leave();
    frame();
    later();
}

static int under(void)
{
    DkEnt *e = dk_cur_entry(dkv.side);

    return e ? e->id : 0;
}

static void cards(void)
{
    int mode, scroll, n, i, x[128], y[128], id[128];

    test_case("K01 every card of every layout, where it is drawn");
    for (mode = 0; mode < 8; mode++) {
        for (scroll = 0; scroll < 2; scroll++) {
            editor(mode, 58, 171);
            if (scroll) {
                dkv.pane[0].top = dkv.pane[0].list_mode ? 5 : dkv.pane[0].lay.cols * 2;
                if (mode < 2)
                    ;
                else if (dkv.pane[1].list_mode)
                    dkv.pane[1].top = 171 - dkv.pane[1].lay.rows;
                else
                    dkv.pane[1].top = 171 / dkv.pane[1].lay.cols * dkv.pane[1].lay.cols - dkv.pane[1].lay.cols;
            }
            draw();
            n = drawn;
            CHECK(n >= (mode == 0 ? 7 : 12));
            for (i = 0; i < n; i++) {
                x[i] = card_x[i];
                y[i] = card_y[i];
                id[i] = card_id[i];
            }
            for (i = 0; i < n; i++) {
                move(x[i] + 1, y[i] + 1);              /* the picture of a card is 23 x 31 */
                frame();
                EQUAL(under(), id[i]);
                move(x[i] + 21, y[i] + 28);
                frame();
                EQUAL(under(), id[i]);
            }
            CHECK(opened == 0 && dk_state == 0);
        }
    }
    test_case("a row counts over its whole width");
    editor(0, 58, 0);
    move(card_x[3] + 300, card_y[3] + 15);
    frame();
    EQUAL(under(), 1003);
    EQUAL(last_sound, 0x6212);
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    EQUAL(sounds, 0);
    test_case("a place without a card keeps the cursor");
    editor(1, 5, 0);
    move(card_x[2] + 5, card_y[2] + 5);
    frame();
    EQUAL(under(), 1002);
    move(card_x[2] + 5 + 28 * 5, card_y[2] + 5);
    frame();
    frame();
    CHECK(under() == 1002 && host_pointer_shown() == HOST_HINT_NORMAL);
    test_case("the pad goes on from a resting pointer");
    move(card_x[1] + 5, card_y[1] + 5);
    frame();
    EQUAL(under(), 1001);
    frame_with(0x20);
    EQUAL(under(), 1002);
    frame();
    EQUAL(under(), 1002);
    test_case("a cursor that something else moved stays where it is");
    move(card_x[1] + 6, card_y[1] + 5);
    frame();
    dkv.pane[0].cx = 3;
    frame();
    EQUAL(under(), 1003);
    dkv.pane[0].cx = 2;
    test_case("not while L or R is held");
    move(card_x[4] + 5, card_y[4] + 5);
    frame_with(0x100);
    EQUAL(under(), 1002);
}

static void clicks(void)
{
    int i, k, m, x, y, side;

    test_case("a click selects, a double click opens the action menu of that card");
    editor(5, 58, 171);
    move(card_x[60] + 5, card_y[60] + 5);
    k = card_id[60];
    press();
    frame();
    CHECK(under() == k && opened == 0 && dk_state == 0);
    press();
    frame();
    CHECK(opened == 2 && opened_on == k && dk_state == 2 && last_sound == 0x6216);
    test_case("two clicks on two cards are no double click");
    editor(5, 58, 171);
    move(card_x[60] + 5, card_y[60] + 5);
    press();
    frame();
    move(card_x[3] + 5, card_y[3] + 5);
    press();
    frame();
    CHECK(opened == 0 && under() == card_id[3]);
    test_case("beside the cards the menu has no card, and an empty pane can be chosen");
    editor(5, 58, 0);
    move(300, 100);
    press();
    frame();
    CHECK(dkv.side == 1 && opened == 0);
    press();
    frame();
    CHECK(opened == 2 && opened_on == 0);

    editor(5, 5, 171);
    move(card_x[1] + 5, card_y[1] + 5);
    frame();
    EQUAL(under(), 1001);
    move(card_x[0] + 28 * 7 + 5, card_y[0] + 5);
    press();
    frame();
    press();
    frame();
    CHECK(opened == 2 && opened_on == 0 && under() == 1001);

    test_case("the tabs, by the numbers that the editor draws them with");
    for (m = 0; m < 8; m++) {
        for (i = 0; i < 6; i++) {
            if (i == 4 && m < 2)
                continue;
            editor(m, 58, 171);
            side = m > 1 && i >= 3;
            x = dkv.pane[side].lay.x + (dk_tab_pos(i) & 0xFFFF) + (i == 3 ? 20 : i == 4 ? 54 : (dk_tab_pos(i) >> 16) - 6);
            y = 30;
            if (m < 4 && m > 1 && i == 3)
                x = dkv.pane[1].lay.x + 5;
            move(x, y);
            frame();
            CHECK(dkv.pane[0].list->tab == 0 && dkv.side == 0);
            press();
            frame();
            CHECK(dkv.side == side && dkv.pane[side].list->tab == i);
            EQUAL(last_sound, i == (side ? 3 : 0) ? 0x6212 : 0x621B);
            frame();
            EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
        }
    }
    test_case("no tab for the partner without one");
    editor(1, 58, 171);
    partner = 0;
    move(148 + 271 + 30, 30);
    press();
    frame();
    CHECK(dkv.pane[0].list->tab == 0 && sounds == 0);
    test_case("in the narrow pane the open tab is in front, then the extra deck");
    editor(2, 58, 171);
    move(364 + 60, 30);
    press();
    frame();
    EQUAL(dkv.pane[1].list->tab, 3);
    editor(2, 58, 171);
    dk_select_tab(1, 5, 2);
    frame();
    move(364 + 95, 30);
    press();
    frame();
    EQUAL(dkv.pane[1].list->tab, 5);
    move(364 + 50, 30);
    press();
    frame();
    EQUAL(dkv.pane[1].list->tab, 4);

    test_case("the icons at the foot of a pane");
    for (m = 0; m < 8; m++) {
        for (side = 0; side < (m > 1 ? 2 : 1); side++) {
            for (i = 0; i < 3; i++) {
                for (k = 0; k < 2; k++) {
                    editor(m, 58, 171);
                    dkv.side = !side && m > 1;
                    dkv.pane[side].list->filter = k;
                    dkv.pane[side].list->dir = k;
                    draw();
                    if (i == 2 && !k) {
                        CHECK(icons[2] == 0);
                        move(icon_x[1][side] + 19 + 5, icon_y[1][side] + 5);
                        press();
                        frame();
                        CHECK(opened == 0);
                        continue;
                    }
                    move(icon_x[i][i == 2 ? 0 : side] + 2 + 13 * k, icon_y[i][i == 2 ? 0 : side] + 2 + 13 * k);
                    press();
                    frame();
                    EQUAL(dkv.side, side);
                    if (i == 1)
                        CHECK(opened == 0 && sorted == 1 && sorted_dir == !k);
                    else
                        CHECK(opened == (i == 0 ? 3 : 4) && dk_state == opened && last_sound == 0x6216);
                }
            }
        }
    }
    test_case("no order to turn in a list that has none");
    editor(1, 58, 171);
    dkv.pane[0].list->sort = 0;
    draw();
    CHECK(icons[0] == 0);
    move(icon_x[1][0] + 5, icon_y[1][0] + 5);
    press();
    frame();
    CHECK(sorted == 0 && opened == 3);
    editor(1, 58, 171);
    dkv.pane[0].list->sort = 0;
    move(icon_x[1][0] - 10, icon_y[1][0] + 5);
    press();
    frame();
    frame();
    CHECK(opened == 0 && host_pointer_shown() == HOST_HINT_NORMAL);
}

static void scrolling(void)
{
    int mode, side, i, n, cols, last, x, y, range;

    test_case("K08 the wheel: a row a step, and never past the ends");
    for (mode = 0; mode < 8; mode++) {
        for (side = 0; side < (mode > 1 ? 2 : 1); side++) {
            DkPane *p = &dkv.pane[side];

            for (n = 0; n < 172; n += 19) {
                editor(mode, n, n);
                cols = p->list_mode ? 1 : p->lay.cols;
                last = (n + cols - 1) / cols - (p->list_mode ? p->lay.rows : p->lay.grid_rows);
                if (last < 0)
                    last = 0;
                move(p->lay.x + 40, p->lay.y + 60);
                frame();
                host_pointer_post_wheel(-1);
                frame();
                EQUAL(p->top, last > 0 ? cols : 0);
                CHECK(sounds == (last > 0) && host_pointer()->wheel == 0);
                host_pointer_post_wheel(1);
                frame();
                host_pointer_post_wheel(3);
                frame();
                EQUAL(p->top, 0);
                EQUAL(sounds, 0);
                for (i = 0; i < 60; i++) {
                    host_pointer_post_wheel(-3);
                    frame();
                }
                EQUAL(p->top, last * cols);
                CHECK(dkv.pane[!side].top == 0 && dk_state == 0);
            }
        }
    }
    test_case("a pane that a former layout had is gone");
    editor(5, 150, 171);
    dk_set_mode(1);
    move(400, 100);
    host_pointer_post_wheel(-1);
    frame();
    CHECK(dkv.pane[0].top == 11 && dkv.pane[1].top == 0);
    move(243 + 5, 38 + 203 - 18 + 5);                 /* where the sort icon of the second pane was */
    press();
    frame();
    CHECK(opened == 0 && dkv.side == 0);
    test_case("the cursor stays under the pointer while the list goes by");
    editor(1, 150, 0);
    move(card_x[13] + 5, card_y[13] + 5);
    frame();
    host_pointer_post_wheel(-1);
    frame();
    EQUAL(under(), 1000 + 13 + 11);

    test_case("the scroll bar: its arrows, and the knob from end to end");
    for (mode = 0; mode < 8; mode++) {
        for (side = 0; side < (mode > 1 ? 2 : 1); side++) {
            DkPane *p = &dkv.pane[side];

            editor(mode, 150, 171);
            draw();
            x = bar_x[side] + 4;
            y = bar_y[side];
            n = bar_total[side] - bar_first[side];
            cols = p->list_mode ? 1 : p->lay.cols;
            move(x, y + bar_h[side] + 4);
            press();
            frame();
            EQUAL(p->top, cols);
            frame();
            EQUAL(p->top, cols);                      /* the button is up again */
            move(x, y - 4);
            press();
            frame();
            EQUAL(p->top, 0);
            move(x, y + 3);
            host_pointer_post_button(HOST_POINTER_LEFT, 1);
            frame();
            EQUAL(p->top, 0);                         /* taking the knob does not move it */
            range = bar_h[side] - 2 - bar_total[side] * 4 / 5;
            range = bar_h[side] - 2 - (range < 10 ? 10 : range);
            move(x - 60, y + 3 + range / 2);
            frame();
            CHECK(p->top > 0 && p->top < n * cols);
            i = p->top;
            frame();
            EQUAL(p->top, i);
            move(x, 271);
            frame();
            EQUAL(p->top, n * cols);
            host_pointer_post_button(HOST_POINTER_LEFT, 0);
            frame();
            move(x, y + 3);
            frame();
            EQUAL(p->top, n * cols);
            draw();
            EQUAL(bar_pos[side], n);
            CHECK(opened == 0 && dkv.pane[!side].top == 0);
        }
    }
    test_case("a press on the bar beside the knob brings the knob there");
    editor(1, 150, 0);
    move(bar_x[0] + 4, bar_y[0] + bar_h[0] - 4);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    frame();
    EQUAL(dkv.pane[0].top, (bar_total[0] - bar_first[0]) * 11);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    frame();
    test_case("a short list has nothing to scroll");
    editor(1, 20, 0);
    move(bar_x[0] + 4, bar_y[0] + bar_h[0] - 4);
    press();
    frame();
    CHECK(dkv.pane[0].top == 0 && sounds == 0);

    test_case("the wheel on the card's text");
    editor(1, 58, 0);
    dkv.cursor.scroll.max = 0x900;
    move(60, 200);
    host_pointer_post_wheel(-2);
    frame();
    EQUAL(dkv.cursor.scroll.pos, 0x800);
    host_pointer_post_wheel(-1);
    frame();
    EQUAL(dkv.cursor.scroll.pos, 0x900);
    host_pointer_post_wheel(3);
    frame();
    CHECK(dkv.cursor.scroll.pos == 0 && dkv.pane[0].top == 0);
    editor(5, 58, 171);
    dkv.scroll_max = 0x700;
    dkv.scroll_pos = 0;
    move(60, 260);
    host_pointer_post_wheel(-1);
    frame();
    EQUAL(dkv.scroll_pos, 0x400);
    host_pointer_post_wheel(-1);
    frame();
    EQUAL(dkv.scroll_pos, 0x700);
    host_pointer_post_wheel(4);
    frame();
    EQUAL(dkv.scroll_pos, 0);
}

static int at_drag[8], n_drag;

static void drag_frame(HostDeckDrag *d)
{
    host_pointer_begin_frame(0, 0, now += 33);
    at_drag[n_drag++ & 7] = host_deck_drag(d, host_pointer_take(HOST_POINTER_LEFT));
}

static void drags(void)
{
    HostDeckDrag d = { 0 };
    int way;

    test_case("K02 a drag begins 4 pixels from the press, in every direction");
    for (way = 0; way < 4; way++) {
        static const signed char dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };

        n_drag = 0;
        move(200, 100);
        host_pointer_post_button(HOST_POINTER_LEFT, 1);
        drag_frame(&d);
        move(200 + 3 * dx[way], 100 + 3 * dy[way]);
        drag_frame(&d);
        CHECK(at_drag[0] == HOST_DECK_STILL && at_drag[1] == HOST_DECK_STILL);
        move(200 + 4 * dx[way], 100 + 4 * dy[way]);
        drag_frame(&d);
        move(200, 100);                               /* back again: it is a drag all the same */
        drag_frame(&d);
        host_pointer_post_button(HOST_POINTER_LEFT, 0);
        drag_frame(&d);
        drag_frame(&d);
        CHECK(at_drag[2] == HOST_DECK_BEGINS && at_drag[3] == HOST_DECK_DRAGS && at_drag[4] == HOST_DECK_DROPPED);
        EQUAL(at_drag[5], HOST_DECK_STILL);
        later();
    }
    test_case("K02 a click is no drag, and one that is over in a frame still drops");
    n_drag = 0;
    press();
    drag_frame(&d);
    move(300, 200);
    drag_frame(&d);
    CHECK(at_drag[0] == HOST_DECK_STILL && at_drag[1] == HOST_DECK_STILL);
    later();
    n_drag = 0;
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    drag_frame(&d);
    move(200, 100);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    drag_frame(&d);
    drag_frame(&d);
    drag_frame(&d);
    CHECK(at_drag[1] == HOST_DECK_BEGINS && at_drag[2] == HOST_DECK_DROPPED && at_drag[3] == HOST_DECK_STILL);
    test_case("K02 a drag that loses the pointer, or meets the pad, drops nothing");
    for (way = 0; way < 2; way++) {
        later();
        n_drag = 0;
        move(200, 100);
        host_pointer_post_button(HOST_POINTER_LEFT, 1);
        drag_frame(&d);
        move(300 - 50 * way, 150);
        drag_frame(&d);
        if (way) {
            host_pointer_begin_frame(0x10, 0, now += 33);
            at_drag[2] = host_deck_drag(&d, 0);
            n_drag = 3;
            host_pointer_post_button(HOST_POINTER_LEFT, 0);
        } else {
            host_pointer_post_leave();
            drag_frame(&d);
        }
        drag_frame(&d);
        CHECK(at_drag[1] == HOST_DECK_BEGINS && at_drag[2] == HOST_DECK_LOST && at_drag[3] == HOST_DECK_STILL);
    }
}

void suite(void)
{
    cards();
    clicks();
    scrolling();
    drags();
}
