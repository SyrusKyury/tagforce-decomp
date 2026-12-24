#include "replay.h"
#include "../../duel-panels/test_duel_panels.c"
#undef suite

static int in_help;

static void begin(void)
{
    text_lines = 40;
    if (in_help)
        hscene_init(1, list, list, list, list);
    else
        opt_init(list, list, 1);
}

static void with_buttons(unsigned int down, unsigned int trig)
{
    if (REPLAY_MOUSE == 2 && !in_help)
        opt_draw(list);                /* the mouse needs what was drawn */
    host_pointer_begin_frame(down, CANCEL, now += 33);
    memset(pad, 0, sizeof(pad));
    pad[4] = pad[5] = 0x80;
    pad[0] = down;
    pad[1] = pad[3] = trig;
    sounds = sound = 0;
    if (in_help)
        hscene_draw(list);
    if (in_help ? hscene_update() : opt_update())
        begin();
}

static void see(void)
{
    if (in_help) {
        look(help_scene.state | help_scene.focus << 4 | help_scene.cat_cursor << 8 | help_scene.idx_cursor << 16);
        look(hidx_cursor() | help_cursor() << 16);
    } else {
        look(options->cursor);
        look_at(&options->cur, sizeof(options->cur));
        look_at(volume, sizeof(volume));
    }
    look(sounds | sound << 8);
}

void suite(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        in_help = i % 2;
        language = i / 2;
        begin();
        replay_screen("duel-panels", 151 + i, 2000, 0x73F0, with_buttons, see);
    }
    CHECK(replay_changes > REPLAY_LIVES);
}
