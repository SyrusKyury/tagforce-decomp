/* Moving cards in the deck editor: the right button and drag and drop must leave behind exactly what the pad leaves behind. The lists, the
   moves, the undo history and the screen's positions are the game's own code. */
#include "check.h"
#include "libdeck.h"
#include "host_pointer_deck.h"

#define ACCEPT 0x4000
#define CANCEL 0x2000
#define TRUNK 3

extern unsigned int pad[20];
extern int sounds, last_sound, partner, action, forbidden_allowed, menu_result, pict_x, pict_y, pict_id, items;
extern unsigned short dk_popup_arg;
extern struct { DkList lists[6]; unsigned char pad[0x316 - 0xC0]; unsigned short n; unsigned char hist[8][10]; } dk_blk;
int memcmp(const void *a, const void *b, unsigned int n);
int heap_used(void);
void heap_empty(void);
void dk_set_mode(unsigned short mode);
int dk_input(PadBits *pad);
void *dk_draw_overlay(void *l);
unsigned int dk_tab_pos(unsigned short i);

static DkEnt ents[6][400];
static unsigned short order[6][400];
static unsigned int now;
static int list[64], start_heap;

/* ---- what a move changes ---- */
typedef struct State {
    int n[6], count[6], total[6];
    DkEnt ents[6][200];
    unsigned short order[6][200];
    unsigned short history;
    unsigned char hist[8][10];
    int popup, popup_arg, state, tab[2];
} State;

static State before, with_pad, with_mouse;

static void save(State *s)
{
    int i, k;

    memset(s, 0, sizeof(*s));
    for (i = 0; i < 6; i++) {
        DkList *l = &dk_lists[i];

        s->n[i] = l->n;
        s->count[i] = l->count;
        s->total[i] = l->total;
        for (k = 0; k < l->n; k++)
            s->ents[i][k] = l->ents[k];
        for (k = 0; k < l->count; k++)
            s->order[i][k] = l->order[k];
    }
    s->history = dk_blk.n;
    for (i = 0; i < dk_blk.n; i++) {
        memcpy(s->hist[i], dk_blk.hist[i], 10);
        s->hist[i][1] = 0;             /* the game leaves this byte as it is on the stack */
    }
    s->popup = dkv.popup;
    s->popup_arg = dkv.popup ? dk_popup_arg : 0;
    s->state = dk_state;
    s->tab[0] = dkv.pane[0].list->tab;
    s->tab[1] = dkv.pane[1].list->tab;
}

static int same(const State *a, const State *b)
{
    return memcmp(a, b, sizeof(*a)) == 0;
}

/* The lists did not change: what dk_state, the popup and the tabs are does not matter. */
static int untouched(void)
{
    static State s;

    save(&s);
    s.popup = before.popup;
    s.popup_arg = before.popup_arg;
    s.state = before.state;
    s.tab[0] = before.tab[0];
    s.tab[1] = before.tab[1];
    return same(&s, &before);
}

/* ---- the editor ---- */

static void frame_with(unsigned int down, unsigned int trig)
{
    pad[4] = pad[5] = 0x80;
    sounds = last_sound = 0;
    pad[0] = pad[1] = host_pointer_begin_frame(down | trig, CANCEL, now += 33);
    pad[0] |= down | trig;
    pad[1] |= trig;
    pad[2] = 0;
    pad[3] = trig;
    pict_id = 0;
    dk_input((PadBits *)pad);
    dk_draw_overlay(list);
}

static void frame(void)
{
    frame_with(0, 0);
}

static void frames(int n)
{
    while (n-- > 0)
        frame();
}

static void put(int tab, int id, int count, int fixed)
{
    DkList *l = &dk_lists[tab];
    DkEnt *e = &l->ents[l->n];

    memset(e, 0, sizeof(*e));
    e->id = id;
    e->count = count;
    e->fixed = fixed;
    l->order[l->count++] = l->n++;
    l->total += count;
    if (tab == 2) {
        dk_lists[4].order[dk_lists[4].count++] = dk_lists[4].n++;
        dk_lists[4].total += count;
    }
}

