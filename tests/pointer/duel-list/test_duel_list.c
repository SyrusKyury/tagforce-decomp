/* The card list of a duel (tributes, a deck to search, a graveyard) and the list of the help, with the mouse. */
#include "check.h"
#include "dd_field_ui.h"
#include "host_pointer.h"

#define CANCEL 0x2000
#define SCREEN HOST_ZONE('s', 'e', 'l')
enum { OK = 1000, SORT, DIR, FILTER, TITLE, BAR, BACK, ON, NEW_DIR };

extern unsigned int pad[24];           /* game.c */
extern int no_input, sounds, last_sound, tag, shown, pushed, card_of_info, opened, item_h[8];
static unsigned int now;
static unsigned int list[64];
static int looks;

/* the start of DdSel in dd_card_select.c */
extern struct {
    MenuWidget list, sub;
    unsigned short title[0x100];
    int done, n_all, ids[512], n, filt[512], order[512], n_saved, saved[512], max, min, n_picked, picked[512], last, mode, key, dir;
} dd_sel;
typedef struct DdSelDesc { int n, unk4; int *ids; int reverse; unsigned short *title; } DdSelDesc;

void dd_sel_open(DdSelDesc *d);
void dd_sel_set_minmax(int min, int max);
void *dd_sel_draw(void *l);
void dd_sel_update(void);
int dd_sel_busy(void);
int dd_sel_active(void);
int dd_sel_get_picked(int *out);
unsigned int *dd_pad(void);

static int next_item;

/* menu.c: a window that is open at once, with a title of 90 x 17 */
int menu_add_item(Menu *m, MenuItemDef *def)
{
    static MenuItem item[2];
    MenuItem *it = &item[next_item++ & 1];

    memset(it, 0, sizeof(*it));
    it->def = def;
    m->items[0] = it;
    def->title_w = 90;
    def->title_h = 17;
    return 1;
}

int menu_cursor_y(Menu *m, MenuItemDef *def)
{
    (void)m;
    return def->y + def->pad_t + 5;
}

int menu_item_is_open(Menu *m, MenuItemDef *def)
{
    (void)m;
    (void)def;
    return 1;
}

static void frame(void)
{
    unsigned int from_mouse, *seen;

    if (dd_sel_busy())
        dd_sel_draw(list);
    from_mouse = host_pointer_begin_frame(0, CANCEL, now += 33);
    memset(pad, 0, sizeof(pad));
    pad[4] = pad[5] = 0x80;
    pad[0] = pad[1] = from_mouse;
    sounds = 0;
    if (!dd_sel_busy())
        return;
    seen = dd_pad();
    dd_sel_update();
    looks += dd_sel_active() && (seen[1] & 0x8000);
}

static void frames(int n)
{
    while (n-- > 0)
        frame();
}

static void press(int button)
{
    host_pointer_post_button(button, 1);
    host_pointer_post_button(button, 0);
}

static void to(int id)
{
    int x, y, w, h;

    CHECK(host_pointer_zone_place(SCREEN, id, &x, &y, &w, &h));
    host_pointer_post_move(x + w / 2, y + h / 2, 480, 272);
}

static void click(int id)
{
    now += 1000;
    to(id);
    frame();
    press(HOST_POINTER_LEFT);
    frame();
}

static void open_list(int n, int min, int max)
{
    static int ids[512];
    static unsigned short title[] = { 'q', 0 };
    DdSelDesc d;
    int i;

    for (i = 0; i < n; i++)
        ids[i] = 200 + i;
    memset(&d, 0, sizeof(d));
    d.n = n;
    d.ids = ids;
    d.title = title;
    no_input = looks = tag = opened = pushed = 0;
    shown = -1;
    dd_sel_open(&d);
    dd_sel_set_minmax(min, max);
    host_pointer_post_leave();
    host_pointer_begin_frame(1, CANCEL, now += 1000);
    frames(3);
    CHECK(dd_sel_active());
}

/* ---- */

