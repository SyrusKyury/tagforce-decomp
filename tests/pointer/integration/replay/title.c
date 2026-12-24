#include "replay.h"
#include "../../title/test_title.c"
#undef suite

static TMenu *menu;

static void buttons(unsigned int down, unsigned int trig)
{
    host_pointer_begin_frame(down, CANCEL, now += 33);
    pad.b.down = down;
    pad.b.trig = pad.b.rep = trig;
    sounds = sound = 0;
}

static void menu_frame(unsigned int down, unsigned int trig)
{
    tmenu_draw(list, menu);
    buttons(down, trig);
    if (menu->state != 3)
        menu->state = 3;
    tmenu_update(menu, 1);
}

static void menu_see(void) { look(menu->cursor | menu->state << 8 | sounds << 16 | sound << 18); }

static void options_frame(unsigned int down, unsigned int trig)
{
    tcfg_draw(list);
    buttons(down, trig);
    if (tcfg_update())
        tcfg_create(0, 0, 0);
}

static void options_see(void)
{
    look_at(volume, sizeof(volume));
    look(sounds | sound << 4);
}

void suite(void)
{
    int k;

    menu = &title.tm[1];
    for (k = 0; k < 4; k++) {
        tmenu_init(menu);
        menu->n = 3 + k;
        menu->state = 3;
        menu->done_state = 4;
        menu->item[2] = k & 1;
        replay_screen("title-menu", 101 + k, 1000, 0x70F0, menu_frame, menu_see);
    }
    for (k = 0; k < 2; k++) {
        language = k;
        tcfg_create(0, 0, 0);
        replay_screen("title-options", 111 + k, 2000, 0x70F0, options_frame, options_see);
    }
    CHECK(replay_changes > REPLAY_LIVES);
}