static void editor(int mode)
{
    int i;

    host_pointer_post_leave();
    host_pointer_begin_frame(0, CANCEL, now += 33);
    memset(&dkv, 0, sizeof(dkv));
    memset(&dk_blk, 0, 0x3D4);
    heap_empty();
    for (i = 0; i < 6; i++) {
        dk_lists[i].tab = i;
        dk_lists[i].ents = ents[i == 4 ? 2 : i];
        dk_lists[i].order = order[i];
        dk_lists[i].sort = 1;
    }
    for (i = 0; i < 14; i++)
        put(0, 1000 + 10 * i, 1, 0);
    put(0, 1500, 1, 1);                    /* a rented card */
    for (i = 0; i < 3; i++)
        put(1, 2009 + 10 * i, 1, 0);
    for (i = 0; i < 4; i++)
        put(2, 3000 + 10 * i, 1, 0);
    for (i = 0; i < 12; i++)
        put(TRUNK, 4000 + 10 * i, 1 + i % 3, 0);
    put(TRUNK, 4009, 2, 0);
    put(TRUNK, 1000, 2, 0);
    put(5, 5000, 1, 1);
    put(5, 5009, 1, 1);
    partner = 1;
    action = 0;
    forbidden_allowed = 0;
    menu_result = -1;
    dkv.pane[0].list = &dk_lists[0];
    dkv.pane[1].list = &dk_lists[TRUNK];
    dk_set_mode(mode);
    dk_state = 0;
    now += 5000;
    frame();
    items = 0;
    start_heap = heap_used();
}

static void settle(void)
{
    int i;

    frame();
    for (i = 0; i < 80 && dk_state == 1; i++)
        frame();
}

/* shows list `tab` with the cursor on its card `at`; the pane it is in, or -1 when this layout has it nowhere */
static int show(int tab, int at)
{
    int side = dkv.mode > 1 && tab >= 3;

    if (tab == 4 && dkv.mode < 2)
        return -1;
    dk_select_tab(side, tab, 2);
    dkv.side = side;
    dkv.pane[side].top = dkv.pane[side].cx = dkv.pane[side].cy = 0;
    if (dkv.pane[side].list_mode)
        dkv.pane[side].cy = at;
    else {
        dkv.pane[side].cx = at % dkv.pane[side].lay.cols;
        dkv.pane[side].cy = at / dkv.pane[side].lay.cols;
    }
    return side;
}

static void to_card(int side)
{
    DkPane *p = &dkv.pane[side];

    if (p->list_mode)
        host_pointer_post_move(p->lay.x + p->lay.row_x + 30, p->lay.y + p->lay.row_y + p->cy * p->lay.row_h + 10, 480, 272);
    else
        host_pointer_post_move(p->lay.x + p->lay.grid_x + p->cx * p->lay.cell_w + 10, p->lay.y + p->lay.grid_y + p->cy * p->lay.cell_h + 10, 480, 272);
}

static void to_tab(int tab)
{
    int side = dkv.mode > 1 && tab >= 3;
    unsigned int at = dk_tab_pos(tab);

    host_pointer_post_move(dkv.pane[side].lay.x + (at & 0xFFFF) + (tab == 3 ? 5 : tab == 4 && (dkv.mode & 6) == 2 ? (dkv.pane[1].list->tab == 5 ? 6 : 54) : (at >> 16) - 5), 30, 480, 272);
}

static void click(int button)
{
    host_pointer_post_button(button, 1);
    host_pointer_post_button(button, 0);
}

static void nothing_left(void)
{
    CHECK(dk_state != 0 || (heap_used() == start_heap && items == 0 && dkv.lock == 0 && dk_flight == 0));
}

/* ---- the right button ---- */

