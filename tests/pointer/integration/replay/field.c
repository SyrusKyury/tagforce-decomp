#include "replay.h"
#include "../../field/test_field.c"
#undef suite

static unsigned int steps;

static void with_buttons(unsigned int down, unsigned int trig)
{
    (void)down;
    field_scene.x88 = 1;                   /* the menu and the talks are other files */
    if (trig)
        steps = trig | (replay_any(3) == 0 ? RUN : 0) | (replay_any(4) == 0 ? 0x20 : 0);
    frame(steps);                      /* a direction stays down until another button */
}

static void see(void)
{
    look_at(&me()->pos, sizeof(me()->pos));
    look(me()->dir | me()->anim << 8);
    look(field_scene.x88);
}

void suite(void)
{
    int k, i;

    for (k = 0; k < 6; k++) {
        open_room(1, 30 + k, 30, k % 2 ? 0.25f : 0.0f);
        for (i = 0; i < 30; i++)
            wall(20 + i, 20 + k);
        person(0, 1, 7, 40, 30);
        replay_screen("field", 61 + k, 2000, 0xF0, with_buttons, see);
    }
    CHECK(replay_changes > REPLAY_LIVES);
}
