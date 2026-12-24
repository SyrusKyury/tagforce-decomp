#include "replay.h"
#include "../../duel-list/test_duel_list.c"
#undef suite

static int lists;

static void with_buttons(unsigned int down, unsigned int trig)
{
    if (!dd_sel_busy())
        open_list(5 + lists % 40, lists % 2, 1 + lists % 3), lists++;
    if (REPLAY_MOUSE == 2 && (dd_sel.mode == 0 || dd_sel.sub.state == 3) && dd_sel.list.state == 3)
        dd_sel_draw(list);             /* the mouse needs what was drawn */
    host_pointer_begin_frame(down, CANCEL, now += 33);
    memset(pad, 0, sizeof(pad));
    pad[4] = pad[5] = 0x80;
    pad[0] = down;
    pad[1] = pad[3] = trig;
    sounds = last_sound = 0;
    dd_pad();
    dd_sel_update();
}

static void see(void)
{
    int i;

    look(dd_sel.n | dd_sel.n_picked << 12 | dd_sel.mode << 20 | dd_sel.done << 28);
    look(dd_sel.list.cursor | dd_sel.list.scroll << 8 | dd_sel.key << 24 | dd_sel.dir << 28);
    for (i = 0; i < dd_sel.n_picked; i++)
        look(dd_sel.picked[i]);
    for (i = 0; i < dd_sel.n; i++)
        look(dd_sel.order[i]);
    look(dd_sel.sub.cursor | sounds << 8 | last_sound << 12);
}

void suite(void)
{
    int k;

    for (k = 0; k < 8; k++)
        replay_screen("duel-list", 71 + k, 2000, 0x70F0, with_buttons, see);
    CHECK(replay_changes > REPLAY_LIVES);
}
