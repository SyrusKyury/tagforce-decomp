/* The card selection (rental, conversion machine, trade) with the mouse: the whole screen runs, and every move is compared with what the
   pad leaves behind. */
#include "check.h"
#include "libselect_card.h"
#include "menu.h"
#include "host_pointer_deck.h"

#define ACCEPT 0x4000
#define CANCEL 0x2000

extern unsigned int pad[20];
extern int sounds, last_sound, name_inputs, saved, info_opened, mark_mode;
extern int drawn, card_x[256], card_y[256], card_id[256], bars, bar_x[2], bar_y[2], bar_h[2], bar_pos[2], held_id;
extern MenuWidget sc_popup;
extern struct { unsigned short step; unsigned char focus : 2; unsigned short *order; unsigned char sort : 6, dir : 2; int base_y; MenuWidget *keys, *dirs; } *sc_sort_menu;
extern struct { unsigned short step; unsigned char sub, alt : 1, col : 4, page : 4; unsigned int mask[2]; MenuWidget *kinds, *vals; } *sc_fmenu;
extern struct { unsigned short step, sstep; unsigned char focus : 2; unsigned short word[0x20], progress; MenuWidget *menu, *hist, *bar; } *sc_word;
int memcmp(const void *a, const void *b, unsigned int n);
int heap_used(void);
void heap_empty(void);
void sc_set_mode(unsigned short mode);
void sc_select_tab(unsigned short side, unsigned short tab, unsigned short how);
unsigned int sc_tab_pos(unsigned short i);
ScEnt *sc_cur_entry(unsigned short side);
void sc_update_anim(void);
void sc_update_input(void);
void libselect_card_08807630(void);

static ScEnt ents[2][400];
static unsigned short order[2][400];
static unsigned int now;

/* ---- the screen ---- */

static void draw(void)
{
    drawn = bars = held_id = 0;
    libselect_card_08807630();
}

static void frame_with(unsigned int down, unsigned int trig)
{
    draw();
    pad[4] = pad[5] = 0x80;
    sounds = last_sound = 0;
    pad[0] = pad[1] = host_pointer_begin_frame(down | trig, CANCEL, now += 33);
    pad[0] |= down | trig;
    pad[1] |= trig;
    pad[2] = 0;
    pad[3] = trig;
    if (sc.state < 9) {                                   /* the frame of libselect_card_088041C4 */
        sc_update_anim();
        sc_update_input();
    }
}

static void frame(void) { frame_with(0, 0); }

static void frames(int n)
{
    while (n-- > 0)
        frame();
}

static void put(int list, int id, int count, int rank)
{
    ScList *l = &sc.list[list];
    ScEnt *e = &l->ents[l->n];

    memset(e, 0, sizeof(*e));
    e->id = id;
    e->count = count;
    e->rank = rank;
    l->order[l->count++] = l->n++;
    l->total += count;
}

static void screen(int kind, int mode, int chosen)
{
    int i;

    host_pointer_post_leave();
    host_pointer_begin_frame(0, CANCEL, now += 5000);
    heap_empty();
    memset(&scv, 0, sizeof(scv));
    memset(&sc, 0, sizeof(sc));
    sc.kind = kind;
    for (i = 0; i < 2; i++) {
        sc.list[i].tab = i;
        sc.list[i].ents = ents[i];
        sc.list[i].order = order[i];
        sc.list[i].sort = 1;
    }
    for (i = 0; i < 90; i++)
        put(0, 4000 + i, 1 + i % 3, 4);
    for (i = 0; i < chosen; i++)
        put(1, 5000 + i, 1, 4);
    scv.pane[0].list = &sc.list[0];
    scv.pane[1].list = &sc.list[1];
    sc_set_mode(mode);
    sc.state = 1;
    name_inputs = saved = info_opened = mark_mode = 0;
    frame();
}

