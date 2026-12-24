#include "liblimitlist.h"
#include "screens.h"

#define PARTS HOST_ZONE('l', 'l', 's')
enum { CARD, TAB = 100, BAR = 110, TITLE };

void limitlist_draw(void);

static LlEntry entries[3][80];

void ll_menu_open_help(void) { ll.state = 3; }

static void step(int press, int wheel)
{
    if (press)
        click();
    if (wheel)
        host_pointer_post_wheel(wheel);
    limitlist_draw();
    frame();
    ll_input();
}

static void go(int id, int press, int wheel)
{
    ll.state = 2;
    menus = 0;
    limitlist_draw();
    CHECK(at_zone(PARTS, id));
    step(press, wheel);
}

void limit_screen(void)
{
    int i, t;

    test_case("limit list");
    for (t = 0; t < 3; t++) {
        for (i = 0; i < 80; i++)
            entries[t][i].id = 5000 + i;
        ll.list[t] = entries[t];
        ll.count[t] = 80;
    }
    ll.count[2] = 3;
    ll.scroll.max = 0x2000;
    go(CARD + 5, 0, 0);
    CHECK(ll.cursor[0] == 5 && ll.state == 2 && ll.scroll.card == 5005 && last_sound == 0x6212);
    go(CARD + 5, 0, 0);
    EQUAL(sounds, 0);
    go(CARD + 5, 0, -2);
    CHECK(ll.top[0] == 2 && ll.scroll.card == 5007);
    for (i = 0; i < 12; i++)
        go(CARD + 5, 0, -8);
    EQUAL(ll.top[0], 73);
    go(CARD + 3, 1, 0);
    CHECK(ll.state == 4 && ll.scroll.card == 5076);
    ll.state = 2;
    point(473, 50);
    hold(1);
    step(0, 0);
    EQUAL(ll.top[0], 0);
    point(473, 50 + 191);
    step(0, 0);
    EQUAL(ll.top[0], 73);
    hold(0);
    point(473, 50);
    step(0, 0);
    EQUAL(ll.top[0], 73);
    point(50, 100);
    step(1, -1);
    CHECK(ll.scroll.pos == 0x400 && ll.top[0] == 73 && ll.state == 2);
    step(0, 1);
    EQUAL(ll.scroll.pos, 0);

    test_case("limit list: tabs, title and pictures");
    go(TAB + 1, 0, 0);
    EQUAL(ll.tab, 0);
    go(TAB + 1, 1, 0);
    CHECK(ll.tab == 1 && !ll.grid && last_sound == 0x621B);
    go(TAB + 0, 1, 0);
    EQUAL(ll.tab, 0);
    go(TAB + 2, 1, 0);
    EQUAL(ll.tab, 2);
    go(CARD + 1, 0, -1);
    EQUAL(ll.top[2], 0);
    point(300, 200);                                      /* under the last card: nothing to scroll */
    step(0, -1);
    CHECK(ll.top[2] == 0 && ll.scroll.pos == 0);
    go(TITLE, 0, 0);
    EQUAL(ll.state, 2);
    go(TITLE, 1, 0);
    CHECK(ll.state == 3 && last_sound == 0x6216);
    go(TAB + 0, 1, 0);
    ll.top[0] = ll.cursor[0] = 0;
    go(TAB + 0, 1, 0);
    CHECK(ll.tab == 0 && ll.grid);
    go(CARD + 2 * 11 + 4, 0, 0);
    CHECK(ll.cursor[0] == 26 && ll.scroll.card == 5026);
    go(CARD + 2 * 11 + 4, 0, -1);
    CHECK(ll.top[0] == 11 && ll.scroll.card == 5037);
    go(CARD + 2 * 11 + 4, 0, 1);
    EQUAL(ll.top[0], 0);
    go(CARD + 2 * 11 + 4, 0, -8);
    EQUAL(ll.top[0], 22);
    ll.state = 2;
    point(473, 50 + 191);
    hold(1);
    step(0, 0);
    EQUAL(ll.top[0], 22);
    point(473, 50);
    step(0, 0);
    EQUAL(ll.top[0], 0);
    hold(0);
    go(TAB + 0, 1, 0);
    CHECK(!ll.grid);
    /* a menu covers the list */
    ll.state = 3;
    for (i = 0; i < 4; i++) {
        limitlist_draw();
        frame();
    }
    CHECK(!at_zone(PARTS, CARD));
}
