/* The exclamation mark of the player's events (docs/events.md), over the head of somebody on the map: a picture of its own in a bubble of the game. A part of src/libfield/f_fx.c. */
#ifndef HOST_MARK_FIELD_H
#define HOST_MARK_FIELD_H
#include "host_events.h"

#define MARK_SIDE 32
static struct { unsigned char head[0x80]; unsigned int pixels[MARK_SIDE * MARK_SIDE]; } mark_picture __attribute__((aligned(16)));

static void mark_write(int at, unsigned int v, int n) { for (; n > 0; n--, at++, v >>= 8) mark_picture.head[at] = (unsigned char)v; }

/* A GIM with 8888 pixels, as that of the portrait in platform/pc/styles.c; the mark is 24 x 24 at its left top, as the icons of the game. */
static FieldFxDef *mark_def(void)
{
    static FieldFxDef def;
    static const unsigned char half[24] = { 0, 0, 3, 4, 4, 4, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 0, 0, 3, 4, 4, 3, 0, 0 };       /* half its width, row by row */
    unsigned int size = sizeof mark_picture;
    int x, y, d;

    if (def.gim != 0)
        return &def;
    memcpy(mark_picture.head, "MIG.00.1PSP", 11);
    mark_write(0x10, 2, 2); mark_write(0x14, size - 0x10, 4); mark_write(0x18, 0x10, 4); mark_write(0x1C, 0x10, 4);
    mark_write(0x20, 3, 2); mark_write(0x24, size - 0x20, 4); mark_write(0x28, 0x10, 4); mark_write(0x2C, 0x10, 4);
    mark_write(0x30, 4, 2); mark_write(0x34, size - 0x30, 4); mark_write(0x38, size - 0x30, 4); mark_write(0x3C, 0x10, 4);
    mark_write(0x40, 0x30, 2); mark_write(0x44, 3, 2); mark_write(0x48, MARK_SIDE, 2); mark_write(0x4A, MARK_SIDE, 2); mark_write(0x4C, 32, 2); mark_write(0x4E, 16, 2); mark_write(0x50, 1, 2); mark_write(0x52, 2, 2);
    mark_write(0x58, 0x30, 4); mark_write(0x5C, 0x40, 4); mark_write(0x60, sizeof mark_picture.pixels + 0x40, 4); mark_write(0x6A, 1, 2); mark_write(0x6C, 1, 2); mark_write(0x6E, 1, 2); mark_write(0x70, 0x40, 4);
    for (y = 0; y < 24; y++)
        for (x = 0; x < 24; x++) {
            d = x < 12 ? 11 - x : x - 12;
            if (half[y] != 0 && d < half[y])
                mark_picture.pixels[y * MARK_SIDE + x] = d == half[y] - 1 ? 0xFF1818A0 : 0xFF2828E8;
        }
    def.gim = &mark_picture;
    def.tw = def.th = MARK_SIDE;
    def.w = def.h = 24;
    def.color = 0xFFFFFFFF;
    def.y = 11;
    return &def;
}

/* Flat on the screen, x and y its left top: for the map of the island. */
void *host_mark_draw(void *list, int x, int y)
{
    list = dl_ambient_color(list, 0xFFFFFFFF);
    list = gim_set_texture(list, mark_def()->gim);
    return draw_sprite(draw_set_offsets(list, 24, 24, 24, 24), x, y, 0, 0, 0, 0, 0);
}

void fld_player_mark(int on)
{
    if (field_player.active == 0)
        return;
    if (on)
        field_player.c.fx = (int)fld_fx_attach(&field_player.c, HOST_MARK, 0);
    else if (field_player.c.fx != 0) {
        fld_fx_free((FieldFx *)field_player.c.fx);
        field_player.c.fx = 0;
    }
}

/* Somebody of the map has been talked to: his mark goes. */
void fld_npc_unmark(int id)
{
    FieldNpc *n = fld_npc_find(id);

    if (n != 0 && n->m.c.fx != 0 && ((FieldFx *)n->m.c.fx)->def == mark_def()) {
        fld_fx_free((FieldFx *)n->m.c.fx);
        n->m.c.fx = 0;
    }
}
#endif
