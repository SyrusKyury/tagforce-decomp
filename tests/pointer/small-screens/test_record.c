#include "libduelrecord.h"
#include "screens.h"

void drec_input(void);
void duelrecord_draw(void);

#define PARTS HOST_ZONE('d', 'r', 'c')

static DrecEntry entries[2][20];

static void go(int id, int press, int wheel)
{
    duelrecord_draw();
    at_zone(PARTS, id);
    if (press)
        click();
    if (wheel)
        host_pointer_post_wheel(wheel);
    duelrecord_draw();
    frame();
    drec_input();
}

void record_screen(void)
{
    int i;

    test_case("duel records");
    drec.state = 2;
    drec.n_tabs = 2;
    for (i = 0; i < 20; i++)
        entries[0][i].lines = entries[1][i].lines = 1;
    drec.entries[0] = entries[0];
    drec.entries[1] = entries[1];
    drec.count[0] = drec.count[1] = 20;                   /* 9 on a page: the last page starts at 11 */
    go(1, 0, 0);
    EQUAL(drec.tab, 0);
    go(1, 1, 0);
    CHECK(drec.tab == 1 && drec.state == 2 && last_sound == 0x621B);
    go(1, 1, 0);
    EQUAL(sounds, 0);
    go(10, 1, 0);
    CHECK(drec.state == 2 && drec.scroll[1] == 0);
    go(10, 0, -2);
    EQUAL(drec.scroll[1], 2);
    go(10, 0, 1);
    EQUAL(drec.scroll[1], 1);
    go(10, 0, 8);
    EQUAL(drec.scroll[1], 0);
    go(10, 0, -8);
    go(10, 0, -8);
    EQUAL(drec.scroll[1], 11);
    /* the bar follows the pressed pointer */
    hold(1);
    go(11, 0, 0);
    EQUAL(drec.scroll[1], 5);
    duelrecord_draw();
    point(0x1D5, 0x32 + 0xD0);
    frame();
    drec_input();
    EQUAL(drec.scroll[1], 11);
    hold(0);
    duelrecord_draw();
    point(0x1D5, 0x32);
    frame();
    frame();
    drec_input();
    EQUAL(drec.scroll[1], 11);
    host_pointer_post_button(HOST_POINTER_RIGHT, 1);
    host_pointer_post_button(HOST_POINTER_RIGHT, 0);
    frame();
    frame();
    drec_input();
    drec.state = 2;
}
