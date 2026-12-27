/* The questions of a duel with the mouse: the real windows, pickers, dice and card declaration over the real menu widget. The window is
   updated and closed as dd_m4_update does it. */
#include "check.h"
#include "dd_field_ui.h"
#include "host_pointer.h"
#include "host_choices.h"

#define ACCEPT 0x4000
#define CANCEL 0x2000

extern unsigned int pad[24];           /* game.c: down, trig, release, rep */
extern int own_choices, no_input, sounds, last_sound, answer, answers, refused_sounds, opened_chain, n_choices, bad_choice, n_names;
static unsigned int now;
static unsigned int list[64];
static int looks;                      /* the player asked for the field */

void func_08824F3C(unsigned short *text, int min, int max, int step, int fmt);
void func_08824CC8(unsigned short *text);
void func_08823674(unsigned short *text);
void func_08823E34(unsigned short *text, int n, int mask);
void func_08824544(unsigned short *text, unsigned int mask);
void dd_dice_open(int a, int max, unsigned int allowed);
void declare_open(int kind);
int dd_ev_49(int kind, unsigned int text, unsigned int arg);
int func_08825674(void);
int func_08825764(void);
int func_08825728(void);
int func_088257C4(void);
int func_088257D0(void);
void func_08825778(void);
void func_08825588(void);
void func_08825824(unsigned short *title, unsigned short *text, int kind, void (*setup)(MenuWidget *w, int open));
MenuWidget *func_08825818(void);
void func_08825B7C(int v);
void *func_088255E8(void *dl);
unsigned int *dd_pad(void);
/* the last lines of DdPick, DdDice and DeclareList, seen from here */
unsigned int dd_pick_mask(void);
extern int browsing_card;

static unsigned short text[] = { 'q', 0 };
static int n_ask = HOST_ZONE('a', 's', 'k'), n_pick = HOST_ZONE('p', 'c', 'k'), n_bar = HOST_ZONE('d', 'c', 'l');

/* menu.c: a window that is open at once, with a line of text of 24 pixels */
int menu_add_item(Menu *m, MenuItemDef *def)
{
    static MenuItem item[2];           /* the window and the confirmation in it */
    static int next;
    MenuItem *it = &item[next++ & 1];

    memset(it, 0, sizeof(*it));
    it->def = def;
    m->items[0] = it;
    return 1;
}

int menu_cursor_y(Menu *m, MenuItemDef *def)
{
    (void)m;
    return def->y + def->pad_t + 5 + (def->text != 0 ? 24 : 0);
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

    if (func_08825728())
        func_088255E8(list);
    from_mouse = host_pointer_begin_frame(0, CANCEL, now += 33);
    memset(pad, 0, sizeof(pad));
    pad[4] = pad[5] = 0x80;
    pad[0] = pad[1] = from_mouse;
    sounds = 0;
    if (!func_08825728())
        return;
    seen = dd_pad();
    if (func_08825674()) {
        func_08825778();
        func_08825588();
        return;
    }
    if (func_08825764() && func_088257D0() && func_088257C4() != 1 && (seen[1] & 0x8000))
        looks++;
}

static void frames(int n)
{
    while (n-- > 0)
        frame();
}

static void start(void)
{
    no_input = looks = answers = 0;
    answer = -1;
    bad_choice = -1;
    host_pointer_post_leave();
    host_pointer_begin_frame(1, CANCEL, now += 1000);     /* the pad was used last */
    host_pointer_begin_frame(0, CANCEL, now += 33);
}

static void open_window(void)
{
    frames(4);
    CHECK(func_08825764());
}

static void move(int x, int y)
{
    host_pointer_post_move(x, y, 480, 272);
}

static void press(int button)
{
    host_pointer_post_button(button, 1);
    host_pointer_post_button(button, 0);
}

static void to_zone(int screen, int id)
{
    int x, y, w, h;

    CHECK(host_pointer_zone_place(screen, id, &x, &y, &w, &h));
    move(x + w / 2, y + h / 2);
}

static void click(int screen, int id)
{
    to_zone(screen, id);
    frame();
    press(HOST_POINTER_LEFT);
    frame();
}

static void two_clicks(int screen, int id)
{
    to_zone(screen, id);
    press(HOST_POINTER_LEFT);
    frames(3);
    press(HOST_POINTER_LEFT);
    frame();
}

/* ---- */

