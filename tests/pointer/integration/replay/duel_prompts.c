#include "replay.h"
#include "../../duel-prompts/test_duel_prompts.c"
#undef suite

static int windows;

static void ask(void)
{
    start();
    host_pointer_enable(REPLAY_MOUSE != 0);
    switch (windows++ % 6) {
    case 0:
        func_08824F3C(text, 0, 9, 1, 0);
        break;
    case 1:
        func_08824CC8(text);
        break;
    case 2:
        func_08823674(text);
        break;
    case 3:
        func_08823E34(text, 1 + replay_any(3), 0x7F);
        break;
    case 4:
        func_08824544(text, 0xFFFFF);
        break;
    case 5:
        dd_dice_open(0, 3, 0x3F);
        break;
    }
}

static void with_buttons(unsigned int down, unsigned int trig)
{
    if (!func_08825728())
        ask();
    if (REPLAY_MOUSE == 2 && func_08825818()->state == 3)
        func_088255E8(list);           /* the mouse needs what was drawn */
    host_pointer_begin_frame(down, CANCEL, now += 33);
    memset(pad, 0, sizeof(pad));
    pad[4] = pad[5] = 0x80;
    pad[0] = down;
    pad[1] = pad[3] = trig;
    sounds = last_sound = 0;
    dd_pad();
    if (func_08825674()) {
        func_08825778();
        func_08825588();
    }
}

static void see(void)
{
    MenuWidget *m = func_08825818();

    look(answer);
    look(answers | sounds << 8 | last_sound << 12);
    look(m->cursor | m->scroll << 8 | m->state << 16 | m->button << 24);
    look(dd_pick_mask());
}

void suite(void)
{
    int k;

    for (k = 0; k < 8; k++)
        replay_screen("duel-prompts", 81 + k, 2000, 0x70F0, with_buttons, see);
    CHECK(replay_changes > REPLAY_LIVES);
}
