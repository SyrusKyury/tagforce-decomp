/* The player on the map in the clothes he has chosen (host_styles.h); a part of src/libfield/f_player.c. His sheets are read for him alone: the pools of the map are for the others. */
#ifndef HOST_STYLE_FIELD_H
#define HOST_STYLE_FIELD_H
#include "host_styles.h"
#include "host_sharp.h"

#define STYLE_LARGE 3                  /* how many times as large a look of several pieces is put together */
#include "host_looks.h"
#include "host_pictures.h"

int ehfile_get_size(int dir, const char *name);
int ehfile_read_file_alias(int dir, const char *name, void *buf, int size);
int sprintf(char *out, const char *format, ...);
int fld_chr_index(int id);
int st_chr_model(int chr);
int st_id_to_deck(int id);
extern int field_chr_sprite_cells[5][7][2];
extern signed char field_chr_sprite_dy[][5][7];

#define STYLE_SHEET_MAX 0x90000        /* 512 x 256, four bytes a pixel, and its palettes */
enum { STYLE_HEADS = 1, STYLE_BODIES = 2 };     /* names in field_res_gim: 2 red and yellow, 3 blue, 4 girls */

/* The first two are on the map; the others are for a look that he only considers, in the shop. */
static unsigned char style_sheets[4][STYLE_SHEET_MAX] __attribute__((aligned(64)));
#define STYLE_COLOURS_MAX 0x8000
static unsigned char style_clean[4][STYLE_COLOURS_MAX];     /* the palettes as they were read: those of the sheets are painted */
static int style_clean_at[4], style_clean_size[4];
static void *style_drawn;              /* the sheet of an outfit of the author that he wears, or style_mixed */
static unsigned char style_mixed[0x80 + 4 * HOST_LOOK_SIDE * HOST_LOOK_SIDE] __attribute__((aligned(16)));      /* pieces of the author and of the game put together, as such a sheet */
#define STYLE_NO_COLOUR 0xFFFFFFFFu    /* style_paint: what it would paint is not seen any more */
static int style_read[4];              /* which one is there: a model, or -1 - its name in field_res_gim */
static int style_files[2];             /* what the map keeps of a file that has been read */

static void style_keep(int slot);

static int style_sheet(int slot, int which)
{
    char path[256];
    int size;

    if (style_read[slot] == which)
        return 1;
    style_read[slot] = 0;
    if (which > 0) {
        FieldPoolDesc *d = &field_pools[0];

        sprintf(path, "%s/%s", d->dir, d->names[fld_chr_index(which)]);
    } else {
        int i = 0;

        while (i < 9 && (int)field_res_gim[i].name != -1 - which)
            i++;
        if (i == 9)
            return 0;
        sprintf(path, "%s/%s", field_res_gim[i].dir, field_res_gim[i].file);
    }
    size = ehfile_get_size(3, path);
    if (size <= 0 || size > STYLE_SHEET_MAX || ehfile_read_file_alias(3, path, style_sheets[slot], size) <= 0)
        return 0;
    if (style_sheets[slot][0] != 'M' || style_sheets[slot][1] != 'I' || style_sheets[slot][2] != 'G')
        return 0;
    style_read[slot] = which;
    style_keep(slot);
    return 1;
}

/* ---- his portrait, from the same sheets: the picture of somebody who stands and looks down to the left */
typedef struct StyleSheet { const unsigned char *pixels; int format, bits, pitch, order, width, height; unsigned int palette[256]; } StyleSheet;
static unsigned int style_u32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned int)p[3] << 24; }
static unsigned int style_u16(const unsigned char *p) { return p[0] | p[1] << 8; }

static unsigned int style_colour(int format, unsigned int v)
{
    if (format == 3)
        return v;
    if (format == 2)
        return (v & 15) * 17 | (v >> 4 & 15) * 17 << 8 | (v >> 8 & 15) * 17 << 16 | (v >> 12 & 15) * 17 << 24;
    if (format == 1)
        return (v & 31) * 255 / 31 | (v >> 5 & 31) * 255 / 31 << 8 | (v >> 10 & 31) * 255 / 31 << 16 | (v >> 15 ? 0xFF000000u : 0);
    return (v & 31) * 255 / 31 | (v >> 5 & 63) * 255 / 63 << 8 | (v >> 11 & 31) * 255 / 31 << 16 | 0xFF000000u;
}

