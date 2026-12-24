#include "libcharalist.h"
#include "screens.h"

void cl_input(void);
void cl_detail_update(void);
void charalist_draw(void);

#define PARTS HOST_ZONE('c', 'l', 's')
enum { ROW, TAB = 10, BAR = 20, BEFORE = 30, AFTER = 40, TEXT = 50, TEXT_BAR, COSTUME, VOICE, VOICE_BEFORE, VOICE_AFTER };

static ClInfo info[8];
static ClEntry entries[3][8];

static void go(int id, int press, int wheel)
{
    charalist_draw();
    at_zone(PARTS, id);
    if (press)
        click();
    if (wheel)
        host_pointer_post_wheel(wheel);
    charalist_draw();
    frame();
    if (cl.state == 3)
        cl_detail_update();
    else
        cl_input();
}

static void drag(int x, int y)
{
    point(x, y);
    hold(1);
    charalist_draw();
    frame();
    if (cl.state == 3)
        cl_detail_update();
    else
        cl_input();
    hold(0);
    frame();
}

void duelist_screen(void)
{
    int i, t;

    test_case("duelists: the list");
    for (t = 0; t < 3; t++) {
        for (i = 0; i < 8; i++) {
            entries[t][i].id = i;
            entries[t][i].simple = t == 2;
            if (t < 2) {
                entries[t][i].u.info = &info[i];
                info[i].n = 3;
                info[i].cur = 1;
            }
        }
        cl.list[t] = entries[t];
        cl.count[t] = 8;
    }
    cl.count[1] = 2;
    cl.state = 2;
    cl.mode = 0;
    go(ROW + 2, 0, 0);
    CHECK(cl.cursor[0] == 2 && cl.state == 2 && last_sound == 0x6212);
    go(ROW + 2, 0, 0);
    EQUAL(sounds, 0);
    go(ROW + 1, 0, -2);
    CHECK(cl.top[0] == 2);
    go(ROW + 1, 0, -8);
    CHECK(cl.top[0] == 4);
    go(ROW + 1, 0, 1);
    CHECK(cl.top[0] == 3);
    drag(480 - 14, 60);
    EQUAL(cl.top[0], 0);
    drag(480 - 14, 23 + 27 + 0xD0);
    EQUAL(cl.top[0], 4);
    charalist_draw();
    point(12, 23 + 20 + 2 * 56 + 46);                     /* the small face at the lower left of the third row */
    click();
    frame();
    cl_input();
    CHECK(cl.cursor[0] == 2 && info[6].cur == 0 && cl.state == 2);
    go(AFTER + 2, 1, 0);
    go(AFTER + 2, 1, 0);
    CHECK(info[6].cur == 2 && cl.state == 2);
    go(TAB + 1, 0, 0);
    EQUAL(cl.tab, 0);
    go(TAB + 1, 1, 0);
    CHECK(cl.tab == 1 && last_sound == 0x621B);
    go(ROW + 1, 0, -3);
    EQUAL(cl.top[1], 0);                            /* all on the screen */
    go(TAB + 0, 1, 0);
    go(ROW + 3, 1, 0);
    CHECK(cl.state == 3 && cl.cursor[0] == 3);

    test_case("duelists: the page of one");
    cl.step = 3;
    cl.anim = 12;
    cl.scroll = 0;
    cl.scroll_max = 0x4000;
    cl.fade = 0;
    cl.alpha = 0xFF;
    cl.n_voices = 30;
    cl.voice = 0;
    info[7].voice = 1;
    info[7].bgm[1] = 1;
    go(TEXT, 0, -1);
    EQUAL(cl.scroll, 0x400);
    go(TEXT, 0, 3);
    EQUAL(cl.scroll, 0);
    go(TEXT, 1, 0);
    CHECK(cl.fade == 0 && cl.step == 3);
    drag(0x11C, 0x5B + 0x8C);
    EQUAL(cl.scroll, 0x4000);
    go(TEXT, 0, -1);
    EQUAL(cl.scroll, 0x4000);
    go(VOICE_AFTER, 1, 0);
    EQUAL(cl.voice, 1);
    go(VOICE, 0, -2);
    EQUAL(cl.voice, 2);
    go(VOICE, 0, 1);
    EQUAL(cl.voice, 1);
    go(VOICE_BEFORE, 1, 0);
    CHECK(cl.voice == 0 && cl.fade == 0);
    go(VOICE, 0, 0);
    EQUAL(sounds, 0);
    go(VOICE, 1, 0);
    CHECK(sounds == 1 && cl.voice == 0);
    point(420, 120);
    click();
    charalist_draw();
    frame();
    cl_detail_update();
    EQUAL(cl.fade, 1);
}
