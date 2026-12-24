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

/* ---- the lists of a screen ----
   What the mouse does on the two panes of a screen: resting on a card selects it, the right button moves it, it can be dragged to another
   list, a double click opens the action menu, and the tabs, the icons, the scroll bars and the wheel work. src/libdeck has more places for
   a card to go to, and code of its own. */
enum { HOST_DECK_SORT = 1, HOST_DECK_DIRECTION, HOST_DECK_FILTER };

typedef struct HostDeckScreen {
    HostDeckBar *bar;
    HostDeckDrag *drag;
    int (*pane)(int side, HostDeckPane *out);  /* 0 when the layout does not show it */
    int (*tab)(int *side);             /* the list whose tab is under the pointer, or -1, and its pane */
    int (*icon)(int *side);            /* HOST_DECK_* of the icon under the pointer, or 0, and its pane */
    int (*cursor_side)(void);          /* the pane with the cursor */
    int (*list)(int side);             /* the list in the pane */
    void (*scroll)(int side, int top);
    int (*cursor)(int side, int at);   /* puts it on position `at` of the list, which is on the screen, or only in the pane (-1): 1 when it
                                          was not there */
    void (*open)(int side, int list);  /* shows the list, and puts the cursor in the pane */
    void (*icon_click)(int icon);      /* for the pane with the cursor */
    void (*action)(int card);          /* the action menu, of the cursor's card or without one */
    int (*move)(int to, int x, int y); /* the cursor's card to list `to`, from that place, or to its first one (-1): 1 when it goes, or
                                          when the game says why not */
    int (*wide)(void);                 /* the text of the card is a line below the panes, not a page beside them */
    unsigned int *page, *page_max;     /* how far the one and the other are scrolled */
    int *line, *line_max;
} HostDeckScreen;

static inline void host_deck_text(const HostDeckScreen *s)
{
    int to = -host_pointer()->wheel * 0x400, max;

    if (to == 0 || !(s->wide() ? host_pointer_in(0, 241, 480, 31) : host_pointer_in(0, 0, 148, 272)))
        return;
    host_pointer_take(HOST_POINTER_WHEEL);
    max = s->wide() ? *s->line_max : (int)*s->page_max;
    to += s->wide() ? *s->line : (int)*s->page;
    to = to < 0 || max <= 0 ? 0 : to > max ? max : to;
    if (s->wide())
        *s->line = to;
    else
        *s->page = to;
}

static inline void host_deck_try(const HostDeckScreen *s, int to, int x, int y)
{
    if (!s->move(to, x, y))
        se_play(0x6215);
}

/* A drag: 0 when there is none, else nothing else counts in this frame. The list the card came from is no place to go to. */
static inline int host_deck_dragging(const HostDeckScreen *s)
{
    HostDeckPane p;
    int what, side, to;

    if (!s->drag->down && !s->drag->on)
        return 0;
    what = host_deck_drag(s->drag, 0);
    if (s->drag->on && host_pointer_take(HOST_POINTER_RIGHT)) {
        s->drag->on = s->drag->down = 0;
        se_play(0x6214);
    } else if (what == HOST_DECK_BEGINS) {
        se_play(0x6212);
    } else if (what == HOST_DECK_DROPPED) {
        to = s->tab(&side);
        for (side = 0; to < 0 && s->pane(side, &p); side++) {
            if (host_deck_over(&p))
                to = s->list(side);
        }
        if (to >= 0 && to != s->list(s->cursor_side()))
            host_deck_try(s, to, host_pointer()->x, host_pointer()->y);
        return 1;
    }
    return s->drag->down || s->drag->on;
}

/* Call it in every frame in which the d-pad could move the cursor. The right button beside the cards becomes the cancel button of `pad`.
   1 when a window opened or a card moves: the pad has nothing more to do in this frame. */
static inline int host_deck_lists(const HostDeckScreen *s, PadState *pad)
{
    HostDeckPane p;
    int side, at, icon, twice = host_pointer()->twice;

    host_pointer_own(HOST_POINTER_RIGHT);
    if (host_deck_dragging(s))
        return 1;
    if (!host_pointer()->active)
        return 0;
    for (side = 0; s->pane(side, &p); side++) {
        if (host_deck_bar(s->bar, &p, side) | host_deck_wheel(&p)) {
            s->scroll(side, p.top);
            se_play(0x6212);
        }
    }
    host_deck_text(s);
    if (s->bar->held)
        return 0;
    if (host_pointer_take(HOST_POINTER_RIGHT)) {
        for (side = 0; s->pane(side, &p); side++) {
            at = host_deck_card(&p);
            if (at >= 0) {
                s->cursor(side, at);
                host_deck_try(s, -1, 0, 0);
                return 1;
            }
        }
        pad->b.trig |= region_pick_value(1);
        return 0;
    }
    at = s->tab(&side);
    icon = at < 0 ? s->icon(&side) : 0;
    if (at >= 0 || icon) {
        host_pointer_hint(HOST_HINT_CLICKABLE);
        if (!host_pointer_take(HOST_POINTER_LEFT))
            return 0;
        s->cursor(side, -1);
        if (icon) {
            s->icon_click(icon);
            return 1;
        }
        se_play(s->list(side) == at ? 0x6212 : 0x621B);
        s->open(side, at);
        return 0;
    }
    for (side = 0; s->pane(side, &p); side++) {
        if (!host_deck_over(&p))
            continue;
        at = host_deck_card(&p);
        if (at >= 0) {
            host_pointer_hint(HOST_HINT_CLICKABLE);
            if ((host_pointer()->moved || (host_pointer()->pressed & HOST_POINTER_LEFT)) && s->cursor(side, at)
                && !(host_pointer()->pressed & HOST_POINTER_LEFT))
                se_play(0x6212);
        }
        if (!host_pointer_take(HOST_POINTER_LEFT))
            return 0;
        s->cursor(side, -1);           /* also a pane without cards, for the menus that work on the list */
        if (twice) {
            s->action(at >= 0);
            return 1;
        }
        if (at >= 0)
            host_deck_drag(s->drag, 1);
        return 0;
    }
    return 0;
}

