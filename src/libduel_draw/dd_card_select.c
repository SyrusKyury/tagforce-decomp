// @range 0x08819C04-0x0881CA2C
// @data 0x08875E60-0x08875F84
// @rodata 0x0887015C-0x08870180
/* The card list window of prompts (choose N cards out of a list: deck search, graveyard, ...):
   list of card rows (picture, name, attribute, ATK/DEF, level), picks with min/max, a sort window
   (key and direction), a filter window by card kind and an options window (card info, sort,
   filter, ...). */
#include "dd_field_ui.h"
#include "allegrex.h"

typedef struct DdSelDesc {             /* what the caller passes to dd_sel_open */
    int n;
    int unk4;
    int *ids;                          /* +0x08 card ids */
    int reverse;                       /* +0x0C sort by index from the end */
    unsigned short *title;             /* +0x10 0: the default title */
} DdSelDesc;

typedef struct DdSel {                 /* 0x2CA8 at 0x08C547B4 */
    MenuWidget list;                   /* +0x0000 */
    MenuWidget sub;                    /* +0x0120 sort/filter/options window */
    unsigned short title[0x100];       /* +0x0240 */
    int done;                          /* +0x0440 the cursor is on the OK button */
    int n_all;                         /* +0x0444 */
    int ids[512];                      /* +0x0448 */
    int n;                             /* +0x0C48 entries after the filter */
    int filt[512];                     /* +0x0C4C */
    int order[512];                    /* +0x144C sorted entries (indexes into ids) */
    int n_saved;                       /* +0x1C4C */
    int saved[512];                    /* +0x1C50 order before the sort window */
    int max;                           /* +0x2450 */
    int min;                           /* +0x2454 */
    int n_picked;                      /* +0x2458 */
    int picked[512];                   /* +0x245C */
    int last;                          /* +0x2C5C entry whose card is shown */
    int mode;                          /* +0x2C60 0 list, 1 sort, 2 options, 3 filter */
    int key;                           /* +0x2C64 sort key */
    int dir;                           /* +0x2C68 */
    int key_saved;                     /* +0x2C6C */
    int dir_saved;                     /* +0x2C70 */
    int filter;                        /* +0x2C74 */
    int filter_saved;                  /* +0x2C78 */
    int opts[8];                       /* +0x2C7C */
    int n_opts;                        /* +0x2C9C */
    int opts_w;                        /* +0x2CA0 */
    int reverse;                       /* +0x2CA4 */
} DdSel;

typedef struct DdSelOpt {              /* an entry of the options window */
    int id;
    int u, v;                          /* icon */
    int text;
} DdSelOpt;

typedef struct DdUv16 {
    short u, v;
} DdUv16;

extern DdSel dd_sel;                   /* 0x08C547B4 */
#ifndef __MWERKS__
#include "host_pointer.h"
/* Things to click, as host_pointer_zone knows them. A card has its place in the list, 0 to 511. */
#define SEL_SCREEN HOST_ZONE('s', 'e', 'l')
#define SEL_OK 1000
#define SEL_SORT 1001
#define SEL_DIR 1002
#define SEL_FILTER 1003
#define SEL_TITLE 1004
#define SEL_BAR 1005
#define SEL_BACK 1006
#define SEL_ON 1007
#define SEL_NEW_DIR 1008               /* the arrow under the sort window */
int dd_input_on(void);
#endif

DdSelOpt dd_sel_opts[5] = {
    { 0, 0, 0x42, 4 }, { 1, 0x4E, 0x69, 0x35 }, { 2, 0x5B, 0x69, 0x36 }, { 3, 0x4E, 0x5C, 0x34 }, { 4, 0x34, 0x4F, 0x33 },
};
typedef struct DdQ { short c[2]; } DdQ;
short dd_sel_qmark[2] = { '?', 0 };
/* (attribute-icon mask, icon) of the row icons */
int dd_sel_icons[11][2] = {
    { 2, 0 }, { 4, 2 }, { 8, 3 }, { 0x10, 1 }, { 0x20, 4 }, { 0x40, 6 }, { 0x80, 5 }, { 0x100, 7 }, { 0x200, 7 },
    { 0x400, 8 }, { 0x800, 9 },
};
DdUv16 dd_sel_key_uv[10] = {
    { 0x1F, 0xF }, { 0, 0x20 }, { 0x44, 0x20 }, { 0x33, 0x20 }, { 0x11, 0x20 },
    { 0x22, 0x20 }, { 0x66, 0x20 }, { 0x55, 0x20 }, { 0x44, 0x31 }, { 0x11, 0x31 },
};
DdUv16 dd_sel_dir_uv[2] = { { 0x22, 0x31 }, { 0x33, 0x31 } };
unsigned char dd_sel_trap_order[8] = { 9, 9, 2, 1, 4, 0, 3, 0 };
unsigned char dd_sel_spell_order[8] = { 0x13, 0x0A, 0x13, 0x13, 0x0B, 0x13, 0x13, 0 };
int dd_sel_filter_icon[7] = { 0, 0, 1, 2, 3, 7, 8 };
DdUv16 dd_sel_filter_uv[7] = {
    { 0x66, 0x5E }, { 0, 0x5E }, { 0x11, 0x5E }, { 0x22, 0x5E }, { 0x33, 0x5E }, { 0x44, 0x5E }, { 0x55, 0x5E },
};

unsigned short *dd_text(int id);
unsigned int *dd_pad(void);
void *dd_alloc(int size);
void dd_free(void *p);
void *dd_heap_get(void);
void *dd_gim_get(int id);
void dd_info_select(int uid);
void dd_mode_push(int id);
void dd_mode_set_flag(int id);
void dd_mode_set_sel_cb(void (*cb)(void));
void dd_mode_set_card(int id);
int dd_is_tag_duel(void);
int hl_allowed(void);
void hl_open(void);
void opt_open(void);
void func_08825B9C(MenuWidget *w);
unsigned int *dd_wline_draw(unsigned int *list, int a, int n, float *v, int b);
unsigned int *dd_wline_sprite(unsigned int *list, int a, float *p, float *q);
unsigned int *func_088212C4(unsigned int *list, int x, int y, int icon);
unsigned int *dd_card_texture(unsigned int *list, int uid);
int dv_0884C824(void);
unsigned short *dv_0884C7EC(int i);
int dv_0884C8E4(int id);
int duel_0884C830(int id);
void declare_open(int a);
void dv_0884C7C0(int id);
void dv_w624_set(int n);
void dv_0884CB8C(int id, int k);
unsigned short *wcscpy(unsigned short *d, const unsigned short *s);
void *memcpy(void *d, const void *s, unsigned int n);
int menu_cursor_y(Menu *m, MenuItemDef *def);
int font_draw_text(int x, int y, int w, unsigned short *text);
int font_get_cursor_x(void);
unsigned int *card_draw_glow(unsigned int *list, int x, int y, int up, int t, int on);
unsigned int *cardlist_draw_bar(unsigned int *list, int x, int y, int w, int pos, int size);
unsigned short *wtext_from_int(int v, unsigned short *out);
unsigned short *card_get_name(int id);
int card_get_attribute_icon(int id);
int card_get_atk_q(int id);
int card_get_def_q(int id);
int card_get_level(int id);
unsigned int *card_draw_frame_special(unsigned int *list, int x, int y, int attr);
int card_get_prop5_hi(int id);
int card_get_attribute(int id);
unsigned int *cardlist_draw_stars(unsigned int *list, int x, int y, int n, unsigned int color);
unsigned int *cardlist_draw_icon(unsigned int *list, int x, int y, int attr, int sub);
unsigned int *dl_set_tex_filter(unsigned int *list, int min, int mag);
int card_get_limit(int id);
int card_get_sort(int id);
int card_get_kind(int id);
int card_get_type(int id);

