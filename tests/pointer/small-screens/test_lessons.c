#include "libtutoriallist.h"
#include "screens.h"

void tlist_input(void);
void tlist_draw(void);

#define PARTS HOST_ZONE('t', 'l', 's')
enum { ROW, TAB = 20, BAR = 30 };

static void go(int id, int press, int wheel)
{
    tlist_draw();
    at_zone(PARTS, id);
    if (press)
        click();
    if (wheel)
        host_pointer_post_wheel(wheel);
    tlist_draw();
    frame();
    tlist_input();
}

void lesson_screen(void)
{
    int i;

    test_case("lessons");
    tl.state = 2;
    tl.tab = 0;
    tl.count[0] = 12;
    tl.count[1] = 3;
    for (i = 0; i < 12; i++)
        tl.list[0][i] = 8 + i;
    for (i = 0; i < 3; i++)
        tl.list[1][i] = i;
    for (i = 0; i <= TL_NONE; i++)
        tl.lines[i] = 1;
    tl.lines[9] = 2;                                      /* the second lesson has two lines */
    tl.lines[19] = 4;                                     /* and the last one four */
    go(ROW + 1, 0, 0);
    CHECK(tl.cursor[0] == 1 && tl.state == 2 && last_sound == 0x6212);
    go(ROW + 2, 0, 0);
    EQUAL(tl.cursor[0], 2);
    point(200, 60 + 24 + 30);                             /* its second line */
    tlist_draw();
    frame();
    tlist_input();
    EQUAL(tl.cursor[0], 1);
    go(ROW + 0, 0, -2);
    EQUAL(tl.top[0], 2);
    go(ROW + 7, 0, 0);
    EQUAL(tl.cursor[0], 7);
    go(ROW + 7, 0, -8);
    CHECK(tl.top[0] == 7 && tl.cursor[0] == 4);           /* three of one line and the last of four */
    go(ROW + 0, 0, 8);
    EQUAL(tl.top[0], 0);
    point(395, 66 + 178);
    hold(1);
    tlist_draw();
    frame();
    tlist_input();
    EQUAL(tl.top[0], 7);
    point(395, 66);
    tlist_draw();
    frame();
    tlist_input();
    EQUAL(tl.top[0], 0);
    hold(0);
    frame();
    go(TAB + 1, 0, 0);
    EQUAL(tl.tab, 0);
    go(TAB + 1, 1, 0);
    EQUAL(tl.tab, 1);
    go(TAB + 1, 1, 0);
    EQUAL(tl.tab, 1);
    go(ROW + 2, 1, 0);
    CHECK(tl.selected == 2 && tl.state == 3);
}
