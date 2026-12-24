/* labo_menu.c and voicetest.c have no header: their variables are read by position. */
#include "screens.h"

extern struct { int state, load, cursor, modid; } labo;
extern struct { unsigned short row, value[4]; } voicetest;
void labo_menu_draw(void);
int voicetest_update(void);
void voicetest_draw(void);

#define ITEMS HOST_ZONE('l', 'a', 'b')
#define ROWS HOST_ZONE('l', 'v', 't')

static int target, step;

/* Runs inside sys_frame_wait of the endless loop of the lab. */
static void script(void)
{
    labo_menu_draw();
    if (step == 1) {
        at_zone(ITEMS, target);
    } else if (step == 2) {
        CHECK(labo.cursor == target && labo.state == 1);
        click();
    }
    frame();
    if (++step > 5)
        pad[1] = ACCEPT;                                  /* the click did nothing: leave the loop */
}

static void voice(int row, int wheel, int press)
{
    voicetest_draw();
    at_zone(ROWS, row);
    if (wheel)
        host_pointer_post_wheel(wheel);
    if (press)
        click();
    frame();
    voicetest_update();
}

void lab_screens(void)
{
    test_case("lab menu");
    for (target = 0; target < 8; target++) {
        step = 0;
        every_frame = script;
        started_module = -1;
        run_labo();                                       /* ends when the module cannot be loaded */
        EQUAL(started_module == target && step == 3, 1);
    }
    test_case("voice test");
    voicetest.row = 0;
    voicetest.value[0] = 10;
    voicetest.value[1] = voicetest.value[2] = voicetest.value[3] = 0;
    voice(3, 0, 0);
    CHECK(voicetest.row == 3 && sounds == 0);
    voice(0, 1, 0);
    CHECK(voicetest.row == 0 && voicetest.value[0] == 11 && sounds == 0);
    voice(0, -1, 0);
    EQUAL(voicetest.value[0], 10);
    voice(3, 1, 0);
    EQUAL(voicetest.value[3], 1);
    voice(3, 0, 1);
    EQUAL(sounds, 1);
}