int dd_sel_filter(int *out, int n, int filter);
void dd_sel_sort(int *list, int n, int key, int dir);
void dd_sel_set_minmax(int min, int max);
void *dd_sel_draw_item(void *list, int i, int x, int y);
void *dd_sel_draw_after(void *list, int x, int y, int w, int h);
void dd_sel_done_cb(void);
unsigned int *dd_sel_draw_key(unsigned int *list, int x, int y, int key);
unsigned int *dd_sel_draw_dir(unsigned int *list, int x, int y, int dir);
unsigned int *dd_sel_draw_filter_icon(unsigned int *list, int x, int y, int f);
int dd_sel_can_accept(void);
int dd_sel_key_of(int i, int id, int key);
void dd_sel_build_opts(void);
void *dd_sel_sort_draw_item(void *list, int i, int x, int y);
void *dd_sel_opts_draw_item(void *list, int i, int x, int y);
void *dd_sel_filter_draw_item(void *list, int i, int x, int y);
int dd_sel_cmp_up(const void *a, const void *b);
int dd_sel_cmp_down(const void *a, const void *b);

void dd_sel_reset(void)
{
    menu_reset(&dd_sel.list);
    menu_reset(&dd_sel.sub);
}

void dd_sel_open(DdSelDesc *d)
{
    DdSel *s = &dd_sel;
    MenuItemDef *w = &dd_sel.list.def;
    unsigned short *title = dd_text(0x2E);

    memset(s, 0, sizeof(DdSel));
    s->n_all = d->n;
    if (s->n_all > 0x200)
        s->n_all = 0x200;
    memcpy(s->ids, d->ids, s->n_all << 2);
    s->last = -1;
    s->max = 0;
    s->min = 0;
    s->n_picked = 0;
    s->reverse = d->reverse;
    s->dir = 1;
    s->filter = 0;
    s->key = 0;
    s->n = dd_sel_filter(s->filt, s->n_all, 0);
    memcpy(s->order, s->filt, s->n << 2);
    dd_sel_sort(s->order, s->n, s->key, s->dir);
    if (d->title != 0)
        wcscpy(s->title, d->title);
    else
        wcscpy(s->title, title);
    memset(s, 0, 0x120);
    w->visible = 1;
    w->auto_size = 1;
    w->font_flag4 = 1;
    w->show_title = 1;
    w->auto_title = 1;
    w->y = 0x32;
    w->w = 0xFE;
    w->color = -1;
    w->title_color = -1;
    w->pad_l = 2;
    w->pad_t = 2;
    w->pad_r = 2;
    w->pad_b = 2;
    w->style2 = 2;
    w->open_anim = 2;
    w->close_anim = 2;
    w->title = s->title;
    w->title_font_size = 0xC;
    w->style = 0;
    s->list.heap = dd_heap_get();
    s->list.no_input = 0;
    s->list.no_cancel = 1;
    s->list.cancel_blocked = 0;
    s->list.keep_open = 1;
    s->list.f0_4 = 0;
    s->list.cancel_resets = 0;
    s->list.center = 1;
    s->list.style = 3;
    s->list.rows = 5;
    s->list.item_w = 0x31;
    s->list.item_h = 0x98;
    s->list.draw_item = (MenuDrawItemFn)dd_sel_draw_item;
    s->list.count = s->n;
    s->list.draw_before = (MenuDrawRectFn)dd_sel_draw_after;
    s->list.accept_blocked = 1;
    s->list.item_y = 0x14;
    menu_open(&s->list);
    w->w = 0xFE;
    w->h += 0x2A;
    w->x = 0x13A - w->w / 2;
    s->list.cursor_h = 0x93 - s->list.item_y;
    se_play(0x621A);
}

/* opens the list with the engine's candidates; pick between min and max */
void dd_sel_open_engine(int max, int min, unsigned short *title, int reverse)
{
    int ids[512];
    DdSelDesc d;
    int n, i;

    n = dv_0884C824();
    max = ALLEGREX_MIN(max, n);
    min = ALLEGREX_MIN(min, n);
    for (i = 0; i < n; i++)
        ids[i] = *dv_0884C7EC(i) & 0x1FFF;
    memset(&d, 0, sizeof(d));
    d.ids = ids;
    d.unk4 = 0;
    d.n = n;
    d.reverse = reverse;
    d.title = title;

    dd_sel_open(&d);
    dd_mode_push(2);
    dd_mode_set_sel_cb(dd_sel_done_cb);
    dd_mode_set_flag(0x31);
    dd_sel_set_minmax(min, max);
}

void *dd_sel_sub_draw(void *list);
void *dd_sel_sub_draw2(void *list);
void *dd_sel_sub_draw3(void *list);

void *dd_sel_draw(void *list)
{
    DdSel *s = &dd_sel;

    menu_draw(&list, &s->list);
    if (dd_sel.mode == 1)
        list = dd_sel_sub_draw(list);
    else if (s->mode == 2)
        list = dd_sel_sub_draw2(list);
    else if (s->mode == 3)
        list = dd_sel_sub_draw3(list);
    return list;
}

int dd_sel_sort_update(void);
void dd_sel_open_sort(void);
int dd_sel_opts_update(void);
void dd_sel_open_opts(void);
void dd_sel_open_filter(void);
int dd_sel_filter_update(void);
void dd_sel_show(int i);
void dd_sel_toggle(int i);
void dd_sel_unpick(int i);