static void quick(void)
{
    static const int sources[6] = { 0, 1, 2, 3, 4, 5 };
    int mode, i, at, side, moves = 0, windows = 0;

    test_case("K03 the right button moves one copy, as R with the accept button");
    for (mode = 0; mode < 8; mode++) {
        for (i = 0; i < 6; i++) {
            for (at = 0; at < 3; at++) {
                editor(mode);
                side = show(sources[i], at);
                if (side < 0 || at >= dkv.pane[side].list->count)
                    continue;
                save(&before);
                frame_with(0x200, ACCEPT);
                settle();
                save(&with_pad);
                editor(mode);
                show(sources[i], at);
                dkv.side = 0;                             /* the click finds the pane by itself */
                dkv.pane[side].cx = dkv.pane[side].cy = 0;
                if (dkv.pane[side].list_mode)
                    dkv.pane[side].cy = at;
                else
                    dkv.pane[side].cx = at;
                to_card(side);
                dkv.pane[side].cx = dkv.pane[side].cy = 0;
                click(HOST_POINTER_RIGHT);                /* in the frame in which the pointer arrives */
                frame();
                EQUAL(last_sound, 0x6213);
                settle();
                save(&with_mouse);
                CHECK(same(&with_pad, &with_mouse));
                CHECK(with_mouse.history == 1 && !same(&before, &with_mouse));
                moves++;
                nothing_left();
            }
        }
    }
    CHECK(moves > 100);
    test_case("the last rented card leaves the other list alone");
    editor(5);
    show(0, 14);
    to_card(0);
    frame();
    click(HOST_POINTER_RIGHT);
    settle();
    CHECK(dk_lists[5].n == 3 && dk_lists[5].ents[2].fixed && dk_lists[TRUNK].n == 14);
    test_case("K05 refused: the game's message, and nothing changed");
    for (mode = 0; mode < 8; mode++) {
        static const int ids[4] = { 4098, 4097, 4096, 1000 }, reasons[4] = { 5, 6, 7, 4 };

        for (i = 0; i < 4; i++) {
            editor(mode);
            dk_lists[TRUNK].ents[1].id = ids[i];
            if (i == 1)
                put(0, ids[i], 1, 0);
            if (i >= 2)
                put(0, ids[i], 2, 0);
            side = show(TRUNK, 1);
            save(&before);
            to_card(side);
            frame();
            click(HOST_POINTER_RIGHT);
            frame();
            CHECK(dkv.popup == 2 && dk_popup_arg == reasons[i] && last_sound == 0x621A);
            CHECK(untouched());
            menu_result = 1;                              /* the message is closed */
            frame();
            menu_result = -1;
            frames(3);
            CHECK(untouched() && dk_state == 0 && dkv.popup == 0);
            nothing_left();
        }
    }
    test_case("a forbidden card where the game allows one");
    editor(5);
    forbidden_allowed = 1;
    dk_lists[TRUNK].ents[1].id = 4098;
    to_card(show(TRUNK, 1));
    frame();
    click(HOST_POINTER_RIGHT);
    settle();
    /* dk_flight_quick refuses it and dk_flight_open does not: the window asks */
    CHECK(dkv.popup == 0 && dk_state == 1 && dk_blk.n == 0);
    frame_with(0, ACCEPT);
    settle();
    CHECK(dk_blk.n == 1 && dk_lists[0].ents[15].id == 4098);
    test_case("K04 a full deck: the window says so and offers the other list");
    for (mode = 0; mode < 8; mode++) {
        editor(mode);
        for (i = 0; dk_lists[0].total < 0x55; i++)
            put(0, 6000 + 10 * i, 1, 0);
        side = show(TRUNK, 1);
        save(&before);
        to_card(side);
        frame();
        click(HOST_POINTER_RIGHT);
        settle();
        CHECK(dk_state == 1 && dkv.popup == 0 && dk_blk.n == 0 && items == 1);
        windows++;
        to_tab(0);
        frame();
        click(HOST_POINTER_LEFT);
        frame();
        CHECK(last_sound == 0x6215 && dk_state == 1);     /* it is full */
        frame();
        EQUAL(host_pointer_shown(), HOST_HINT_REFUSED);
        to_tab(2);
        frame();
        click(HOST_POINTER_LEFT);
        settle();
        CHECK(dk_state == 0 && dk_blk.n == 1 && dk_lists[2].n == 5 && dk_lists[0].total == 0x55);
        nothing_left();
    }
}