static unsigned int style_back(int format, unsigned int c)
{
    unsigned int r = c & 255, g = c >> 8 & 255, b = c >> 16 & 255, a = c >> 24;

    if (format == 3)
        return c;
    if (format == 2)
        return r >> 4 | g >> 4 << 4 | b >> 4 << 8 | a >> 4 << 12;
    if (format == 1)
        return r >> 3 | g >> 3 << 5 | b >> 3 << 10 | a >> 7 << 15;
    return r >> 3 | g >> 2 << 5 | b >> 3 << 11;
}

/* Where a sheet has the palette number set; *sets: how many there are. They are the cells of one frame, as gim_set_texture_sub counts them: 42 how many, 44 the kind (3: a list). */
static const unsigned char *style_palette(const unsigned char *colours, int set, int *sets)
{
    int n = style_u16(colours + 44) == 3 ? (int)style_u16(colours + 42) * (int)style_u16(colours + 46) : 1;

    if (sets != 0)
        *sets = n > 1 ? n : 1;
    return colours + style_u32(colours + (n > 1 && set < n ? style_u32(colours + 24) + 4 * (unsigned int)set : 28));
}

static const unsigned char *style_colours_of(const unsigned char *d, const unsigned char **image, int *size_of)
{
    const unsigned char *colours = 0;
    unsigned int o = 16, id, size;

    *image = 0;
    while (o + 16 <= STYLE_SHEET_MAX - 64) {
        id = style_u16(d + o);
        size = style_u32(d + o + 4);
        if (size == 0 || size > STYLE_SHEET_MAX)
            break;
        if (id == 4)
            *image = d + o + 16;
        if (id == 5) {
            colours = d + o + 16;
            *size_of = (int)size - 16;
        }
        o += id == 2 || id == 3 ? 16 : size;
    }
    return colours;
}

static int style_open(StyleSheet *s, const unsigned char *d, int set)
{
    const unsigned char *image, *colours, *from;
    int i, bytes, size;

    colours = style_colours_of(d, &image, &size);
    if (image == 0)
        return 0;
    s->format = (int)style_u16(image + 4);
    s->order = (int)style_u16(image + 6);
    s->width = (int)style_u16(image + 8);
    s->height = (int)style_u16(image + 10);
    s->bits = (int)style_u16(image + 12);
    if (s->width > 512 || s->height > 512 || s->format > 5 || (s->format > 3 && colours == 0))
        return 0;
    s->pitch = (s->width * s->bits / 8 + 15) & ~15;
    s->pixels = image + style_u32(image + 28);
    if (s->format > 3) {
        bytes = (int)style_u16(colours + 12) / 8;
        from = style_palette(colours, set, 0);
        for (i = 0; i < 256 && i < (int)style_u16(colours + 8); i++)
            s->palette[i] = style_colour((int)style_u16(colours + 4), bytes == 4 ? style_u32(from + 4 * i) : style_u16(from + 2 * i));
    }
    return 1;
}

static const unsigned char *style_at_pixel(const StyleSheet *s, int x, int y)
{
    int b = x * s->bits / 8, at = s->order == 1 ? (y >> 3) * s->pitch * 8 + (b >> 4) * 128 + (y & 7) * 16 + (b & 15) : y * s->pitch + b;
    return s->pixels + at;
}

/* Of a sheet with a palette. */
static int style_index(const StyleSheet *s, int x, int y)
{
    int v = *style_at_pixel(s, x, y);

    return s->format == 4 ? v >> 4 * (x & 1) & 15 : v;
}

static unsigned int style_pixel(const StyleSheet *s, int x, int y)
{
    const unsigned char *p = style_at_pixel(s, x, y);

    if (x < 0 || y < 0 || x >= s->width || y >= s->height)
        return 0;
    if (s->format > 3)
        return s->palette[style_index(s, x, y)];
    return style_colour(s->format, s->bits == 32 ? style_u32(p) : style_u16(p));
}