static void one_card(void)
{
    test_case("a tribute: the card and OK");
    open_list(12, 1, 1);
    to(3);
    frame();
    CHECK(shown == 100 + 3 && last_sound == 0x6212 && dd_sel.n_picked == 0);
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    to(OK);
    frames(2);
    CHECK(dd_sel.done && host_pointer_shown() == HOST_HINT_REFUSED);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(last_sound == 0x6215 && dd_sel_active());
    click(3);
    CHECK(dd_sel.n_picked == 1 && dd_sel.picked[0] == 3 && last_sound == 0x6213);
    click(1);                                             /* another one instead */
    CHECK(dd_sel.n_picked == 1 && dd_sel.picked[0] == 1 && last_sound == 0x6213);
    click(1);
    CHECK(dd_sel.n_picked == 0 && last_sound == 0x6214);
    click(2);
    to(OK);
    frames(2);
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    press(HOST_POINTER_LEFT);
    frames(10);
    CHECK(!dd_sel_active() && dd_sel_get_picked(0) == 1 && dd_sel.picked[0] == 2);
    test_case("a double click");
    open_list(12, 1, 1);
    now += 1000;
    to(4);
    press(HOST_POINTER_LEFT);
    frame();
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    frames(10);
    CHECK(!dd_sel_active() && dd_sel.n_picked == 1 && dd_sel.picked[0] == 4);
}

static void more_cards(void)
{
    test_case("two or three cards");
    open_list(12, 2, 3);
    click(0);
    click(1);
    CHECK(dd_sel.n_picked == 2 && !dd_sel.done);
    click(4);
    CHECK(dd_sel.n_picked == 3 && dd_sel.done);
    to(2);
    frames(2);
    EQUAL(host_pointer_shown(), HOST_HINT_REFUSED);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(dd_sel.n_picked == 3 && last_sound == 0x6215);
    to(1);
    frames(2);
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    test_case("the right button takes the last mark back");
    press(HOST_POINTER_RIGHT);
    frame();
    CHECK(dd_sel.n_picked == 2 && dd_sel.picked[1] == 1 && sounds == 1 && last_sound == 0x6214);
    to(OK);
    frame();
    press(HOST_POINTER_RIGHT);
    frame();
    CHECK(dd_sel.n_picked == 1 && !dd_sel.done && dd_sel.list.no_cancel);
    press(HOST_POINTER_RIGHT);
    frame();
    CHECK(dd_sel.n_picked == 0 && dd_sel.mode == 0 && dd_sel_active());
    test_case("the right button opens the options when nothing can be taken back");
    press(HOST_POINTER_RIGHT);
    frame();
    CHECK(dd_sel.mode == 2 && last_sound == 0x6216);
    frame();
    press(HOST_POINTER_RIGHT);                            /* and closes them */
    frames(3);
    CHECK(dd_sel.mode == 0 && dd_sel_active());
    test_case("the field can be looked at");
    press(HOST_POINTER_MIDDLE);
    frame();
    CHECK(looks == 1 && dd_sel_active());
    test_case("a list that can be left");
    open_list(12, 0, 2);
    click(0);
    press(HOST_POINTER_RIGHT);
    frame();
    CHECK(dd_sel.n_picked == 0 && dd_sel_active());
    press(HOST_POINTER_RIGHT);
    frames(3);
    CHECK(!dd_sel_active());
    test_case("a double click on one of several is two clicks");
    open_list(12, 1, 3);
    now += 1000;
    to(4);
    press(HOST_POINTER_LEFT);
    frame();
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(dd_sel.n_picked == 0 && dd_sel_active());
}

static void only_look(void)
{
    test_case("a list to look at");
    open_list(12, 0, 0);
    to(2);
    frame();
    EQUAL(shown, 102);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(dd_sel_active() && dd_sel.n_picked == 0 && last_sound != 0x6215);
    click(OK);
    frames(3);
    CHECK(!dd_sel_active());
}

