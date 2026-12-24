/* The card panes of the deck editor with the mouse, for the port only (docs/features/F335/FEATURE.md, section 4.6). The editor, the card
   selection, the deck swap and the deck lessons draw the same panes with the same layout record, so what is where is written once here.
   Include it inside #ifndef __MWERKS__, after host_pointer.h; game thread. */
#ifndef HOST_POINTER_DECK_H
#define HOST_POINTER_DECK_H

#include "host_pointer.h"

/* A pane as the game has it: the record of DkLayout, ScLayout, DsLayout and DtLayout, and what the pane shows of its list. */
typedef struct HostDeckPane {
    short x, y, w, h;                  /* frame */
    short row_x, row_y;                /* first row of a list, from the frame */
    unsigned short rows;
    short row_w, row_h;
    short grid_x, grid_y;              /* first cell of a grid, from the frame */
    unsigned short cols;
    short cell_w;
    unsigned short grid_rows;
    short cell_h;
    unsigned short list_mode;          /* one card per row, else a grid */
    int count, top;                    /* cards in the list, and the first one on the screen */
} HostDeckPane;

/* `layout` is the 15 shorts of the game's record. */
static inline void host_deck_pane(HostDeckPane *p, const void *layout, int list_mode, int count, int top)
{
    const short *from = layout;
    short *to = &p->x;
    int i;

    for (i = 0; i < 15; i++)
        to[i] = from[i];
    p->list_mode = list_mode != 0;
    p->count = count;
    p->top = top;
}

static inline int host_deck_cols(const HostDeckPane *p) { return p->list_mode || p->cols == 0 ? 1 : p->cols; }
static inline int host_deck_rows(const HostDeckPane *p) { return p->list_mode ? p->rows : p->grid_rows; }

/* The pointer is on the frame of the pane. */
static inline int host_deck_over(const HostDeckPane *p) { return host_pointer_in(p->x, p->y, p->w, p->h); }

/* Position in the list of the card under the pointer, or -1. The cells touch, so there is no gap between two cards. */
static inline int host_deck_card(const HostDeckPane *p)
{
    int at = p->list_mode ? host_pointer_grid(p->x + p->row_x, p->y + p->row_y, p->row_w, p->row_h, 1, p->rows)
                          : host_pointer_grid(p->x + p->grid_x, p->y + p->grid_y, p->cell_w, p->cell_h, p->cols, p->grid_rows);

    return at >= 0 && p->top + at < p->count ? p->top + at : -1;
}

/* `top` with the pane at `row`, held between the first and the last page. */
static inline int host_deck_top(const HostDeckPane *p, int row)
{
    int cols = host_deck_cols(p), last = (p->count + cols - 1) / cols - host_deck_rows(p);

    if (row > last)
        row = last;
    return row > 0 ? row * cols : 0;
}

/* The wheel over the pane, one row per step: 1 when `top` changed. A step at the end of the list is taken as well. */
static inline int host_deck_wheel(HostDeckPane *p)
{
    int steps = host_pointer()->wheel, top;

    if (steps == 0 || !host_deck_over(p) || !host_pointer_take(HOST_POINTER_WHEEL))
        return 0;
    top = host_deck_top(p, p->top / host_deck_cols(p) - steps);
    if (top == p->top)
        return 0;
    p->top = top;
    return 1;
}

/* The scroll bar of the pane, where dk_draw_scrollbar draws it: its arrows go by one row, and its knob follows the pressed pointer. */
typedef struct HostDeckBar {
    int held;                          /* pane that has it, counted from 1; 0 none */
    int grab;                          /* where on the knob it was taken */
} HostDeckBar;

#define HOST_DECK_ARROW 9

