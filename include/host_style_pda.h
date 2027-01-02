/* The page "Style" of the PDA: what the player wears (host_styles.h). A part of src/libfield/f_pdapage.c; f_cal.c and f_pdaparts.c lead to it. */
#ifndef HOST_STYLE_PDA_H
#define HOST_STYLE_PDA_H
#include "host_styles.h"

void fld_player_dress(void);
unsigned short region_pick_value(int flag);

enum { STYLE_ROW_KIND, STYLE_ROW_FULL, STYLE_ROW_HEAD = 1, STYLE_ROW_COLOUR, STYLE_ROW_SKIN, STYLE_ROW_CLOTHES, STYLE_ROW_DYE, STYLE_ROWS };
enum { STYLE_KEPT = 20 };                  /* the cursor on the looks he keeps, beside his picture: + 2 * which one, + 1 to keep what he wears */
static int style_at[HOST_STYLE_KINDS];     /* the piece that is looked at, its place in the list */

/* The row of the hair: the ten colours of the game, the tints, and then what the author drew. style_at[HOST_STYLE_HAIR] is the place in it that is looked at. */
static int style_hairs(void) { return HOST_STYLE_COLOURS + host_tint_count(HOST_TINT_HAIR); }
static int style_wig(void) { return style_at[HOST_STYLE_HAIR] < style_hairs() ? -1 : host_style_at(HOST_STYLE_HAIR, style_at[HOST_STYLE_HAIR] - style_hairs()); }

static int style_looked = -1;              /* the style that host_style_considered shows now */

static int style_rows(const HostLook *look) { return look->made ? STYLE_ROWS : 2; }
static int style_pitch(const HostLook *look) { return look->made ? 18 : 23; }       /* six rows, and his picture below them */

/* A row that is a colour: which one it is now, of how many. 0 for the others. */
static int *style_tint(HostLook *look, int row, int *count)
{
    if (!look->made)
        return 0;
    if (row == STYLE_ROW_COLOUR) {
        *count = HOST_STYLE_COLOURS + host_tint_count(HOST_TINT_HAIR);
        return &look->colour;
    }
    *count = 1 + host_tint_count(row == STYLE_ROW_SKIN ? HOST_TINT_SKIN : HOST_TINT_CLOTHES);
    return row == STYLE_ROW_SKIN ? &look->skin : row == STYLE_ROW_DYE ? &look->dye : 0;
}
static int style_kind(const HostLook *look, int row) { return !look->made ? HOST_STYLE_FULL : row == STYLE_ROW_HEAD ? HOST_STYLE_HEAD : HOST_STYLE_CLOTHES; }

static int style_place(int kind, int number)
{
    int i, n;

    for (i = 0; (n = host_style_at(kind, i)) >= 0; i++)
        if (n == number)
            return i;
    return 0;
}

void fpda_style_open(void)
{
    HostLook look;

    host_styles_check();
    style_looked = -1;
    host_look_get(&look);
    style_at[HOST_STYLE_FULL] = style_place(HOST_STYLE_FULL, look.full);
    style_at[HOST_STYLE_HEAD] = style_place(HOST_STYLE_HEAD, look.head);
    style_at[HOST_STYLE_CLOTHES] = style_place(HOST_STYLE_CLOTHES, look.clothes);
    style_at[HOST_STYLE_HAIR] = host_look_wig(&look) != 0 ? style_hairs() + style_place(HOST_STYLE_HAIR, host_look_wig(&look)) : look.colour;
    field_pda->cursor = 0;
}

static void style_wear(const HostLook *look)
{
    host_look_set(look);
    style_looked = -1;
    fld_player_dress();
}