/* ---- other colours. The sheets have palettes, and what each colour is of can be told from them: that of the hair is another one in each palette of the heads,
   that of the skin looks like skin in all of them, and what is left of the clothes and is not grey is their colour. Each shade stays as much lighter or darker as it was. */
static void style_keep(int slot)
{
    const unsigned char *image, *colours;
    int i, size = 0;

    style_clean_size[slot] = 0;
    colours = style_colours_of(style_sheets[slot], &image, &size);
    if (colours == 0 || size <= 48 || size > STYLE_COLOURS_MAX)
        return;
    style_clean_at[slot] = (int)(colours - style_sheets[slot]);
    style_clean_size[slot] = size;
    for (i = 0; i < size; i++)
        style_clean[slot][i] = colours[i];
}

static void style_wash(int slot)
{
    int i;

    for (i = 0; i < style_clean_size[slot]; i++)
        style_sheets[slot][style_clean_at[slot] + i] = style_clean[slot][i];
}

static unsigned int style_light(unsigned int c) { return ((c & 255) * 77 + (c >> 8 & 255) * 150 + (c >> 16 & 255) * 29) >> 8; }

static int style_is_skin(unsigned int c)
{
    int r = (int)(c & 255), g = (int)(c >> 8 & 255), b = (int)(c >> 16 & 255);

    /* between a pale pink and a light brown: red most, blue least, green between them, and neither grey nor bright */
    return r >= 110 && r > g && g > b && (r - b) * 100 > r * 12 && (r - b) * 100 < r * 66 && (g - b) * 100 > (r - b) * 15 && (g - b) * 100 < (r - b) * 76;
}

static int style_is_coloured(unsigned int c)
{
    int r = (int)(c & 255), g = (int)(c >> 8 & 255), b = (int)(c >> 16 & 255), high = r > g ? r : g, low = r < g ? r : g;

    high = high > b ? high : b;
    low = low < b ? low : b;
    return high > 40 && (high - low) * 100 > high * 25;
}

static unsigned int style_shade(unsigned int c, int mean, unsigned int rgb)
{
    int light = (int)style_light(c), i, v, up = light > mean ? (light - mean) * 160 / (mean + 20) : 0;
    unsigned int out = c & 0xFF000000u;

    if (up > 120)
        up = 120;
    for (i = 0; i < 3; i++) {
        v = (int)(rgb >> (16 - 8 * i) & 255);
        v = light > mean ? v + (255 - v) * up / 255 : v * light / (mean > 0 ? mean : 1);
        out |= (unsigned int)v << 8 * i;
    }
    return out;
}