static void number(void)
{
    MenuWidget *w = func_08825818();

    test_case("number: the arrows and the wheel change it, a click on it answers");
    start();
    func_08824F3C(text, 1, 8, 1, 5);
    open_window();
    click(n_ask, 1);
    EQUAL(w->scroll + w->cursor, 1);
    EQUAL(sounds, 1);
    click(n_ask, 1);
    click(n_ask, 0);
    EQUAL(w->scroll + w->cursor, 1);
    to_zone(n_ask, 2);
    frame();
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    host_pointer_post_wheel(-3);
    frame();
    EQUAL(w->scroll + w->cursor, 4);
    host_pointer_post_wheel(-8);
    frame();
    EQUAL(w->scroll + w->cursor, 7);                      /* it stops at the end */
    host_pointer_post_wheel(-1);
    frame();
    EQUAL(w->scroll + w->cursor, 7);
    EQUAL(sounds, 0);
    host_pointer_post_wheel(2);
    frame();
    EQUAL(w->scroll + w->cursor, 5);
    host_pointer_post_wheel(8);
    frame();
    EQUAL(w->scroll + w->cursor, 0);
    host_pointer_post_wheel(-5);
    frame();
    EQUAL(answers, 0);
    click(n_ask, 2);
    frames(30);
    CHECK(answers == 1 && answer == 6);

    test_case("number: the wheel beside the window does nothing");
    start();
    func_08824F3C(text, 1, 8, 1, 5);
    open_window();
    move(470, 260);
    host_pointer_post_wheel(-3);
    frame();
    EQUAL(w->scroll + w->cursor, 0);

    test_case("the field can be looked at");
    press(HOST_POINTER_RIGHT);
    frame();
    CHECK(looks == 1 && sounds == 0 && answers == 0);
    press(HOST_POINTER_MIDDLE);
    frame();
    CHECK(looks == 2);
    frame();
    EQUAL(looks, 2);
    func_08825B7C(1);                                     /* not where the game forbids it */
    press(HOST_POINTER_RIGHT);
    frame();
    EQUAL(looks, 2);

    test_case("no input: replays and the demonstration");
    func_08825B7C(0);
    no_input = 1;
    to_zone(n_ask, 2);
    press(HOST_POINTER_LEFT);
    press(HOST_POINTER_RIGHT);
    frames(3);
    CHECK(answers == 0 && looks == 2 && w->state == 3);
    no_input = 0;
    click(n_ask, 2);
    frames(30);
    CHECK(answers == 1 && answer == 1);
}

static void coin(void)
{
    MenuWidget *w = func_08825818();

    test_case("coin");
    start();
    func_08824CC8(text);
    open_window();
    click(n_ask, 1);
    EQUAL(w->cursor, 1);
    click(n_ask, 0);
    EQUAL(w->cursor, 0);
    click(n_ask, 1);
    click(n_ask, 2);
    frames(30);
    CHECK(answers == 1 && answer == 1);
}

static void choices(void)
{
    MenuWidget *w = func_08825818();

    test_case("list of effects: a tab and its text");
    start();
    n_choices = 3;
    func_08823674(text);
    open_window();
    move(w->def.x + w->def.pad_l + 4 + 70 + 35, w->def.y + w->def.pad_t + 24);
    host_pointer_post_wheel(-1);
    frame();
    EQUAL(w->cursor, 1);
    host_pointer_post_wheel(-1);
    move(w->def.x + 30, w->def.y + w->def.h - 10);
    frame();
    EQUAL(w->cursor, 2);
    EQUAL(answers, 0);
    click(n_ask, 2);
    frames(30);
    CHECK(answers == 1 && answer == 2);
    test_case("list of effects: one that cannot be chosen");
    start();
    bad_choice = 1;
    func_08823674(text);
    open_window();
    to_zone(n_ask, 2);
    host_pointer_post_wheel(-1);
    frames(2);
    EQUAL(host_pointer_shown(), HOST_HINT_REFUSED);
    press(HOST_POINTER_LEFT);
    frame();
    EQUAL(last_sound, 0x6215);
    frames(30);
    EQUAL(answers, 0);
    host_pointer_post_wheel(1);
    frame();
    click(n_ask, 2);
    frames(30);
    CHECK(answers == 1 && answer == 0);
}

