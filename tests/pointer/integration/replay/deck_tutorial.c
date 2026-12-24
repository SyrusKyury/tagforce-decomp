#include "replay.h"
#include "../../deck-tutorial/test_deck_tutorial.c"
#undef suite

static State now_is;

static int layout_now;
static const unsigned int masks[] = { ALL, ALL, ALL, DPAD, DPAD | ACCEPT, DPAD | ACCEPT | CANCEL, 0xF3F0, 0 };

static void with_buttons(unsigned int down, unsigned int trig)
{
    if (dt.state > 2) {                    /* the player left */
        start(layout_now);
        plays(masks[layout_now]);
    }
    frame_with(down, trig);
}

static void see(void)
{
    save(&now_is);
    look_at(&now_is, sizeof(now_is));
    look(last_sound | dt.step << 16 | dt.done << 24);
    look(dt.pad.trig);
}

void suite(void)
{
    int mode;

    for (mode = 0; mode < 8; mode++) {
        layout_now = mode;
        start(mode);
        plays(masks[mode]);
        replay_screen("deck-tutorial", 31 + mode, 2000, 0xF3F1, with_buttons, see);
    }
    CHECK(replay_changes > REPLAY_LIVES);
}
