#include "replay.h"
#include "../../card-lists/test_limits.c"
#undef suite

static unsigned int time;

static void with_buttons(unsigned int down, unsigned int trig)
{
    static int frames;

    pad[0] = down;
    pad[1] = pad[3] = trig;
    pad[2] = 0;
    pad[4] = pad[5] = 0x80;
    sounds = last_sound = 0;
    if (REPLAY_MOUSE == 2)
        limitlist_draw();              /* the mouse needs what was drawn */
    host_pointer_begin_frame(down, 0x2000, time += 33);
    if (++frames % 10 == 0)
        ll.state = 2;                  /* the card, the menu and leaving are other files */
    ll_input();
}

static void see(void)
{
    int i;

    for (i = 0; i < 3; i++)
        look(ll.top[i] | ll.cursor[i] << 16);
    look(ll.tab | ll.state << 8 | last_sound << 16);
    look(ll.scroll.card);
}

void suite(void)
{
    int i, t;

    for (t = 0; t < 3; t++) {
        for (i = 0; i < 80; i++)
            entries[t][i].id = 5000 + 100 * t + i;
        ll.list[t] = entries[t];
        ll.count[t] = 80 - 35 * t;
    }
    ll.state = 2;
    for (i = 0; i < 4; i++)
        replay_screen("limit-list", 121 + i, 2000, 0xF3F1, with_buttons, see);
    CHECK(replay_changes > REPLAY_LIVES);
}
