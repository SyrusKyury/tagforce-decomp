/* What the player can wear: the list of $TAGFORCE_STYLES, or that of the game itself (styles_default.h) when there is no file.

   The page makes both (platform/web/ui/lib/styles.js), but nothing in the file is trusted: a wrong file counts for nothing.
   Little endian: "TFST", version 2, number of styles, number of conditions (u32), what the girl of the shop says (HOST_STYLE_SAY_*, 128 letters each), then STYLE_BYTES for each style:
     0 number (0..159, its cell in the save), 1 kind (HOST_STYLE_*), 2 1: everybody has it from the start, 3 1: one of its conditions is enough (u8), 4 what it is made of (host_style_model; something of the author: HOST_STYLE_DRAWN + its number) (u16),
     6 how many conditions, 8 the first one (u16), 10 zero (u16), 12 its name: 24 letters, 60 what it needs, in words: 64 letters (u16, both end with 0),
     188 its price, 0: not in the shop, 192 what it costs on the days of its sale, 0: the same (u32), 196 the first and 198 the last of these days (month * 100 + day as in a condition, 0: no such days), 200 1: it is sold only then, 202 zero (u16).
   After them the conditions, as those of an event (platform/pc/events.c). */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "host_events.h"
#include "host_styles.h"
#include "host_sharp.h"
#include "styles_default.h"

char *getenv(const char *);        /* not <stdlib.h>: see cards.c */

#define VERSION 2
#define SAY_LETTERS 128
#define HEADER_BYTES (16 + HOST_STYLE_SAYS * SAY_LETTERS * 2)
#define STYLE_BYTES 204
#define PRICE_MAX 999999
#define CONDITIONS_MAX 1000
#define FILE_MAX_BYTES (HEADER_BYTES + HOST_STYLES_MAX * STYLE_BYTES + CONDITIONS_MAX * HOST_CONDITION_BYTES)

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

static u8 file[FILE_MAX_BYTES + 1] __attribute__((aligned(16)));
static const u8 *styles[HOST_STYLES_MAX];          /* by number */
static int order[HOST_STYLES_MAX], count, tried;

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static u16 rd16(const u8 *p) { return (u16)(p[0] | p[1] << 8); }

static const char *take(int size)
{
    u32 i, n, conditions;
    const u8 *asked;

    count = 0;
    memset(styles, 0, sizeof styles);
    if (size < HEADER_BYTES || size > FILE_MAX_BYTES || memcmp(file, "TFST", 4) != 0)
        return "not a file of styles";
    if (rd32(file + 4) != VERSION)
        return "made for another version";
    n = rd32(file + 8);
    conditions = rd32(file + 12);
    if (n > HOST_STYLES_MAX || conditions > CONDITIONS_MAX || (u32)size != HEADER_BYTES + n * STYLE_BYTES + conditions * HOST_CONDITION_BYTES)
        return "wrong size";
    for (i = 0; i < HOST_STYLE_SAYS; i++)
        if (rd16(file + 16 + (i + 1) * SAY_LETTERS * 2 - 2) != 0)
            return "wrong words";
    asked = file + HEADER_BYTES + n * STYLE_BYTES;
    for (i = 0; i < conditions; i++)
        if (!host_condition_ok(asked + i * HOST_CONDITION_BYTES))
            return "wrong conditions";
    for (i = 0; i < n; i++) {
        const u8 *r = file + HEADER_BYTES + i * STYLE_BYTES;
        int made = rd16(r + 4);

        if (r[0] >= HOST_STYLES_MAX || styles[r[0]] != 0 || r[1] >= HOST_STYLE_KINDS || r[2] > 1 || r[3] > 1 || rd16(r + 58) != 0 || rd16(r + 186) != 0 || rd16(r + 12) == 0
            || rd16(r + 6) + rd16(r + 8) > (int)conditions || (made != HOST_STYLE_DRAWN + r[0] && (r[1] == HOST_STYLE_FULL ? made < 1 || made > 40 : r[1] == HOST_STYLE_HEAD ? made > 9 : r[1] == HOST_STYLE_HAIR || made > 3)) || (made >= HOST_STYLE_DRAWN && r[0] < HOST_STYLE_FIRST)
            || rd32(r + 188) > PRICE_MAX || rd32(r + 192) > rd32(r + 188) || rd16(r + 196) > rd16(r + 198) || rd16(r + 200) > 1 || rd16(r + 202) != 0)
            return "a wrong style";
        styles[r[0]] = r;
        order[count++] = r[0];
    }
    for (i = 0; i < HOST_STYLE_HAIR; i++) {        /* there is always something to wear */
        int k, open = 0;

        for (k = 0; k < count; k++)
            open |= styles[order[k]][1] == i && styles[order[k]][2];
        if (!open)
            return "nothing to begin with";
    }
    return 0;
}