/* Paints a part of a sheet, as it is seen in w x h pixels from u, v on, in its palette set; a hair tint is painted in the first one. */
static void style_paint(int slot, int part, int set, int u, int v, int w, int h, unsigned int rgb)
{
    static StyleSheet s[16];
    static int count[256];
    static unsigned char is[256];
    const unsigned char *image, *colours, *to;
    int i, k, x, y, n, sets, size, format, bytes, best = -1, from = set, mean = 1;

    colours = style_colours_of(style_sheets[slot], &image, &size);
    if (style_clean_size[slot] == 0 || !style_open(&s[0], style_sheets[slot], 0) || s[0].format < 4)
        return;
    to = style_palette(colours, set, &sets);
    if (sets > 16)
        sets = 16;
    for (k = 1; k < sets; k++)
        if (!style_open(&s[k], style_sheets[slot], k))
            return;
    /* told from the palettes as they were read, whatever has been painted already */
    n = (int)style_u16(colours + 8);
    format = (int)style_u16(colours + 4);
    bytes = (int)style_u16(colours + 12) / 8;
    for (k = 0; k < sets; k++) {
        int at = (int)(style_palette(colours, k, 0) - colours);

        for (i = 0; i < 256 && i < n && at + bytes * (i + 1) <= style_clean_size[slot]; i++) {
            const unsigned char *p = style_clean[slot] + at + bytes * i;

            s[k].palette[i] = style_colour(format, bytes == 4 ? style_u32(p) : style_u16(p));
        }
    }
    for (i = 0; i < 256; i++)
        count[i] = 0;
    for (y = v; y < v + h && y < s[0].height; y++)
        for (x = u; x < u + w && x < s[0].width; x++)
            count[style_index(&s[0], x, y)]++;
    for (i = 0; i < 256; i++) {
        int skin = 1, varies = 0;

        is[i] = 0;
        if (count[i] == 0 || i >= n || s[set].palette[i] >> 24 == 0)
            continue;
        for (k = 0; k < sets; k++) {
            unsigned int a = s[0].palette[i], b = s[k].palette[i];
            int j, far = 0;

            for (j = 0; j < 24; j += 8)
                far += (int)(a >> j & 255) > (int)(b >> j & 255) ? (int)(a >> j & 255) - (int)(b >> j & 255) : (int)(b >> j & 255) - (int)(a >> j & 255);
            varies |= far > 48;
            skin &= style_is_skin(b);
        }
        is[i] = (unsigned char)(part == HOST_TINT_SKIN ? skin : skin ? 0 : part == HOST_TINT_HAIR ? varies : style_is_coloured(s[set].palette[i]));
    }
    /* how light it is as a whole; hair is taken from the palette where it is lightest, black has no shades */
    for (k = part == HOST_TINT_HAIR ? 0 : set; k < (part == HOST_TINT_HAIR ? sets : set + 1); k++) {
        int sum = 0, all = 0;

        for (i = 0; i < 256; i++)
            if (is[i]) {
                sum += (int)style_light(s[k].palette[i]) * count[i];
                all += count[i];
            }
        if (all > 0 && sum / all > best) {
            best = mean = sum / all;
            from = k;
        }
    }
    if (best < 0)
        return;
    for (i = 0; i < 256; i++)
        if (is[i]) {
            unsigned int c = rgb == STYLE_NO_COLOUR ? 0 : style_back(format, style_shade(s[from].palette[i], mean, rgb));

            for (k = 0; k < bytes; k++)
                style_sheets[slot][to - style_sheets[slot] + bytes * i + k] = (unsigned char)(c >> 8 * k);
        }
}

static void style_copy(unsigned int *out, const unsigned char *sheet, int set, int u, int v, int h, int to)
{
    static StyleSheet s;
    unsigned int c;
    int x, y;

    if (!style_open(&s, sheet, set))
        return;
    for (y = 0; y < h; y++)
        for (x = 0; x < 51; x++)
            if (((c = style_pixel(&s, u + x, v + y)) >> 24) > 32 && y + to >= 0 && y + to < 128)
                out[(y + to) * 64 + x] = c;
}

/* The same into a cell of 51 x 84, which is drawn the other way round when flip is set. */
static void style_stamp(unsigned int *cell, const unsigned char *sheet, int set, int u, int v, int h, int to, int flip, int k)
{
    static StyleSheet s;
    unsigned int c;
    int x, y, i;

    if (!style_open(&s, sheet, set))
        return;
    for (y = 0; y < h; y++)
        for (x = 0; x < HOST_LOOK_CELL_W; x++)
            if (((c = style_pixel(&s, u + x, v + y)) >> 24) > 32 && y + to >= 0 && y + to < HOST_LOOK_CELL_H)
                for (i = 0; i < k * k; i++)
                    cell[((y + to) * k + i / k) * HOST_LOOK_CELL_W * k + (flip ? HOST_LOOK_CELL_W - 1 - x : x) * k + i % k] = c;
}

/* The pieces of the author as large as he made them, while a look is put together. */
static struct { unsigned int *dots; int number, w, h, times; } style_large[3];