/* the menu of a card of the player: up to eight, as wide as its texts need, right of the panel of the card (include/host_choices.h) */
static void own_menu(void)
{
    MenuWidget *w = func_08825818();
    int n;

    own_choices = 1;
    bad_choice = -1;
    for (n = 2; n <= HOST_MENU_MAX; n++) {
        test_case("the menu of a card of the player: it fits, and the last one can be chosen");
        start();
        n_choices = n;
        func_08823674(text);
        open_window();
        EQUAL(w->count, n);
        CHECK(w->item_w * n > HOST_MENU_WIDTH - n && w->item_w >= 30);
        CHECK(w->def.x >= 145 && w->def.x + w->def.w <= 480 && w->def.w >= w->item_w * n);
        move(w->def.x + 30, w->def.y + w->def.h - 10);
        host_pointer_post_wheel(-(n - 1));
        frame();
        EQUAL(w->cursor, n - 1);
        click(n_ask, 2);
        frames(30);
        CHECK(answers == 1 && answer == n - 1);
    }
    own_choices = 0;
    n_choices = 3;
}

static void grids(void)
{
    test_case("attributes: two of them");
    start();
    func_08823E34(text, 2, 0x7E & ~(1 << 3));             /* the third is not offered */
    open_window();
    click(n_pick, 0);
    EQUAL(dd_pick_mask(), 1 << 1);
    to_zone(n_pick, 99);
    frames(2);
    EQUAL(host_pointer_shown(), HOST_HINT_REFUSED);       /* OK, but one is missing */
    press(HOST_POINTER_LEFT);
    frames(30);
    EQUAL(answers, 0);
    click(n_pick, 2);
    EQUAL(dd_pick_mask(), 1 << 1);
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_REFUSED);
    click(n_pick, 4);
    EQUAL(dd_pick_mask(), 1 << 1 | 1 << 5);
    click(n_pick, 5);                                     /* never more than two */
    EQUAL(dd_pick_mask(), 1 << 1 | 1 << 5);
    click(n_pick, 0);                                     /* a click on a mark takes it back */
    EQUAL(dd_pick_mask(), 1 << 5);
    click(n_pick, 1);
    EQUAL(dd_pick_mask(), 1 << 5 | 1 << 2);
    press(HOST_POINTER_RIGHT);
    frame();
    CHECK(dd_pick_mask() == 1 << 5 && looks == 0);
    press(HOST_POINTER_RIGHT);
    frame();
    CHECK(dd_pick_mask() == 0 && looks == 0);
    press(HOST_POINTER_RIGHT);
    frame();
    CHECK(looks == 1 && answers == 0);
    click(n_pick, 1);
    click(n_pick, 3);
    frame();
    to_zone(n_pick, 99);
    frames(2);
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    press(HOST_POINTER_LEFT);
    frames(40);
    CHECK(answers == 1 && answer == (1 << 2 | 1 << 4));

    test_case("types: a click moves the only mark");
    start();
    func_08824544(text, 0x1FFFFE & ~(1 << 7));
    open_window();
    click(n_pick, 3);
    EQUAL(dd_pick_mask(), 1 << 4);
    click(n_pick, 12);
    EQUAL(dd_pick_mask(), 1 << 13);
    click(n_pick, 6);                                     /* not offered: the mark stays */
    EQUAL(dd_pick_mask(), 1 << 13);
    click(n_pick, 12);
    EQUAL(dd_pick_mask(), 0);
    click(n_pick, 19);
    click(n_pick, 99);
    frames(40);
    CHECK(answers == 1 && answer == 20);

    test_case("types: a double click answers");
    start();
    func_08824544(text, 0x1FFFFE);
    open_window();
    two_clicks(n_pick, 7);
    frames(40);
    CHECK(answers == 1 && answer == 8);

    test_case("types: no input");
    start();
    func_08824544(text, 0x1FFFFE);
    open_window();
    no_input = 1;
    to_zone(n_pick, 7);
    press(HOST_POINTER_LEFT);
    frames(3);
    EQUAL(dd_pick_mask(), 0);
    no_input = 0;
    two_clicks(n_pick, 0);
    frames(40);
    EQUAL(answer, 1);
}

static void dice(void)
{
    MenuWidget *w = func_08825818();
    int i;

    test_case("dice: two faces of those that are left");
    start();
    dd_dice_open(0, 2, 0x7E & ~(1 << 2));                 /* 2 is not allowed */
    open_window();
    no_input = 1;
    click(n_ask, 1);
    EQUAL(w->scroll + w->cursor, 0);
    no_input = 0;
    click(n_ask, 1);
    EQUAL(w->scroll + w->cursor, 2);
    click(n_ask, 0);
    EQUAL(w->scroll + w->cursor, 0);
    click(n_ask, 2);
    frames(14);
    click(n_ask, 1);
    click(n_ask, 1);
    i = w->scroll + w->cursor + 1;
    CHECK(i != 1 && i != 2);
    click(n_ask, 2);
    frames(14);
    EQUAL(answers, 0);
    press(HOST_POINTER_RIGHT);                            /* "no" on the confirmation: the last face is chosen again */
    frames(20);
    CHECK(answers == 0 && func_08825728() && looks == 0);
    CHECK(host_pointer_zone_place(n_ask, 2, &i, &i, &i, &i));
}

