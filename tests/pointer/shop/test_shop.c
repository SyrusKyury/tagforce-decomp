/* The mouse in the card shop: the shelf, the packs of a kind, the opening, the bought cards, their menu and the sort windows. */
#include "check.h"
#include "libshop.h"
#include "host_pointer.h"

#define CANCEL 0x2000

ShopState shop;
extern PadState pad;                   /* game.c */
extern int sound, sounds, sold_out, dialog, scrolled, marked, menu_place, menu_answer, sort_opened, points, matrix_x;
extern void *memory;
static unsigned int now;

void shop_shelf_input(void);
void shop_pick_input(void);
void shop_list_input(void);
int shop_result_input(void);
void shop_detail_menu(void);
void shop_sort_update(void);
void shop_draw_shelf(void);
void shop_draw_shelf_3d(void);
void shop_draw_list(void);
void shop_draw_open(void);
unsigned int *shop_detail_draw_all(unsigned int *list, int x, int y);

/* used by game.c, which does not see the structures of the shop */
int widget_state(void *w, int state);
int widget_state(void *w, int state)
{
    MenuWidget *m = w;

    if (state)
        m->state = state;
    return m->scroll + m->cursor;
}

#define PACKS HOST_ZONE('s', 'p', 'k')
#define PICK HOST_ZONE('s', 'p', '3')
#define BOX HOST_ZONE('s', 'b', 'x')
extern int shop_box_asked;
void shop_draw_counter(void);
int shop_pack_price(int pack);
#define LIST HOST_ZONE('s', 'l', 's')
#define DETAIL HOST_ZONE('s', 'd', 't')
#define PAGE HOST_ZONE('s', 'p', 'g')
#define SKIP HOST_ZONE('s', 's', 'k')

static void frame(void)
{
    host_pointer_begin_frame(0, CANCEL, now += 1000);
    pad.b.trig = pad.b.rep = pad.b.down = 0;
    sounds = 0;
}

static void press(void)
{
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
}

static void go(void (*draw)(void), int screen, int id, int click)
{
    int x, y, w, h;

    draw();
    frame();
    CHECK(host_pointer_zone_place(screen, id, &x, &y, &w, &h));
    host_pointer_post_move(x + 2, y + 2, 480, 272);
    if (click)
        press();
    draw();
    frame();
}

static void beside(void (*draw)(void), int x, int y)
{
    host_pointer_post_move(x, y, 480, 272);
    press();
    draw();
    frame();
}

static void shelf(void)
{
    int i;

    test_case("the shelf");
    shop.state = 1;
    for (i = 0; i < 48; i++)
        shop.stock[i] = 0x33;
    for (i = 47; i >= 0; i -= 5) {
        go(shop_draw_shelf, PACKS, i, 0);
        shop_shelf_input();
        EQUAL(shop.pack, i);
        EQUAL(shop.state, 1);
        EQUAL(sounds, i != 0 || shop.pack != 0);
    }
    beside(shop_draw_shelf, 20, 250);
    shop_shelf_input();
    EQUAL(shop.state, 1);
    /* a click on another kind selects it and looks at its packs */
    go(shop_draw_shelf, PACKS, 30, 1);
    shop_shelf_input();
    CHECK(shop.pack == 30 && shop.state == 2 && shop.cur == 2);
    /* sold out: the clerk's message */
    shop.state = 1;
    sold_out = 9;
    go(shop_draw_shelf, PACKS, 9, 1);
    shop_shelf_input();
    CHECK(shop.pack == 9 && shop.state == 1 && sound == 0x6215);
    host_pointer_begin_frame(0, CANCEL, now += 1000);
    EQUAL(host_pointer_shown(), HOST_HINT_REFUSED);
    sold_out = -1;
}

static void key(unsigned int button)
{
    frame();
    pad.b.trig = pad.b.rep = button;
    shop_shelf_input();
}