/* A piece of the author over it. lift: how much higher than when he stands a head is in this step. */
static void style_lay(unsigned int *cell, int number, int row, int step, int lift, int times)
{
    const unsigned char *sheet = host_look_sheet(HOST_LOOK_STYLE, number);
    const unsigned int *dots = sheet != 0 ? (const unsigned int *)(const void *)(sheet + 0x80) : 0;
    int x, y, still = host_look_still(HOST_LOOK_STYLE, number), from, i, has = 1, line = HOST_LOOK_SIDE, wide = HOST_LOOK_CELL_W * times;
    unsigned int c, a, under, k, out;

    if (sheet == 0)
        return;
    for (i = 0; times > 1 && i < 3; i++)
        if (style_large[i].dots != 0 && style_large[i].number == number) {
            dots = style_large[i].dots;
            line = style_large[i].w;
            has = style_large[i].times;
        }
    for (y = 0; y < HOST_LOOK_CELL_H * times; y++) {
        from = y + (still ? lift * times : 0);
        if (from < 0 || from >= HOST_LOOK_CELL_H * times)
            continue;
        for (x = 0; x < wide; x++) {
            c = dots[(row * HOST_LOOK_CELL_H * has + from * has / times) * line + (still ? 0 : step) * HOST_LOOK_CELL_W * has + x * has / times];
            a = c >> 24;
            if (a == 0)
                continue;
            under = cell[y * wide + x];
            if (a == 255 || under >> 24 == 0) {
                cell[y * wide + x] = c;
                continue;
            }
            for (k = 0, out = (under >> 24 > a ? under >> 24 : a) << 24; k < 24; k += 8)
                out |= ((c >> k & 255) * a + (under >> k & 255) * (255 - a)) / 255 << k;
            cell[y * wide + x] = out;
        }
    }
}

/* One cell of a look with something of the author in it: clothes, head and hair, one over the other, each his own or that of the game. The places are those of fld_chr_draw_sprite, whose
   lower edge lies 3 lines below that of a cell. */
static void style_cell(const HostLook *look, int at, int row, int step, unsigned int *cell, int k)
{
    int head, body, colour, column = row == 1 || row == 2, size, dy, first;

    host_look_pieces(look, &head, &body, &colour);
    for (dy = 0; dy < HOST_LOOK_CELL_W * HOST_LOOK_CELL_H * k * k; dy++)
        cell[dy] = 0;
    size = body > 0 && body <= 3 ? body - 1 : 0;
    dy = field_chr_sprite_dy[size][column][step];
    first = field_chr_sprite_dy[size][column][0];
    if (body >= HOST_STYLE_DRAWN)
        style_lay(cell, body - HOST_STYLE_DRAWN, row, step, 0, k);
    else
        style_stamp(cell, style_sheets[at + 1], body == 1, field_chr_sprite_cells[column][step][0], field_chr_sprite_cells[column][step][1], 64, 23, row > 1, k);
    if (head >= HOST_STYLE_DRAWN)
        style_lay(cell, head - HOST_STYLE_DRAWN, row, step, dy - first, k);
    else
        style_stamp(cell, style_sheets[at], colour, column * 51 + (head >= 5 ? 255 : 0), head % 5 * 50, 50, 7 - dy, row > 1, k);
    if (host_look_wig(look) != 0)
        style_lay(cell, host_look_wig(look), row, step, dy - first, k);
}

