/* The styles in the card shop (host_styles.h): a page of its own beside the shelf, where he buys what has a price. A part of src/libshop/shop_state.c; shop_shelf.c, shop_clerk.c
   and shop_dialog.c lead to it. The state of the shop stays 1, that of the shelf: the girl, her words and the DP go on as there. */
#ifndef HOST_STYLE_SHOP_H
#define HOST_STYLE_SHOP_H
#include "host_styles.h"

#define SHOP_STYLE HOST_ZONE('s', 's', 't')    /* id: the row, or SHOP_STYLE_MARK */
enum { SHOP_STYLE_ROWS = 9, SHOP_STYLE_MARK = 50, SHOP_STYLE_HIGH = 20, SHOP_STYLE_X = 0x56, SHOP_STYLE_Y = 5, SHOP_STYLE_W = 0x106 };

int shop_styles;                       /* 1: the page is there */
static int style_list[HOST_STYLES_MAX], style_count, style_cursor, style_top;

/* What is sold today and what he has bought; the order is that of the file. */
static void style_fill(void)
{
    int kind, i, n;

    style_count = 0;
    for (kind = 0; kind < HOST_STYLE_KINDS; kind++)
        for (i = 0; (n = host_style_at(kind, i)) >= 0; i++)
            if (host_style_sold(n))
                style_list[style_count++] = n;
}

static void style_select(int at)
{
    style_cursor = at;
    if (style_top > at)
        style_top = at;
    if (style_top < at - SHOP_STYLE_ROWS + 1)
        style_top = at - SHOP_STYLE_ROWS + 1;
    host_style_consider(style_list[at]);
}

static void style_says(int which)
{
    shop_msg_set(host_style_say(which), 0);
    shop_clerk_set(3);
}

static void style_open_page(void)
{
    int i, sale = 0;

    host_styles_check();
    shop_styles = 1;
    style_top = 0;
    style_select(0);
    for (i = 0; i < style_count; i++)
        sale |= host_style_on_sale(style_list[i]) && !host_style_open(style_list[i]);
    style_says(sale ? HOST_STYLE_SAY_SALE : HOST_STYLE_SAY_ENTER);
    se_play(0x6213);
}

static void style_close_page(void)
{
    shop_styles = 0;
    shop_msg_set(0, 0);
    shop.msg_dirty = 1;                /* what she says of the pack comes back */
    se_play(0x6214);
}

static void style_ask(void)
{
    int number = style_list[style_cursor];

    if (!host_style_ready(number)) {   /* the line below the list says why */
        se_play(0x6215);
    } else if (sysstate_get_u32_54(0) < host_style_price(number)) {
        se_play(0x6215);
        shop_clerk_voice(4);
        style_says(HOST_STYLE_SAY_POOR);
    } else {
        shop_dialog_open(4, 0);
        se_play(0x621A);
    }
}

/* He has said yes (shop_dialog.c). */
void shop_style_buy(void)
{
    int number = style_list[style_cursor], price = host_style_price(number);

    if (!shop_styles || !host_style_ready(number) || sysstate_get_u32_54(0) < price)
        return;
    shop_points_add(-price, 240, 136);
    shop.spent += price;
    host_style_give(number);
    se_play(0x6265);
    se_play(0x6267);
    shop_clerk_voice(3);
    style_says(HOST_STYLE_SAY_BOUGHT);
}