/* ---- the windows of these screens ----
   They are MenuWidgets that the game copied from screen to screen. Some draw their entries themselves, and then menu_update does not know
   where the entries are. The functions below do, and give the game the button that a click stands for. For files that include menu.h. */
#ifdef MENU_H

/* The pointer came here, or the click did: a resting pointer leaves the cursor to the pad. */
static inline int host_deck_arrives(void) { return host_pointer()->moved || (host_pointer()->pressed & HOST_POINTER_LEFT) != 0; }

static inline int host_deck_on(const MenuWidget *m) { return host_pointer_in(m->def.x, m->def.y, m->def.w, m->def.h); }

/* A copy of the pad with `button` pressed in this frame. */
static inline PadState *host_deck_press(const PadState *pad, unsigned int button)
{
    static PadState with_mouse;
    PadState copy = *pad;

    copy.b.trig |= button;
    with_mouse = copy;
    return &with_mouse;
}

/* menu_update with a pad of its own; menu_mouse leaves such a window alone */
static inline int host_deck_update(MenuWidget *m, PadState *pad)
{
    int r;

    m->pad = pad;
    r = menu_update(m);
    m->pad = 0;
    return r;
}

/* menu_update, with a left click beside the window as its cancel button. */
static inline int host_deck_menu(MenuWidget *m)
{
    if (m->state != 3 || !host_pointer()->active || host_deck_on(m) || !host_pointer_take(HOST_POINTER_LEFT))
        return menu_update(m);
    return host_deck_update(m, host_deck_press(pad_get(), region_pick_value(1)));
}

/* The action menu of a card (dk_action_draw_items): the first two of its seven items stand beside the picture of the card, and there is a
   rule after the second and the fifth. Without a card the first two are missing. Resting on an item selects it. */
static inline int host_deck_action_menu(MenuWidget *m, int no_card)
{
    int first = no_card ? 2 : 0, x = m->def.x + m->def.pad_l + 4, y = menu_cursor_y(&m->menu, &m->def) + 1, i;

    for (i = 0; m->state == 3 && i < m->count; i++) {
        int dx = i + first < 2 ? 0x1D : 0;

        if (host_pointer_in(x + dx, y, m->item_w - dx, m->item_h)) {
            host_pointer_hint(m->disabled >> i & 1 ? HOST_HINT_REFUSED : HOST_HINT_CLICKABLE);
            if (host_deck_arrives() && m->cursor != i) {
                m->cursor = i;
                if (!(host_pointer()->pressed & HOST_POINTER_LEFT))
                    se_play(0x6212);
            }
            if (!host_pointer_take(HOST_POINTER_LEFT))
                break;
            return host_deck_update(m, host_deck_press(pad_get(), region_pick_value(0)));
        }
        y += m->item_h + (i + first == 1 || i + first == 4 ? 4 : 0);
    }
    return host_deck_menu(m);
}

/* The layout picker (dk_draw_layouts): resting on a layout shows it, as the d-pad does, a click keeps it, and a click beside the window
   brings the former layout back. Returns the pad for the game's own code. */
static inline PadState *host_deck_layouts(MenuWidget *m, PadState *pad, void (*show)(int mode))
{
    int x = m->def.x + m->def.pad_l + 4, y = menu_cursor_y(&m->menu, &m->def) + 1;
    int at = m->state == 3 ? host_pointer_grid(x - 2, y - 2, 36, 20, 4, 2) : -1;

    if (at < 0) {
        if (m->state == 3 && host_pointer()->active && !host_deck_on(m) && host_pointer_take(HOST_POINTER_LEFT))
            return host_deck_press(pad, region_pick_value(1));
        return pad;
    }
    host_pointer_hint(HOST_HINT_CLICKABLE);
    if (host_deck_arrives() && m->cursor != at) {
        m->cursor = at;
        show(at);
        if (!(host_pointer()->pressed & HOST_POINTER_LEFT))
            se_play(0x6212);
    }
    return host_pointer_take(HOST_POINTER_LEFT) ? host_deck_press(pad, region_pick_value(0)) : pad;
}