/* 1 when `top` changed. `id` tells the panes of a screen apart. */
static inline int host_deck_bar(HostDeckBar *b, HostDeckPane *p, int id)
{
    int x = p->x + p->w - 10, y = p->y + 12, track = p->h - 41 - 2, end = y + track + 2;
    int cols = host_deck_cols(p), rows = host_deck_rows(p), total = (p->count + cols - 1) / cols;
    int over = host_pointer_in(x, y - HOST_DECK_ARROW, 8, end - y + 2 * HOST_DECK_ARROW);
    int knob, range, at, row = p->top / cols, top;

    if (b->held == id + 1 && !(host_pointer()->active && (host_pointer()->held & HOST_POINTER_LEFT)))
        b->held = 0;
    if (total <= rows || (b->held != id + 1 && (!over || b->held != 0)))
        return 0;
    host_pointer_hint(HOST_HINT_CLICKABLE);
    knob = track - total * 4 / 5;
    if (knob < 10)
        knob = 10;
    if (knob > track - 2)
        knob = track - 2;
    range = track - knob;
    at = host_pointer()->y - y;
    if (b->held != id + 1) {
        if (!host_pointer_take(HOST_POINTER_LEFT))
            return 0;
        if (at < 0 || at >= track + 2) {
            row += at < 0 ? -1 : 1;
        } else {
            int off = row * range / (total - rows);

            b->held = id + 1;
            b->grab = at >= off && at < off + knob ? at - off : knob / 2;
        }
    }
    if (b->held == id + 1) {
        int off = at - b->grab;

        /* resting on the knob must not move it: the place it has now stays its own */
        if (off != row * range / (total - rows))
            row = off <= 0 ? 0 : (off * (total - rows) + range / 2) / range;
    }
    top = host_deck_top(p, row);
    if (top == p->top)
        return 0;
    p->top = top;
    return 1;
}

/* A press that becomes a drag when the pointer goes 4 pixels away with the button down. */
#define HOST_DECK_DRAG 4

typedef struct HostDeckDrag {
    unsigned char down, on;
    short x, y;                        /* the press */
} HostDeckDrag;

enum { HOST_DECK_STILL, HOST_DECK_BEGINS, HOST_DECK_DRAGS, HOST_DECK_DROPPED, HOST_DECK_LOST };

/* Call it once a frame, with `pressed` when the left button went down on something that can be dragged. BEGINS comes once, DROPPED when
   the button goes up after it, LOST when the drag ends without a drop (the window lost the pointer, or the pad is in use). */
static inline int host_deck_drag(HostDeckDrag *d, int pressed)
{
    const HostPointer *m = host_pointer();
    int dx, dy, was = d->on;

    if (pressed) {
        d->down = 1;
        d->on = 0;
        d->x = m->x;
        d->y = m->y;
    }
    if (!d->down) {
        d->on = 0;
        return was ? HOST_DECK_DROPPED : HOST_DECK_STILL;  /* the button went up in the frame in which the drag began */
    }
    if (!m->active || (!(m->held & HOST_POINTER_LEFT) && !(m->released & HOST_POINTER_LEFT))) {
        d->down = d->on = 0;
        return was ? HOST_DECK_LOST : HOST_DECK_STILL;
    }
    dx = m->x - d->x;
    dy = m->y - d->y;
    if (!d->on && (dx >= HOST_DECK_DRAG || dx <= -HOST_DECK_DRAG || dy >= HOST_DECK_DRAG || dy <= -HOST_DECK_DRAG))
        d->on = 1;
    if (m->released & HOST_POINTER_LEFT)
        d->down = 0;
    if (!d->on)
        return HOST_DECK_STILL;
    host_pointer_hint(HOST_HINT_DRAGGING);
    if (!was)
        return HOST_DECK_BEGINS;
    if (d->down)
        return HOST_DECK_DRAGS;
    d->on = 0;
    return HOST_DECK_DROPPED;
}

/* ---- src/libdeck ---- */
#ifdef LIBDECK_H

/* Pane `side` of the editor as above. 0 when the layout does not show it. */
int dk_mouse_pane(int side, HostDeckPane *out);
/* The list tab under the pointer, or -1, and the pane it belongs to. */
int dk_mouse_tab(int *side);
/* What is under the pointer in the foot of a pane, and the pane. */
enum { DK_MOUSE_NOTHING, DK_MOUSE_SORT, DK_MOUSE_DIRECTION, DK_MOUSE_FILTER };
int dk_mouse_foot(int *side);
/* The card being dragged, or null. */
DkEnt *dk_mouse_dragged(void);
/* The card under the cursor was dropped at (x, y) on the place of list `tab`: it goes there, or the game's own window asks where to. 0 when
   either happened, else the reason of dk_flight_open. */
int dk_mouse_drop(int tab, int x, int y);
#endif

#endif
