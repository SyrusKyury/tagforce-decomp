#include "replay.h"
#include "../../duel-field/test_duel_field.c"
#undef suite

static const int modes[] = { 2, 3, 4, 7, 2, 10, 3, 1 };

static void with_buttons(unsigned int down, unsigned int trig)
{
    static int frames, k;

    if (++frames % 200 == 0)               /* nothing here ends a question or the turn */
        open_duel(modes[++k % 8]);
    dd_mode_draw(list);
    pad[0] = down;
    pad[1] = pad[3] = trig;
    pad[2] = 0;
    pad[4] = pad[5] = 0x80;
    sounds = last_sound = 0;
    host_pointer_begin_frame(down, CANCEL, now += 33);
    dd_mode_update();
}

static void see(void)
{
    DdLoc at;

    dd_cursor_get(&at);
    look(at.player | at.zone << 4 | at.idx << 12);
    look(dd_mode_get() | n_chosen << 8 | ended << 24);
    look(chosen.player | chosen.zone << 4 | chosen.idx << 12 | action << 20);
    look(sounds | last_sound << 8 | popups << 24);
}

void suite(void)
{
    int k;

    for (k = 0; k < 8; k++) {
        open_duel(modes[k]);
        replay_screen("duel-field", 91 + k, 2000, 0x70F0, with_buttons, see);
    }
    CHECK(replay_changes > REPLAY_LIVES);
}
