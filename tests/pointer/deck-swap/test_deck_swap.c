/* The deck swap between two duels of a match with the mouse: the whole screen runs, and every move is compared with what the pad leaves
   behind. The lists are 0 the main deck, 1 the extra deck, which stays, and 2 the side deck. */
#include "check.h"
#include "libdeck_swap.h"
#include "menu.h"
#include "host_pointer_deck.h"

#define ACCEPT 0x4000
#define CANCEL 0x2000

extern unsigned int pad[20];
extern int sounds, last_sound, name_inputs, saved, info_opened, mark_mode;
extern int drawn, card_x[256], card_y[256], card_id[256], bars, bar_x[2], bar_y[2], bar_h[2], bar_pos[2], held_id;
extern MenuWidget ds_popup;
extern struct { unsigned short step; unsigned char focus : 2; unsigned short *order; unsigned char sort : 6, dir : 2; int base_y; MenuWidget *keys, *dirs; } *ds_sort_menu;
extern struct { unsigned short step; unsigned char sub, alt : 1, col : 4, page : 4; unsigned int mask[2]; MenuWidget *kinds, *vals; } *ds_fmenu;
extern struct { unsigned short step, sstep; unsigned char focus : 2; unsigned short word[0x20], progress; MenuWidget *menu, *hist, *bar; } *ds_word;
int memcmp(const void *a, const void *b, unsigned int n);
int heap_used(void);
void heap_empty(void);
void ds_set_mode(unsigned short mode);
void ds_select_tab(unsigned short side, unsigned short tab, unsigned short how);
unsigned int ds_tab_pos(unsigned short i);
DsEnt *ds_cur_entry(unsigned short side);
void libdeck_swap_08806654(void);
int libdeck_swap_088158E0(void);

static DsEnt ents[3][400];
static unsigned short order[3][400];
static RecipeData deck;
static unsigned int now;

/* ---- the screen ---- */

static void draw(void)
{
    drawn = bars = held_id = 0;
    libdeck_swap_08806654();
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
    if (ds.state < 9)
        libdeck_swap_088158E0();
}

static void frame(void) { frame_with(0, 0); }

static void frames(int n)
{
    while (n-- > 0)
        frame();
}

static void put(int list, int id, int count)
{
    DsList *l = &ds.list[list];
    DsEnt *e = &l->ents[l->n];

    memset(e, 0, sizeof(*e));
    e->id = id;
    e->count = count;
    l->order[l->count++] = l->n++;
    l->total += count;
}

static void screen(int mode, int side)
{
    int i;

    host_pointer_post_leave();
    host_pointer_begin_frame(0, CANCEL, now += 5000);
    heap_empty();
    memset(&dsv, 0, sizeof(dsv));
    memset(&ds, 0, sizeof(ds));
    ds.deck = &deck;
    deck.n_main = 90;
    for (i = 0; i < 3; i++) {
        ds.list[i].tab = i;
        ds.list[i].ents = ents[i];
        ds.list[i].order = order[i];
        ds.list[i].sort = 1;
    }
    for (i = 0; i < 90; i++)
        put(0, 4000 + i, 1);
    for (i = 0; i < 4; i++)
        put(1, 5000 + i, 1);
    for (i = 0; i < side; i++)
        put(2, 6000 + i, 1);
    dsv.pane[0].list = &ds.list[0];
    dsv.pane[1].list = &ds.list[2];
    ds_set_mode(mode);
    ds.state = 1;
    name_inputs = saved = info_opened = mark_mode = 0;
    frame();
}

static void settle(void)
{
    int i;

    frame();
    for (i = 0; i < 200 && ds.state == 2; i++)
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
    int side = dsv.mode > 1 && list == 2;
    DsPane *p = &dsv.pane[side];

    ds_select_tab(side, list - 2 * side, 2);
    dsv.side = side;
    p->top = 0;
    p->cx = p->list_mode ? 0 : at % p->lay.cols;
    p->cy = p->list_mode ? at : at / p->lay.cols;
    return side;
}