/* The same look with the large pieces: the whole sheet for the map, one cell for his picture. Those of the game are as they are, each of their dots a square. */
static void style_mix_large(const HostLook *look, int at, const unsigned int *out)
{
    static unsigned int cell[HOST_LOOK_CELL_W * HOST_LOOK_CELL_H * STYLE_LARGE * STYLE_LARGE], face[2][HOST_LOOK_CELL_W * HOST_LOOK_CELL_H * STYLE_LARGE * STYLE_LARGE];
    static unsigned int *all;
    const int wide = HOST_LOOK_CELL_W * STYLE_LARGE, high = HOST_LOOK_CELL_H * STYLE_LARGE, line = wide * HOST_LOOK_COLUMNS;
    int pieces[3], row, step, i, any = 0;

    if (host_sharp_read == 0)
        return;
    host_look_pieces(look, &pieces[0], &pieces[1], &i);
    pieces[0] -= HOST_STYLE_DRAWN;
    pieces[1] -= HOST_STYLE_DRAWN;
    pieces[2] = host_look_wig(look) != 0 ? host_look_wig(look) : -1;
    for (i = 0; i < 3; i++) {
        style_large[i].number = pieces[i];
        style_large[i].dots = pieces[i] >= 0 ? host_sharp_read(HOST_LOOK_STYLE, pieces[i], 0, &style_large[i].w, &style_large[i].h, &style_large[i].times) : 0;
        if (style_large[i].dots != 0 && (style_large[i].w < HOST_LOOK_CELL_W * HOST_LOOK_COLUMNS * style_large[i].times || style_large[i].h < HOST_LOOK_CELL_H * HOST_LOOK_ROWS * style_large[i].times)) {
            host_sharp_give(style_large[i].dots);
            style_large[i].dots = 0;
        }
        any |= style_large[i].dots != 0;
    }
    if (any) {
        style_cell(look, at, 0, 0, face[at != 0], STYLE_LARGE);
        host_sharp_dots(out, 64, 128, HOST_LOOK_CELL_W, HOST_LOOK_CELL_H, STYLE_LARGE, face[at != 0], wide);
    }
    if (at == 0 && all == 0 && any)
        all = host_sharp_room(4 * line * high * HOST_LOOK_ROWS);
    if (at == 0 && any && all != 0) {
        for (row = 0; row < HOST_LOOK_ROWS; row++)
            for (step = 0; step < HOST_LOOK_COLUMNS; step++) {
                style_cell(look, at, row, step, cell, STYLE_LARGE);
                for (i = 0; i < wide * high; i++)
                    all[(row * high + i / wide) * line + step * wide + i % wide] = cell[i];
            }
        host_sharp_dots(style_mixed + 0x80, HOST_LOOK_SIDE, HOST_LOOK_SIDE, HOST_LOOK_CELL_W * HOST_LOOK_COLUMNS, HOST_LOOK_CELL_H * HOST_LOOK_ROWS, STYLE_LARGE, all, line);
    } else if (at == 0)
        host_sharp_forget(style_mixed + 0x80);
    for (i = 0; i < 3; i++) {
        host_sharp_give(style_large[i].dots);
        style_large[i].dots = 0;
    }
}

static void style_mix(const HostLook *look, int at, unsigned int *out)
{
    static unsigned int cell[HOST_LOOK_CELL_W * HOST_LOOK_CELL_H];
    unsigned int *to = (unsigned int *)(void *)(style_mixed + 0x80);
    int row, step, i;

    style_cell(look, at, 0, 0, cell, 1);
    for (i = 0; i < HOST_LOOK_CELL_W * HOST_LOOK_CELL_H; i++)
        out[i / HOST_LOOK_CELL_W * 64 + i % HOST_LOOK_CELL_W] = cell[i];
    if (at != 0)
        return;                        /* only his picture */
    host_gim_head(style_mixed, HOST_LOOK_SIDE);
    for (row = 0; row < HOST_LOOK_ROWS; row++)
        for (step = 0; step < HOST_LOOK_COLUMNS; step++) {
            style_cell(look, at, row, step, cell, 1);
            for (i = 0; i < HOST_LOOK_CELL_W * HOST_LOOK_CELL_H; i++)
                to[(row * HOST_LOOK_CELL_H + i / HOST_LOOK_CELL_W) * HOST_LOOK_SIDE + step * HOST_LOOK_CELL_W + i % HOST_LOOK_CELL_W] = cell[i];
        }
    style_drawn = style_mixed;
}

/* Reads the sheets of a look to the places at and at + 1, paints them, and makes the picture of 64 x 128 pixels. -> what to show: HOST_STYLE_SPRITE or a character,
   0 for the player of the game or when a file is missing. */
