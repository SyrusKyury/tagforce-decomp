/* The player on the map in the clothes he has chosen (host_styles.h); a part of src/libfield/f_player.c. His sheets are read for him alone: the pools of the map are for the others. */
#ifndef HOST_STYLE_FIELD_H
#define HOST_STYLE_FIELD_H
#include "host_styles.h"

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

static unsigned char style_sheets[2][STYLE_SHEET_MAX] __attribute__((aligned(64)));
static int style_read[2];              /* which one is there: a model, or -1 - its name in field_res_gim */
static int style_files[2];             /* what the map keeps of a file that has been read */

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

static int style_open(StyleSheet *s, const unsigned char *d, int set)
{
    const unsigned char *image = 0, *colours = 0, *from;
    unsigned int o = 16, id, size;
    int i, n, bytes;

    while (o + 16 <= STYLE_SHEET_MAX - 64) {
        id = style_u16(d + o);
        size = style_u32(d + o + 4);
        if (size == 0 || size > STYLE_SHEET_MAX)
            break;
        if (id == 4)
            image = d + o + 16;
        if (id == 5)
            colours = d + o + 16;
        o += id == 2 || id == 3 ? 16 : size;
    }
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
        n = (int)style_u16(colours + 46);
        from = colours + style_u32(colours + (n > 1 && set < n ? style_u32(colours + 24) + 4 * (unsigned int)set : 28));
        for (i = 0; i < 256 && i < (int)style_u16(colours + 8); i++)
            s->palette[i] = style_colour((int)style_u16(colours + 4), bytes == 4 ? style_u32(from + 4 * i) : style_u16(from + 2 * i));
    }
    return 1;
}

static unsigned int style_pixel(const StyleSheet *s, int x, int y)
{
    int b = x * s->bits / 8, at = s->order == 1 ? (y >> 3) * s->pitch * 8 + (b >> 4) * 128 + (y & 7) * 16 + (b & 15) : y * s->pitch + b;
    const unsigned char *p = s->pixels + at;

    if (x < 0 || y < 0 || x >= s->width || y >= s->height)
        return 0;
    if (s->format == 4)
        return s->palette[*p >> 4 * (x & 1) & 15];
    if (s->format == 5)
        return s->palette[*p];
    return style_colour(s->format, s->bits == 32 ? style_u32(p) : style_u16(p));
}

static void style_copy(const unsigned char *sheet, int set, int u, int v, int h, int to)
{
    static StyleSheet s;
    unsigned int *out = host_style_canvas(), c;
    int x, y;

    if (!style_open(&s, sheet, set))
        return;
    for (y = 0; y < h; y++)
        for (x = 0; x < 51; x++)
            if (((c = style_pixel(&s, u + x, v + y)) >> 24) > 32 && y + to >= 0 && y + to < 128)
                out[(y + to) * 64 + x] = c;
}

/* Puts him into what he wears now, where and as he stands. 0: into that of the game, which the caller loads as ever. */
static int style_dress(FieldChr *c)
{
    HostLook look;
    unsigned int *out = host_style_canvas();
    int i, model, head, body, colour;

    host_look_get(&look);
    model = look.made ? 0 : host_style_model(look.full);
    if (!look.made && model > 1)
        model = st_chr_model(st_id_to_deck(model));      /* as he is dressed in the story now */
    if (!look.made && (model <= 1 || model == 0x3A || (model > 51 && (model < 1000 || model > 1012)))) {
        host_style_drawn(0);
        return 0;
    }
    for (i = 0; i < 64 * 128; i++)
        out[i] = 0;
    if (look.made) {
        host_style_pieces(&head, &body, &colour);
        if (!style_sheet(0, -1 - STYLE_HEADS) || !style_sheet(1, -1 - (body < 2 ? 2 : body + 1))) {
            host_style_drawn(0);
            return 0;
        }
        c->id = HOST_STYLE_SPRITE;
        style_copy(style_sheets[1], body == 1, field_chr_sprite_cells[0][0][0], field_chr_sprite_cells[0][0][1], 64, 16);
        style_copy(style_sheets[0], colour, head >= 5 ? 255 : 0, head % 5 * 50, 50, -field_chr_sprite_dy[body > 0 ? body - 1 : 0][0][0]);
        style_files[0] = (int)style_sheets[0];
        style_files[1] = (int)style_sheets[1];
    } else {
        if (!style_sheet(0, model)) {
            host_style_drawn(0);
            return 0;
        }
        c->id = model;
        style_copy(style_sheets[0], 0, field_chr_cells[0][0][0], field_chr_cells[0][0][1], 84, 0);
        style_files[0] = style_files[1] = (int)style_sheets[0];       /* four directions: the others show the nearest one */
    }
    c->tex[0] = style_files[0];
    c->tex[1] = style_files[1];
    host_style_drawn(1);
    return 1;
}
#endif