static void pages(void)
{
    int i, x, y, w, h;

    test_case("the second page of the shelf");
    host_pointer_post_leave();
    shop.state = 1;
    shop.pack = 5;
    /* without packs of the player there is no page to turn */
    shop_own_count = 0;
    key(0x200);
    CHECK(shop.pack == 5 && sounds == 0);
    shop_draw_shelf();
    frame();
    CHECK(!host_pointer_zone_place(PAGE, 0, &x, &y, &w, &h));
    CHECK(host_pointer_zone_place(PACKS, 47, &x, &y, &w, &h) && !host_pointer_zone_place(PACKS, 48, &x, &y, &w, &h));
    /* both shoulder buttons turn it, and each page keeps its place */
    shop_own_count = 14;
    key(0x200);
    CHECK(shop.pack == 48 && sounds == 1);
    for (i = 0; i < 13; i++)
        key(0x20);
    EQUAL(shop.pack, 61);
    key(0x100);
    EQUAL(shop.pack, 5);
    key(0x200);
    EQUAL(shop.pack, 61);
    /* the arrows go around inside of the page, also over places without a pack */
    key(0x40);
    EQUAL(shop.pack, 73);
    key(0x10);
    key(0x10);
    EQUAL(shop.pack, 49);
    key(0x10);
    EQUAL(shop.pack, 85);
    key(0x40);
    key(0x80);
    key(0x80);
    EQUAL(shop.pack, 95);
    key(0x20);
    EQUAL(shop.pack, 48);
    /* only the packs of this page can be clicked, and a place without one does nothing */
    shop_draw_shelf();
    frame();
    CHECK(host_pointer_zone_place(PACKS, 48, &x, &y, &w, &h) && x == 0x56 && y == 5);
    CHECK(host_pointer_zone_place(PACKS, 61, &x, &y, &w, &h) && !host_pointer_zone_place(PACKS, 62, &x, &y, &w, &h) && !host_pointer_zone_place(PACKS, 47, &x, &y, &w, &h));
    shop.pack = 70;
    key(0x4000);
    EQUAL(shop.state, 1);
    go(shop_draw_shelf, PACKS, 60, 1);
    shop_own_stock[12] = 0xAA;
    shop_shelf_input();
    CHECK(shop.pack == 60 && shop.state == 2 && shop.cur == 9);
    shop.state = 1;
    /* the mark above the picture turns the page too */
    go(shop_draw_shelf, PAGE, 0, 0);
    shop_shelf_input();
    EQUAL(shop.pack, 60);
    go(shop_draw_shelf, PAGE, 0, 1);
    shop_shelf_input();
    CHECK(shop.pack == 5 && shop.state == 1);
    /* fewer packs than the last time */
    shop_own_count = 3;
    host_pointer_post_leave();
    key(0x100);
    EQUAL(shop.pack, 48);
    key(0x100);
    EQUAL(shop.pack, 5);
    /* back from the opening the cursor is on the first pack: the other page is still the other page */
    key(0x100);
    shop.pack = 0;
    key(0x100);
    EQUAL(shop.pack, 48);
    shop_own_count = 0;
    shop.pack = 0;
    shop.state = 0;
}

