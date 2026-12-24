#include "replay.h"
#include "../../select-card/test_select_card.c"
#undef suite

static void see(void)
{
    save(&with_pad);
    look_at(&with_pad, sizeof(with_pad));
    look(scv.side | scv.mode << 8 | last_sound << 12);
    look(scv.pane[0].top | scv.pane[0].cx << 10 | scv.pane[0].cy << 20);
    look(scv.pane[1].top | scv.pane[1].cx << 10 | scv.pane[1].cy << 20);
}

void suite(void)
{
    int mode;

    for (mode = 0; mode < 8; mode++) {
        screen(mode % 3, mode, 2);
        replay_screen("select-card", 23 + mode, 2000, 0xF3F1, frame_with, see);
    }
    CHECK(replay_changes > REPLAY_LIVES);
}