/* On the shelf. 1: the frame is used up. */
static int shop_style_input(void)
{
    PadState *pad = pad_get();
    int at = host_pointer_zone_at(SHOP_STYLE), wheel = host_pointer()->wheel, to = style_cursor;
    unsigned int trig = pad->b.trig, rep = pad->b.rep;

    if (shop.back)
        return 0;
    style_fill();
    if (!shop_styles || style_count == 0) {
        if (shop_styles) {             /* the last day of a sale is over, or the like */
            style_close_page();
            return 1;
        }
        if (style_count == 0)
            return 0;
        if (at == SHOP_STYLE_MARK) {
            host_pointer_hint(HOST_HINT_CLICKABLE);
            if (host_pointer_take(HOST_POINTER_LEFT))
                trig = 0x1000;
        }
        if (!(trig & 0x1000))
            return 0;
        style_open_page();
        return 1;
    }
    if (trig & (region_pick_value(1) | 0x1000)) {
        style_close_page();
        return 1;
    }
    if (rep & 0x10)
        to = (to + style_count - 1) % style_count;
    if (rep & 0x40)
        to = (to + 1) % style_count;
    if (rep & 0x180)                   /* left or L, right or R: a page */
        to = to > SHOP_STYLE_ROWS ? to - SHOP_STYLE_ROWS : 0;
    if (rep & 0x220)
        to = to + SHOP_STYLE_ROWS < style_count ? to + SHOP_STYLE_ROWS : style_count - 1;
    if (wheel != 0 && host_pointer_take(HOST_POINTER_WHEEL))
        to += wheel > 0 ? -1 : 1;
    if (at == SHOP_STYLE_MARK) {
        host_pointer_hint(HOST_HINT_CLICKABLE);
        if (host_pointer_take(HOST_POINTER_LEFT)) {
            style_close_page();
            return 1;
        }
    } else if (at >= 0 && at < SHOP_STYLE_ROWS && style_top + at < style_count) {
        host_pointer_hint(host_style_ready(style_list[style_top + at]) ? HOST_HINT_CLICKABLE : HOST_HINT_REFUSED);
        if (host_pointer_take(HOST_POINTER_LEFT)) {
            to = style_top + at;
            trig = region_pick_value(0);
        } else if (host_pointer()->moved) {
            to = style_top + at;
        }
    }
    to = to < 0 ? 0 : to >= style_count ? style_count - 1 : to;
    if (to != style_cursor) {
        style_select(to);
        se_play(0x6212);
    }
    if (trig & region_pick_value(0))
        style_ask();
    return 1;
}

/* ---- how it looks */
static unsigned int *style_fill_box(unsigned int *list, int x, int y, int w, int h, unsigned int color)
{
    list = dl_disable(list, 9);
    list = dl_tex_func(list, 4, 0);
    list = dl_ambient_color(list, color);
    list = draw_set_offsets(list, 0, 0, w, h);
    list = draw_sprite(list, x, y, 0, 0, 0, 0, 0);
    list = dl_enable(list, 9);
    list = dl_tex_func(list, 0, 1);
    return dl_ambient_color(list, 0xFFFFFFFF);
}

static int style_put(unsigned short *s, int i, const char *text)
{
    while (*text && i < 100)
        s[i++] = (unsigned char)*text++;
    s[i] = 0;
    return i;
}

static int style_put_wide(unsigned short *s, int i, const unsigned short *text)
{
    while (text != 0 && *text && i < 100)
        s[i++] = *text++;
    s[i] = 0;
    return i;
}

static int style_put_number(unsigned short *s, int i, int n)
{
    int d = 1;

    while (n / d >= 10)
        d *= 10;
    for (; d > 0; d /= 10)
        s[i++] = (unsigned short)('0' + n / d % 10);
    s[i] = 0;
    return i;
}

static void style_text(int x, int y, int w, unsigned int color, unsigned short *s)
{
    font_set_color(0xFF000000);
    font_draw_text((x + 1) << 6, (y + 1) << 6, w << 6, s);
    font_set_color(color);
    font_draw_text(x << 6, y << 6, w << 6, s);
}

/* The way in and out, under the DP. */
unsigned int *shop_style_mark(unsigned int *list)
{
    unsigned short s[110];

    if (shop.state != 1 || (!shop_styles && style_count == 0))
        return list;
    style_put(s, 0, shop_styles ? "Triangle: Packs" : "Triangle: Styles");
    list = style_fill_box(list, 374, 20, 102, 17, 0xB0401808);
    font_set_size(12, 12);
    font_set_flag4(0);
    font_text_set(list);
    style_text(380, 22, 96, 0xFFFFFFFF, s);
    list = font_text_clear();
    font_set_flag4(1);
    host_pointer_zone(SHOP_STYLE, SHOP_STYLE_MARK, 374, 20, 102, 17);
    return list;
}

