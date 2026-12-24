#include "replay.h"
#include "../../cardinfo/test_cardinfo.c"
#undef suite

static int done;

static void with_buttons(unsigned int down, unsigned int trig)
{
    host_pointer_begin_frame(down, CANCEL, now += 33);
    pad.b.down = down;
    pad.b.release = 0;
    pad.b.trig = pad.b.rep = trig;
    pad.b.analog_x = pad.b.analog_y = 128;
    done = cardinfo_update();
    if (done) {
        open(replay_any(2), replay_any(2));
        host_pointer_post_leave();
        host_pointer_enable(REPLAY_MOUSE != 0);
    }
}

static void see(void)
{
    look(cardinfo_view_state | cardinfo_tab << 8 | done << 16);
    look((int)cardinfo_scroll);
    look(picture);
}

void suite(void)
{
    int i;

    open(1, 1);
    host_pointer_post_leave();
    for (i = 0; i < 4; i++)
        replay_screen("card-viewer", 161 + i, 2000, 0x73F0, with_buttons, see);
    CHECK(replay_changes > REPLAY_LIVES);
}
