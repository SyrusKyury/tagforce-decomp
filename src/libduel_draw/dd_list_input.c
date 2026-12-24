// @range 0x088649D4-0x08864B80
/* Input of the scrolling list widget: cancel/accept buttons (swapped by region) set the result,
   up/down move the cursor with wrap-around. */
#include "dd_duelui.h"

void listw_input_reset(DdList *l)
{
    l->result = 0;
}

#ifndef __MWERKS__
#include "host_pointer.h"

/* The pad with what the mouse does on the list: resting on an entry moves the cursor there, a click accepts it, and the wheel moves
   the cursor, which the list follows. The places are those of list_draw. */
static PadState *listw_mouse(DdList *l, PadState *pad)
{
    static PadState with_mouse;
    const HostPointer *mouse = host_pointer();
    int w = l->w - l->pad_l - l->pad_r, top = l->y + l->pad_t, cursor = l->cursor, y, h, i;

    with_mouse = *pad;
    if (l->no_move || !host_pointer_in(l->x, top, l->w, l->h - l->pad_t - l->pad_b))
        return &with_mouse;
    if (mouse->wheel != 0) {
        cursor -= mouse->wheel;
        host_pointer_take(HOST_POINTER_WHEEL);
        cursor = cursor < 0 ? 0 : cursor >= l->count ? l->count - 1 : cursor;
    }
    for (i = 0, y = top + l->scroll; i < l->count; i++, y += h) {
        h = l->item_h(i, w);
        if (!host_pointer_in(l->x + l->pad_l, y, w, h))
            continue;
        host_pointer_hint(HOST_HINT_CLICKABLE);
        if (mouse->moved || (mouse->pressed & HOST_POINTER_LEFT))
            cursor = i;
        if (host_pointer_take(HOST_POINTER_LEFT))
            with_mouse.b.trig |= region_pick_value(0);
        break;
    }
    if (cursor != l->cursor) {
        l->cursor = cursor;
        se_play(0x6212);
    }
    return &with_mouse;
}
#endif

void listw_input(DdList *l)
{
    PadState *pad;

    if (l->result != 2 && l->result != 1 && l->active) {
        pad = pad_get();
#ifndef __MWERKS__
        pad = listw_mouse(l, pad);
#endif
        if (pad->b.trig & region_pick_value(0)) {
            if (!l->no_cancel) {
                l->result = 1;
                se_play(0x6213);
            }
        } else if (pad->b.trig & region_pick_value(1)) {
            if (!l->no_accept) {
                l->result = 2;
                se_play(0x6214);
            }
        } else if (!l->no_move) {
            if (pad->b.rep & 0x40) {
                if (l->cursor < l->count - 1)
                    l->cursor++;
                else
                    l->cursor = 0;
                se_play(0x6212);
            }
            if (pad->b.rep & 0x10) {
                if (l->cursor > 0)
                    l->cursor--;
                else
                    l->cursor = l->count - 1;
                se_play(0x6212);
            }
        }
    }
}

void listw_term(DdList *l)
{
}

void listw_set_active(DdList *l, int on)
{
    l->active = on;
}

int listw_cursor(DdList *l)
{
    return l->cursor;
}

void listw_set_cursor(DdList *l, int c)
{
    l->cursor = c;
}
