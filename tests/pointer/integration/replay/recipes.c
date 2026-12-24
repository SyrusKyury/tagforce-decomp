#include "replay.h"
#include "../../card-lists/test_recipes.c"
#undef suite

static unsigned int time;

static void with_buttons(unsigned int down, unsigned int trig)
{
    pad[0] = down;
    pad[1] = pad[3] = trig;
    pad[2] = 0;
    pad[4] = pad[5] = 0x80;
    sounds = last_sound = 0;
    if (REPLAY_MOUSE == 2)
        recipe_viewer_draw();          /* the mouse needs what was drawn */
    host_pointer_begin_frame(down, 0x2000, time += 33);
    rv.shown = 60;
    rv.osk = 0;
    if (rv.state != 3)
        rv.state = 3;
    recipe_viewer_update();
}

static void see(void)
{
    int i;

    for (i = 0; i < 2; i++)
        look(rv.pos[i].top | rv.pos[i].cursor << 16);
    look(rv.tab | rv.mode << 8 | last_sound << 16);
    look(rv.grid.c.main[0].id);
}

void suite(void)
{
    int i;

    rv.mode = 0;
    rv.state = 3;
    rv.tab = 0;
    rv.n_recipes = 3;
    rv_select();
    for (i = 0; i < 4; i++)
        replay_screen("recipes", 131 + i, 2000, 0xF3F1, with_buttons, see);
    CHECK(replay_changes > REPLAY_LIVES);
}
