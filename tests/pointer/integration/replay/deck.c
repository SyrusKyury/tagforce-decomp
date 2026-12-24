#include "replay.h"
#include "../../deck-tools/test_deck_tools.c"
#undef suite

void dk_word_open(void);

static int layout_now;

static void start_again(void)
{
    unsigned short *words = (unsigned short *)((char *)dk_lists + 0x116);
    int i;

    editor(layout_now);
    for (i = 0; i < 3; i++)
        words[32 * i] = 'x' + i;           /* the last words of the search */
}

/* also the help, which START opens; the screen is drawn because the game reads some places of it back */
static void with_buttons(unsigned int down, unsigned int trig)
{
    static int frames;

    if (++frames % 250 == 0)               /* nothing here ends the name input or a deck operation */
        start_again();
    if (dkv.help)
        dk_help_draw(list);
    else
        dk_draw_scene();
    pad[0] = down;
    pad[1] = pad[3] = trig;
    pad[2] = 0;
    pad[4] = pad[5] = 0x80;
    sounds = last_sound = 0;
    host_pointer_begin_frame(down, CANCEL, now += 33);
    if (replay_any(30) == 0 && dk_state == 0 && dkv.popup == 0 && !dkv.help)
        dk_word_open();                /* random buttons seldom find the search */
    dk_update();
    dk_input((PadBits *)pad);
}

static void see(void)
{
    int i;

    look(dk_state | dkv.popup << 8 | dkv.side << 16 | dkv.mode << 20 | dkv.help << 28);
    look(last_sound | sounds << 16);
    for (i = 0; i < 2; i++)
        look(dkv.pane[i].top | dkv.pane[i].cx << 10 | dkv.pane[i].cy << 20 | dkv.pane[i].list->tab << 28);
    for (i = 0; i < 6; i++) {
        look(dk_lists[i].n | dk_lists[i].total << 12);
        look(dk_lists[i].sort | dk_lists[i].dir << 8 | dk_lists[i].filter << 12 | dk_lists[i].count << 16);
        look_at(dk_lists[i].order, 2 * dk_lists[i].count);
    }
    look(dk_help.topic | dk_help.state << 8 | dk_help.on_pages << 16 | dk_help.topic_row << 20 | dk_help.page << 26);
    if (dk_state == 5 && dk_word != 0 && dk_word->hist != 0)
        look(dk_word->step | dk_word->focus << 4 | dk_word->hist->cursor << 8);
    look(name_inputs | info_opened << 8 | mark_mode << 16);
}

void suite(void)
{
    int mode;

    for (mode = 0; mode < 8; mode++) {
        layout_now = mode;
        start_again();
        replay_screen("deck", 41 + mode, 2000, mode % 2 ? 0xF3F9 : 0xF3F1, with_buttons, see);
    }
    CHECK(replay_changes > REPLAY_LIVES);
}