static void settle(void)
{
    int i;

    frame();
    for (i = 0; i < 200 && sc.state == 2; i++)
        frame();
    frame();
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

/* shows `list` with the cursor on its card `at`, which is on the first page; the pane it is in */
static int show(int list, int at)
{
    int side = scv.mode > 1 && list == 1;
    ScPane *p = &scv.pane[side];

    sc_select_tab(side, list - side, 2);
    scv.side = side;
    p->top = 0;
    p->cx = p->list_mode ? 0 : at % p->lay.cols;
    p->cy = p->list_mode ? at : at / p->lay.cols;
    return side;
}

static void to_cursor(void)
{
    ScPane *p = &scv.pane[scv.side];

    if (p->list_mode)
        move(p->lay.x + p->lay.row_x + 30, p->lay.y + p->lay.row_y + p->cy * p->lay.row_h + 10);
    else
        move(p->lay.x + p->lay.grid_x + p->cx * p->lay.cell_w + 10, p->lay.y + p->lay.grid_y + p->cy * p->lay.cell_h + 10);
}

static void to_tab(int list)
{
    unsigned int at = sc_tab_pos(list);

    move(scv.pane[scv.mode > 1 && list].lay.x + (at & 0xFFFF) + (at >> 16) / 2, 30);
}

/* ---- what a move leaves behind ---- */

typedef struct State {
    int n[2], count[2], total[2], history, popup, state, tab[2];
    ScEnt ents[2][120];
    unsigned short order[2][120];
    unsigned char hist[8][10];
} State;

static State before, with_pad, with_mouse;

static void save(State *s)
{
    int i, k;

    memset(s, 0, sizeof(*s));
    for (i = 0; i < 2; i++) {
        ScList *l = &sc.list[i];

        s->n[i] = l->n;
        s->count[i] = l->count;
        s->total[i] = l->total;
        for (k = 0; k < l->n; k++) {
            s->ents[i][k] = l->ents[k];
            s->ents[i][k].marked = 0;  /* set when the cursor rests on a card for 16 frames */
        }
        for (k = 0; k < l->count; k++)
            s->order[i][k] = l->order[k];
        s->tab[i] = scv.pane[i].list->tab;
    }
    s->history = sc.nhist;
    for (i = 0; i < sc.nhist; i++) {
        memcpy(s->hist[i], &sc.hist[i], 10);
        s->hist[i][1] = 0;             /* the game leaves this byte as it is on the stack */
    }
    s->popup = scv.popup;
    s->state = sc.state;
}

static int same(const State *a, const State *b) { return memcmp(a, b, sizeof(*a)) == 0; }

/* ---- the cases ---- */

static void panes(void)
{
    int kind, mode, i, n, side, x[256], y[256], id[256];

    test_case("every card of every layout, where it is drawn");
    for (mode = 0; mode < 8; mode++) {
        screen(mode % 3, mode, 3);
        scv.pane[0].top = scv.pane[0].list_mode ? 5 : scv.pane[0].lay.cols;
        draw();
        n = drawn;
        CHECK(n >= 7);
        for (i = 0; i < n; i++) {
            x[i] = card_x[i];
            y[i] = card_y[i];
            id[i] = card_id[i];
        }
        for (i = 0; i < n; i++) {
            move(x[i] + 1 + 20 * (i % 2), y[i] + 2 + 26 * (i % 2));
            frame();
            CHECK(sc_cur_entry(scv.side) && sc_cur_entry(scv.side)->id == id[i]);
            EQUAL(sounds, i != 0);
        }
        frame();
        CHECK(host_pointer_shown() == HOST_HINT_CLICKABLE && sounds == 0);
    }
    test_case("the tabs");
    for (kind = 0; kind < 3; kind++) {
        for (mode = 0; mode < 8; mode++) {
            screen(kind, mode, 2);
            to_tab(1);
            press(HOST_POINTER_LEFT);
            frame();
            side = mode > 1;
            CHECK(scv.side == side && scv.pane[side].list->tab == 1 && last_sound == (side ? 0x6212 : 0x621B));
            to_tab(0);
            press(HOST_POINTER_LEFT);
            frame();
            CHECK(scv.side == 0 && scv.pane[0].list->tab == 0);
        }
    }
    test_case("the icons at the foot of both panes");
    for (side = 0; side < 2; side++) {
        for (i = 0; i < 3; i++) {
            screen(1, 5, 3);
            scv.pane[side].list->filter = 2;
            click(scv.pane[side].lay.x + 3 + (i ? i * 19 : 0) + 8, scv.pane[side].lay.y + scv.pane[side].lay.h - 18 + 8);
            EQUAL(scv.side, side);
            CHECK(i == 1 ? sc.state == 1 && scv.pane[side].list->dir == 1 && last_sound == 0x6212 : sc.state == (i ? 5 : 4) && last_sound == 0x6216);
        }
    }
    screen(1, 5, 3);
    click(3 + 38 + 8, 38 + 203 - 18 + 8);                 /* no filter, no icon */
    EQUAL(sc.state, 1);
    scv.pane[0].list->sort = 0;
    click(3 + 8, 38 + 203 - 18 + 8);
    EQUAL(sc.state, 1);
    screen(1, 5, 3);
    sc_set_mode(1);
    click(243 + 8, 38 + 203 - 18 + 8);                    /* where the icon of a second pane was */
    CHECK(sc.state == 1 && scv.side == 0);
    test_case("the wheel, the scroll bar and the text of the card");
    for (mode = 0; mode < 8; mode++) {
        ScPane *p = &scv.pane[0];

        screen(0, mode, 3);
        n = p->list_mode ? 1 : p->lay.cols;
        move(p->lay.x + 60, 100);
        frame();
        host_pointer_post_wheel(-1);
        frame();
        CHECK(p->top == n && last_sound == 0x6212);
        for (i = 0; i < 40; i++) {
            host_pointer_post_wheel(-4);
            frame();
        }
        EQUAL(p->top, ((90 + n - 1) / n - (p->list_mode ? p->lay.rows : p->lay.grid_rows)) * n);
        draw();
        move(bar_x[0] + 4, bar_y[0] + bar_h[0] - 5);
        host_pointer_post_button(HOST_POINTER_LEFT, 1);
        frame();
        move(bar_x[0] - 40, 5);
        frame();
        EQUAL(p->top, 0);
        host_pointer_post_button(HOST_POINTER_LEFT, 0);
        frame();
        CHECK(scv.pane[1].top == 0 && sc.state == 1);
        scv.cursor.scroll.max = scv.scroll_max = 0x700;
        scv.cursor.scroll.pos = scv.scroll_pos = 0;
        move(60, mode < 4 ? 200 : 260);
        host_pointer_post_wheel(-1);
        frame();
        CHECK(mode < 4 ? scv.cursor.scroll.pos == 0x400 && scv.scroll_pos == 0 : scv.scroll_pos == 0x400 && scv.cursor.scroll.pos == 0);
        host_pointer_post_wheel(-3);
        frame();
        CHECK(scv.cursor.scroll.pos + scv.scroll_pos == 0x700);
        host_pointer_post_wheel(3);
        frame();
        CHECK(scv.cursor.scroll.pos + scv.scroll_pos == 0);
    }
}

static void moves(void)
{
    int kind, mode, from, how, at, side, done = 0;

    test_case("the right button and a drop leave what the accept button leaves");
    for (kind = 0; kind < 3; kind++) {
        for (mode = 0; mode < 8; mode++) {
            for (from = 0; from < 2; from++) {
                for (at = 0; at < 2; at++) {
                    screen(kind, mode, 2);
                    show(from, at);
                    save(&before);
                    frame_with(0, ACCEPT);
                    settle();
                    save(&with_pad);
                    CHECK(!same(&before, &with_pad) && with_pad.history == 1);
                    for (how = 0; how < 3; how++) {       /* right button, drop on the tab, drop on the other pane */
                        if (how == 2 && mode < 2)
                            continue;
                        screen(kind, mode, 2);
                        side = show(from, at);
                        to_cursor();
                        if (how == 0) {
                            scv.side = 0;
                            scv.pane[side].cx = scv.pane[side].cy = 0;
                            press(HOST_POINTER_RIGHT);    /* in the frame in which the pointer arrives */
                        } else {
                            frame();
                            host_pointer_post_button(HOST_POINTER_LEFT, 1);
                            frame();
                            move(240, 160);
                            frame();
                            EQUAL(last_sound, 0x6212);
                            draw();
                            CHECK(held_id == sc_cur_entry(side)->id && card_x[drawn - 1] == 240 - 11 && card_y[drawn - 1] == 160 - 15);
                            if (how == 1)
                                to_tab(!from);
                            else
                                move(scv.pane[!side].lay.x + 90, 180);
                            frame();
                            frame();
                            EQUAL(host_pointer_shown(), HOST_HINT_DRAGGING);
                            host_pointer_post_button(HOST_POINTER_LEFT, 0);
                        }
                        frame();
                        CHECK(last_sound == 0x6213 && sc.state == 2);
                        if (how) {
                            draw();                       /* it flies from there, unless the list scrolls first */
                            CHECK(card_x[drawn - 1] == host_pointer()->x - 11 && card_y[drawn - 1] == host_pointer()->y - 15);
                        }
                        settle();
                        save(&with_mouse);
                        CHECK(same(&with_pad, &with_mouse) && heap_used() == 0);
                        done++;
                    }
                }
            }
        }
    }
    CHECK(done > 200);
    test_case("the limits of the calling screen, with the game's message");
    for (kind = 0; kind < 3; kind++) {
        for (how = 0; how < 2; how++) {
            screen(kind, 5, kind == 0 ? 50 : kind == 1 ? 99 : 5);
            show(0, 4);
            save(&before);
            to_cursor();
            frame();
            if (how == 0) {
                press(HOST_POINTER_RIGHT);
            } else {
                host_pointer_post_button(HOST_POINTER_LEFT, 1);
                frame();
                move(300, 160);
                frame();
                host_pointer_post_button(HOST_POINTER_LEFT, 0);
            }
            frame();
            EQUAL(last_sound, 0x621A);
            CHECK(scv.popup == 2 && sc.nhist == 0);
            frames(12);
            click(sc_popup.def.x + sc_popup.def.w / 2, menu_cursor_y(&sc_popup.menu, &sc_popup.def) + 1 + 10 + 12);
            frames(30);
            save(&with_mouse);
            CHECK(same(&before, &with_mouse));
        }
    }
    test_case("a card that the partner may not lend stays, with the sound of refusal");
    screen(0, 5, 1);
    show(0, 4);
    sc_cur_entry(0)->rank = 1;
    save(&before);
    to_cursor();
    frame();
    press(HOST_POINTER_RIGHT);
    frame();
    EQUAL(last_sound, 0x6215);
    save(&with_mouse);
    CHECK(same(&before, &with_mouse));
    test_case("a drop on its own list, beside the panes, or ended by the right button");
    for (how = 0; how < 3; how++) {
        screen(1, 5, 2);
        show(0, 4);
        save(&before);
        to_cursor();
        frame();
        host_pointer_post_button(HOST_POINTER_LEFT, 1);
        frame();
        if (how == 0)
            move(100, 180);
        else if (how == 1)
            move(200, 260);
        else
            move(300, 180);
        frame();
        if (how == 2) {
            press(HOST_POINTER_RIGHT);
            frame();
            EQUAL(last_sound, 0x6214);
        }
        host_pointer_post_button(HOST_POINTER_LEFT, 0);
        frames(3);
        save(&with_mouse);
        CHECK(same(&before, &with_mouse) && sc_cur_entry(0)->id == 4004);
    }
}

static void leaving(void)
{
    int kind;
    MenuItemDef *d = &sc_popup.def;

    test_case("the right button beside the cards asks, and yes saves and leaves");
    for (kind = 0; kind < 3; kind++) {
        screen(kind, 5, 2);
        move(100, 260);
        frame();
        press(HOST_POINTER_RIGHT);
        frame();
        CHECK(scv.popup == 3 && last_sound == 0x621A);
        frames(12);
        press(HOST_POINTER_RIGHT);
        frames(30);
        CHECK(scv.popup == 0 && sc.state == 1 && saved == 0);
        press(HOST_POINTER_RIGHT);
        frames(14);
        click(d->x + d->w / 2 - 0x46 + 30, menu_cursor_y(&sc_popup.menu, d) + 1 + 10 + 12);
        frames(30);
        CHECK(sc.state >= 9 && saved == 1);
    }
}

/* ---- the windows ---- */

static void to_item(MenuWidget *m, int i, int *x, int *y)
{
    *x = m->def.x + m->def.pad_l + 4 + 40;
    *y = menu_cursor_y(&m->menu, &m->def) + 1 + m->item_h * i + m->item_h / 2;
}

/* the action menu, by a double click on a card */
static void action_menu(int kind)
{
    screen(kind, 5, 2);
    show(0, 3);
    to_cursor();
    frame();
    press(HOST_POINTER_LEFT);
    frame();
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(sc.state == 3 && last_sound == 0x6216 && sc_action->ent == &sc.list[0].ents[3]);
    frames(14);
}

static void pick(int k)
{
    int x, y;

    to_item(sc_action->menu, k, &x, &y);
    click(x, y + (k > 1 ? 4 : 0) + (k > 4 ? 4 : 0));
}

static void pick_sub(int i)
{
    int x, y;

    to_item(sc_action->sub, i, &x, &y);
    click(x, y);
}

static void windows(void)
{
    int i, x, y;
    MenuItemDef *d;

    test_case("the action menu and the undo");
    action_menu(1);
    pick(5);
    EQUAL(last_sound, 0x6215);
    pick(0);
    frames(40);
    CHECK(info_opened == 1 && sc.state == 3);
    click(20, 250);
    EQUAL(last_sound, 0x6214);
    frames(20);
    CHECK(sc.state == 1 && sc_action == 0);
    show(0, 3);
    to_cursor();
    now += 5000;
    press(HOST_POINTER_RIGHT);
    settle();
    CHECK(sc.nhist == 1 && sc.list[1].n == 3);
    now += 5000;
    press(HOST_POINTER_LEFT);
    frame();
    press(HOST_POINTER_LEFT);
    frames(15);
    pick(6);
    frames(100);
    CHECK(sc.state == 1 && sc.nhist == 0 && sc.list[1].n == 2);
    test_case("clearing the list");
    action_menu(2);
    pick(3);
    frames(30);
    click(20, 250);
    frames(20);
    CHECK(sc.state == 3 && sc_action->step == 0 && sc.list[1].n == 2);
    pick(3);
    frames(30);
    pick_sub(1);
    frames(50);
    CHECK(sc.state == 1 && sc.list[1].n == 0);
    test_case("the layouts");
    action_menu(1);
    pick(4);
    frames(30);
    d = &sc_action->sub->def;
    y = menu_cursor_y(&sc_action->sub->menu, d) + 1;
    for (i = 0; i < 8; i++) {
        move(d->x + d->pad_l + 4 + i % 4 * 36 + 16, y + i / 4 * 20 + 8);
        frame();
        EQUAL(scv.mode, i);
    }
    click(20, 250);
    frames(20);
    CHECK(scv.mode == 5 && sc.state == 3);
    pick(4);
    frames(30);
    click(d->x + d->pad_l + 4 + 2 * 36 + 16, y + 8);
    frames(50);
    CHECK(scv.mode == 2 && sc.state == 1);
    test_case("the marks");
    action_menu(1);
    pick(2);
    frames(30);
    pick_sub(3);
    frames(50);
    pick_sub(1);
    frames(50);
    EQUAL(sc_action->step, 5);
    d = &sc_action->sub->def;
    click(d->x + d->w / 2 - 0x46 + 30, menu_cursor_y(&sc_action->sub->menu, d) + 1 + 10 + 12);
    frames(50);
    CHECK(mark_mode == 1 && sc.state == 1);
    test_case("the sort menu");
    action_menu(1);
    pick(2);
    frames(30);
    pick_sub(0);
    frames(40);
    EQUAL(sc.state, 4);
    to_item(sc_sort_menu->keys, 5, &x, &y);
    move(x, y);
    frame();
    EQUAL(sc.list[0].sort, 6);
    frame();                                              /* the direction follows the key */
    to_item(sc_sort_menu->dirs, 1, &x, &y);
    click(x, y);
    frames(30);
    CHECK(sc.state == 1 && sc.list[0].sort == 6 && sc.list[0].dir == 1);
    action_menu(1);
    pick(2);
    frames(30);
    pick_sub(0);
    frames(40);
    to_item(sc_sort_menu->keys, 5, &x, &y);
    move(x, y);
    frame();
    click(20, 250);
    frames(30);
    CHECK(sc.state == 1 && sc.list[0].sort == 1);
    test_case("the filter");
    for (i = 0; i < 2; i++) {
        action_menu(1);
        pick(2);
        frames(30);
        pick_sub(1);
        frames(40);
        EQUAL(sc.state, 5);
        to_item(sc_fmenu->kinds, 1, &x, &y);
        click(x, y);
        frames(30);
        d = &sc_fmenu->vals->def;
        click(d->x + d->pad_l + 4 + 2 * 0x19 + 12, menu_cursor_y(&sc_fmenu->vals->menu, d) + 1 + 0x19 + 12);
        CHECK(sc_fmenu->mask[0] == 1u << 8 && sc_fmenu->sub == 0);
        if (i) {
            click(20, 250);
            frames(30);
            EQUAL(sc_fmenu->step, 0);
            click(20, 250);
            frames(30);
            CHECK(sc.state == 1 && scv.popup == 0 && sc.list[0].filter == 0);
        } else {
            click(d->x + d->w / 2, d->y + d->h - d->pad_b - 5 - 12);
            frames(60);
            CHECK(sc.state == 1 && scv.popup == 4 && sc.list[0].filter == 2);
        }
    }
    test_case("the search");
    action_menu(1);
    sc.words[0][0] = 'x';
    sc.words[1][0] = 'y';
    pick(2);
    frames(30);
    pick_sub(2);
    frames(40);
    EQUAL(sc.state, 6);
    to_item(sc_word->hist, 1, &x, &y);
    click(x, y);
    frames(12);
    CHECK(sc_word->word[0] == 'y' && sc_word->focus == 2 && sc_word->step == 0);
    d = &sc_word->menu->def;
    x = d->x + d->pad_l + 4;
    y = menu_cursor_y(&sc_word->menu->menu, d) + 1;
    click(x + 100, y + 5);
    CHECK(name_inputs == 1 && sc_word->focus == 0);
    frames(30);
    click(x + 0xD6 + 30, y + 12);
    frames(80);
    CHECK(sc.state == 1 && scv.popup == 4 && sc.list[0].filter == 8);
}

void suite(void)
{
    panes();
    moves();
    leaving();
    windows();
}
