/* What the player wears, with the list of the game and with files the page makes: platform/pc/styles.c, and the part of the map that dresses him (include/host_style_field.h) with made-up sheets. */
#include "check.h"
#include "libc.h"
#include "host_events.h"
#include "host_styles.h"

/* made.h, by the runner: made, a file of the page (OWN), or one that is damaged */
#include "made.h"
static int at_;
char *getenv(const char *n) { return n[9] == 'S' ? "x" : 0; }
int open(const char *p, int mode, ...) { (void)p; (void)mode; at_ = 0; return 3; }
int read(int fd, void *out, unsigned long n) { int i; (void)fd; for (i = 0; i < (int)n && at_ < (int)sizeof made; i++) ((unsigned char *)out)[i] = made[at_++]; return i; }
int close(int fd) { return fd; }
int memcmp(const void *a, const void *b, unsigned long n) { const unsigned char *x = a, *y = b; for (; n; n--, x++, y++) if (*x != *y) return *x - *y; return 0; }
static int same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static int length(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void join(char *d, const char *s) { d += length(d); while ((*d++ = *s++) != 0) { } }
int sprintf(char *out, const char *format, ...) { __builtin_va_list a; (void)format; __builtin_va_start(a, format); out[0] = 0; join(out, __builtin_va_arg(a, const char *)); join(out, "/"); join(out, __builtin_va_arg(a, const char *)); __builtin_va_end(a); return 0; }

static unsigned short cells[HOST_STYLES_MAX];
unsigned short *host_style_cell(int n) { return &cells[n]; }
static int won[5], friendship, today = 301;
int host_event_value(int kind, int who)
{
    switch (kind) {
    case HOST_EVENT_IF_RANK_WON: return won[who];
    case HOST_EVENT_IF_FRIENDSHIP: return who == 2 ? friendship : 1;
    case HOST_EVENT_IF_STYLE: return host_style_open(who);
    case HOST_EVENT_IF_DATE: return today;
    case HOST_EVENT_IF_TIME: return 30;
    }
    return 0;
}
int host_card_number(int slot) { (void)slot; return 0; }
int host_condition_ok(const unsigned char *c) { return c[0] >= 1 && c[0] < HOST_EVENT_IF_KINDS; }
int host_conditions_hold(const unsigned char *c, int n, int any)
{
    int i;
    for (i = 0; i < n; i++, c += 12) {
        unsigned int v = (unsigned int)host_event_value(c[0], c[2] | c[3] << 8), low = c[4] | c[5] << 8, high = c[8] | c[9] << 8 | c[10] << 16 | (unsigned int)c[11] << 24;
        if (((v >= low && v <= high) != c[1]) == any) return any;
    }
    return !any;
}

/* ---- the map */
typedef struct FieldChr { int id; int tex[2]; } FieldChr;
typedef struct { const char *dir; const char **names; } FieldPoolDesc;
typedef struct { const char *name, *dir, *file; } FieldResEnt;
static const char *names[60];
static FieldPoolDesc field_pools[1] = { { "chr", names } };
static FieldResEnt field_res_gim[9] = { { (const char *)9, "x", "y" }, { (const char *)1, "sd", "heads" }, { (const char *)2, "sd", "bodies" }, { (const char *)3, "sd", "blue" }, { (const char *)4, "sd", "girls" } };
int field_chr_cells[4][7][2], field_chr_sprite_cells[5][7][2];
signed char field_chr_sprite_dy[3][5][7] = { { { 2 } }, { { -3 } } };
static char asked[200];
int fld_chr_index(int id) { return id - 1; }
int st_id_to_deck(int id) { return id - 2; }
int st_chr_model(int chr) { return chr + 10; }
int ehfile_get_size(int dir, const char *name) { (void)dir; join(asked, name); join(asked, " "); return name[length(name) - 1] == 'e' && name[0] == 'c' ? -1 : 0x21000; }
static void w(unsigned char *p, int at, unsigned int v, int n) { for (; n; n--, at++, v >>= 8) p[at] = (unsigned char)v; }
/* 512 x 256 with two palettes: the colour tells the sheet, the palette and the column of 51 pixels */
int ehfile_read_file_alias(int dir, const char *name, void *buf, int size)
{
    unsigned char *d = buf;
    int i, mark = name[length(name) - 1];
    (void)dir;
    memset(d, 0, size);
    memcpy(d, "MIG.00.1PSP", 11);
    w(d, 0x10, 2, 2); w(d, 0x14, 1, 4); w(d, 0x20, 3, 2); w(d, 0x24, 1, 4);
    w(d, 0x30, 5, 2); w(d, 0x34, 0x10 + 0x40 + 2048, 4);
    w(d, 0x44, 3, 2); w(d, 0x48, 256, 2); w(d, 0x4A, 1, 2); w(d, 0x4C, 32, 2); w(d, 0x58, 0x30, 4); w(d, 0x5C, 0x40, 4); w(d, 0x6A, 2, 2); w(d, 0x6C, 3, 2); w(d, 0x6E, 1, 2); w(d, 0x70, 0x40, 4); w(d, 0x74, 0x440, 4);
    for (i = 0; i < 512; i++) w(d, 0x80 + 4 * i, i % 256 == 0 ? 0 : 0xFF000000u | (unsigned int)mark << 16 | (unsigned int)(i / 256) << 8 | (unsigned int)(i % 256), 4);
    /* index 1 is skin in both palettes, 2 is hair: dark, then blond; 3 is the same grey; the clothes: 1 is a hand, 2 and 3 two shades of a colour */
    if (mark == 's' || mark == 'e' || mark == 'g')
        for (i = 0; i < 2; i++) {
            w(d, 0x80 + 1024 * i + 4, 0xFFB0D0F8u, 4);
            w(d, 0x80 + 1024 * i + 8, i ? 0xFF3CC8F0u : 0xFF202830u, 4);
            w(d, 0x80 + 1024 * i + 12, name[3] == 'h' ? 0xFF808080u : 0xFF64A0u | 0xFF000000u, 4);
        }
    i = 0x80 + 2048;
    w(d, i, 4, 2); w(d, i + 4, 0x10 + 0x40 + 512 * 256, 4);
    w(d, i + 0x14, 5, 2); w(d, i + 0x18, 512, 2); w(d, i + 0x1A, 256, 2); w(d, i + 0x1C, 8, 2); w(d, i + 0x28, 0x30, 4); w(d, i + 0x2C, 0x40, 4); w(d, i + 0x3E, 1, 2); w(d, i + 0x40, 0x40, 4);
    i += 0x50;
    { int x, y; for (y = 0; y < 256; y++) for (x = 0; x < 512; x++) d[i + 512 * y + x] = (unsigned char)(1 + x / 51 + 16 * (y / 50)); }
    return size;
}
#include "host_looks.h"
/* 61 a head (four cells), 62 clothes (7 x 4), 63 hair (four cells): one colour each, whose green tells the row and whose blue the step */
static unsigned int drawn_[3][32 + 512 * 512];
void *host_look_sheet(int kind, int number)
{
    unsigned int *d = drawn_[number - 61] + 32;
    int x, y, low = number == 62 ? 50 : number == 63 ? 4 : 10, high = number == 62 ? 84 : number == 63 ? 12 : 50;

    if (kind != HOST_LOOK_STYLE || number < 61 || number > 63)
        return 0;
    for (y = 0; y < 4 * 84; y++)
        for (x = 0; x < 7 * 51; x++)
            d[512 * y + x] = y % 84 >= low && y % 84 < high && (number == 62 || x < 51) ? 0xFF000000u | (unsigned int)(x / 51) << 16 | (unsigned int)(y / 84) << 8 | (unsigned int)number : 0;
    return drawn_[number - 61];
}
int host_look_still(int kind, int number) { (void)kind; return number != 62; }
void host_gim_head(unsigned char *gim, int side) { gim[0] = (unsigned char)(side >> 8); }
#include "host_sharp.h"
/* the same pieces twice as large, and what has been handed over */
static unsigned int twice[3][714 * 672], room_[1071 * 1008];
static int lent, sharp_line;
static const unsigned int *sharp_sheet, *sharp_face;
unsigned int *host_sharp_read(int kind, int number, int face, int *w, int *h, int *times)
{
    const unsigned int *d = (const unsigned int *)host_look_sheet(kind, number) + 32;
    int i;

    (void)face;
    *w = 714; *h = 672; *times = 2;
    for (i = 0; i < 714 * 672; i++) twice[number - 61][i] = d[i / 714 / 2 * 512 + i % 714 / 2];
    lent++;
    return twice[number - 61];
}
void *host_sharp_room(int bytes) { return bytes == (int)sizeof room_ ? room_ : 0; }
void host_sharp_give(void *room) { if (room != 0) lent--; }
void host_sharp_dots(const void *small, int w, int h, int part_w, int part_h, int times, const unsigned int *dots, int line) { (void)small; (void)h; if (times != 3) return; if (w == 512 && part_w == 357 && part_h == 336) { sharp_sheet = dots; sharp_line = line; } else if (w == 64 && part_w == 51 && line == 153) sharp_face = dots; }
void host_sharp_forget(const void *small) { (void)small; }
void host_sharp_look(const void *small, int w, int h, int part_w, int part_h, int kind, int number, int face) { (void)small; (void)w; (void)h; (void)part_w; (void)part_h; (void)kind; (void)number; (void)face; }
#include "host_style_field.h"
/* Each dot of the large look is the one of the small look at the same place. */
static int same_large(void)
{
    const unsigned int *low = (const unsigned int *)(const void *)(style_mixed + 0x80);
    int x, y;

    for (y = 0; y < 1008; y++) for (x = 0; x < 1071; x++) if (sharp_sheet[y * sharp_line + x] != low[y / 3 * 512 + x / 3]) return 0;
    return 1;
}

#ifndef OWN

void suite(void)
{
    HostLook look;
    FieldChr c = { 1, { 0, 0 } };
    int i, head, body, colour;
    unsigned int *p = host_style_canvas(0);

    test_case("the list of the game, because the file is damaged");
    for (i = 0; i < 60; i++) names[i] = i == 20 ? "gone" : "m";
    CHECK(host_style_count(HOST_STYLE_FULL) == 39 && host_style_count(HOST_STYLE_HEAD) == 10 && host_style_count(HOST_STYLE_CLOTHES) == 4 && host_style_at(HOST_STYLE_HEAD, 10) == -1);
    host_look_get(&look);
    CHECK(!look.made && look.full == 0 && look.head == 41 && look.clothes == 51 && look.colour == 0);
    CHECK(style_dress(&c) == 0 && host_style_portrait() == 0);
    won[2] = 9; won[3] = 50; friendship = 8; host_styles_check();
    CHECK(!host_style_open(52) && !host_style_open(53) && !host_style_open(2) && host_style_hint(52)[0] == '1' && host_style_hint(51) == 0);
    won[2] = 10; friendship = 9; host_styles_check();      /* the blue one needs the yellow one, in the same moment */
    CHECK(host_style_open(52) && host_style_open(53) && host_style_open(54) && host_style_open(2) && !host_style_open(3));
    won[2] = 0; friendship = 1; host_styles_check();
    CHECK(host_style_open(53) && host_style_open(2));      /* it stays */
    /* the shop: two heads are free, the others cost 1000 DP */
    CHECK(host_style_open(41) && host_style_open(46) && !host_style_open(48) && host_style_ready(48) && host_style_price(48) == 1000 && !host_style_sold(41) && !host_style_sold(52) && !host_style_on_sale(48));
    CHECK(host_style_consider(0) && host_style_considered() != 0 && host_style_portrait() == 0);       /* himself as the game has him */
    CHECK(!host_style_consider(13) && host_style_considered() == 0);       /* a file that is not there */
    CHECK(host_style_consider(48) && host_style_considered() != 0 && host_style_portrait() == 0 && host_style_canvas(1)[20 * 64 + 25] == (0xFF000000u | 's' << 16 | (1 + 5 + 32)) && p[20 * 64 + 25] == 0);
    host_style_fade(1); { unsigned int v = host_style_canvas(1)[20 * 64 + 25]; CHECK(v >> 24 == 255 && (v & 255) == (v >> 8 & 255) && (v & 255) == (v >> 16 & 255)); }
    CHECK(!host_style_open(48));       /* only looked at */
    host_style_give(48); CHECK(host_style_open(48) && !host_style_ready(48) && host_style_sold(48) && !host_style_open(49));
    cells[2] = (unsigned short)(51 << 8 | (cells[2] & 255)); host_look_get(&look); CHECK(look.head == 50 && host_style_open(50));       /* worn since before it had a price: he keeps it */
    look.made = 1; look.head = 48; look.clothes = 52; look.colour = 1; host_look_set(&look);
    CHECK(host_style_open(0) && host_style_open(41) && !host_style_open(3));      /* what he wears lies beside that */
    host_look_get(&look); CHECK(look.made && look.head == 48 && look.clothes == 52 && look.colour == 1 && host_style_worn(52) && !host_style_worn(0));
    host_style_pieces(&head, &body, &colour); CHECK(head == 7 && body == 1 && colour == 1);
    asked[0] = 0;
    CHECK(style_dress(&c) && c.id == HOST_STYLE_SPRITE && c.tex[0] == (int)style_sheets[0] && c.tex[1] == (int)style_sheets[1] && same(asked, "sd/heads sd/bodies "));
    CHECK(host_style_portrait() != 0);
    /* head 7 is the third of the girls: column 5 on, the third row, in the second colour; the clothes below it in theirs */
    CHECK(p[20 * 64 + 25] == (0xFF000100u | 's' << 16 | (1 + 5 + 32)) && p[70 * 64 + 25] == (0xFF000100u | 's' << 16 | (1 + 16)) && p[90 * 64 + 25] == 0 && p[20 * 64 + 55] == 0);
    look.clothes = 53; host_look_set(&look); asked[0] = 0; CHECK(style_dress(&c) && same(asked, "sd/blue ") && p[48 * 64 + 5] != 0 && p[3 * 64 + 5] != 0 && p[2 * 64 + 5] == 0);
    look.made = 0; look.full = 2; host_look_set(&look); asked[0] = 0;
    CHECK(style_dress(&c) && c.id == 10 && c.tex[0] == c.tex[1] && same(asked, "chr/m ") && p[83 * 64 + 50] == (0xFF000000u | 'm' << 16 | 17) && p[84 * 64 + 5] == 0);
    /* three looks that he keeps, beside what he wears */
    { HostLook a, b;
      CHECK(!host_look_kept(0, &b) && !host_look_kept(2, &b));
      a.made = 1; a.full = 0; a.head = 48; a.clothes = 53; a.colour = 3; a.skin = 2; a.dye = 1; host_look_keep(2, &a);
      CHECK(host_look_kept(2, &b) && b.made && b.head == 48 && b.clothes == 53 && b.colour == 3 && b.skin == 2 && b.dye == 1 && !host_look_kept(1, &b));
      a.made = 0; a.full = 2; host_look_keep(0, &a); CHECK(host_look_kept(0, &b) && !b.made && b.full == 2);
      host_look_get(&b); CHECK(!b.made && b.full == 2 && b.head == 48 && host_style_open(2) && !host_style_open(7)); }
    test_case("other colours");
    for (i = 0; i < 99; i++) if (host_tint(HOST_TINT_SKIN, i, 0) == 0) break;
    CHECK(i == host_tint_count(HOST_TINT_SKIN) && i == 8 && host_tint_count(HOST_TINT_HAIR) == 15 && host_tint_count(HOST_TINT_CLOTHES) == 13 && host_tint(3, 0, 0) == 0);
    look.made = 1; look.head = 41; look.clothes = 51; look.colour = HOST_STYLE_COLOURS + 12; look.skin = 8; look.dye = 4; host_look_set(&look);
    host_look_get(&look); CHECK(look.colour == 22 && look.skin == 8 && look.dye == 4);
    field_chr_sprite_cells[0][0][0] = 0;
    /* his picture is the first column: skin; the second one is hair, looked at in the sheet */
    { static StyleSheet s; unsigned int was[4], now_[4], body_[4];
      look.colour = look.skin = look.dye = 0; host_look_set(&look); CHECK(style_dress(&c)); style_open(&s, style_sheets[0], 0); for (i = 0; i < 4; i++) was[i] = s.palette[i];
      look.skin = 8; host_look_set(&look); CHECK(style_dress(&c)); style_open(&s, style_sheets[0], 0);
      CHECK(s.palette[1] != was[1] && (s.palette[1] & 255) < 0x60 && s.palette[2] == was[2] && s.palette[3] == was[3]);
      CHECK((p[20 * 64 + 25] & 0xFFFFFF) == (s.palette[1] & 0xFFFFFF));
      style_open(&s, style_sheets[1], 0); CHECK((s.palette[1] & 255) < 0x60);
      look.skin = 0; look.colour = HOST_STYLE_COLOURS + 12; host_look_set(&look); CHECK(style_dress(&c)); style_open(&s, style_sheets[0], 0); for (i = 0; i < 4; i++) now_[i] = s.palette[i];
      CHECK(now_[1] == was[1] && now_[3] == was[3] && (now_[2] >> 16 & 255) > 0xB0 && (now_[2] & 255) < 0x60);      /* blue, and as light as the blond one allows */
      host_style_pieces(&head, &body, &colour); CHECK(colour == 0);
      look.skin = 8; look.dye = 4; host_look_set(&look); CHECK(style_dress(&c)); style_open(&s, style_sheets[0], 0); CHECK(s.palette[2] == now_[2] && s.palette[1] != was[1]);
      style_open(&s, style_sheets[1], 0); for (i = 0; i < 4; i++) body_[i] = s.palette[i];
      CHECK((body_[3] >> 8 & 255) > (body_[3] & 255) && (body_[3] >> 8 & 255) > (body_[3] >> 16 & 255) && style_light(body_[2]) < style_light(body_[3]));      /* green, and the dark shade is the dark one */
      look.colour = look.skin = look.dye = 0; host_look_set(&look); CHECK(style_dress(&c)); style_open(&s, style_sheets[0], 0); for (i = 0; i < 4; i++) CHECK(s.palette[i] == was[i]); }
    look.made = 0;
    look.full = 3; host_look_set(&look); host_look_get(&look); CHECK(look.full == 0);      /* locked: the original */
    cells[13] |= 1; look.full = 13; host_look_set(&look); CHECK(style_dress(&c) == 0 && host_style_portrait() == 0);      /* a file that is not there */
}
#else
void suite(void)
{
    test_case("a file of the page");
    CHECK(host_style_count(0) == 40 && host_style_model(60) == HOST_STYLE_DRAWN + 60 && host_style_open(60) && host_style_name(60)[0] == 'C' && host_style_count(1) == 11 && host_style_count(2) == 5 && host_style_name(52)[0] == 'S' && host_style_open(2) && !host_style_open(52));
    won[2] = 3; host_styles_check(); CHECK(host_style_open(52) && !host_style_open(53));
    /* 53: needs the yellow one and costs 500, on the sale days 200; 42 is sold only on some days; 43 needs an event that is not there */
    CHECK(host_style_sold(53) && !host_style_ready(53) && host_style_price(53) == 500 && !host_style_on_sale(53) && !host_style_sold(42) && !host_style_ready(42) && !host_style_ready(43) && host_style_sold(43));
    host_style_give(99); CHECK(host_style_open(53) == 0 && host_style_say(HOST_STYLE_SAY_POOR)[0] == 'N' && host_style_say(HOST_STYLE_SAY_POOR)[1] == 'o' && host_style_say(HOST_STYLE_SAY_ENTER)[0] == 'T');
    won[3] = 20; host_styles_check(); CHECK(host_style_ready(53) && !host_style_open(53));
    today = 824; CHECK(host_style_on_sale(53) && host_style_price(53) == 200 && host_style_usual_price(53) == 500 && host_style_ready(42) && host_style_on_sale(42) && host_style_price(42) == 1000 && !host_style_ready(43));
    today = 827; CHECK(host_style_price(53) == 500 && !host_style_sold(42));
    host_style_give(53); host_style_give(42); CHECK(host_style_open(53) && host_style_open(42) && !host_style_ready(53));
    test_case("pieces of the author");
    { HostLook look;
      FieldChr c = { 1, { 0, 0 } };
      unsigned int *p = host_style_canvas(0), *q = (unsigned int *)(void *)(style_mixed + 0x80), v;
#define DOT(row, step, x, y) q[((row) * 84 + (y)) * 512 + (step) * 51 + (x)]
      CHECK(host_style_count(HOST_STYLE_HEAD) == 11 && host_style_count(HOST_STYLE_CLOTHES) == 5 && host_style_count(HOST_STYLE_HAIR) == 1 && host_style_at(HOST_STYLE_HAIR, 0) == 63 && host_style_open(61) && !host_style_open(63));
      field_chr_sprite_cells[0][0][0] = field_chr_sprite_cells[1][4][0] = 51; field_chr_sprite_dy[0][0][0] = 2; field_chr_sprite_dy[0][0][3] = 5; field_chr_sprite_dy[0][1][4] = -1;
      host_look_get(&look); look.made = 1; look.head = 61; look.clothes = 51; host_look_set(&look); asked[0] = 0;
      CHECK(style_dress(&c) && c.id == HOST_STYLE_OWN && c.tex[0] == (int)style_mixed && style_mixed[0] == 2 && same(asked, "sd/bodies "));      /* the heads of the game are not read */
      CHECK(same_large() && sharp_face[30 * 3 * 153 + 25 * 3] == p[30 * 64 + 25] && lent == 0);      /* and the same three times as large, for the map and for his portrait */
      CHECK((DOT(0, 0, 25, 30) & 0xFFFFFF) == 61 && DOT(0, 0, 25, 9) == 0 && DOT(0, 0, 25, 60) != 0 && DOT(0, 0, 25, 22) != DOT(0, 0, 25, 60) && (DOT(2, 5, 25, 30) & 0xFFFFFF) == (61 | 2 << 8));
      CHECK((DOT(0, 3, 25, 7) & 0xFFFFFF) == 61 && DOT(0, 3, 25, 6) == 0);      /* in this step the heads of the game are 3 higher */
      CHECK(p[30 * 64 + 25] == DOT(0, 0, 25, 30) && p[60 * 64 + 25] == DOT(0, 0, 25, 60) && host_style_portrait() != 0);
      look.head = 41; look.clothes = 62; host_look_set(&look); asked[0] = 0; CHECK(style_dress(&c) && same_large() && c.id == HOST_STYLE_OWN && same(asked, "sd/heads "));
      CHECK((DOT(3, 6, 25, 70) & 0xFFFFFF) == (62 | 3 << 8 | 6 << 16) && (v = DOT(0, 0, 25, 30)) != 0 && (v & 255) != 62);
      /* hair of his own: locked, then a present; that of the head is gone, and what lies under it is seen */
      look.colour = HOST_STYLE_WIG + 3; host_look_set(&look); host_look_get(&look); EQUAL(look.colour, 0);
      host_style_give(63); host_look_with(&look, 63); EQUAL(look.colour, HOST_STYLE_WIG + 3); host_look_set(&look); host_look_get(&look); CHECK(host_look_wig(&look) == 63 && host_style_worn(63) && !host_style_worn(61));
      CHECK(style_dress(&c) && same_large() && (DOT(0, 0, 25, 8) & 0xFFFFFF) == 63);
      { static StyleSheet s; style_open(&s, style_sheets[0], 0); CHECK(s.palette[2] >> 24 == 0 && s.palette[1] >> 24 == 255); }
      look.colour = 0; host_look_set(&look); CHECK(style_dress(&c)); { static StyleSheet s; style_open(&s, style_sheets[0], 0); CHECK(s.palette[2] >> 24 == 255); }
      look.head = 41; look.clothes = 51; host_look_set(&look); CHECK(style_dress(&c) && c.id == HOST_STYLE_SPRITE); }
}
#endif