/* The sort menu is two windows, the keys and beside them the direction: the one under the pointer gets the focus (0 or 1), as with the
   d-pad. Returns the focus. */
static inline int host_deck_sort_focus(MenuWidget *keys, MenuWidget *dirs, int focus)
{
    int to = focus;

    if (host_pointer()->active && dirs->state == 2)
        menu_update(dirs);             /* it opens now and not with the focus, so that the first click on it counts */
    if (host_deck_arrives() && keys->state == 3 && host_deck_on(keys))
        to = 0;
    else if (host_deck_arrives() && dirs->state == 3 && host_deck_on(dirs))
        to = 1;
    if (to != focus) {
        keys->no_cancel = to == 0;
        dirs->no_cancel = to == 1;
    }
    return to;
}

/* The values of a filter (dk_draw_fmenu_values), `n` of them, with OK below as page 15: resting moves the cursor, a click is the accept
   button, a click beside the window the cancel button. Returns the pad for the game's own code. */
static inline PadState *host_deck_values(MenuWidget *m, int n, int *col, int *page, PadState *pad)
{
    MenuItemDef *d = &m->def;
    int x = d->x + d->pad_l + 4, y = menu_cursor_y(&m->menu, d) + 1, cols = m->count, at, to_col = *col, to_page;

    if (!menu_item_is_open(&m->menu, d) || !host_pointer()->active)
        return pad;                    /* nothing calls menu_update here, so the state of the window does not tell */
    at = host_pointer_grid(x, y, m->item_w, m->item_h, cols, (n + cols - 1) / cols);
    if (host_pointer_in(x + (d->x + d->w - x - d->pad_r - 5 - 0x3C) / 2, d->y + d->h - d->pad_b - 5 - 0x18, 0x3C, 0x18)) {
        to_page = 0xF;
    } else if (at >= 0 && at < n) {
        to_page = at / cols;
        to_col = at % cols;
    } else {
        return !host_deck_on(m) && host_pointer_take(HOST_POINTER_LEFT) ? host_deck_press(pad, region_pick_value(1)) : pad;
    }
    host_pointer_hint(HOST_HINT_CLICKABLE);
    if (host_deck_arrives() && (to_page != *page || to_col != *col)) {
        *page = to_page;
        *col = to_col;
        if (!(host_pointer()->pressed & HOST_POINTER_LEFT))
            se_play(0x6212);
    }
    return host_pointer_take(HOST_POINTER_LEFT) ? host_deck_press(pad, region_pick_value(0)) : pad;
}

/* The window of the word search (dk_draw_word_win), `words` being the list of the last words or null. `step` is 0 for the window and 1 for
   that list, `focus` 0 for the field and 2 for OK. Resting brings the focus there, a click is the accept button, and a click beside both
   the cancel button of the window. Returns the pad for the game's own code. */
static inline PadState *host_deck_word(MenuWidget *m, MenuWidget *words, int *step, int *focus, PadState *pad)
{
    int x, y, field, ok, leave = 0;

    if (host_pointer()->active && words != 0 && words->state == 2)
        menu_update(words);            /* it opens now and not with the focus, so that the first click on a word counts */
    if (!menu_item_is_open(&m->menu, &m->def) || !host_pointer()->active)
        return pad;
    x = m->def.x + m->def.pad_l + 4;
    y = menu_cursor_y(&m->menu, &m->def) + 1;
    field = host_pointer_in(x, y + 4, 0xC8, 0x12);  /* it is 17 high, and a pixel higher in the card selection */
    ok = host_pointer_in(x + 0xD6, y, 0x3C, 0x18);
    if (field || ok) {
        host_pointer_hint(HOST_HINT_CLICKABLE);
        if (host_deck_arrives() && (*step == 1 || *focus != (ok ? 2 : 0))) {
            leave = 1;
            *focus = ok ? 2 : 0;
            if (!(host_pointer()->pressed & HOST_POINTER_LEFT))
                se_play(0x6212);
        }
        if (host_pointer_take(HOST_POINTER_LEFT))
            pad = host_deck_press(pad, region_pick_value(0));
    } else if (words != 0 && host_deck_on(words)) {
        if (host_deck_arrives() && *step == 0) {
            *step = 1;                 /* menu_update does the rest */
            *focus = 0;
            words->cursor = 0;
            words->no_cancel = 1;
        }
    } else if (!host_deck_on(m) && host_pointer_take(HOST_POINTER_LEFT)) {
        leave = 1;
        pad = host_deck_press(pad, region_pick_value(1));
    }
    if (leave && *step == 1) {
        *step = 0;
        words->cancelled = words->accepted = 0;
        words->no_cancel = 0;
        words->cursor = words->count;
    }
    return pad;
}
#endif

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