static void to_cursor(void)
{
    DsPane *p = &dsv.pane[dsv.side];

    if (p->list_mode)
        move(p->lay.x + p->lay.row_x + 30, p->lay.y + p->lay.row_y + p->cy * p->lay.row_h + 10);
    else
        move(p->lay.x + p->lay.grid_x + p->cx * p->lay.cell_w + 10, p->lay.y + p->lay.grid_y + p->cy * p->lay.cell_h + 10);
}

static void to_tab(int list)
{
    unsigned int at = ds_tab_pos(list);

    move(dsv.pane[dsv.mode > 1 && list == 2].lay.x + (at & 0xFFFF) + (at >> 16) / 2, 30);
}

/* ---- what a move leaves behind ---- */

typedef struct State {
    int n[3], count[3], total[3], history, popup, state, tab[2];
    DsEnt ents[3][120];
    unsigned short order[3][120];
    unsigned char hist[8][10];
} State;

static State before, with_pad, with_mouse;

static void save(State *s)
{
    int i, k;

    memset(s, 0, sizeof(*s));
    for (i = 0; i < 3; i++) {
        DsList *l = &ds.list[i];

        s->n[i] = l->n;
        s->count[i] = l->count;
        s->total[i] = l->total;
        for (k = 0; k < l->n; k++) {
            s->ents[i][k] = l->ents[k];
            s->ents[i][k].marked = 0;  /* set when the cursor rests on a card for 16 frames */
        }
        for (k = 0; k < l->count; k++)
            s->order[i][k] = l->order[k];
    }
    s->tab[0] = dsv.pane[0].list->tab;
    s->tab[1] = dsv.pane[1].list->tab;
    s->history = ds.nhist;
    for (i = 0; i < ds.nhist; i++) {
        memcpy(s->hist[i], &ds.hist[i], 10);
        s->hist[i][1] = 0;             /* the game leaves this byte as it is on the stack */
    }
    s->popup = dsv.popup;
    s->state = ds.state;
}

static int same(const State *a, const State *b) { return memcmp(a, b, sizeof(*a)) == 0; }

/* ---- the cases ---- */

static void panes(void)
{
    int mode, i, n, side, x[256], y[256], id[256];

    test_case("every card of every layout, where it is drawn");
    for (mode = 0; mode < 8; mode++) {
        screen(mode, 3);
        dsv.pane[0].top = dsv.pane[0].list_mode ? 5 : dsv.pane[0].lay.cols;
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
            CHECK(ds_cur_entry(dsv.side) && ds_cur_entry(dsv.side)->id == id[i]);
            EQUAL(sounds, i != 0);
        }
        frame();
        CHECK(host_pointer_shown() == HOST_HINT_CLICKABLE && sounds == 0);
    }
    test_case("the tabs");
    for (mode = 0; mode < 8; mode++) {
        screen(mode, 2);
        for (i = 0; i < 6; i++) {
            int to = (i + 1) % 3, was;

            side = mode > 1 && to == 2;
            was = dsv.pane[side].list->tab;
            to_tab(to);
            press(HOST_POINTER_LEFT);
            frame();
            CHECK(dsv.side == side && dsv.pane[side].list->tab == to && last_sound == (was == to ? 0x6212 : 0x621B));
        }
    }
    test_case("the icons at the foot of both panes");
    for (side = 0; side < 2; side++) {
        for (i = 0; i < 3; i++) {
            screen(5, 3);
            dsv.pane[side].list->filter = 2;
            click(dsv.pane[side].lay.x + 3 + (i ? i * 19 : 0) + 8, dsv.pane[side].lay.y + dsv.pane[side].lay.h - 18 + 8);
            EQUAL(dsv.side, side);
            CHECK(i == 1 ? ds.state == 1 && dsv.pane[side].list->dir == 1 && last_sound == 0x6212 : ds.state == (i ? 5 : 4) && last_sound == 0x6216);
        }
    }
    screen(5, 3);
    click(3 + 38 + 8, 38 + 203 - 18 + 8);                 /* no filter, no icon */
    EQUAL(ds.state, 1);
    dsv.pane[0].list->sort = 0;
    click(3 + 8, 38 + 203 - 18 + 8);
    EQUAL(ds.state, 1);
    screen(5, 3);
    ds_set_mode(1);
    click(243 + 8, 38 + 203 - 18 + 8);                    /* where the icon of a second pane was */
    CHECK(ds.state == 1 && dsv.side == 0);
    test_case("the wheel, the scroll bar and the text of the card");
    for (mode = 0; mode < 8; mode++) {
        DsPane *p = &dsv.pane[0];

        screen(mode, 3);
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
        CHECK(dsv.pane[1].top == 0 && ds.state == 1);
        dsv.cursor.scroll.max = dsv.scroll_max = 0x700;
        dsv.cursor.scroll.pos = dsv.scroll_pos = 0;
        move(60, mode < 4 ? 200 : 260);
        host_pointer_post_wheel(-1);
        frame();
        CHECK(mode < 4 ? dsv.cursor.scroll.pos == 0x400 && dsv.scroll_pos == 0 : dsv.scroll_pos == 0x400 && dsv.cursor.scroll.pos == 0);
        host_pointer_post_wheel(-3);
        frame();
        CHECK(dsv.cursor.scroll.pos + dsv.scroll_pos == 0x700);
        host_pointer_post_wheel(3);
        frame();
        CHECK(dsv.cursor.scroll.pos + dsv.scroll_pos == 0);
    }
}