/* One step to the left or to the right in a row. What is still locked can be looked at, but he keeps what he has. */
static void style_step(int row, int d)
{
    HostLook look;
    int kind, n, number, *tint;

    host_look_get(&look);
    if (row == STYLE_ROW_KIND) {
        look.made = !look.made;
        fpda_style_open();
    } else if (look.made && row == STYLE_ROW_COLOUR) {
        n = style_hairs() + host_style_count(HOST_STYLE_HAIR);
        style_at[HOST_STYLE_HAIR] = (style_at[HOST_STYLE_HAIR] + n + d) % n;
        number = style_wig();
        if (number >= 0 && !host_style_open(number)) {
            se_play(0x6215);
            return;
        }
        look.colour = number >= 0 ? HOST_STYLE_WIG + number - HOST_STYLE_FIRST : style_at[HOST_STYLE_HAIR];
    } else if ((tint = style_tint(&look, row, &n)) != 0) {
        *tint = (*tint + n + d) % n;
    } else {
        kind = style_kind(&look, row);
        n = host_style_count(kind);
        style_at[kind] = (style_at[kind] + n + d) % n;
        number = host_style_at(kind, style_at[kind]);
        if (!host_style_open(number)) {
            se_play(0x6215);
            return;
        }
        if (kind == HOST_STYLE_FULL)
            look.full = number;
        else if (kind == HOST_STYLE_HEAD)
            look.head = number;
        else
            look.clothes = number;
    }
    se_play(0x6212);
    style_wear(&look);
}

/* His picture: with the outfit, or the locked piece, that is looked at, which is grey as long as he cannot wear it. */
static void *style_picture(const HostLook *look)
{
    int number = -1, i;

    if (!look->made)
        number = host_style_at(HOST_STYLE_FULL, style_at[HOST_STYLE_FULL]);
    else if (style_wig() >= 0 && !host_style_open(style_wig()))
        number = style_wig();
    else
        for (i = HOST_STYLE_HEAD; i <= HOST_STYLE_CLOTHES; i++)
            if (!host_style_open(host_style_at(i, style_at[i])) && (number < 0 || style_kind(look, field_pda->cursor) == i))
                number = host_style_at(i, style_at[i]);
    if (number < 0)
        return host_style_portrait();
    if (number != style_looked) {
        style_looked = number;
        host_style_consider(number);
        if (!host_style_open(number))
            host_style_fade(1);
    }
    return host_style_considered() != 0 ? host_style_considered() : host_style_portrait();
}

/* One of the looks he keeps: he puts it on, or keeps in its place what he wears. */
static void style_use_kept(int at)
{
    HostLook look;

    if (at & 1) {
        host_look_get(&look);
        host_look_keep(at / 2, &look);
        se_play(0x6213);
    } else if (host_look_kept(at / 2, &look)) {
        style_wear(&look);
        at = field_pda->cursor;
        fpda_style_open();
        field_pda->cursor = (unsigned short)at;
        se_play(0x6213);
    } else {
        se_play(0x6215);
    }
}

/* Up and down go through the rows and then the three looks; left and right change a row, or go from Wear to Keep. */
static void style_move(int rows, int d)
{
    int at = field_pda->cursor, side = at >= STYLE_KEPT ? at & 1 : 0, line = at >= STYLE_KEPT ? rows + (at - STYLE_KEPT) / 2 : at;

    line = (line + d + rows + HOST_LOOKS) % (rows + HOST_LOOKS);
    field_pda->cursor = (unsigned short)(line < rows ? line : STYLE_KEPT + 2 * (line - rows) + side);
    se_play(0x6212);
}