static void load(void)
{
    const char *path = getenv("TAGFORCE_STYLES"), *why;
    int fd, got, size = 0;

    tried = 1;
    if (path != 0 && *path != 0 && (fd = open(path, O_RDONLY)) >= 0) {
        while (size <= FILE_MAX_BYTES && (got = (int)read(fd, file + size, (size_t)(FILE_MAX_BYTES + 1 - size))) > 0)
            size += got;
        close(fd);
        why = take(size);
        if (why == 0)
            return;
        fprintf(stderr, "styles: %s: %s, those of the game are used\n", path, why);
    }
    memcpy(file, styles_default, sizeof styles_default);
    take((int)sizeof styles_default);
}

static const u8 *find(int number)
{
    if (!tried)
        load();
    return number >= 0 && number < HOST_STYLES_MAX ? styles[number] : 0;
}

int host_style_at(int kind, int i)
{
    int k;

    find(0);
    for (k = 0; k < count; k++)
        if (styles[order[k]][1] == kind && i-- == 0)
            return order[k];
    return -1;
}

int host_style_count(int kind)
{
    int n = 0;

    while (host_style_at(kind, n) >= 0)
        n++;
    return n;
}

static unsigned short *words(int number, int at)
{
    const u8 *r = find(number);

    return r != 0 && rd16(r + at) != 0 ? (unsigned short *)(void *)(file + (r - file) + at) : 0;
}

unsigned short *host_style_name(int number) { return words(number, 12); }
unsigned short *host_style_hint(int number) { return words(number, 60); }
int host_style_model(int number) { const u8 *r = find(number); return r != 0 ? rd16(r + 4) : 0; }
int host_style_open(int number) { const u8 *r = find(number); return r != 0 && (r[2] || (*host_style_cell(number) & 2) || ((*host_style_cell(number) & 1) && rd32(r + 188) == 0)); }

static int its_days(const u8 *r)
{
    int today;

    if (rd16(r + 196) == 0)
        return 0;
    today = host_event_value(HOST_EVENT_IF_DATE, 0);
    return today >= rd16(r + 196) && today <= rd16(r + 198);
}

int host_style_sold(int number)
{
    const u8 *r = find(number);

    return r != 0 && !r[2] && rd32(r + 188) != 0 && (!r[200] || its_days(r));
}

int host_style_price(int number)
{
    const u8 *r = find(number);

    return r == 0 ? 0 : (int)rd32(r + (rd32(r + 192) != 0 && its_days(r) ? 192 : 188));
}

int host_style_usual_price(int number) { const u8 *r = find(number); return r != 0 ? (int)rd32(r + 188) : 0; }

int host_style_on_sale(int number)
{
    const u8 *r = find(number);

    return host_style_sold(number) && (r[200] || rd32(r + 192) != 0) && its_days(r);
}

int host_style_ready(int number)
{
    const u8 *r = find(number);

    return host_style_sold(number) && !host_style_open(number) && (rd16(r + 6) == 0 || (*host_style_cell(number) & 1));
}

void host_style_give(int number)
{
    if (find(number) != 0)
        *host_style_cell(number) |= 2;
}

unsigned short *host_style_say(int which)
{
    find(0);
    return (unsigned short *)(void *)(file + 16 + which * SAY_LETTERS * 2);
}

void host_styles_check(void)
{
    const u8 *asked;
    int k, again;

    find(0);
    asked = file + HEADER_BYTES + count * STYLE_BYTES;
    do {                                           /* one can need another one */
        again = 0;
        for (k = 0; k < count; k++) {
            const u8 *r = styles[order[k]];

            if (host_style_open(r[0]) || (*host_style_cell(r[0]) & 1) || rd16(r + 6) == 0 || !host_conditions_hold(asked + rd16(r + 8) * HOST_CONDITION_BYTES, rd16(r + 6), r[3]))
                continue;
            *host_style_cell(r[0]) |= 1;
            fprintf(stderr, "styles: number %d is unlocked\n", r[0]);
            again = 1;
        }
    } while (again);
}

