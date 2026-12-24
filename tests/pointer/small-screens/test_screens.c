/* The mouse on the password machine, the card conversion machine, the lab, the duel records, the list of duelists and the lessons. */
#include "screens.h"

static unsigned int now;

void frame(void)
{
    pad[3] = 0;
    pad[4] = pad[5] = 0x80;                               /* the stick at rest */
    sounds = last_sound = 0;
    pad[1] = host_pointer_begin_frame(0, CANCEL, now += 1000);
}

void point(int x, int y) { host_pointer_post_move(x, y, 480, 272); }
void hold(int down) { host_pointer_post_button(HOST_POINTER_LEFT, down); }

void click(void)
{
    hold(1);
    hold(0);
}

void at_zone(int screen, int id)
{
    int x = 0, y = 0, w = 0, h = 0;

    frame();
    CHECK(host_pointer_zone_place(screen, id, &x, &y, &w, &h));
    point(x + w / 2, y + h / 2);
}

void suite(void)
{
    password_screens();
    machine_screens();
    lab_screens();
    record_screen();
    duelist_screen();
    lesson_screen();
}