#ifndef __MWERKS__
static int mouse_drag;                 /* the left button holds the scroll bar */

static void mouse_done(DdSel *s, int on)
{
    if (s->done == on)
        return;
    s->done = on;
    s->list.no_cancel = !on;
    if (!(host_pointer()->pressed & HOST_POINTER_LEFT))
        se_play(0x6212);
}

/* Scroll bar, its arrows, and the wheel while the cursor is on OK (otherwise the menu widget has the wheel). */
static void mouse_scroll(DdSel *s, int at, int click)
{
    const HostPointer *mouse = host_pointer();
    int last = s->list.count - s->list.rows, to = s->list.scroll, x, y, w, h;

    if (!(mouse->held & HOST_POINTER_LEFT))
        mouse_drag = 0;
    if (at == SEL_BAR && click)
        mouse_drag = 1;
    if (last <= 0)
        return;
    if (mouse_drag && host_pointer_zone_place(SEL_SCREEN, SEL_BAR, &x, &y, &w, &h))
        to = (mouse->x - x) * s->list.count / w - s->list.rows / 2;
    else if (click && (at == SEL_BACK || at == SEL_ON))
        to += at == SEL_BACK ? -s->list.rows : s->list.rows;
    else if (s->done && mouse->wheel != 0 && host_pointer_in(s->list.def.x, s->list.def.y, s->list.def.w, s->list.def.h)) {
        to -= mouse->wheel;
        host_pointer_take(HOST_POINTER_WHEEL);
    }
    to = to < 0 ? 0 : to > last ? last : to;
    if (to == s->list.scroll)
        return;
    mouse_done(s, 0);
    s->list.scroll = to;
    se_play(0x6212);
}

/* The pad with what the mouse does in the list, or 0 when it opened a window. A click marks a card or takes the mark back; where one card
   is wanted, a click on another one moves the mark, and a double click confirms. The right button takes the last mark back or cancels;
   when neither is possible it opens the options, as Triangle does. */
static unsigned int *mouse_list(DdSel *s, unsigned int *pad)
{
    static unsigned int with_mouse[10];
    const HostPointer *mouse = host_pointer();
    int at = host_pointer_zone_at(SEL_SCREEN), click, i, off, marked = 0;

    if (!dd_input_on())
        return pad;
    host_pointer_own(HOST_POINTER_RIGHT);
    memcpy(with_mouse, pad, sizeof(with_mouse));
    if (host_pointer_take(HOST_POINTER_MIDDLE))
        pad[1] |= 0x8000;              /* the field, as Square; dd_m2_update reads it after the list */
    if (host_pointer_take(HOST_POINTER_RIGHT)) {
        if (s->n_picked > 0 && s->done && s->list.count > 0)
            mouse_done(s, 0);
        with_mouse[1] |= s->n_picked > 0 || !s->list.cancel_blocked ? region_pick_value(1) : 0x1000;
        return with_mouse;
    }
    click = at >= 0 && host_pointer_take(HOST_POINTER_LEFT);
    mouse_scroll(s, at, click);
    s->list.pad = mouse_drag ? pad_get() : 0;              /* the cards do not follow a pointer that holds the bar */
    if (mouse_drag) {
        host_pointer_hint(HOST_HINT_DRAGGING);
        return with_mouse;
    }
    if (at < 0 || (at < SEL_OK && s->max == 0))
        return with_mouse;             /* a list to look at: the menu widget moves the cursor */
    for (i = 0; at < SEL_OK && i < s->n_picked; i++)
        marked |= s->picked[i] == s->order[at];
    off = at == SEL_OK ? !dd_sel_can_accept() : at < SEL_OK && !marked && s->max > 1 && s->n_picked >= s->max;
    host_pointer_hint(off ? HOST_HINT_REFUSED : HOST_HINT_CLICKABLE);
    if (click && mouse->twice && marked && s->n_picked >= s->max)
        at = SEL_OK;                   /* the first click marked the last card */
    if (at <= SEL_OK && (click || mouse->moved))
        mouse_done(s, at == SEL_OK);
    if (!click)
        return with_mouse;
    switch (at) {
    default:
        if (at < SEL_OK) {
            s->list.cursor = at - s->list.scroll;
            if (s->max == 1 && s->n_picked == 1 && !marked)
                s->n_picked = 0;
        }
        with_mouse[1] |= region_pick_value(0);
        break;
    case SEL_SORT:
        dd_sel_open_sort();
        s->mode = 1;
        return 0;
    case SEL_FILTER:
        dd_sel_open_filter();
        s->mode = 3;
        return 0;
    case SEL_DIR:
        s->dir = !s->dir;
        memcpy(s->order, s->filt, s->n << 2);
        dd_sel_sort(s->order, s->n, s->key, s->dir);
        s->last = -1;
        se_play(0x6212);
        break;
    case SEL_TITLE:
        with_mouse[1] |= 0x1000;
        break;
    case SEL_BACK:
    case SEL_ON:
        break;
    }
    return with_mouse;
}

/* menu_update of a window over the list: a click beside it closes it, as cancel does. */
static int mouse_sub_update(MenuWidget *w)
{
    static PadState with_mouse;
    int r;

    if (w->state != 3 || !(host_pointer()->pressed & HOST_POINTER_LEFT) || host_pointer_in(w->def.x, w->def.y, w->def.w, w->def.h) ||
        host_pointer_zone_at(SEL_SCREEN) == SEL_NEW_DIR || !host_pointer_take(HOST_POINTER_LEFT))
        return menu_update(w);
    memcpy(&with_mouse, dd_pad(), sizeof(with_mouse));
    with_mouse.b.trig |= region_pick_value(1);
    w->pad = &with_mouse;
    r = menu_update(w);
    w->pad = 0;
    return r;
}

/* The arrow under the sort window: up or down on the pad. */
static unsigned int *mouse_direction(unsigned int *pad)
{
    static unsigned int with_mouse[10];

    if (!dd_input_on() || host_pointer_zone_at(SEL_SCREEN) != SEL_NEW_DIR)
        return pad;
    host_pointer_hint(HOST_HINT_CLICKABLE);
    if (!host_pointer_take(HOST_POINTER_LEFT))
        return pad;
    memcpy(with_mouse, pad, sizeof(with_mouse));
    with_mouse[1] |= 0x40;
    return with_mouse;
}
#endif