static void scrolling(void)
{
    int x, y, w, h;

    test_case("the wheel and the scroll bar");
    open_list(40, 1, 2);
    to(2);
    frame();
    host_pointer_post_wheel(-3);
    frame();
    EQUAL(dd_sel.list.scroll, 3);
    host_pointer_post_wheel(8);
    frame();
    EQUAL(dd_sel.list.scroll, 0);
    click(ON);
    EQUAL(dd_sel.list.scroll, 5);
    click(ON);
    click(BACK);
    EQUAL(dd_sel.list.scroll, 5);
    click(BACK);
    click(BACK);
    EQUAL(dd_sel.list.scroll, 0);
    CHECK(host_pointer_zone_place(SCREEN, BAR, &x, &y, &w, &h));
    host_pointer_post_move(x + w / 2, y + 5, 480, 272);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    frame();
    EQUAL(dd_sel.list.scroll, 17);                        /* the middle of the bar is the middle of the list: 40 / 2 - 5 / 2, rounded down */
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_DRAGGING);
    y = dd_sel.list.cursor;
    host_pointer_post_move(x + w - 1, 100, 480, 272);     /* over the cards, still held */
    frame();
    CHECK(dd_sel.list.scroll == 35 && dd_sel.list.cursor == y && dd_sel.n_picked == 0);
    host_pointer_post_move(x, 100, 480, 272);
    frame();
    EQUAL(dd_sel.list.scroll, 0);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    frame();
    host_pointer_post_move(x + w - 30, 100, 480, 272);
    frame();
    CHECK(dd_sel.list.scroll == 0 && dd_sel.list.cursor != y);
    test_case("the wheel while the cursor is on OK");
    to(OK);
    frame();
    host_pointer_post_wheel(-2);
    frame();
    CHECK(dd_sel.list.scroll == 2 && !dd_sel.done);
    to(OK);
    host_pointer_post_wheel(0);
    host_pointer_post_move(470, 268, 480, 272);
    dd_sel.done = 1;
    host_pointer_post_wheel(-2);
    frame();
    EQUAL(dd_sel.list.scroll, 2);
    test_case("a short list does not scroll");
    open_list(4, 1, 1);
    click(ON);
    host_pointer_post_wheel(-1);
    frame();
    EQUAL(dd_sel.list.scroll, 0);
}

static void windows(void)
{
    MenuWidget *w = &dd_sel.sub;

    test_case("sorting");
    open_list(12, 1, 1);
    click(DIR);                                           /* from the end, without a window */
    CHECK(dd_sel.order[0] == 11 && dd_sel.dir == 0 && dd_sel.mode == 0);
    frame();
    EQUAL(shown, 111 - dd_sel.list.cursor);
    click(DIR);
    EQUAL(dd_sel.order[0], 0);
    click(SORT);
    CHECK(dd_sel.mode == 1 && last_sound == 0x6216);
    frames(2);
    host_pointer_post_move(w->def.x + 12 + 17 + 8, w->def.y + 13 + 8, 480, 272);
    frame();
    CHECK(dd_sel.key == 1 && dd_sel.order[0] == 11);      /* shown at once */
    frame();
    click(NEW_DIR);
    CHECK(dd_sel.key == 1 && dd_sel.dir == 0 && dd_sel.order[0] == 0 && dd_sel.mode == 1);
    host_pointer_post_move(w->def.x + 12 + 17 + 8, w->def.y + 13 + 8, 480, 272);
    press(HOST_POINTER_LEFT);
    frames(14);
    CHECK(dd_sel.mode == 0 && dd_sel.key == 1 && dd_sel.dir == 0);
    test_case("a click beside the window takes the sorting back");
    open_list(12, 1, 1);
    click(SORT);
    frames(2);
    host_pointer_post_move(w->def.x + 12 + 17 + 8, w->def.y + 13 + 8, 480, 272);
    frame();
    EQUAL(dd_sel.key, 1);
    host_pointer_post_move(300, 200, 480, 272);
    press(HOST_POINTER_LEFT);
    frames(3);
    CHECK(dd_sel.mode == 0 && dd_sel.key == 0 && dd_sel.order[0] == 0 && dd_sel.n_picked == 0 && w->pad == 0);
    test_case("filtering");
    click(FILTER);
    EQUAL(dd_sel.mode, 3);
    frames(2);
    host_pointer_post_move(w->def.x + 12 + 17 * 5 + 8, w->def.y + 13 + 8, 480, 272);
    press(HOST_POINTER_LEFT);
    frames(14);
    CHECK(dd_sel.mode == 0 && dd_sel.n == 4 && dd_sel.list.count == 4);
    test_case("a filter that leaves nothing");
    click(FILTER);
    frames(2);
    host_pointer_post_move(w->def.x + 12 + 17 * 3 + 8, w->def.y + 13 + 8, 480, 272);
    press(HOST_POINTER_LEFT);
    frames(14);
    CHECK(dd_sel.mode == 0 && dd_sel.list.count == 0 && dd_sel.done);
    host_pointer_post_wheel(-1);
    press(HOST_POINTER_RIGHT);
    frames(2);
    CHECK(dd_sel.done && dd_sel.mode == 2);
    test_case("the title opens the options");
    open_list(12, 1, 1);
    to(2);
    frame();
    click(TITLE);
    EQUAL(dd_sel.mode, 2);
    frames(2);
    EQUAL(w->count, 5);
    host_pointer_post_move(w->def.x + 20, w->def.y + w->def.pad_t + 5 + 17 + 8, 480, 272);
    press(HOST_POINTER_LEFT);
    frames(12);
    EQUAL(dd_sel.mode, 1);
    test_case("a click beside the options closes them");
    open_list(12, 1, 1);
    click(TITLE);
    frames(2);
    host_pointer_post_move(w->def.x - 10, w->def.y + 10, 480, 272);
    press(HOST_POINTER_LEFT);
    frames(3);
    CHECK(dd_sel.mode == 0 && dd_sel.n_picked == 0);
}

