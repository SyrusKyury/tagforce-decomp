#include "replay.h"
#include "../../deck-swap/test_deck_swap.c"
#undef suite

static void see(void)
{
    save(&with_pad);
    look_at(&with_pad, sizeof(with_pad));
    look(dsv.side | dsv.mode << 8 | last_sound << 12);
    look(dsv.pane[0].top | dsv.pane[0].cx << 10 | dsv.pane[0].cy << 20);
    look(dsv.pane[1].top | dsv.pane[1].cx << 10 | dsv.pane[1].cy << 20);
}

void suite(void)
{
    int mode;

    for (mode = 0; mode < 8; mode++) {
        screen(mode, 3);
        replay_screen("deck-swap", 11 + mode, 2000, 0xF3F1, frame_with, see);
    }
    CHECK(replay_changes > REPLAY_LIVES);
}