void dd_sel_update(void)
{
    DdSel *s = &dd_sel;
    unsigned int *pad = dd_pad();
    unsigned int ok = region_pick_value(0) & 0xFFFF;
    unsigned int cancel = region_pick_value(1) & 0xFFFF;
    int i;

    if (s->min > 0 || s->n_picked > 0)
        s->list.cancel_blocked = 1;
    else
        s->list.cancel_blocked = 0;
    if (s->list.state != 3) {
        menu_update(&s->list);
        return;
    }
#ifndef __MWERKS__
    if (s->mode == 0) {
        pad = mouse_list(s, pad);
        if (pad == 0)
            return;
    }
#endif
    switch (s->mode) {
    case 0:
        if (pad[1] & 0x1000) {
            dd_sel_open_opts();
            s->mode = 2;
        } else if (s->done == 0) {
            if (s->list.count > 0)
                menu_update(&s->list);
            i = s->list.scroll + s->list.cursor;
            if (s->last != i) {
                s->last = i;
                dd_sel_show(i);
            }
            if (pad[1] & ok) {
                dd_sel_toggle(i);
            } else if (pad[1] & cancel) {
                dd_sel_unpick(i);
            } else if ((pad[3] & 0x40) || s->list.count == 0) {
                s->done = 1;
                s->list.no_cancel = 0;
                se_play(0x6212);
            }
        } else if ((pad[3] & 0x10) && s->list.count > 0) {
            s->list.no_cancel = 1;
            s->done = 0;
            se_play(0x6212);
        } else if (s->min == 0 && s->max == 0) {
            if (pad[1] & (ok | cancel))
                dd_sel_unpick(-1);
        } else if (dd_sel_can_accept() != 0) {
            if (pad[1] & ok) {
                se_play(0x6213);
                menu_finish(&s->list);
            } else if (pad[1] & cancel) {
                dd_sel_unpick(-1);
                s->list.no_cancel = 1;
                s->done = 0;
            }
        } else if (pad[1] & (ok | cancel))
            se_play(0x6215);
        break;
    case 1:
        if (dd_sel_sort_update() != 0)
            s->mode = 0;
        break;
    case 2:
        switch (dd_sel_opts_update()) {
        case 1:
            s->mode = 0;
            break;
        case 2:
            dd_sel_open_sort();
            s->mode = 1;
            break;
        case 3:
            dd_sel_open_filter();
            s->mode = 3;
            break;
        }
        break;
    case 3:
        if (dd_sel_filter_update() != 0) {
            s->mode = 0;
            if (s->list.count == 0) {
                s->done = 1;
                s->list.no_cancel = 0;
                se_play(0x6212);
            }
        }
        break;
    }
}

int dd_sel_busy(void)
{
    switch (dd_sel.list.state) {
    case 0:
    case 1:
    case 6:
        return 0;
    }
    return 1;
}

int dd_sel_active(void)
{
    return dd_sel.list.state == 3;
}

void dd_sel_set_minmax(int min, int max)
{
    dd_sel.min = min;
    dd_sel.max = max;
}

int dd_sel_get_picked(int *out)
{
    DdSel *s = &dd_sel;

    if (out != 0)
        memcpy(out, s->picked, s->n_picked << 2);
    return s->n_picked;
}

void dd_sel_close(void)
{
    menu_finish(&dd_sel.list);
}

unsigned int *dd_sel_draw_number(unsigned int *list, int x, int y, int v);
int dd_sel_icons_of(int *out, int attr);
unsigned int *dd_sel_draw_icon(unsigned int *list, int x, int y, int icon);

/* a row of the list: picture, pick mark, name, frame, ATK/DEF and level */
void *dd_sel_draw_item(void *dl, int i, int x, int y)
{
    DdSel *s = &dd_sel;
    unsigned int *list;
    int id = s->order[(unsigned short)i];
    int f = dv_0884C8E4(id);
    int uid;

#ifndef __MWERKS__
    if (s->mode == 0)
        host_pointer_zone(SEL_SCREEN, (unsigned short)i, x, y + 0x14, 0x31, 0x7F);
#endif
    dl = dl_ambient_color(dl, 0xFFFFFFFF);
    list = dl_set_tex_filter(dl, 0, 1);
    uid = duel_0884C830(id);
    if (uid <= 0)
        uid = -1;
    {
        float r[12] = { 0 };
        int icons[4];
        unsigned short num[8];
        void *gim;
        int k, n, atk, def, lv;
        unsigned short *name;
        r[0] = (float)(x + 4);
        r[9] = r[0];
        r[1] = (float)(y + 0x14);
        r[3] = (float)(x + 0x2C);
        r[6] = r[3];
        r[4] = (float)(y + 0x15);
        r[7] = (float)(y + 0x93);
        r[10] = r[7];
        list = dd_wline_draw(list, 0, 4, r, 1);
        gim = dd_gim_get(0x40005);
        if (gim != 0)
            list = gim_set_texture(list, gim);
        list = draw_set_offsets(dl_ambient_color(list, 0xFFFFFFFF), 0x25, 0xF, 0x25, 0xF);
        list = draw_sprite(list, x + 5, y + 0x19, 0, (f & 0x1000) ? 0x58 : 0x30, 0x10, 0, 0);
        n = dd_sel_icons_of(icons, f);
        if (n == 1) {
            list = dd_sel_draw_icon(list, x + 0x10, y + 0x19, icons[0]);
        } else if (n == 2) {
            list = dd_sel_draw_icon(list, x + 8, y + 0x19, icons[0]);
            list = dd_sel_draw_icon(list, x + 0x18, y + 0x19, icons[1]);
        }
        list = dd_card_texture(list, uid);
        list = draw_set_offsets(list, 0x40, 0x40, 0x20, 0x2E);
        list = draw_sprite(list, x + 8, y + 0x2D, 0, 0, 0, 0, 0);
        k = -1;
        {
            int j;

            for (j = 0; j < s->n_picked; j++) {
                if (s->picked[j] == s->order[(unsigned short)i]) {
                    k = j;
                    break;
                }
            }
        }
        if (k >= 0) {
            gim = dd_gim_get(0x40005);
            if (gim != 0)
                list = gim_set_texture(list, gim);
            list = dl_tex_func(list, 0, 1);
            list = dl_enable(list, 4);
            list = dl_blend_func(list, 0, 2, 3, 0, 0);
            list = draw_set_offsets(list, 0x17, 0xE, 0x17, 0xE);
            list = draw_sprite(list, x + 0xD, y + 0x27, 0, 0x35, 0x69, 0, 0);
            if (s->max == 1) {
                list = func_088212C4(list, x + 0x12, y + 0x27, 0xB);
            } else {
                wtext_from_int(k + 1, num);
                font_text_set(list);
                font_set_size(0xC, 0xC);
                font_set_color(0xFF000000);
                font_draw_text((x + (0x31 - (font_measure_text(num) >> 6)) / 2) << 6, (y + 0x29) << 6, 0xA00, num);
                list = font_text_clear();
            }
        }
        if (uid > 0) {
            name = card_get_name(uid);
            font_text_set(list);
            font_set_size(0xC, 0xC);
            font_set_color(0xFF000000);
            font_draw_text((x + 4) << 6, (y + 0x5F) << 6, 0xA00, name);
            list = font_text_clear();
            switch (card_get_attribute_icon(uid)) {
            case 0:
            case 1:
            case 2:
            case 3:
                gim = dd_gim_get(0x40006);
                if (gim != 0)
                    list = gim_set_texture(list, gim);
                list = draw_set_offsets(dl_ambient_color(list, 0xFFFFFFFF), 8, 8, 8, 8);
                list = draw_sprite(list, x + 6, y + 0x6E, 0, 0, 0x53, 0, 0);
                list = draw_sprite(list, x + 6, y + 0x7B, 0, 9, 0x53, 0, 0);
                atk = card_get_atk_q(uid);
                def = card_get_def_q(uid);
                lv = card_get_level(uid);
                if (atk == 0xFFFF)
                    atk = -1;
                if (def == 0xFFFF)
                    def = -1;
                list = dd_sel_draw_number(list, x + 0xF, y + 0x6C, atk);
                list = dd_sel_draw_number(list, x + 0xF, y + 0x79, def);
                list = cardlist_draw_stars(dl_ambient_color(list, 0xFFFFFFFF), x + 6, y + 0x86, lv, 0xFF000000);
                list = dl_ambient_color(list, 0xFFFFFFFF);
                break;
            case 7:
            case 8:
                list = dl_ambient_color(list, 0xFFFFFFFF);
                if (card_get_prop5_hi(uid) == 0) {
                    list = card_draw_frame_special(list, x + 0x10, y + 0x6C, card_get_attribute(uid));
                } else {
                    list = card_draw_frame_special(list, x + 6, y + 0x6C, card_get_attribute(uid));
                    list = cardlist_draw_icon(list, x + 0x19, y + 0x6C, card_get_attribute(uid), card_get_prop5_hi(uid));
                }
                break;
            }
        }
        if (s->done == 0 && s->mode == 2 && (unsigned short)i == s->list.scroll + s->list.cursor) {
            s->sub.def.x = x + (0x31 - s->sub.def.w) / 2;
            s->sub.def.y = y + 0x32 - s->sub.def.h;
        }
        return list;
    }
}