static void moves(void)
{
    int mode, from, how, at, side, done = 0;

    test_case("the right button and a drop leave what the accept button leaves");
    {
        for (mode = 0; mode < 8; mode++) {
            for (from = 0; from < 3; from += 2) {
                for (at = 0; at < 2; at++) {
                    screen(mode, 2);
                    show(from, at);
                    save(&before);
                    frame_with(0, ACCEPT);
                    settle();
                    save(&with_pad);
                    CHECK(!same(&before, &with_pad) && with_pad.history == 1);
                    for (how = 0; how < 3; how++) {       /* right button, drop on the tab, drop on the other pane */
                        if (how == 2 && mode < 2)
                            continue;
                        screen(mode, 2);
                        side = show(from, at);
                        to_cursor();
                        if (how == 0) {
                            dsv.side = 0;
                            dsv.pane[side].cx = dsv.pane[side].cy = 0;
                            press(HOST_POINTER_RIGHT);    /* in the frame in which the pointer arrives */
                        } else {
                            frame();
                            host_pointer_post_button(HOST_POINTER_LEFT, 1);
                            frame();
                            move(240, 160);
                            frame();
                            EQUAL(last_sound, 0x6212);
                            draw();
                            CHECK(held_id == ds_cur_entry(side)->id && card_x[drawn - 1] == 240 - 11 && card_y[drawn - 1] == 160 - 15);
                            if (how == 1)
                                to_tab(2 - from);
                            else
                                move(dsv.pane[!side].lay.x + 90, 180);
                            frame();
                            frame();
                            EQUAL(host_pointer_shown(), HOST_HINT_DRAGGING);
                            host_pointer_post_button(HOST_POINTER_LEFT, 0);
                        }
                        frame();
                        CHECK(last_sound == 0x6213 && ds.state == 2);
                        if (how && from == 0) {
                            draw();                       /* it flies from there; the long list of the main deck scrolls first */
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
    CHECK(done > 70);
    test_case("a card of the extra deck stays, and no card can be dropped there");
    for (how = 0; how < 4; how++) {
        screen(how % 2 ? 5 : 1, 2);
        show(how == 3 ? 0 : 1, 1);
        save(&before);
        to_cursor();
        frame();
        if (how == 0) {
            press(HOST_POINTER_RIGHT);
        } else {
            host_pointer_post_button(HOST_POINTER_LEFT, 1);
            frame();
            to_tab(how == 1 ? 2 : how == 2 ? 0 : 1);
            frame();
            host_pointer_post_button(HOST_POINTER_LEFT, 0);
        }
        frame();
        EQUAL(last_sound, 0x6215);
        save(&with_mouse);
        CHECK(same(&before, &with_mouse) && heap_used() == 0);
    }
    test_case("a drop on its own list, beside the panes, or ended by the right button");
    for (how = 0; how < 3; how++) {
        screen(5, 2);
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
        CHECK(same(&before, &with_mouse) && ds_cur_entry(0)->id == 4004);
    }
}

static void leaving(void)
{
    MenuItemDef *d = &ds_popup.def;

    test_case("the right button beside the cards asks, and yes saves and leaves");
    screen(5, 2);
    move(100, 260);
    frame();
    press(HOST_POINTER_RIGHT);
    frame();
    CHECK(dsv.popup == 2 && last_sound == 0x621A);
    frames(12);
    press(HOST_POINTER_RIGHT);
    frames(30);
    CHECK(dsv.popup == 0 && ds.state == 1 && saved == 0);
    press(HOST_POINTER_RIGHT);
    frames(14);
    click(d->x + d->w / 2 - 0x46 + 30, menu_cursor_y(&ds_popup.menu, d) + 1 + 10 + 12);
    frames(30);
    CHECK(ds.state >= 9 && saved == 1);
    test_case("not with another number of cards than before");
    screen(5, 2);
    show(0, 1);
    to_cursor();
    press(HOST_POINTER_RIGHT);
    settle();
    CHECK(ds.list[0].n == 89 && ds.list[2].n == 3);
    move(100, 260);
    press(HOST_POINTER_RIGHT);
    frame();
    EQUAL(dsv.popup, 3);
    frames(12);
    click(d->x + d->w / 2, menu_cursor_y(&ds_popup.menu, d) + 1 + 10 + 12);
    frames(30);
    CHECK(dsv.popup == 0 && ds.state == 1 && saved == 0);
}

/* ---- the windows ---- */

static void to_item(MenuWidget *m, int i, int *x, int *y)
{
    *x = m->def.x + m->def.pad_l + 4 + 40;
    *y = menu_cursor_y(&m->menu, &m->def) + 1 + m->item_h * i + m->item_h / 2;
}

/* the action menu, by a double click on a card */
static void action_menu(void)
{
    screen(5, 2);
    show(0, 3);
    to_cursor();
    frame();
    press(HOST_POINTER_LEFT);
    frame();
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(ds.state == 3 && last_sound == 0x6216 && ds_action->ent == &ds.list[0].ents[3]);
    frames(14);
}

static void pick(int k)
{
    int x, y;

    to_item(ds_action->menu, k, &x, &y);
    click(x, y + (k > 1 ? 4 : 0) + (k > 4 ? 4 : 0));
}

static void pick_sub(int i)
{
    int x, y;

    to_item(ds_action->sub, i, &x, &y);
    click(x, y);
}

static void windows(void)
{
    int i, x, y;
    MenuItemDef *d;

    test_case("the action menu and the undo");
    action_menu();
    pick(5);
    EQUAL(last_sound, 0x6215);
    pick(0);
    frames(40);
    CHECK(info_opened == 1 && ds.state == 3);
    click(20, 250);
    EQUAL(last_sound, 0x6214);
    frames(20);
    CHECK(ds.state == 1 && ds_action == 0);
    show(0, 3);
    to_cursor();
    now += 5000;
    press(HOST_POINTER_RIGHT);
    settle();
    CHECK(ds.nhist == 1 && ds.list[2].n == 3);
    now += 5000;
    press(HOST_POINTER_LEFT);
    frame();
    press(HOST_POINTER_LEFT);
    frames(15);
    pick(6);
    frames(100);
    CHECK(ds.state == 1 && ds.nhist == 0 && ds.list[2].n == 2);
    test_case("clearing the list");
    action_menu();
    pick(3);
    frames(30);
    click(20, 250);
    frames(20);
    CHECK(ds.state == 3 && ds_action->step == 0 && ds.list[0].n == 90);
    pick(3);
    frames(30);
    pick_sub(1);
    frames(50);
    CHECK(ds.state == 1 && ds.list[0].n == 0 && ds.list[2].n == 92);
    test_case("the layouts");
    action_menu();
    pick(4);
    frames(30);
    d = &ds_action->sub->def;
    y = menu_cursor_y(&ds_action->sub->menu, d) + 1;
    for (i = 0; i < 8; i++) {
        move(d->x + d->pad_l + 4 + i % 4 * 36 + 16, y + i / 4 * 20 + 8);
        frame();
        EQUAL(dsv.mode, i);
    }
    click(20, 250);
    frames(20);
    CHECK(dsv.mode == 5 && ds.state == 3);
    pick(4);
    frames(30);
    click(d->x + d->pad_l + 4 + 2 * 36 + 16, y + 8);
    frames(50);
    CHECK(dsv.mode == 2 && ds.state == 1);
    test_case("the sort menu");
    action_menu();
    pick(2);
    frames(30);
    pick_sub(0);
    frames(40);
    EQUAL(ds.state, 4);
    to_item(ds_sort_menu->keys, 5, &x, &y);
    move(x, y);
    frame();
    EQUAL(ds.list[0].sort, 6);
    frame();                                              /* the direction follows the key */
    to_item(ds_sort_menu->dirs, 1, &x, &y);
    click(x, y);
    frames(30);
    CHECK(ds.state == 1 && ds.list[0].sort == 6 && ds.list[0].dir == 1);
    action_menu();
    pick(2);
    frames(30);
    pick_sub(0);
    frames(40);
    to_item(ds_sort_menu->keys, 5, &x, &y);
    move(x, y);
    frame();
    click(20, 250);
    frames(30);
    CHECK(ds.state == 1 && ds.list[0].sort == 1);
    test_case("the filter");
    for (i = 0; i < 2; i++) {
        action_menu();
        pick(2);
        frames(30);
        pick_sub(1);
        frames(40);
        EQUAL(ds.state, 5);
        to_item(ds_fmenu->kinds, 1, &x, &y);
        click(x, y);
        frames(30);
        d = &ds_fmenu->vals->def;
        click(d->x + d->pad_l + 4 + 2 * 0x19 + 12, menu_cursor_y(&ds_fmenu->vals->menu, d) + 1 + 0x19 + 12);
        CHECK(ds_fmenu->mask[0] == 1u << 8 && ds_fmenu->sub == 0);
        if (i) {
            click(20, 250);
            frames(30);
            EQUAL(ds_fmenu->step, 0);
            click(20, 250);
            frames(30);
            CHECK(ds.state == 1 && dsv.popup == 0 && ds.list[0].filter == 0);
        } else {
            click(d->x + d->w / 2, d->y + d->h - d->pad_b - 5 - 12);
            frames(60);
            CHECK(ds.state == 1 && dsv.popup == 4 && ds.list[0].filter == 2);
        }
    }
    test_case("the search");
    action_menu();
    ds.words[0][0] = 'x';
    ds.words[1][0] = 'y';
    pick(2);
    frames(30);
    pick_sub(2);
    frames(40);
    EQUAL(ds.state, 6);
    to_item(ds_word->hist, 1, &x, &y);
    click(x, y);
    frames(12);
    CHECK(ds_word->word[0] == 'y' && ds_word->focus == 2 && ds_word->step == 0);
    d = &ds_word->menu->def;
    x = d->x + d->pad_l + 4;
    y = menu_cursor_y(&ds_word->menu->menu, d) + 1;
    click(x + 100, y + 5);
    CHECK(name_inputs == 1 && ds_word->focus == 0);
    frames(30);
    click(x + 0xD6 + 30, y + 12);
    frames(80);
    CHECK(ds.state == 1 && dsv.popup == 4 && ds.list[0].filter == 8);
}

void suite(void)
{
    panes();
    moves();
    leaving();
    windows();
}