void fpda_style_update(void)
{
    PadState *pad = pad_get();
    HostLook look;
    int at = host_pointer_zone_at(PDA_PARTS), wheel = host_pointer()->wheel, rows, x, y, w, h;

    host_look_get(&look);
    rows = style_rows(&look);
    host_pointer_own(HOST_POINTER_RIGHT);
    if (field_pda->cursor >= STYLE_KEPT && (pad->b.trig & region_pick_value(0))) {
        style_use_kept(field_pda->cursor - STYLE_KEPT);
        return;
    }
    if ((pad->b.trig & (region_pick_value(0) | region_pick_value(1))) || host_pointer_take(HOST_POINTER_RIGHT)) {
        field_pda->state = 2;
        field_pda->cursor = 0;
        se_play(0x6214);
        return;
    }
    if (at >= 0 && at < rows && host_pointer_zone_place(PDA_PARTS, at, &x, &y, &w, &h)) {
        host_pointer_hint(HOST_HINT_CLICKABLE);
        if (host_pointer()->moved)
            field_pda->cursor = (unsigned short)at;
        if (wheel != 0 && host_pointer_take(HOST_POINTER_WHEEL)) {
            style_step(at, wheel > 0 ? -1 : 1);
            return;
        }
        if (host_pointer_take(HOST_POINTER_LEFT)) {
            field_pda->cursor = (unsigned short)at;
            style_step(at, host_pointer()->x < x + w / 2 ? -1 : 1);
            return;
        }
    }
    if (at >= STYLE_KEPT && at < STYLE_KEPT + 2 * HOST_LOOKS) {
        host_pointer_hint(HOST_HINT_CLICKABLE);
        if (host_pointer()->moved)
            field_pda->cursor = (unsigned short)at;
        if (host_pointer_take(HOST_POINTER_LEFT)) {
            field_pda->cursor = (unsigned short)at;
            style_use_kept(at - STYLE_KEPT);
            return;
        }
    }
    if (pad->b.rep & 0x10)
        style_move(rows, -1);
    if (pad->b.rep & 0x40)
        style_move(rows, 1);
    if (field_pda->cursor >= STYLE_KEPT) {
        if (pad->b.rep & 0xA0) {
            field_pda->cursor ^= 1;
            se_play(0x6212);
        }
        return;
    }
    if (pad->b.rep & 0x80)
        style_step(field_pda->cursor, -1);
    else if (pad->b.rep & 0x20)
        style_step(field_pda->cursor, 1);
}

static unsigned short *style_wide(const char *s)
{
    static unsigned short out[4][32];
    static int next;
    int i;

    next = (next + 1) % 4;
    for (i = 0; s[i] != 0 && i < 31; i++)
        out[next][i] = (unsigned char)s[i];
    out[next][i] = 0;
    return out[next];
}

static void style_centred(int middle, int y, unsigned short *t)
{
    int w = font_measure_text(t) >> 6;

    font_draw_wtext((middle - w / 2) << 6, y << 6, 0x2400, t);
}