static void elsewhere(void)
{
    int i;

    test_case("the right button beside the cards asks to leave the editor");
    for (i = 0; i < 4; i++) {
        editor(5);
        host_pointer_post_move(i == 0 ? 200 : i == 1 ? 100 : i == 2 ? 30 : 450, i == 0 ? 220 : i == 1 ? 260 : i == 2 ? 30 : 100, 480, 272);
        frame();
        click(HOST_POINTER_RIGHT);
        frame();
        CHECK(dkv.popup == 4 && dk_blk.n == 0);           /* 15 cards are too few */
    }
    test_case("the middle button opens the help, also on a card");
    editor(5);
    to_card(show(TRUNK, 1));
    frame();
    save(&before);
    EQUAL(dk_help_page, 0);
    click(HOST_POINTER_MIDDLE);
    frame();
    CHECK(dk_help_page == 0xFF && untouched() && dk_state == 0);
    dk_help_page = 0;
}

/* ---- drag and drop ---- */

static void drag(int side, int tab, int to_pane)
{
    now += 5000;
    to_card(side);
    frame();
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    frame();
    host_pointer_post_move(240, 150, 480, 272);
    frame();
    if (to_pane)
        host_pointer_post_move(dkv.pane[!side].lay.x + 90, dkv.pane[!side].lay.y + 150, 480, 272);
    else
        to_tab(tab);
    frame();
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    frame();
}

/* with the pad: the window, then the tab picked in it, then accept; 0 when the window does not offer it */
static int pad_move(int tab)
{
    int k;

    frame_with(0, ACCEPT);
    if (dk_state != 1)
        return 0;
    frames(20);
    for (k = 0; k < 3; k++) {
        int to = dkv.pane[dkv.mode > 1 ? !dkv.side : dkv.side].list->tab;

        if (to == tab) {
            frame_with(0, ACCEPT);
            settle();
            return dk_state == 0;
        }
        frame_with(0, 0x20);
    }
    return 0;
}