/* sort and filter bar, scroll bar and the OK button */
void *dd_sel_draw_after(void *dl, int x0, int y0, int w0, int h0)
{
    DdSel *s = &dd_sel;
    MenuItemDef *d = &s->list.def;
    unsigned int *list;
    int x = d->x + d->pad_l + 4;       /* left edge of the list + 4 */
    int y = menu_cursor_y(&s->list.menu, d);
    int cx = d->w - 9;
    unsigned short *t = dd_text(0x2D);
    void *gim;
    int px, bw, pos, size, tw, n, bx, by;

    font_text_set(dl);
    font_set_size(0xC, 0xC);
    font_set_color(0xFF000000);
    font_draw_text((x + 4) << 6, (y + 2) << 6, 0x3C40, t);
    list = font_text_clear();
    px = font_get_cursor_x() >> 6;
    gim = dd_gim_get(0x40005);
    if (gim != 0)
        list = gim_set_texture(list, gim);
    list = dl_ambient_color(list, 0xFFFFFFFF);
#ifndef __MWERKS__
    if (s->mode == 0) {
        host_pointer_zone(SEL_SCREEN, SEL_SORT, x, y - 1, px + 0x1E - x, 0x11);
        host_pointer_zone(SEL_SCREEN, SEL_DIR, px + 0x1F, y - 1, 0x11, 0x11);
        host_pointer_zone(SEL_SCREEN, SEL_FILTER, px + 0x34, y - 1, x + cx - (px + 0x34), 0x11);
        host_pointer_zone(SEL_SCREEN, SEL_TITLE, d->x, d->y - d->title_h, d->title_w, d->title_h);
    }
#endif
    list = dd_sel_draw_key(list, px + 0xC, y - 1, s->key);
    list = dd_sel_draw_dir(list, px + 0x1F, y - 1, s->dir);
    if (s->filter != 0) {
        t = dd_text(0x42);
        font_text_set(list);
        font_draw_text((px + 0x35) << 6, (y + 2) << 6, (0x1E0 - (px + 0x35)) << 6, t);
        list = font_text_clear();
        px = font_get_cursor_x() >> 6;
        gim = dd_gim_get(0x40006);
        if (gim != 0)
            list = gim_set_texture(list, gim);
        list = dl_ambient_color(list, 0xFFFFFFFF);
        list = dd_sel_draw_filter_icon(list, px + 0xC, y - 1, s->filter);
    }
    n = s->list.count;
    bw = cx - 30;
    bx = x + 5;
    by = y + 0x9E;
    /* the scroll bar under the list, between its two arrows */
    if (n == 0)
        pos = 0;
    else
        pos = s->list.scroll * bw / n;
    if (n == 0)
        size = bw;
    else
        size = s->list.rows * bw / n;
    gim = dd_gim_get(0x40004);
    if (gim != 0)
        list = gim_set_texture(list, gim);
#ifndef __MWERKS__
    if (s->mode == 0) {
        host_pointer_zone(SEL_SCREEN, SEL_BACK, bx - 2, by - 2, 12, 13);
        host_pointer_zone(SEL_SCREEN, SEL_BAR, bx + 10, by - 2, bw, 13);
        host_pointer_zone(SEL_SCREEN, SEL_ON, bx + 10 + bw, by - 2, 12, 13);
    }
#endif
    list = card_draw_glow(list, bx, by, 1, gfx_get_state()[1], pos > 0);
    bx += 10;
    list = cardlist_draw_bar(list, bx, by, bw, pos, size);
    bx += bw;
    list = card_draw_glow(list, bx, by, 0, gfx_get_state()[1], s->list.scroll < s->list.count - s->list.rows);
    cx = x + cx / 2;
    {
        int ty = y + 0xAE;
        font_set_size(0xC, 0xC);
        if (s->min == 0 && s->max == 0)
            t = dd_text(0x31);
        else
            t = dd_text(0x16);
        tw = (font_measure_text(t) >> 6) + 2;
#ifndef __MWERKS__
        if (s->mode == 0)
            host_pointer_zone(SEL_SCREEN, SEL_OK, cx - 0x1E, ty - 6, 60, 24);
#endif
        list = menu_draw_button(list, &s->list, cx - 0x1E, ty - 6, 0, s->done != 0);
        font_set_size(0xC, 0xC);
        if (dd_sel_can_accept() != 0)
            font_set_color(0xFF000000);
        else
            font_set_color(0xFF808080);
        font_text_set(list);
        font_draw_text((cx - tw / 2) << 6, (ty + 1) << 6, tw << 6, t);
    }
    return font_text_clear();
}