static int style_make(const HostLook *look, int at, unsigned int *out)
{
    int i, model, head, body, colour;
    unsigned int rgb;

    if (host_sharp_forget != 0)
        host_sharp_forget(out);
    model = look->made ? 0 : host_style_model(look->full);
    if (model >= HOST_STYLE_DRAWN) {
        unsigned char *sheet = host_look_sheet(HOST_LOOK_STYLE, model - HOST_STYLE_DRAWN);

        for (i = 0; i < 64 * 128; i++)
            out[i] = sheet != 0 && i % 64 < HOST_LOOK_CELL_W && i / 64 < HOST_LOOK_CELL_H ? ((unsigned int *)(void *)(sheet + 0x80))[i / 64 * HOST_LOOK_SIDE + i % 64] : 0;
        if (at == 0)
            style_drawn = sheet;
        if (sheet != 0 && host_sharp_look != 0)
            host_sharp_look(out, 64, 128, HOST_LOOK_CELL_W, HOST_LOOK_CELL_H, HOST_LOOK_STYLE, model - HOST_STYLE_DRAWN, 0);
        return sheet != 0 ? HOST_STYLE_OWN : 0;
    }
    if (!look->made && model > 1)
        model = st_chr_model(st_id_to_deck(model));      /* as he is dressed in the story now */
    if (at != 0 && model == 1 && !look->made)            /* he looks at himself as the game has him */
        ;
    else if (!look->made && (model <= 1 || model == 0x3A || (model > 51 && (model < 1000 || model > 1012))))
        return 0;
    for (i = 0; i < 64 * 128; i++)
        out[i] = 0;
    if (look->made) {
        host_look_pieces(look, &head, &body, &colour);
        if ((head < HOST_STYLE_DRAWN && !style_sheet(at, -1 - STYLE_HEADS)) || (body < HOST_STYLE_DRAWN && !style_sheet(at + 1, -1 - (body < 2 ? 2 : body + 1))))
            return 0;
        style_wash(at);
        style_wash(at + 1);
        if (host_tint(HOST_TINT_SKIN, look->skin - 1, &rgb) != 0) {
            if (head < HOST_STYLE_DRAWN)
                style_paint(at, HOST_TINT_SKIN, colour, head >= 5 ? 255 : 0, head % 5 * 50, 255, 50, rgb);
            if (body < HOST_STYLE_DRAWN)
                style_paint(at + 1, HOST_TINT_SKIN, body == 1, 0, 0, 512, 256, rgb);
        }
        if (host_look_wig(look) != 0)
            rgb = STYLE_NO_COLOUR;         /* the hair of the head goes */
        if (head < HOST_STYLE_DRAWN && (host_look_wig(look) != 0 || host_tint(HOST_TINT_HAIR, look->colour - HOST_STYLE_COLOURS, &rgb) != 0))
            style_paint(at, HOST_TINT_HAIR, colour, head >= 5 ? 255 : 0, head % 5 * 50, 255, 50, rgb);
        if (body < HOST_STYLE_DRAWN && host_tint(HOST_TINT_CLOTHES, look->dye - 1, &rgb) != 0)
            style_paint(at + 1, HOST_TINT_CLOTHES, body == 1, 0, 0, 512, 256, rgb);
        if (head >= HOST_STYLE_DRAWN || body >= HOST_STYLE_DRAWN || host_look_wig(look) != 0) {
            style_mix(look, at, out);
            style_mix_large(look, at, out);
            return HOST_STYLE_OWN;
        }
        style_copy(out, style_sheets[at + 1], body == 1, field_chr_sprite_cells[0][0][0], field_chr_sprite_cells[0][0][1], 64, 16);
        style_copy(out, style_sheets[at], colour, head >= 5 ? 255 : 0, head % 5 * 50, 50, -field_chr_sprite_dy[body > 0 ? body - 1 : 0][0][0]);
        return HOST_STYLE_SPRITE;
    }
    if (!style_sheet(at, model))
        return 0;
    style_copy(out, style_sheets[at], 0, field_chr_cells[0][0][0], field_chr_cells[0][0][1], 84, 0);
    return model;
}

/* Puts him into what he wears now, where and as he stands. 0: into that of the game, which the caller loads as ever. */
static int style_dress(FieldChr *c)
{
    HostLook look;
    int model;

    host_look_get(&look);
    model = style_make(&look, 0, host_style_canvas(0));
    host_style_drawn(0, model != 0);
    if (model == 0)
        return 0;
    c->id = model;
    style_files[0] = model == HOST_STYLE_OWN ? (int)style_drawn : (int)style_sheets[0];
    style_files[1] = model == HOST_STYLE_OWN ? (int)style_drawn : (int)style_sheets[model == HOST_STYLE_SPRITE];       /* a character has four directions: the others show the nearest one */
    c->tex[0] = style_files[0];
    c->tex[1] = style_files[1];
    return 1;
}

int host_style_consider(int number)
{
    HostLook look;
    int there;

    host_look_with(&look, number);
    there = style_make(&look, 2, host_style_canvas(1)) != 0;
    host_style_drawn(1, there);
    return there;
}
#endif