static void declaration(void)
{
    MenuWidget *w = func_08825818();
    int x, y, bw, h, pos;

    test_case("card name: the wheel, the scroll bar and a click");
    start();
    declare_open(75);
    open_window();
    n_names = w->count;
    CHECK(n_names > 1000);
    CHECK(!host_pointer_zone_place(n_bar, 0, &x, &y, &bw, &h));   /* none while the pad is in use */
    move(w->def.x + 60, w->def.y + 100);
    frame();
    host_pointer_post_wheel(-2);
    frame();
    EQUAL(w->scroll, 6);
    EQUAL(last_sound, 0x6212);
    host_pointer_post_wheel(8);
    frame();
    EQUAL(w->scroll, 0);
    move(470, 5);
    host_pointer_post_wheel(-2);
    frame();
    EQUAL(w->scroll, 0);
    move(100, 100);
    frames(3);
    CHECK(host_pointer_zone_place(n_bar, 0, &x, &y, &bw, &h));
    CHECK(x >= w->def.x + w->def.pad_l + 4 + w->cursor_w && x + bw <= w->def.x + w->def.w + 2 && h == 180);
    move(x + 3, y + h / 2);
    frames(2);
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    frames(2);
    CHECK(w->scroll > n_names / 2 - 12 && w->scroll < n_names / 2 + 12);
    EQUAL(host_pointer_shown(), HOST_HINT_DRAGGING);
    move(x - 90, 271);                                    /* the bar is held outside of it too */
    frame();
    EQUAL(w->scroll, n_names - 10);
    move(x - 90, 0);
    frame();
    EQUAL(w->scroll, 0);
    pos = w->cursor;
    move(x - 90, y + 18 * 7 + 9);
    frame();
    EQUAL(w->cursor, pos);
    move(x + 3, y + h / 2);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    frames(2);
    x = w->scroll;
    move(w->def.x + 100, y + 18 * 4 + 9);
    frame();
    CHECK(w->scroll == x && w->cursor == 4 && answers == 0);
    press(HOST_POINTER_LEFT);
    frames(30);
    CHECK(answers == 1 && answer == 4007 + x + 4);
}

static void chain(void)
{
    static const struct { int buttons, keys, arg, opens; } cases[] = {
        { 0, 0, 0, 0 }, { HOST_POINTER_LEFT, 0, 0, 1 }, { HOST_POINTER_LEFT, 0, 1, 1 }, { HOST_POINTER_RIGHT, 0, 0, 0 },
        { 0, 0, 2, 1 }, { HOST_POINTER_RIGHT, 0, 2, 0 }, { HOST_POINTER_RIGHT, 0, 3, 0 }, { HOST_POINTER_LEFT, 0, 2, 1 },
        { HOST_POINTER_LEFT | HOST_POINTER_RIGHT, 0, 2, 1 }, { 0, ACCEPT, 0, 1 }, { 0, CANCEL, 2, 0 },
    };
    int i;

    test_case("the chain question looks at the held buttons");
    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++) {
        start();
        move(100, 100);
        if (cases[i].buttons & HOST_POINTER_LEFT)
            host_pointer_post_button(HOST_POINTER_LEFT, 1);
        if (cases[i].buttons & HOST_POINTER_RIGHT)
            host_pointer_post_button(HOST_POINTER_RIGHT, 1);
        frames(2);
        pad[0] = cases[i].keys;
        opened_chain = 0;
        dd_ev_49(2, (unsigned int)text, cases[i].arg);
        EQUAL(opened_chain * 100 + i, cases[i].opens * 100 + i);
    }
    start();
    move(100, 100);
    host_pointer_post_button(HOST_POINTER_RIGHT, 1);
    frames(2);
    pad[0] = 0;
    no_input = 1;
    opened_chain = 0;
    dd_ev_49(2, (unsigned int)text, 2);
    EQUAL(opened_chain, 1);
    host_pointer_post_leave();
    frame();
    move(100, 100);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    frames(2);
    CHECK(host_pointer()->held & HOST_POINTER_LEFT);
    opened_chain = 0;
    dd_ev_49(2, (unsigned int)text, 0);
    EQUAL(opened_chain, 0);
}

void suite(void)
{
    number();
    coin();
    choices();
    own_menu();
    grids();
    dice();
    declaration();
    chain();
}