static void drops(void)
{
    int mode, from, to, side, at, offered, moved = 0, asked = 0;

    test_case("K03 a card dropped on a tab goes there, as with the game's window");
    for (mode = 0; mode < 8; mode++) {
        for (from = 0; from < 6; from++) {
            for (to = 0; to < 6; to++) {
                for (at = 0; at < 2; at++) {
                    int twins = from == to || (from == 2 && to == 4) || (from == 4 && to == 2), want = to;

                    editor(mode);
                    if ((mode < 2 && (from == 4 || to == 4)) || show(from, at) < 0)
                        continue;
                    if (mode > 1 && to == 2 && from < 3)
                        want = 4;
                    if (to == 4 && from >= 3)
                        want = 2;                         /* the same list under its other tab */
                    offered = !twins && pad_move(want);
                    save(&with_pad);
                    editor(mode);
                    side = show(from, at);
                    save(&before);
                    drag(side, to, 0);
                    if (twins) {
                        CHECK(untouched() && dk_state == 0 && dkv.popup == 0 && sounds == 0);
                        nothing_left();
                        continue;
                    }
                    if (offered) {
                        settle();
                        CHECK(dk_state == 0);
                        save(&with_mouse);
                        /* the pad's window turned the pane to the list; the drop leaves the panes as they are */
                        CHECK(with_mouse.tab[0] == before.tab[0] && with_mouse.tab[1] == before.tab[1]);
                        with_mouse.tab[0] = with_pad.tab[0];
                        with_mouse.tab[1] = with_pad.tab[1];
                        CHECK(same(&with_pad, &with_mouse));
                        nothing_left();
                        moved++;
                    } else {                              /* not a place for this card: the window asks, and can be left */
                        CHECK(dk_state == 1 && dk_blk.n == 0);
                        frames(30);
                        CHECK(dk_state == 1);
                        frame_with(0, CANCEL);
                        settle();
                        save(&with_mouse);
                        editor(mode);
                        show(from, at);
                        frame_with(0, ACCEPT);
                        frames(30);
                        frame_with(0, CANCEL);
                        settle();
                        save(&with_pad);
                        CHECK(same(&with_pad, &with_mouse) && dk_blk.n == 0 && dk_state == 0);
                        nothing_left();
                        asked++;
                    }
                }
            }
        }
    }
    CHECK(moved > 60);
    CHECK(asked > 20);
    test_case("K03 a card dropped on the other pane goes to the list it shows");
    for (mode = 2; mode < 8; mode++) {
        editor(mode);
        side = show(TRUNK, 2);
        drag(side, 0, 1);
        settle();
        CHECK(dk_blk.n == 1 && dk_lists[0].n == 16 && dk_lists[0].ents[15].id == 4020 && dk_lists[TRUNK].ents[2].count == 2);
        editor(mode);
        side = show(0, 1);
        drag(side, 0, 1);
        settle();
        CHECK(dk_blk.n == 1 && dk_lists[0].n == 14 && dk_lists[TRUNK].n == 15);
        nothing_left();
    }
    test_case("a rented card dropped on the trunk goes back to the partner");
    editor(5);
    side = show(0, 14);
    drag(side, 3, 0);
    settle();
    CHECK(dk_lists[5].n == 3 && dk_lists[TRUNK].n == 14 && dk_blk.n == 1);
    test_case("K04, K05 a drop that the game refuses");
    editor(5);
    for (at = 0; dk_lists[0].total < 0x55; at++)
        put(0, 6000 + 10 * at, 1, 0);
    save(&before);
    side = show(TRUNK, 1);
    drag(side, 0, 0);
    frames(30);
    CHECK(dk_state == 1 && untouched() == 0);             /* the card is in the window, which says that the deck is full */
    click(HOST_POINTER_LEFT);
    frame();
    CHECK(last_sound == 0x6215 || last_sound == 0x6214);
    click(HOST_POINTER_RIGHT);
    settle();
    CHECK(untouched() && dk_state == 0);
    nothing_left();
    editor(5);
    dk_lists[TRUNK].ents[1].id = 4098;
    save(&before);
    side = show(TRUNK, 1);
    drag(side, 0, 0);
    CHECK(dkv.popup == 2 && dk_popup_arg == 5 && untouched() && last_sound == 0x621A);
    nothing_left();
}

static void holding(void)
{
    int side;

    test_case("the card follows the pointer, and the cursor stays on it");
    editor(5);
    side = show(TRUNK, 3);
    save(&before);
    to_card(side);
    frame();
    frame();
    EQUAL(pict_id, 0);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    frame();
    EQUAL(pict_id, 0);
    host_pointer_post_move(300, 90, 480, 272);
    frame();
    CHECK(last_sound == 0x6212 && pict_id == 4030 && pict_x == 300 - 11 && pict_y == 90 - 15);
    host_pointer_post_move(100, 90, 480, 272);
    host_pointer_post_wheel(-1);
    frame();
    frame();
    CHECK(pict_id == 4030 && pict_x == 100 - 11 && dkv.side == 1 && dkv.pane[0].top == 0 && sounds == 0);
    EQUAL(host_pointer_shown(), HOST_HINT_DRAGGING);
    test_case("the right button lets it go where it was");
    host_pointer_post_button(HOST_POINTER_RIGHT, 1);
    host_pointer_post_button(HOST_POINTER_RIGHT, 0);
    frame();
    CHECK(last_sound == 0x6214 && dkv.popup == 0);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    frames(3);
    CHECK(untouched() && dk_state == 0 && pict_id == 0 && dkv.popup == 0);
    test_case("a drop beside the panes, on its own list, or outside of the picture is none");
    editor(5);
    side = show(TRUNK, 3);
    save(&before);
    to_card(side);
    frame();
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    frame();
    host_pointer_post_move(200, 262, 480, 272);
    frame();
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    frames(3);
    CHECK(untouched() && dk_state == 0 && dkv.popup == 0);
    drag(1, 3, 0);
    CHECK(untouched() && dk_state == 0);
    now += 5000;
    to_card(1);
    frame();
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    frame();
    host_pointer_post_move(90, 100, 480, 272);
    frame();
    host_pointer_post_leave();
    frames(3);
    CHECK(untouched() && dk_state == 0 && pict_id == 0);
    test_case("nor one whose last place in the picture was a pane, nor one that the pad ends");
    for (side = 0; side < 2; side++) {
        now += 5000;
        to_card(1);
        frame();
        host_pointer_post_button(HOST_POINTER_LEFT, 1);
        frame();
        host_pointer_post_move(90, 100, 480, 272);
        frame();
        if (side)
            frame_with(0x200, 0);
        else
            host_pointer_post_move(90, 300, 480, 272);
        host_pointer_post_button(HOST_POINTER_LEFT, 0);
        frames(3);
        CHECK(untouched() && dk_state == 0 && dkv.popup == 0 && pict_id == 0);
    }
    test_case("a double click still opens the action menu, and moves nothing");
    to_card(1);
    frame();
    now += 5000;
    click(HOST_POINTER_LEFT);
    frame();
    click(HOST_POINTER_LEFT);
    frame();
    EQUAL(action, 1);
    CHECK(untouched());
}

