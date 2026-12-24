#include "libcardalbum.h"
#include "screens.h"

#define PARTS HOST_ZONE('c', 'a', 'l')
#define LETTERS HOST_ZONE('c', 'a', 'i')
enum { CARD, BACK = 20, FORWARD, MENU = 30, NUMBER = 40, PANEL };

void ca_input(void);
void ca_turn_update(void);
void cardalbum_draw(void);
void ca_index_update(void);
void *ca_index_draw_cb(void *dl, int x, int y, int w, int h);
extern CaIndex ca_index;
extern int anim_from;

static CaPage page[2];
static unsigned char has[27];
static unsigned char layout[28];
static MenuWidget menu;
static int turned;                     /* -1 back, 1 forward */

void ca_page_set_kind(CaPage *p, int kind, float speed)
{
    (void)speed;
    p->kind = kind;
    turned = p->slot == 3 ? -1 : 1;
}

void menu_set_cursor(MenuWidget *w, int index)
{
    (void)index;
    w->state = 6;
}

/* The book as it lies open: page[0] on the left, page[1] on the right. */
static void open_book(void)
{
    page[0].slot = 3;
    page[1].slot = 4;
    page[0].kind = page[1].kind = 0;
    page[0].prev = page[1].next = 0;
    page[0].next = &page[1];
    page[1].prev = &page[0];
    ca.pages = page;
    ca.state = 3;
}

static void step(int press, int wheel)
{
    if (press)
        click();
    if (wheel)
        host_pointer_post_wheel(wheel);
    turned = 0;
    cardalbum_draw();
    frame();
    ca_input();
}

static void go(int id, int press, int wheel)
{
    open_book();
    cardalbum_draw();
    CHECK(at_zone(PARTS, id));
    step(press, wheel);
}

static void letter(int cell, int press)
{
    ca_index_draw_cb(0, 100, 60, 154, 110);
    CHECK(at_zone(LETTERS, cell));
    if (press)
        click();
    ca_index_draw_cb(0, 100, 60, 154, 110);
    frame();
    ca_index_update();
}

void album_screen(void)
{
    int i, x, y, w, h;

    test_case("album: the book");
    open_book();
    page[0].page = 3;
    page[1].page = 4;
    for (i = 0; i < CA_PER_PAGE; i++)
        page[0].cards[i] = page[1].cards[i] = 100 + i;
    page[0].cards[9] = 0;                                 /* the first card on the left is missing */
    ca.n_cards = 180;
    ca.n_total = 180;
    ca.panel.desc_max = 0x2000;
    go(CARD + 4, 0, 0);
    CHECK(ca.cur.area == 0 && ca.cur.pos == 4 && ca.state == 3 && last_sound == 0x6212);
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    go(CARD + 0, 1, 0);
    CHECK(ca.cur.pos == 0 && ca.state == 3);              /* nothing to open */
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_NORMAL);
    go(CARD + 17, 1, 0);
    CHECK(ca.cur.pos == 17 && ca.state == 6 && last_sound == 0x6213);
    /* the middle of a card as the camera shows it */
    open_book();
    point(270, 128);
    step(0, 0);
    EQUAL(ca.cur.pos, 8);
    point(353, 128);
    step(0, 0);
    EQUAL(ca.cur.pos, 9);
    go(BACK, 0, 0);
    CHECK(ca.cur.area == 1 && ca.cur.side == 0 && turned == 0);
    go(BACK, 1, 0);
    CHECK(turned == -1 && last_sound == 0x621B);
    go(FORWARD, 1, 0);
    EQUAL(turned, 1);
    open_book();
    point(470, 100);                                      /* the edge beside the cards */
    step(1, 0);
    EQUAL(turned, 1);
    go(CARD + 8, 0, 1);
    EQUAL(turned, -1);
    go(CARD + 8, 0, -1);
    EQUAL(turned, 1);
    go(PANEL, 1, -2);
    CHECK(turned == 0 && ca.panel.scroll == 0x800 && ca.state == 3);
    go(PANEL, 0, 1);
    EQUAL(ca.panel.scroll, 0x400);
    go(MENU + 5, 0, 0);
    CHECK(ca.cur.area == 2 && ca.cur.item == 5 && turned == 0);
    go(MENU + 2, 1, 0);
    CHECK(turned == -1 && ca.cur.item == 2);
    go(MENU + 3, 1, 0);
    EQUAL(turned, 1);
    anim_from = -1;
    go(CARD + 8, 0, 0);
    EQUAL(anim_from, 9);                                  /* no entry of the bottom menu is pressed any more */
    go(NUMBER, 0, 0);
    EQUAL(ca.state, 3);
    go(NUMBER, 1, 0);
    CHECK(ca.state == 5 && last_sound == 0x6216);
    /* at the end of the album one side has no page */
    go(CARD + 6, 0, 0);
    page[1].slot = 5;
    at_zone(PARTS, CARD + 9);
    step(1, 0);
    CHECK(ca.cur.pos == 6 && ca.state == 3);
    at_zone(PARTS, FORWARD);
    step(1, 0);
    CHECK(turned == 0 && ca.cur.area == 0);
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_REFUSED);
    open_book();

    test_case("album: a jump ends with a click");
    ca.state = 4;
    ca.jump.active = 1;
    ca.jump.page = 8;
    ca.jump.pos = 2;
    page[0].kind = 4;
    frame();
    ca_turn_update();
    EQUAL(ca.jump.active, 1);
    click();
    frame();
    ca_turn_update();
    CHECK(ca.jump.active == 0 && ca.cur.pos == 2 && last_sound == 0x6213);
    page[0].kind = 0;

    test_case("album: letters");
    for (i = 0; i < 28; i++)
        layout[i] = i < 27 ? i : 0xFF;
    has[9] = 1;
    ca_index.menu = &menu;
    ca_index.cols = 7;
    ca_index.rows = 4;
    ca_index.layout = layout;
    ca_index.has = has;
    ca_index.extra = 1;
    menu.state = 3;
    ca_index_draw_cb(0, 100, 60, 154, 110);
    frame();
    CHECK(!host_pointer_zone_place(LETTERS, 27, &x, &y, &w, &h));
    letter(9, 0);
    CHECK(ca_index.row == 1 && ca_index.col == 2 && menu.state == 3 && last_sound == 0x6212);
    letter(100, 0);
    CHECK(ca_index.on_extra && menu.state == 3);
    letter(10, 1);
    CHECK(menu.state == 3 && !ca_index.on_extra);
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_REFUSED);
    letter(9, 1);
    EQUAL(menu.state, 6);
    menu.state = 3;
    letter(100, 1);
    EQUAL(menu.state, 6);
}