static void packs(void)
{
    int x, y, w, h, x2;

    test_case("the packs of a kind");
    shop.state = 3;
    shop.pack = 5;
    shop.stock[5] = 0x44;
    shop.cur = 3;
    points = 1000;
    shop_draw_shelf_3d();
    frame();
    /* as projected by hand: the rows are 6 units apart at a depth of about 38 */
    CHECK(host_pointer_zone_place(PICK, 0, &x, &y, &w, &h) && host_pointer_zone_place(PICK, 1, &x2, &y, &w, &h));
    CHECK(x < 240 && x + w <= 240 && x2 >= 240 && x2 - x > 50 && x2 - x < 70);
    /* the first click on the other row selects it, the second buys */
    go(shop_draw_shelf_3d, PICK, 1, 1);
    shop_pick_input();
    CHECK(shop.state == 3 && shop.cur == (3 | 0x80));
    go(shop_draw_shelf_3d, PICK, 1, 0);
    shop_pick_input();
    CHECK(shop.state == 3);
    go(shop_draw_shelf_3d, PICK, 1, 1);
    shop_pick_input();
    CHECK(shop.state == 4);
    shop.state = 3;
    go(shop_draw_shelf_3d, PICK, 0, 1);
    shop_pick_input();
    CHECK(shop.state == 3 && shop.cur == 3);
    host_pointer_post_wheel(1);
    frame();
    shop_pick_input();
    EQUAL(shop.cur, 2);
    host_pointer_post_wheel(-1);
    frame();
    shop_pick_input();
    EQUAL(shop.cur, 3);
    beside(shop_draw_shelf_3d, 3, 3);
    shop_pick_input();
    EQUAL(shop.state, 3);
    /* without the points for it */
    points = 0;
    dialog = 0;
    go(shop_draw_shelf_3d, PICK, 0, 1);
    shop_pick_input();
    CHECK(shop.state == 3 && dialog == 2);
    /* the whole box: 8 packs, asked once; another click in between forgets it */
    {
        int price = shop_pack_price(5), before = shop.spent;

        shop.bought[5] = 1;
        shop.mode = 1;
        shop.back = 0;
        points = 8 * price - 1;
        dialog = 0;
        go(shop_draw_counter, BOX, 0, 1);
        shop_pick_input();
        CHECK(dialog == 2 && shop.bought[5] == 1 && !shop_box_asked);
        points = 8 * price;
        go(shop_draw_counter, BOX, 0, 1);
        shop_pick_input();
        CHECK(shop_box_asked && shop.bought[5] == 1);
        go(shop_draw_shelf_3d, PICK, 1, 1);
        shop_pick_input();
        CHECK(!shop_box_asked);
        go(shop_draw_counter, BOX, 0, 1);
        shop_pick_input();
        go(shop_draw_counter, BOX, 0, 0);
        shop_pick_input();
        CHECK(shop.bought[5] == 1);
        go(shop_draw_counter, BOX, 0, 1);
        shop_pick_input();
        CHECK(shop.bought[5] == 9 && shop.stock[5] == 0 && shop.spent - before == 8 * price && shop.back && !shop_box_asked);
        shop.back = 0;
        shop.bought[5] = 0;
        shop.state = 3;
    }
    /* an empty row is not there */
    shop.stock[5] = 0x04;
    shop_draw_shelf_3d();
    frame();
    CHECK(!host_pointer_zone_place(PICK, 1, &x, &y, &w, &h));
    shop.state = 0;
}

static void cards(void)
{
    static ShopItem items[12];
    static unsigned short order[12];
    int i, x, y, w, h;

    test_case("the bought cards");
    for (i = 0; i < 12; i++) {
        items[i].id = 100 + i;
        order[i] = i;
    }
    shop.items = items;
    shop.order = order;
    shop.n_items = 12;
    shop.state = 9;
    shop.top = 3;
    shop.cursor = 0;
    pad.b.analog_y = 128;
    for (i = 4; i >= 0; i--) {
        go(shop_draw_list, LIST, i, 0);
        shop_list_input();
        CHECK(shop.cursor == i && shop.top == 3 && !shop.info);
    }
    go(shop_draw_list, LIST, 2, 1);
    shop_list_input();
    CHECK(shop.info && shop.cursor == 2);
    shop.info = 0;
    marked = 0;
    go(shop_draw_list, LIST, 14, 1);
    shop_list_input();
    CHECK(!shop.info && marked == 107);
    host_pointer_post_wheel(-3);
    shop_draw_list();
    frame();
    shop_list_input();
    CHECK(shop.top == 6 && shop.cursor == 4);
    host_pointer_post_wheel(-3);
    shop_draw_list();
    frame();
    shop_list_input();
    EQUAL(shop.top, 7);
    host_pointer_post_wheel(8);
    shop_draw_list();
    frame();
    shop_list_input();
    EQUAL(shop.top, 0);
    /* the bar */
    shop_draw_list();
    frame();
    CHECK(host_pointer_zone_place(LIST, 21, &x, &y, &w, &h));
    host_pointer_post_move(x + 1, y + h - 1, 480, 272);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    shop_draw_list();
    frame();
    shop_list_input();
    CHECK(shop.top == 7 && !shop.info);
    host_pointer_post_move(x + 1, y, 480, 272);
    shop_draw_list();
    frame();
    shop_list_input();
    EQUAL(shop.top, 0);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    host_pointer_post_move(x + 1, y + h - 1, 480, 272);
    shop_draw_list();
    frame();
    shop_list_input();
    EQUAL(shop.top, 0);
    /* the text of the card at the left */
    host_pointer_post_move(20, 200, 480, 272);
    host_pointer_post_wheel(-2);
    shop_draw_list();
    frame();
    shop_list_input();
    CHECK(shop.top == 0 && scrolled == -2);
    beside(shop_draw_list, 20, 200);
    shop_list_input();
    CHECK(!shop.info && shop.state == 9);
    /* fewer cards than rows */
    shop.n_items = 2;
    for (i = 0; i < 4; i++) {
        shop_draw_list();
        frame();
    }
    CHECK(!host_pointer_zone_place(LIST, 2, &x, &y, &w, &h));
    host_pointer_post_wheel(-1);
    shop_list_input();
    EQUAL(shop.top, 0);
    shop.sort = 1;
    go(shop_draw_list, LIST, 20, 1);
    shop_list_input();
    EQUAL(shop.state, 12);
}