void dd_sel_show(int i)
{
    int uid = duel_0884C830(dd_sel.order[i]);

    if (uid < 1)
        uid = -1;
    dd_info_select(uid);
}

void dd_sel_toggle(int i)
{
    int id = dd_sel.order[i];
    DdSel *s = &dd_sel;
    int n = dd_sel.n_picked;
    int k;

    for (k = 0; k < n; k++) {
        if (id == s->picked[k]) {
            if (k < n - 1)
                memcpy(&s->picked[k], &s->picked[k + 1], (n - k - 1) * 4);
            s->n_picked--;
            se_play(0x6214);
            return;
        }
    }
    if (n >= s->max) {
        se_play(0x6215);
    } else {
        s->picked[n] = id;
        s->n_picked++;
        se_play(0x6213);
        if (s->n_picked >= s->max) {
            s->done = 1;
            s->list.no_cancel = 0;
        }
    }
}

void dd_sel_unpick(int i)
{
    DdSel *s = &dd_sel;

    if (dd_sel.n_picked == 0) {
        if (s->list.cancel_blocked) {
            se_play(0x6215);
            return;
        }
        menu_finish(&s->list);
        se_play(0x6214);
    } else {
        s->n_picked--;
        se_play(0x6214);
    }
}

/* end of the prompt: the picks go back to the engine */
void dd_sel_done_cb(void)
{
    int picks[512];
    int n = dd_sel_get_picked(picks);
    int i;

    dv_0884C7C0(picks[0]);
    dv_w624_set(n);
    for (i = 0; i < n; i++)
        dv_0884CB8C(picks[i], i + 1);
}

/* ATK/DEF digits right-aligned at x + 0x15 ("?" when unknown) */
unsigned int *dd_sel_draw_number(unsigned int *list, int x, int y, int v)
{
    short q[2];

    font_text_set(list);
    font_set_size(10, 0xC);
    if (v < 0) {
        *(DdQ *)q = *(DdQ *)dd_sel_qmark;
        font_draw_text(x << 6, y << 6, (0x1E0 - x) << 6, (unsigned short *)q);
    } else {
        x += 0x15;
        v = ALLEGREX_MIN(ALLEGREX_MAX(v, 0), 9999);
        do {
            char d[4] = { 0 };
            d[0] = v % 10 + '0';
            font_draw_text(x << 6, y << 6, (0x1E0 - x) << 6, (unsigned short *)d);
            v /= 10;
            x -= 7;
        } while (v > 0);
    }
    return font_text_clear();
}

typedef struct DdSelIconTab {
    int v[11][2];                      /* (flag mask, icon) */
} DdSelIconTab;

/* up to two icons of a candidate's flags */
int dd_sel_icons_of(int *out, int attr)
{
    DdSelIconTab tab;
    int n;
    int i;

    tab = *(DdSelIconTab *)dd_sel_icons;
    n = 0;
    for (i = 0; i < 11; i++) {
        if (attr & tab.v[i][0]) {
            n++;
            *out++ = tab.v[i][1];
            if (n > 1)
                break;
        }
    }
    return n;
}

unsigned int *dd_sel_draw_icon(unsigned int *list, int x, int y, int icon)
{
    void *gim = dd_gim_get(0x40005);

    if (gim != 0)
        list = gim_set_texture(list, gim);
    list = draw_set_offsets(list, 0x10, 0x10, 0x10, 0x10);
    return draw_sprite(list, x, y, 0, (icon % 8) << 4, (icon / 8) << 4, 0, 0);
}


void dd_sel_open_sort(void)
{
    MenuWidget *w = &dd_sel.sub;
    MenuItemDef *d = &w->def;

    func_08825B9C(w);
    d->title = dd_text(0x21);
    w->cancel_blocked = 0;
    w->style = 3;
    w->count = 10;
    w->rows = 10;
    w->draw_item = (MenuDrawItemFn)dd_sel_sort_draw_item;
    w->item_h = 0x11;
    w->item_w = 0x11;
    menu_open(w);
    d->x = 0xF0;
    d->y = 0x32;
    memcpy(dd_sel.saved, dd_sel.order, dd_sel.n << 2);
    dd_sel.n_saved = dd_sel.n;
    dd_sel.dir_saved = dd_sel.dir;
    dd_sel.key_saved = dd_sel.key;
    se_play(0x6216);
}

void dd_sel_sub_reset(void)
{
    menu_reset(&dd_sel.sub);
}

int dd_sel_sort_update(void)
{
    MenuWidget *w = &dd_sel.sub;
    DdSel *s = &dd_sel;
#ifndef __MWERKS__
    int r = mouse_sub_update(w);
#else
    int r = menu_update(w);
#endif
    unsigned int *pad;
    int k;
    int changed;

    if (r == -1) {
        changed = 0;
        pad = dd_pad();
        if (menu_item_is_open(&w->menu, &w->def) == 0)
            return 0;
#ifndef __MWERKS__
        pad = mouse_direction(pad);
#endif
        if (pad[1] & 0x50) {
            changed = 1;
            s->dir = !s->dir;
            se_play(0x6212);
        }
        k = w->scroll + w->cursor;
        if (s->key != k) {
            s->key = k;
            changed = 1;
        }
        if (changed) {
            memcpy(s->order, s->saved, s->n << 2);
            dd_sel_sort(s->order, s->n, s->key, s->dir);
        }
        return 0;
    }
    if (r == -2) {
        memcpy(s->order, s->saved, 0x800);
        s->key = s->key_saved;
        s->dir = s->dir_saved;
    }
    dd_sel_sub_reset();
    return 1;
}

void *dd_sel_sub_draw(void *list)
{
    menu_draw(&list, &dd_sel.sub);
    return list;
}