/* Of the sheets of the students; the brightest shades become lighter, the others darker than this. */
static const struct { const char *name; u32 rgb; } tints[HOST_TINT_PARTS][16] = {
    { { "Black", 0x2A2A34 }, { "Dark brown", 0x4A2E20 }, { "Brown", 0x7A4A2A }, { "Light brown", 0xA97845 }, { "Blond", 0xE8C860 }, { "Platinum", 0xEEE4C0 }, { "White", 0xE8E8F0 }, { "Grey", 0x8A8E98 },
      { "Red", 0xB82828 }, { "Orange", 0xE07828 }, { "Pink", 0xF088B0 }, { "Purple", 0x7C48B0 }, { "Blue", 0x3458C0 }, { "Light blue", 0x60B8E0 }, { "Green", 0x3C9850 } },
    { { "Porcelain", 0xFCE6DA }, { "Fair", 0xF6D2B8 }, { "Peach", 0xEEBE98 }, { "Golden", 0xDCA878 }, { "Tan", 0xC48C5C }, { "Brown", 0x9C6840 }, { "Dark brown", 0x74482C }, { "Deep", 0x50301F } },
    { { "Red", 0xC83030 }, { "Orange", 0xE08030 }, { "Yellow", 0xE8C838 }, { "Green", 0x389048 }, { "Teal", 0x2C9890 }, { "Light blue", 0x58A8E0 }, { "Blue", 0x3050B8 }, { "Purple", 0x7840A8 }, { "Pink", 0xE878A8 },
      { "Brown", 0x805030 }, { "Black", 0x30303A }, { "Grey", 0x888C98 }, { "White", 0xE4E6EE } },
};

const char *host_tint(int part, int i, unsigned int *rgb)
{
    if (part < 0 || part >= HOST_TINT_PARTS || i < 0 || i >= 16 || tints[part][i].name == 0)
        return 0;
    if (rgb != 0)
        *rgb = tints[part][i].rgb;
    return tints[part][i].name;
}

int host_tint_count(int part)
{
    int n = 0;

    while (host_tint(part, n, 0) != 0)
        n++;
    return n;
}

/* What was kept as number + 1 when it is of this kind and can be worn, else the first one that everybody has. */
static int worn(int kept, int kind)
{
    const u8 *r = find(kept - 1);
    int i, n;

    if (r != 0 && r[1] == kind && rd32(r + 188) != 0)      /* he has worn it, so he had it before it got its price */
        host_style_give(r[0]);
    if (r != 0 && r[1] == kind && host_style_open(r[0]))
        return r[0];
    for (i = 0; (n = host_style_at(kind, i)) >= 0; i++)
        if (styles[n][2])
            return n;
    return 0;
}

int host_look_wig(const HostLook *look) { return look->colour >= HOST_STYLE_WIG ? look->colour - HOST_STYLE_WIG + HOST_STYLE_FIRST : 0; }

/* A look is seven cells from at on. */
static void look_read(int at, HostLook *out)
{
    out->made = (*host_style_cell(at) >> 8 & 1);
    out->full = worn(*host_style_cell(at + 1) >> 8, HOST_STYLE_FULL);
    out->head = worn(*host_style_cell(at + 2) >> 8, HOST_STYLE_HEAD);
    out->clothes = worn(*host_style_cell(at + 3) >> 8, HOST_STYLE_CLOTHES);
    out->colour = *host_style_cell(at + 4) >> 8;
    out->skin = *host_style_cell(at + 5) >> 8;
    out->dye = *host_style_cell(at + 6) >> 8;
    if (out->colour >= HOST_STYLE_WIG) {
        const u8 *r = find(host_look_wig(out));

        if (r == 0 || r[1] != HOST_STYLE_HAIR || !host_style_open(r[0]))
            out->colour = 0;
    } else if (out->colour >= HOST_STYLE_COLOURS + host_tint_count(HOST_TINT_HAIR))
        out->colour = 0;
    if (out->skin > host_tint_count(HOST_TINT_SKIN))
        out->skin = 0;
    if (out->dye > host_tint_count(HOST_TINT_CLOTHES))
        out->dye = 0;
}

void host_look_get(HostLook *out) { look_read(0, out); }

static void look_write(int at, const HostLook *look, int first)
{
    int kept[7], i;

    kept[0] = first;
    kept[1] = look->full + 1;
    kept[2] = look->head + 1;
    kept[3] = look->clothes + 1;
    kept[4] = look->colour;
    kept[5] = look->skin;
    kept[6] = look->dye;
    for (i = 0; i < 7; i++)
        *host_style_cell(at + i) = (u16)((*host_style_cell(at + i) & 255) | kept[i] << 8);
}