static void replay(void)
{
    test_case("no input: replays and the demonstration");
    open_list(12, 1, 1);
    no_input = 1;
    to(OK);
    press(HOST_POINTER_LEFT);
    frame();
    to(FILTER);
    press(HOST_POINTER_LEFT);
    press(HOST_POINTER_MIDDLE);
    frame();
    CHECK(dd_sel.mode == 0 && !dd_sel.done && looks == 0 && dd_sel.n_picked == 0);
    no_input = 0;
    click(SORT);
    frames(2);
    no_input = 1;
    to(NEW_DIR);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(dd_sel.dir == 1);
}

/* ---- the list of the help ---- */

void listw_input(DdList *l);
static DdList l;

static int height(int i, int w)
{
    CHECK(w == 380 && i >= 0 && i < 5);
    return item_h[i];
}

static void list_frame(void)
{
    host_pointer_begin_frame(0, CANCEL, now += 33);
    memset(pad, 0, sizeof(pad));
    pad[4] = pad[5] = 0x80;
    sounds = 0;
    listw_input(&l);
}

static void help(void)
{
    static const int heights[5] = { 20, 40, 20, 60, 90 };

    memcpy(item_h, heights, sizeof(heights));
    memset(&l, 0, sizeof(l));
    l.x = 75;
    l.y = 30;
    l.w = 397;
    l.h = 109;
    l.pad_t = 4;
    l.pad_b = l.pad_l = 5;
    l.pad_r = 12;
    l.count = 5;
    l.active = 1;
    l.item_h = height;
    test_case("help: entries of different heights");
    host_pointer_post_move(100, 34 + 20 + 39, 480, 272);
    list_frame();
    CHECK(l.cursor == 1 && last_sound == 0x6212 && l.result == 0);
    list_frame();
    CHECK(sounds == 0 && host_pointer_shown() == HOST_HINT_CLICKABLE);
    host_pointer_post_move(100, 34 + 60, 480, 272);
    list_frame();
    EQUAL(l.cursor, 2);
    host_pointer_post_wheel(-2);
    list_frame();
    EQUAL(l.cursor, 4);
    host_pointer_post_wheel(-2);
    list_frame();
    CHECK(l.cursor == 4 && sounds == 0);
    l.scroll = -30;
    host_pointer_post_wheel(1);
    list_frame();
    EQUAL(l.cursor, 3);
    host_pointer_post_wheel(8);
    list_frame();
    EQUAL(l.cursor, 0);
    test_case("help: an entry that is scrolled away is not there");
    host_pointer_post_move(100, 20, 480, 272);
    press(HOST_POINTER_LEFT);
    list_frame();
    CHECK(l.cursor == 0 && l.result == 0);
    host_pointer_post_move(100, 150, 480, 272);
    press(HOST_POINTER_LEFT);
    list_frame();
    CHECK(l.cursor == 0 && l.result == 0);
    test_case("help: beside the entries");
    host_pointer_post_move(465, 60, 480, 272);
    press(HOST_POINTER_LEFT);
    list_frame();
    CHECK(l.cursor == 0 && l.result == 0);
    test_case("help: a click");
    host_pointer_post_move(100, 34, 480, 272);            /* 30 pixels are scrolled away: the second entry */
    press(HOST_POINTER_LEFT);
    list_frame();
    CHECK(l.cursor == 1 && l.result == 1);
    l.result = 0;
    l.no_move = 1;
    host_pointer_post_move(100, 100, 480, 272);
    press(HOST_POINTER_LEFT);
    list_frame();
    CHECK(l.cursor == 1 && l.result == 0);
}

void suite(void)
{
    one_card();
    more_cards();
    only_look();
    scrolling();
    windows();
    replay();
    help();
}
