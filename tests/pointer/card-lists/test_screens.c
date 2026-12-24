/* The mouse on the card album, the limit list and the recipe viewer. */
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

int at_zone(int screen, int id)
{
    int x = 0, y = 0, w = 0, h = 0, found;

    frame();
    found = host_pointer_zone_place(screen, id, &x, &y, &w, &h);
    if (found)
        point(x + w / 2, y + h / 2);
    return found;
}

void suite(void)
{
    album_screen();
    limit_screen();
    recipe_screen();
}