void host_look_set(const HostLook *look) { look_write(0, look, look->made); }

/* The first cell of one that is kept has 2 more, so that an empty one is told from it. */
void host_look_keep(int i, const HostLook *look) { look_write(7 * (i + 1), look, 2 + look->made); }

int host_look_kept(int i, HostLook *out)
{
    if (*host_style_cell(7 * (i + 1)) >> 8 < 2)
        return 0;
    look_read(7 * (i + 1), out);
    return 1;
}

int host_style_worn(int number)
{
    HostLook now;

    host_look_get(&now);
    return now.made ? number == now.head || number == now.clothes || (number != 0 && number == host_look_wig(&now)) : number == now.full;
}

void host_look_with(HostLook *out, int number)
{
    const u8 *r = find(number);

    host_look_get(out);
    if (r == 0)
        return;
    out->made = r[1] != HOST_STYLE_FULL;
    if (r[1] == HOST_STYLE_HAIR)
        out->colour = HOST_STYLE_WIG + number - HOST_STYLE_FIRST;
    else
        *(r[1] == HOST_STYLE_FULL ? &out->full : r[1] == HOST_STYLE_HEAD ? &out->head : &out->clothes) = number;
}

void host_look_pieces(const HostLook *look, int *head, int *body, int *colour)
{
    *head = host_style_model(look->head);
    *body = host_style_model(look->clothes);
    *colour = look->colour < HOST_STYLE_COLOURS ? look->colour : 0;  /* a tint is painted over the first one */
}

void host_style_pieces(int *head, int *body, int *colour)
{
    HostLook now;

    host_look_get(&now);
    host_look_pieces(&now, head, body, colour);
}

/* A GIM of one picture of 64 x 128 with 8888 pixels, as those of the characters of the player. */
#define PICTURE_BYTES (64 * 128 * 4)
static struct { u8 head[0x80]; u32 pixels[64 * 128]; } pictures[2] __attribute__((aligned(16)));
static int there_[2];
static u8 *head;

static void wr(int at, u32 v, int n) { for (; n > 0; n--, at++, v >>= 8) head[at] = (u8)v; }

unsigned int *host_style_canvas(int which) { return pictures[which].pixels; }

void host_style_drawn(int which, int there)
{
    u32 size = 0x80 + PICTURE_BYTES;

    head = pictures[which].head;
    memset(head, 0, sizeof pictures[which].head);
    memcpy(head, "MIG.00.1PSP", 11);
    wr(0x10, 2, 2); wr(0x14, size - 0x10, 4); wr(0x18, 0x10, 4); wr(0x1C, 0x10, 4);
    wr(0x20, 3, 2); wr(0x24, size - 0x20, 4); wr(0x28, 0x10, 4); wr(0x2C, 0x10, 4);
    wr(0x30, 4, 2); wr(0x34, size - 0x30, 4); wr(0x38, size - 0x30, 4); wr(0x3C, 0x10, 4);
    wr(0x40, 0x30, 2); wr(0x44, 3, 2); wr(0x48, 64, 2); wr(0x4A, 128, 2); wr(0x4C, 32, 2); wr(0x4E, 16, 2); wr(0x50, 1, 2); wr(0x52, 2, 2);
    wr(0x58, 0x30, 4); wr(0x5C, 0x40, 4); wr(0x60, PICTURE_BYTES + 0x40, 4); wr(0x6A, 1, 2); wr(0x6C, 1, 2); wr(0x6E, 1, 2); wr(0x70, 0x40, 4);
    there_[which] = there;
}

void host_style_fade(int which)
{
    int i;

    if (host_sharp_forget != 0)
        host_sharp_forget(pictures[which].pixels);
    for (i = 0; i < 64 * 128; i++) {
        u32 c = pictures[which].pixels[i], v = ((c & 255) * 77 + (c >> 8 & 255) * 150 + (c >> 16 & 255) * 29) >> 8;

        v = 70 + v * 5 / 8;                                          /* paler too, so that somebody in black is told from one in colours */
        pictures[which].pixels[i] = (c & 0xFF000000u) | v | v << 8 | v << 16;
    }
}

void *host_style_portrait(void) { return there_[0] ? (void *)&pictures[0] : 0; }
void *host_style_considered(void) { return there_[1] ? (void *)&pictures[1] : 0; }