/* x, y: the page. The rows, then his picture and, for something that is locked, what it needs. */
void *pda_draw_style(void *list, int x, int y)
{
    static const char *const names[2][STYLE_ROWS] = { { "Style", "Outfit", "", "", "", "" }, { "Style", "Head", "Hair", "Skin", "Clothes", "Colour" } };
    HostLook look;
    int i, rows, number, high, n, *tint, locked = -1;
    char digits[4];
    void *picture;

    if (field_pda->gim == 0)
        return list;
    host_look_get(&look);
    rows = style_rows(&look);
    high = style_pitch(&look);
    list = gim_set_texture(list, field_pda->gim);
    list = dl_ambient_color(list, 0xFFFFFFFF);
    list = dl_set_tex_filter(list, 0, 0);
    for (i = 0; i < rows; i++)
        list = pda_draw_frame(list, x + 3, y + 0x13 + i * high, 0xD8, high - 1, 0x580047);
    for (i = 0; i < 2 * HOST_LOOKS; i++)
        list = pda_draw_frame(list, x + (i & 1 ? 0x8C : 0x03), y + 0x88 + i / 2 * 24, 0x4E, 22, 0x580047);
    if (field_pda->cursor < STYLE_KEPT) {
        list = pda_draw_cursor(list, x + 3, y + 0x13 + field_pda->cursor * high, 0xD7, high - 1);
    } else {
        i = field_pda->cursor - STYLE_KEPT;
        list = pda_draw_cursor(list, x + (i & 1 ? 0x8C : 0x03), y + 0x88 + i / 2 * 24, 0x4D, 22);
    }
    if ((picture = style_picture(&look)) != 0) {
        list = gim_set_texture(list, picture);
        list = draw_set_offsets(list, 51, 84, 51, 84);
        list = draw_sprite(list, x + 0x54, y + 0x14 + 6 * 18, 0, 0, 0, 0, 0);
    }
    font_text_set(list);
    font_set_size(0x0D, 0x0D);
    for (i = 0; i < rows; i++) {
        unsigned short *value;

        host_pointer_zone(PDA_PARTS, PDA_ROW + i, x + 3, y + 0x13 + i * high, 0xD8, high - 1);
        font_set_color(FONT_BROWN);
        font_draw_wtext((x + 9) << 6, (y + 0x13 + (high - 14) / 2 + i * high) << 6, 0xC00, style_wide(names[look.made][i]));
        if (i == STYLE_ROW_KIND) {
            value = style_wide(look.made ? "Your own" : "Whole outfit");
        } else if ((tint = style_tint(&look, i, &n)) != 0 && i != STYLE_ROW_COLOUR) {
            value = style_wide(*tint == 0 ? "As drawn" : host_tint(i == STYLE_ROW_SKIN ? HOST_TINT_SKIN : HOST_TINT_CLOTHES, *tint - 1, 0));
        } else if (tint != 0 && style_wig() >= 0) {
            number = style_wig();
            value = host_style_name(number);
            if (!host_style_open(number)) {
                font_set_color(0xFF808080);
                if (locked < 0 || i == field_pda->cursor)
                    locked = number;
            }
        } else if (tint != 0 && style_at[HOST_STYLE_HAIR] >= HOST_STYLE_COLOURS) {
            value = style_wide(host_tint(HOST_TINT_HAIR, style_at[HOST_STYLE_HAIR] - HOST_STYLE_COLOURS, 0));
        } else if (tint != 0) {
            digits[0] = (char)(style_at[HOST_STYLE_HAIR] == 9 ? '1' : '1' + style_at[HOST_STYLE_HAIR]);
            digits[1] = style_at[HOST_STYLE_HAIR] == 9 ? '0' : 0;
            digits[2] = 0;
            value = style_wide(digits);
        } else {
            number = host_style_at(style_kind(&look, i), style_at[style_kind(&look, i)]);
            value = host_style_name(number);
            if (!host_style_open(number)) {
                font_set_color(0xFF808080);
                if (locked < 0 || i == field_pda->cursor)
                    locked = number;
            }
        }
        style_centred(x + 0x8C, y + 0x13 + (high - 14) / 2 + i * high, value != 0 ? value : style_wide("?"));
        font_set_color(FONT_BROWN);
        font_draw_wtext((x + 0x42) << 6, (y + 0x13 + (high - 14) / 2 + i * high) << 6, 0x300, style_wide("<"));
        font_draw_wtext((x + 0xCF) << 6, (y + 0x13 + (high - 14) / 2 + i * high) << 6, 0x300, style_wide(">"));
    }
    for (i = 0; i < 2 * HOST_LOOKS; i++) {
        HostLook kept;
        static char wear[] = "Wear 1", keep[] = "Keep as 1";

        wear[5] = keep[8] = (char)('1' + i / 2);
        host_pointer_zone(PDA_PARTS, PDA_ROW + STYLE_KEPT + i, x + (i & 1 ? 0x8C : 0x03), y + 0x88 + i / 2 * 24, 0x4E, 22);
        font_set_color(i & 1 || host_look_kept(i / 2, &kept) ? FONT_BROWN : 0xFF808080);
        style_centred(x + (i & 1 ? 0x8C : 0x03) + 0x27, y + 0x8C + i / 2 * 24, style_wide(i & 1 ? keep : wear));
    }
    list = font_text_clear();
    if (locked >= 0) {
        unsigned short *hint = host_style_hint(locked);

        list = func_0881FBCC(list, x, y, host_style_ready(locked) ? style_wide("You can buy it in the shop.") : hint != 0 ? hint : style_wide("You cannot wear this yet."));
    }
    return list;
}
#endif