/* In the place of the packs: the rows, and at their left how he would look. */
unsigned int *shop_style_draw(unsigned int *list)
{
    int i, n, x, y, w;
    unsigned short s[110];
    void *him = host_style_considered();

    list = style_fill_box(list, 4, SHOP_STYLE_Y, 76, 180, 0xB0401808);
    if (him != 0) {
        list = gim_set_texture(list, him);
        list = draw_set_offsets(list, 51, 84, 77, 126);
        list = draw_sprite(list, 4, 32, 0, 0, 0, 0, 0);
    }
    list = style_fill_box(list, SHOP_STYLE_X, SHOP_STYLE_Y, SHOP_STYLE_W, SHOP_STYLE_ROWS * SHOP_STYLE_HIGH, 0xB0401808);
    if (style_cursor - style_top < SHOP_STYLE_ROWS)
        list = style_fill_box(list, SHOP_STYLE_X, SHOP_STYLE_Y + (style_cursor - style_top) * SHOP_STYLE_HIGH, SHOP_STYLE_W, SHOP_STYLE_HIGH, 0xD0B06020);
    if (style_count > SHOP_STYLE_ROWS)
        list = style_fill_box(list, SHOP_STYLE_X + SHOP_STYLE_W - 3, SHOP_STYLE_Y + style_top * SHOP_STYLE_ROWS * SHOP_STYLE_HIGH / style_count, 3, SHOP_STYLE_ROWS * SHOP_STYLE_ROWS * SHOP_STYLE_HIGH / style_count, 0xFFE0C080);
    font_set_size(13, 13);
    font_set_flag4(0);
    font_text_set(list);
    for (i = 0; i < SHOP_STYLE_ROWS && style_top + i < style_count; i++) {
        int open, ready;

        n = style_list[style_top + i];
        y = SHOP_STYLE_Y + i * SHOP_STYLE_HIGH;
        open = host_style_open(n);
        ready = host_style_ready(n);
        host_pointer_zone(SHOP_STYLE, i, SHOP_STYLE_X, y, SHOP_STYLE_W, SHOP_STYLE_HIGH);
        if (open)
            style_put(s, 0, "Yours");
        else
            style_put(s, style_put_number(s, 0, host_style_price(n)), " DP");
        w = font_measure_text(s) >> 6;
        x = SHOP_STYLE_X + SHOP_STYLE_W - 8 - w;
        style_text(x, y + 3, w + 8, open ? 0xFF80E080 : !ready ? 0xFFA0A0A0 : sysstate_get_u32_54(0) < host_style_price(n) ? 0xFF6060FF : host_style_on_sale(n) ? 0xFF40E0FF : 0xFFFFFFFF, s);
        style_text(SHOP_STYLE_X + 8, y + 3, x - SHOP_STYLE_X - 16, ready || open ? 0xFFFFFFFF : 0xFFA0A0A0, host_style_name(n));
    }
    list = font_text_clear();
    font_set_flag4(1);
    return list;
}

/* The line below, where the shelf has the name of the pack and its price. */
unsigned int *shop_style_line(unsigned int *list, int x, int y)
{
    unsigned short s[110];
    int n, i;

    if (style_cursor >= style_count)
        return list;
    n = style_list[style_cursor];
    if (host_style_open(n)) {
        style_put(s, 0, "It is yours: put it on in the PDA, under Style.");
    } else if (!host_style_ready(n)) {
        i = style_put(s, 0, "Not for sale to you yet: ");
        style_put_wide(s, i, host_style_hint(n));
    } else if (host_style_on_sale(n)) {
        i = style_put(s, 0, "Only for some days: ");
        i = style_put_number(s, i, host_style_price(n));
        i = style_put(s, i, " DP");
        if (host_style_price(n) < host_style_usual_price(n))
            style_put(s, style_put_number(s, style_put(s, i, " instead of "), host_style_usual_price(n)), "");
    } else {
        i = style_put_wide(s, 0, host_style_name(n));
        i = style_put(s, i, ": ");
        style_put(s, style_put_number(s, i, host_style_price(n)), " DP");
    }
    font_set_size(14, 14);
    if (font_measure_text(s) >> 6 > 464)
        font_set_size(10, 14);         /* a long hint has to fit */
    font_set_color(0xFFFFFFFF);
    font_text_set(list);
    font_draw_text((x + 6) << 6, (y + 1) << 6, 464 << 6, s);
    return font_text_clear();
}

/* What the dialog asks. */
unsigned short *shop_style_question(void)
{
    static unsigned short s[110];
    int n = style_list[style_cursor], i;

    i = style_put(s, 0, "Buy ");
    i = style_put_wide(s, i, host_style_name(n));
    i = style_put(s, i, " for ");
    style_put(s, style_put_number(s, i, host_style_price(n)), " DP?");
    return s;
}
#endif