static void window(void)
{
    test_case("the window of a move: the wheel, resting on a tab, a click on it or beside");
    editor(5);
    show(TRUNK, 1);
    save(&before);
    frame_with(0, ACCEPT);
    frames(20);
    to_tab(2);
    frame();
    CHECK(dkv.pane[0].list->tab == 2 && last_sound == 0x6212 && dk_state == 1);
    frame();
    CHECK(sounds == 0 && host_pointer_shown() == HOST_HINT_CLICKABLE);
    to_tab(1);                                            /* not offered */
    frame();
    EQUAL(dkv.pane[0].list->tab, 2);
    click(HOST_POINTER_LEFT);
    frame();
    EQUAL(last_sound, 0x6214);
    settle();
    CHECK(untouched() && dk_state == 0);
    nothing_left();
    show(TRUNK, 1);
    frame_with(0, ACCEPT);
    frames(20);
    host_pointer_post_move(60, 60, 480, 272);             /* on the window */
    frame();
    click(HOST_POINTER_LEFT);
    settle();
    CHECK(dk_state == 0 && dk_blk.n == 1);
    test_case("the wheel turns the list the card would go to");
    editor(5);
    for (partner = 0; partner < 40; partner++)
        put(0, 6000 + 10 * partner, 1, 0);
    show(TRUNK, 1);
    frame_with(0, ACCEPT);
    frames(20);
    to_tab(0);
    frame();
    host_pointer_post_move(60, 200, 480, 272);
    frame();
    host_pointer_post_wheel(-1);
    frame();
    EQUAL(dkv.pane[0].top, 8);
    EQUAL(dk_state, 1);
}

static void undo(void)
{
    static const int to[3] = { 0, 2, TRUNK };
    static State start;
    int mode, i, side;

    test_case("K06 every move of the mouse can be taken back");
    for (mode = 0; mode < 8; mode++) {
        for (i = 0; i < 3; i++) {
            editor(mode);
            side = show(to[i] == TRUNK ? 0 : TRUNK, 3);
            save(&start);
            drag(side, to[i], 0);
            settle();
            EQUAL(dk_undo_count, 1);
            frame_with(0x200, 1);
            settle();
            frame();
            save(&with_mouse);
            CHECK(with_mouse.history == 0 && with_mouse.n[0] == start.n[0] && with_mouse.n[2] == start.n[2] && with_mouse.n[TRUNK] == start.n[TRUNK]);
            CHECK(memcmp(with_mouse.total, start.total, sizeof(start.total)) == 0);
            nothing_left();
        }
    }
}

void suite(void)
{
    quick();
    elsewhere();
    drops();
    holding();
    window();
    undo();
}