static void draw_detail(void) { static unsigned int list[8]; shop_detail_draw_all(list, 140, 70); }

static void nothing(void) { }

static void windows(void)
{
    struct { int words[4]; MenuWidget *menu, *sub; } *sort;     /* ShopSort of shop_sort.c */
    MenuWidget *w;

    test_case("the sort windows");
    sort = memory;                      /* the first block that shop_sort_open got */
    CHECK(sort != 0);
    sort->menu->state = sort->sub->state = 3;
    sort->menu->def.x = 170;
    sort->menu->def.y = 58;
    sort->menu->def.w = 140;
    sort->menu->def.h = 180;
    sort->sub->def.x = 306;
    sort->sub->def.w = 60;
    sort->sub->def.h = 44;
    menu_answer = -1;
    beside(nothing, 20, 20);
    shop_sort_update();                 /* puts the second window beside the key */
    beside(nothing, 330, sort->sub->def.y + 20);
    shop_sort_update();
    CHECK(sort->sub->no_cancel && !sort->menu->no_cancel);
    beside(nothing, 200, 100);
    shop_sort_update();
    CHECK(!sort->sub->no_cancel && sort->menu->no_cancel);
    beside(nothing, 20, 20);
    shop_sort_update();
    CHECK(sort->menu->no_cancel);

    test_case("the menu of a card");
    {
        extern struct ShopDetail { int step; ShopItem *item; MenuWidget *menu; } *shop_detail;
        static MenuWidget menu;
        static ShopItem item;
        static struct ShopDetail detail;

        shop_detail = &detail;
        detail.menu = w = &menu;
        detail.item = &item;
        w->state = 3;
        w->style = 2;
        w->count = 3;
        w->item_w = w->cursor_w = 0xD4;
        w->item_h = w->cursor_h = 0x13;
        menu_place = -1;
        go(draw_detail, DETAIL, 2, 0);
        shop_detail_menu();
        CHECK(w->cursor == 2 && menu_place == -1 && sounds == 1);
        go(draw_detail, DETAIL, 1, 1);
        shop_detail_menu();
        CHECK(menu_place == 1 && w->state == 4);
        go(draw_detail, DETAIL, 0, 1);
        shop_detail_menu();
        EQUAL(menu_place, 1);           /* while it blinks */
        w->state = 3;
        beside(draw_detail, 5, 5);
        shop_detail_menu();
        EQUAL(menu_place, 1);
    }
}

