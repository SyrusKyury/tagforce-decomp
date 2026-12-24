#include "replay.h"
#include "../../campus/test_campus.c"
#undef suite

static void with_buttons(unsigned int down, unsigned int trig)
{
    pad[0] = down;
    pad[1] = pad[3] = trig;
    pad[2] = last_sound = 0;
    host_pointer_begin_frame(down, CANCEL, now += 33);
    if (field_bm.state == 4 || !field_bm.active)
        open_map(replay_any(14), 0);
    fbm_update();
}

static void see(void)
{
    look(field_bm.state | field_bm.cur << 8 | field_bm.prev << 16 | field_bm.home << 24);
    look(field_bm.dest);
    look(last_sound);
}

void suite(void)
{
    int k;

    for (k = 0; k < 6; k++) {
        open_map(k, k * 0x0140);
        replay_screen("campus", 51 + k, 2000, 0x70F0, with_buttons, see);
    }
    CHECK(replay_changes > REPLAY_LIVES);
}
