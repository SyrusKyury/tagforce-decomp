#include "replay.h"
#include "../../shop/test_shop.c"
#undef suite

static void (*input)(void);
static void (*draw)(void);
static int stays;

static void with_buttons(unsigned int down, unsigned int trig)
{
    if (REPLAY_MOUSE == 2)
        draw();                        /* the mouse needs what was drawn */
    host_pointer_begin_frame(down, CANCEL, now += 33);
    pad.b.down = down;
    pad.b.trig = pad.b.rep = trig;
    pad.b.analog_x = pad.b.analog_y = 128;
    sounds = sound = 0;
    shop.state = stays;
    shop.info = 0;
    input();
}

static void see(void)
{
    look(shop.state | shop.pack << 8 | shop.cur << 16);
    look(shop.top | shop.cursor << 8 | shop.info << 16);
    look(sounds | sound << 8);
    look(marked | dialog << 16);
}

void suite(void)
{
    static ShopItem items[12];
    static unsigned short order[12];
    static void (*const screens[3])(void) = { shop_shelf_input, shop_pick_input, shop_list_input };
    static void (*const drawn[3])(void) = { shop_draw_shelf, shop_draw_shelf_3d, shop_draw_list };
    static const int states[3] = { 1, 3, 9 };
    int i;

    for (i = 0; i < 48; i++)
        shop.stock[i] = i % 7 ? 0x33 : 0x04;
    for (i = 0; i < 12; i++) {
        items[i].id = 100 + i;
        order[i] = i;
    }
    shop.items = items;
    shop.order = order;
    shop.n_items = 12;
    points = 1000;
    sold_out = 9;
    for (i = 0; i < 3; i++) {                     /* the menu of a card and the sort windows are not here */
        input = screens[i];
        draw = drawn[i];
        stays = states[i];
        shop.pack = 5;
        shop.cur = 3;
        /* in front of the packs of one kind L and R now sell the whole box (shop_box_buy); they did nothing there. shop/test_shop.c has them */
        replay_screen("shop", 141 + i, 2000, i == 2 ? 0xE1F1 : i == 1 ? 0xF0F1 : 0xF3F1, with_buttons, see);
    }
    CHECK(replay_changes > REPLAY_LIVES);
}