static void opening(void)
{
    static ShopOpen open;

    test_case("opening packs");
    shop_open = &open;
    open.step = 99;
    host_pointer_post_move(100, 100, 480, 272);
    shop_draw_open();
    frame();
    EQUAL(shop_result_input(), 0);
    EQUAL(open.speed, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    shop_draw_open();
    frame();
    EQUAL(shop_result_input(), 0);
    EQUAL(open.speed, 3);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    shop_draw_open();
    frame();
    EQUAL(shop_result_input(), 0);
    EQUAL(open.speed, 1);
    go(shop_draw_open, SKIP, 0, 1);
    EQUAL(shop_result_input(), 1);
}

#define STYLE HOST_ZONE('s', 's', 't')
extern int styles_there, style_his[40], considered, shop_styles;
void shop_style_buy(void);
unsigned short *shop_style_question(void);

static void styles(void)
{
    int i, x, y, w, h;
    unsigned short *q;

    test_case("the styles");
    host_pointer_post_leave();
    shop.state = 1;
    shop.pack = 5;
    styles_there = 0;
    key(0x1000);
    shop_draw_counter();
    frame();
    CHECK(!shop_styles && !host_pointer_zone_place(STYLE, 50, &x, &y, &w, &h));      /* nothing is sold: no way in */
    styles_there = 12;
    key(0);
    go(shop_draw_counter, STYLE, 50, 0);
    shop_shelf_input();
    CHECK(!shop_styles);
    go(shop_draw_counter, STYLE, 50, 1);
    shop_shelf_input();
    CHECK(shop_styles && considered == 20 && shop.state == 1);
    shop_draw_shelf();
    frame();
    CHECK(host_pointer_zone_place(STYLE, 8, &x, &y, &w, &h) && !host_pointer_zone_place(STYLE, 9, &x, &y, &w, &h) && !host_pointer_zone_place(PACKS, 3, &x, &y, &w, &h));
    /* the keys go through them, also past the ninth, and do nothing to the packs */
    host_pointer_post_leave();
    for (i = 0; i < 11; i++)
        key(0x40);
    EQUAL(considered, 31);
    key(0x40);
    EQUAL(considered, 20);
    key(0x10);
    EQUAL(considered, 31);
    go(shop_draw_shelf, STYLE, 0, 0);
    shop_shelf_input();
    EQUAL(considered, 23);                 /* the list has gone three down */
    host_pointer_post_leave();
    key(0x100);
    EQUAL(considered, 20);
    key(0x20);
    EQUAL(considered, 29);
    key(0x80);
    CHECK(considered == 20 && shop.pack == 5);
    /* too few DP; not ready; then the question, and only the answer buys */
    points = 999;
    dialog = 0;
    key(0x4000);
    CHECK(dialog == 0 && sound == 0x6215 && !style_his[20]);
    points = 1000;
    key(0x40);
    key(0x40);
    key(0x4000);
    CHECK(considered == 22 && dialog == 0);
    go(shop_draw_shelf, STYLE, 1, 1);
    shop_shelf_input();
    CHECK(considered == 21 && dialog == 4 && !style_his[21]);
    q = shop_style_question();
    CHECK(q[0] == 'B' && q[4] == 21 && q[10] == '1' && q[13] == '0' && q[17] == '?' && q[18] == 0);
    i = shop.spent;
    shop_style_buy();
    CHECK(style_his[21] && shop.spent - i == 1000);
    shop_style_buy();
    CHECK(shop.spent - i == 1000);         /* once */
    dialog = 0;
    key(0x4000);
    EQUAL(dialog, 0);
    /* what was sold is gone: back to the packs */
    styles_there = 0;
    key(0x40);
    CHECK(!shop_styles && shop.pack == 5);
    styles_there = 12;
    host_pointer_post_leave();
    key(0x1000);
    CHECK(shop_styles);
    key(CANCEL);
    CHECK(!shop_styles && shop.msg_dirty && shop.state == 1);
    styles_there = 0;
    key(0);
    shop.pack = 0;
    shop.state = 0;
    points = 0;
}

void suite(void)
{
    shelf();
    pages();
    styles();
    packs();
    cards();
    windows();
    opening();
}