/* an entry of the sort window; the current key also shows both directions */
void *dd_sel_sort_draw_item(void *dl, int i, int x, int y)
{
    DdSel *s = &dd_sel;
    unsigned int *list = dl_ambient_color(dl, 0xFFFFFFFF);
    void *gim = dd_gim_get(0x40005);
    int k;

    if (gim != 0)
        list = gim_set_texture(list, gim);
    i = (unsigned short)i;
    list = dd_sel_draw_key(list, x, y, i);
    if (i == s->sub.scroll + s->sub.cursor) {
        float r[12] = { 0 };

        r[0] = (float)(x + 8);
        r[1] = (float)(y + 0x1A);
        r[3] = (float)(x + 0x19);
        r[4] = r[1];
        r[6] = r[3];
        r[7] = (float)(y + 0x2B);
        r[9] = r[0];
        r[10] = r[7];
#ifndef __MWERKS__
        host_pointer_zone(SEL_SCREEN, SEL_NEW_DIR, x + 4, y + 0x16, 0x15, 0x15);
#endif
        list = dl_ambient_color(list, 0xFF808080);
        list = dd_wline_sprite(list, 0, &r[0], &r[6]);
        list = dd_wline_draw(list, 0, 4, r, 1);
        gim = dd_gim_get(0x40005);
        if (gim != 0)
            list = gim_set_texture(list, gim);
        list = dd_sel_draw_dir(list, (int)r[0], (int)r[1], !s->dir);
        for (k = 0; k < 12; k += 3) {
            r[k] -= 4.0f;
            r[k + 1] -= 4.0f;
        }
        list = dl_ambient_color(list, 0x80FFFFFF);
        list = dd_wline_sprite(list, 0, &r[0], &r[6]);
        list = dl_ambient_color(list, 0xFFFFFFFF);
        list = dd_wline_draw(list, 0, 4, r, 1);
        gim = dd_gim_get(0x40005);
        if (gim != 0)
            list = gim_set_texture(list, gim);
        list = dd_sel_draw_dir(list, (int)r[0], (int)r[1], s->dir);
    }
    return list;
}

unsigned int *dd_sel_draw_key(unsigned int *list, int x, int y, int key)
{
    list = draw_set_offsets(list, 0x11, 0x11, 0x11, 0x11);
    return draw_sprite(list, x, y, 0, dd_sel_key_uv[key].u, dd_sel_key_uv[key].v, 0, 0);
}

unsigned int *dd_sel_draw_dir(unsigned int *list, int x, int y, int dir)
{
    dir = dir != 0;
    list = draw_set_offsets(list, 0x11, 0x11, 0x11, 0x11);
    return draw_sprite(list, x, y, 0, dd_sel_dir_uv[dir].u, dd_sel_dir_uv[dir].v, 0, 0);
}

typedef struct DdSelKey {
    unsigned short id;
    unsigned short idx;
    int key;
} DdSelKey;

/* sorts the entries by key (ties by index) */
void dd_sel_sort(int *list, int n, int key, int dir)
{
    DdSel *s = &dd_sel;
    DdSelKey *k;
    int i;

    if (n == 0)
        return;
    k = dd_alloc(n << 3);
    for (i = 0; i < n; i++) {
        int id = list[i];
        k[i].id = id;
        k[i].idx = i;
        k[i].key = dd_sel_key_of(id, s->ids[id], key);
    }
    if (dir != 0)
        qsort(k, n, 8, dd_sel_cmp_down);
    else
        qsort(k, n, 8, dd_sel_cmp_up);
    for (i = 0; i < n; i++)
        list[i] = k[i].id;
    if (k != 0)
        dd_free(k);
}

/* sort value of a card for a key (0 list order, 1 sort, 2 kind, 3 level, 4 ATK, 5 DEF, 6 type,
   7 attribute, 8 spell/trap kind, 9 limit) */
int dd_sel_key_of(int i, int id, int key)
{
    DdSel *s = &dd_sel;
    int a;

    switch (key) {
    case 0:
        return s->reverse ? 0x200 - i : i;
    case 1:
        return card_get_sort(id);
    case 2:
        return card_get_attribute_icon(id);
    case 9:
        return card_get_limit(id);
    }
    switch (card_get_attribute_icon(id)) {
    case 7:
        if (key != 8)
            break;
        return dd_sel_trap_order[card_get_prop5_hi(id)];
    case 8:
        if (key != 8)
            break;
        return dd_sel_spell_order[card_get_prop5_hi(id)];
    default:
        switch (key) {
        case 3:
            return 0xFFFF - card_get_level(id);
        case 4:
            a = card_get_atk(id);
            if (a == 0xFFFF)
                a = 0x10000;
            else
                a = 0xFFFF - a;
            return a;
        case 5:
            a = card_get_def(id);
            if (a == 0xFFFF)
                a = 0x10000;
            else
                a = 0xFFFF - a;
            return a;
        case 6:
            return card_get_type(id);
        case 7:
            return card_get_kind(id);
        }
    }
    return 0xFFFF7FFF;
}

int dd_sel_cmp_down(const void *pa, const void *pb)
{
    const DdSelKey *a = pa;
    const DdSelKey *b = pb;

    if (a->key == b->key) {
        if (a->idx < b->idx)
            return -1;
        if (b->idx < a->idx)
            return 1;
    } else {
        if (a->key == 0xFFFF7FFF)
            return 1;
        if (b->key == 0xFFFF7FFF)
            return -1;
        if (b->key > a->key)
            return -1;
        if (a->key > b->key)
            return 1;
    }
    return 0;
}

int dd_sel_cmp_up(const void *pa, const void *pb)
{
    const DdSelKey *a = pa;
    const DdSelKey *b = pb;

    if (a->key == b->key) {
        if (a->idx > b->idx)
            return -1;
        if (b->idx > a->idx)
            return 1;
    } else {
        if (a->key == 0xFFFF7FFF)
            return 1;
        if (b->key == 0xFFFF7FFF)
            return -1;
        if (b->key > a->key)
            return 1;
        if (a->key > b->key)
            return -1;
    }
    return 0;
}

int dd_sel_can_accept(void)
{
    DdSel *s = &dd_sel;

    if (dd_sel.min == 0 && s->max == 0)
        return 1;
    if (s->n_picked >= s->min)
        return 1;
    return 0;
}

void dd_sel_open_opts(void)
{
    MenuWidget *w = &dd_sel.sub;
    MenuItemDef *d = &w->def;
    MenuItemDef *ld = &dd_sel.list.def;

    dd_sel_build_opts();
    func_08825B9C(w);
    d->pad_t = 2;
    d->pad_b = 2;
    d->pad_l = 2;
    d->pad_r = 2;
    d->title = 0;
    w->cancel_blocked = 0;
    w->style = 2;
    d->show_title = 0;
    w->count = dd_sel.n_opts;
    w->draw_item = (MenuDrawItemFn)dd_sel_opts_draw_item;
    w->rows = dd_sel.n_opts;
    w->item_w = dd_sel.opts_w + 0x12;
    w->item_h = 0x11;
    menu_open(w);
    d->tab = 1;
    d->tab_x = d->w / 2;
    d->x = ld->x + ld->w / 2 - d->w / 2;
    d->y = ld->y + ld->h - 0x1E - d->h;
    se_play(0x6216);
}

void dd_sel_sub_reset2(void)
{
    menu_reset(&dd_sel.sub);
}

/* 0 open, 1 closed, 2 sort, 3 filter */
int dd_sel_opts_update(void)
{
    DdSel *s = &dd_sel;
#ifndef __MWERKS__
    int r = mouse_sub_update(&dd_sel.sub);
#else
    int r = menu_update(&dd_sel.sub);
#endif
    int ret;

    if (r == -1)
        return 0;
    ret = 1;
    if (r != -2) {
        switch (s->opts[r]) {
        case 0:
            dd_mode_set_card(s->ids[s->order[s->list.scroll + s->list.cursor]]);
            dd_mode_push(5);
            dd_mode_set_flag(0x31);
            break;
        case 1:
            ret = 2;
            break;
        case 2:
            ret = 3;
            break;
        case 3:
            opt_open();
            break;
        case 4:
            hl_open();
            break;
        }
    }
    dd_sel_sub_reset2();
    return ret;
}

void *dd_sel_sub_draw2(void *list)
{
    menu_draw(&list, &dd_sel.sub);
    return list;
}

void *dd_sel_opts_draw_item(void *dl, int i, int x, int y)
{
    DdSelOpt *o = &dd_sel_opts[dd_sel.opts[(unsigned short)i]];
    unsigned int *list = dl_ambient_color(dl, 0xFFFFFFFF);
    unsigned short *t;

    list = dl_set_tex_filter(list, 0, 1);
    list = gim_set_texture(list, dd_gim_get(0x40005));
    list = draw_set_offsets(list, 0xD, 0xD, 0xD, 0xD);
    list = draw_sprite(list, x, y + 1, 0, o->u, o->v, 0, 0);
    font_set_size(0xC, 0xC);
    t = dd_text(o->text);
    font_text_set(list);
    font_set_color(0xFF000000);
    font_draw_text((x + 0xF) << 6, (y + 1) << 6, (0x1E0 - (x + 0xF)) << 6, t);
    return font_text_clear();
}

/* entries of the options window: card info (when the card is known), sort, filter, ... */
void dd_sel_build_opts(void)
{
    DdSel *s = &dd_sel;
    int n = 0;
    int id, w;

    if (dd_sel.done == 0) {
        id = s->order[s->list.scroll + s->list.cursor];
        dv_0884C8E4(id);
        if (!(duel_0884C830(id) > 0) == 0) {
            s->opts[n] = 0;
            n++;
        }
    }
    s->opts[n++] = 1;
    s->opts[n++] = 2;
    if (dd_is_tag_duel() == 0)
        s->opts[n++] = 3;
    if (hl_allowed() != 0)
        s->opts[n++] = 4;
    s->n_opts = n;
    s->opts_w = 0;
    font_set_size(0xC, 0xC);
    for (n = 0; n < s->n_opts; n++) {
        w = font_measure_text(dd_text(dd_sel_opts[s->opts[n]].text)) >> 6;
        if (w > s->opts_w)
            s->opts_w = w;
    }
}

/* entries passing filter (0 all, else the attribute icon of dd_sel_filter_icon) */
int dd_sel_filter(int *out, int n, int filter)
{
    DdSel *s = &dd_sel;
    int want, k, i;

    if (filter == 0) {
        for (i = 0; i < n; i++)
            out[i] = i;
        return n;
    }
    want = dd_sel_filter_icon[filter];
    k = 0;
    for (i = 0; i < n; i++) {
        int a = card_get_attribute_icon(s->ids[i]);
        if (a == want) {
            out[k] = i;
            k++;
        }
    }
    return k;
}


void dd_sel_open_filter(void)
{
    MenuWidget *w = &dd_sel.sub;
    MenuItemDef *d = &w->def;

    func_08825B9C(w);
    d->title = dd_text(0x42);
    w->cancel_blocked = 0;
    w->style = 3;
    w->count = 7;
    w->rows = 7;
    w->draw_item = (MenuDrawItemFn)dd_sel_filter_draw_item;
    w->item_h = 0x11;
    w->item_w = 0x11;
    menu_open(w);
    d->x = 0xF0;
    d->y = 0x32;
    memcpy(dd_sel.saved, dd_sel.order, dd_sel.n << 2);
    dd_sel.filter_saved = dd_sel.filter;
    se_play(0x6216);
}

int dd_sel_filter_update(void)
{
    MenuWidget *w = &dd_sel.sub;
    DdSel *s = &dd_sel;
#ifndef __MWERKS__
    int r = mouse_sub_update(w);
#else
    int r = menu_update(w);
#endif
    int f;
    int changed;

    if (r == -1) {
        changed = 0;
        f = w->scroll + w->cursor;
        if (s->filter != f) {
            s->filter = f;
            changed = 1;
        }
        if (changed) {
            s->n = dd_sel_filter(s->filt, s->n_all, s->filter);
            memcpy(s->order, s->filt, s->n << 2);
            dd_sel_sort(s->order, s->n, s->key, s->dir);
            s->list.count = s->n;
            if (s->list.scroll + s->list.cursor >= s->list.count) {
                s->list.scroll = 0;
                s->list.cursor = 0;
            }
        }
        return 0;
    }
    if (r == -2) {
        s->n = dd_sel_filter(s->filt, s->n_all, s->filter_saved);
        memcpy(s->order, s->filt, s->n << 2);
        dd_sel_sort(s->order, s->n, s->key, s->dir);
        s->list.count = s->n;
        s->filter = s->filter_saved;
        if (s->list.scroll + s->list.cursor >= s->list.count) {
            s->list.scroll = 0;
            s->list.cursor = 0;
        }
    }
    dd_sel_sub_reset();
    return 1;
}

void *dd_sel_sub_draw3(void *list)
{
    menu_draw(&list, &dd_sel.sub);
    return list;
}

void *dd_sel_filter_draw_item(void *dl, int i, int x, int y)
{
    void *gim;

    dl = dl_ambient_color(dl, 0xFFFFFFFF);
    gim = dd_gim_get(0x40006);
    if (gim != 0)
        dl = gim_set_texture(dl, gim);
    return dd_sel_draw_filter_icon(dl, x, y, (unsigned short)i);
}

unsigned int *dd_sel_draw_filter_icon(unsigned int *list, int x, int y, int f)
{
    list = draw_set_offsets(list, 0x11, 0x11, 0x11, 0x11);
    return draw_sprite(list, x, y, 0, dd_sel_filter_uv[f].u, dd_sel_filter_uv[f].v, 0, 0);
}
