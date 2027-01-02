/* Characters made by the player (optional): reads the file named by $TAGFORCE_CHARACTERS.

   The page makes the file (platform/web/ui/lib/characters.js), but nothing in it is trusted: a wrong file adds nobody, a wrong character is left out alone.
   Little endian: "TFCH", version, number of characters (u32), then RECORD_BYTES for each:
     0 number (one of the free ones), 1 page, 2 rank, 3 the character of the game it borrows from (u8), 4 flags: 1 known from the start, 2 a change to a character of the
       game (0 and 3 are both his number, 1 and 2 are not looked at, and an empty name keeps his), 5 lines of the timetable, 6 parts of the story he is in (a bit each), 7 zero (u8),
     8 name (32 u16, ended by 0), 72 place of the picture (u32, 0 none), 76 his first day: month, day, 78 his last one: month, day (u8; month 1 is May, 8 December), 80 the timetable: PLACE_BYTES each, in the order of the day:
       0 from (quarter of an hour, 1..73), 1 days: 1 Monday to Saturday, 2 Sunday, 2 room (0: nowhere), 3 direction + 16 * how far he walks around, 4 x, 5 z, 6 zero (u16).
     and at the end: how many phrases (u16), zero (u16), the place of their list (u32): PHRASE_BYTES each: 0 moment (HOST_SAYS_*), 1 the line of the timetable they are for, 255 for
     all, 2 lowest and 3 highest friendship, 0 for all, 4 room, 0 for all, 5 parts of the story, a bit each, 0 for all, 6 first day: month, day, 8 last day, 0 for all,
     10 the number of an event + 1, 0 for none, 11 what it has to have left: bits of HOST_EVENT_*, or with 128 what it must not have left (u8),
     12 place of the text (u32): UTF-16, ended by 0, 16 the number of something the player wears (host_styles.h) + 1, 0 for none, 17 his expression, as
     host_look_face, 0 for that of the script (u8), 18 zero.
     After it: 8 place of the big figure, 12 place of the text of his page (u32, 0 none), 16 what he thinks of each sandwich, 1 to 50: 0 his favourite to 6 he hates it (u8), 2 zero.
   A picture is a GIM with 8888 pixels, at a multiple of 16: the small one 64x128, the big one 256x256. */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "host_characters.h"
#include "host_events.h"
#include "host_looks.h"
#include "host_sharp.h"

char *getenv(const char *);        /* not <stdlib.h>: see cards.c */

#define VERSION 4
#define HEADER_BYTES 12
#define PLACE_BYTES 8
#define PLACES_AT 80
#define SAYS_AT (PLACES_AT + HOST_CHARACTER_PLACES * PLACE_BYTES)
#define PHRASE_BYTES 20
#define MORE_AT (SAYS_AT + 8)
#define TASTES 7
#define SANDWICHES 50
#define PROFILE_MAX 1000
#define RECORD_BYTES (MORE_AT + 8 + SANDWICHES + 2)
#define PHRASES_MAX 1000
#define PHRASE_MAX 240                 /* the game works on 256 letters of a text, with the names it puts in */
#define TEXT_BYTES (2 * 1024 * 1024)
#define PICTURE_BYTES (0x80 + 64 * 128 * 4)
#define FIGURE_BYTES (0x80 + 256 * 256 * 4)
#define FILE_MAX_BYTES (HEADER_BYTES + 16 + HOST_CHARACTERS_MAX * (RECORD_BYTES + PICTURE_BYTES + FIGURE_BYTES) + TEXT_BYTES)

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

static u8 file[FILE_MAX_BYTES + 1] __attribute__((aligned(16)));
static u16 names[HOST_CHARACTERS_MAX][32];
static const u8 *record_of[256];   /* by number */
static int tried;

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static u16 rd16(const u8 *p) { return (u16)(p[0] | p[1] << 8); }

/* The numbers of charmap_table (src/BOOT/wstr.c) that have a face and no rank: no list, room or duel of the game has them. */
#define CHANGE 2                       /* flag */

static int free_number(int id)
{
    return (id >= 47 && id <= 49) || (id >= 89 && id <= 101) || id == 108 || id == 116 || id == 122 || id == 124 || id == 128 || id == 130 || (id >= 132 && id <= 135);
}

/* The students and teachers of the third page: made of a head and a body, so any of them can stand in. */
static int can_lend(int id) { return id >= 41 && id <= 136 && !free_number(id); }

static int picture_ok(u32 at, u32 size, int w, int h)
{
    const u8 *g = file + at;
    const u32 bytes = 0x80 + (u32)(w * h * 4);

    return at >= HEADER_BYTES && (at & 15) == 0 && at <= size && size - at >= bytes && memcmp(g, "MIG.00.1PSP", 11) == 0
        && rd32(g + 0x10) == 2 && rd32(g + 0x14) == bytes - 0x10 && rd32(g + 0x18) == 0x10 && rd16(g + 0x20) == 3 && rd32(g + 0x24) == bytes - 0x20 && rd32(g + 0x28) == 0x10
        && rd16(g + 0x30) == 4 && rd32(g + 0x34) == bytes - 0x30 && rd16(g + 0x40) == 0x30 && rd16(g + 0x44) == 3 && rd16(g + 0x46) == 0 && rd16(g + 0x48) == w
        && rd16(g + 0x4A) == h && rd16(g + 0x4C) == 32 && rd32(g + 0x58) == 0x30 && rd32(g + 0x5C) == 0x40 && rd32(g + 0x60) == bytes - 0x40 && rd32(g + 0x70) == 0x40;
}

/* A text at a place of the file: 1 to most letters. */
static int text_ok(u32 text, u32 size, int most)
{
    int k;

    if (text < HEADER_BYTES || text & 1)
        return 0;
    for (k = 0; k <= most; k++, text += 2) {
        if (text > size || size - text < 2)
            return 0;
        if (rd16(file + text) == 0)
            return k > 0;
    }
    return 0;
}

static int phrases_ok(const u8 *r, u32 size)
{
    u32 n = rd16(r + SAYS_AT), at = rd32(r + SAYS_AT + 4), i;

    if (n == 0)
        return 1;
    if (n > PHRASES_MAX || at < HEADER_BYTES || at > size || size - at < PHRASE_BYTES * n)
        return 0;
    for (i = 0; i < n; i++, at += PHRASE_BYTES) {
        if (file[at] >= HOST_SAYS || (file[at + 1] != 255 && file[at + 1] >= r[5]) || file[at + 2] > file[at + 3] || file[at + 5] > 7 || !text_ok(rd32(file + at + 12), size, PHRASE_MAX))
            return 0;
    }
    return 1;
}

/* Why r is no character, 0 when it is one. */
static const char *check(const u8 *r, u32 size)
{
    int i, n;

    int change = r[4] & CHANGE;

    if (change ? r[0] < 2 || r[0] > 151 || free_number(r[0]) || r[3] != r[0] : !free_number(r[0]))
        return change ? "it changes nobody of the game" : "its number belongs to the game";
    if (record_of[r[0]] != 0)
        return "its number is there twice";
    if (!change && (r[1] < 1 || r[1] > 3))
        return "a page this version does not have";
    if (!change && (r[2] < 1 || r[2] > 6 || r[2] == 5 || !can_lend(r[3])))
        return "wrong values";
    for (n = 0; n < HOST_CHARACTER_NAME_MAX + 1 && rd16(r + 8 + 2 * n) != 0; n++)
        if (rd16(r + 8 + 2 * n) < 32)
            return "wrong name";
    if (n < !change || n > HOST_CHARACTER_NAME_MAX)
        return "wrong name";
    if (rd32(r + 72) != 0 && !picture_ok(rd32(r + 72), size, 64, 128))
        return "wrong picture";
    if (rd32(r + MORE_AT) != 0 && !picture_ok(rd32(r + MORE_AT), size, 256, 256))
        return "wrong figure";
    if (rd32(r + MORE_AT + 4) != 0 && !text_ok(rd32(r + MORE_AT + 4), size, PROFILE_MAX))
        return "wrong profile";
    for (i = 0; i < SANDWICHES; i++)
        if (r[MORE_AT + 8 + i] >= TASTES)
            return "wrong sandwiches";
    if (r[6] < 1 || r[6] > 7 || r[76] < 1 || r[76] > 8 || r[78] < 1 || r[78] > 8 || r[77] < 1 || r[77] > 31 || r[79] < 1 || r[79] > 31 || r[76] * 100 + r[77] > r[78] * 100 + r[79])
        return "wrong days";
    if (r[5] > HOST_CHARACTER_PLACES)
        return "wrong timetable";
    for (i = 0; i < r[5]; i++) {
        const u8 *p = r + PLACES_AT + i * PLACE_BYTES;

        if (p[0] < 1 || p[0] > 73 || p[1] < 1 || p[1] > 3 || (p[3] & 15) > 7 || p[3] >> 4 > 8 || (i > 0 && p[0] < p[-PLACE_BYTES]))
            return "wrong timetable";
    }
    if (!phrases_ok(r, size))
        return "wrong phrases";
    return 0;
}

static void load(void)
{
    const char *path = getenv("TAGFORCE_CHARACTERS"), *why = 0;
    int fd, got, size = 0;
    u32 i, k;

    tried = 1;
    if (path == 0 || *path == 0 || (fd = open(path, O_RDONLY)) < 0)
        return;
    while (size <= FILE_MAX_BYTES && (got = (int)read(fd, file + size, (size_t)(FILE_MAX_BYTES + 1 - size))) > 0)
        size += got;
    close(fd);
    if (size == 0)
        return;
    if (size < HEADER_BYTES || size > FILE_MAX_BYTES || memcmp(file, "TFCH", 4) != 0)
        why = "not a file of characters";
    else if (rd32(file + 4) != VERSION)
        why = "made for another version";
    else if (rd32(file + 8) > HOST_CHARACTERS_MAX || (u32)size < HEADER_BYTES + rd32(file + 8) * RECORD_BYTES)
        why = "wrong size";
    if (why != 0) {
        fprintf(stderr, "characters: %s: %s, nobody added\n", path, why);
        return;
    }
    for (i = 0; i < rd32(file + 8); i++) {
        const u8 *r = file + HEADER_BYTES + i * RECORD_BYTES;

        why = check(r, (u32)size);
        if (why != 0) {
            fprintf(stderr, "characters: number %d: %s, left out\n", r[0], why);
            continue;
        }
        for (k = 0; k < 32; k++)
            names[i][k] = k < HOST_CHARACTER_NAME_MAX ? rd16(r + 8 + 2 * k) : 0;
        record_of[r[0]] = r;
    }
}

static const u8 *find(int id)
{
    if (!tried)
        load();
    return id > 0 && id < 256 ? record_of[id] : 0;
}

/* One of his own, not a change. */
static const u8 *own(int id) { const u8 *r = find(id); return r != 0 && !(r[4] & CHANGE) ? r : 0; }

int host_character(int id) { return own(id) != 0; }
int host_character_changed(int id) { return find(id) != 0 && own(id) == 0; }
int host_character_base(int id) { const u8 *r = own(id); return r != 0 ? r[3] : id; }
int host_character_rank(int id) { const u8 *r = own(id); return r != 0 ? r[2] : 0; }
int host_character_page(int id) { const u8 *r = own(id); return r != 0 ? r[1] : 0; }
int host_character_friend(int id) { return host_character_page(id) == 1; }
int host_character_open(int id) { const u8 *r = own(id); return r != 0 && (r[4] & 1); }

unsigned short *host_character_name(int id)
{
    const u8 *r = find(id);

    return r != 0 && rd16(r + 8) != 0 ? names[(r - file - HEADER_BYTES) / RECORD_BYTES] : 0;
}

/* A picture of this file, and word of the large one that looks.bin has of it. */
static void *with_large(u8 *gim, int w, int h, int kind, int id)
{
    if (host_sharp_look != 0)
        host_sharp_look(gim + 0x80, w, h, w, h, kind, id, 0);
    return gim;
}

void *host_character_portrait(int id)
{
    const u8 *r = find(id);

    return r != 0 && rd32(r + 72) != 0 ? with_large(file + rd32(r + 72), 64, 128, HOST_LOOK_PORTRAIT, id) : 0;
}

int host_character_taste(int id, int sandwich)
{
    const u8 *r = own(id);

    return r != 0 && sandwich >= 1 && sandwich <= SANDWICHES ? r[MORE_AT + 8 + sandwich - 1] : 0;
}

int host_character_likes(int id, int sandwich)
{
    static const short points[TASTES] = { 1000, 500, 250, 100, 50, -50, -500 };     /* the first five as in the game's own scripts */

    return host_character_friend(id) && sandwich >= 1 && sandwich <= SANDWICHES ? points[host_character_taste(id, sandwich)] : 0;
}

void *host_character_figure(int id)
{
    const u8 *r = find(id);

    return r != 0 && rd32(r + MORE_AT) != 0 ? with_large(file + rd32(r + MORE_AT), 256, 256, HOST_LOOK_FIGURE, id) : 0;
}

unsigned short *host_character_profile(int id)
{
    const u8 *r = find(id);

    return r != 0 && rd32(r + MORE_AT + 4) != 0 ? (unsigned short *)(void *)(file + rd32(r + MORE_AT + 4)) : 0;
}

/* The line of the timetable that holds, -1 for none. */
static int line_now(const u8 *r, const HostWhen *when)
{
    int i, at = -1, date = when->month * 100 + when->day;

    if (when->part < 1 || when->part > 3 || !(r[6] >> (when->part - 1) & 1) || date < r[76] * 100 + r[77] || date > r[78] * 100 + r[79])
        return -1;
    for (i = 0; i < r[5]; i++) {
        const u8 *p = r + PLACES_AT + i * PLACE_BYTES;

        if (p[0] <= when->slot && (p[1] & (when->sunday ? 2 : 1)))
            at = i;
    }
    return at;
}

int host_character_place(int id, const HostWhen *when, HostPlace *out)
{
    const u8 *r = find(id), *at = 0;
    int line;

    if (r == 0)
        return 0;
    memset(out, 0, sizeof *out);
    line = line_now(r, when);
    if (line >= 0)
        at = r + PLACES_AT + line * PLACE_BYTES;
    if (at != 0 && at[2] != 0) {
        out->room = at[2];
        out->dir = (at[3] & 15) | 1;             /* the people of the map have pictures for the four odd directions only */
        out->walk = at[3] >> 4;
        out->x = at[4];
        out->z = at[5];
    }
    return own(id) != 0 || out->room != 0;
}

/* How well a phrase fits now: 0 not at all. The place counts more than the friendship, and that more than the days. */
static int fits(const u8 *p, int line, int room, const HostWhen *when)
{
    int date = when->month * 100 + when->day, points = 1;

    if (p[1] != 255) {
        if (p[1] != line)
            return 0;
        points += 8;
    }
    if (p[4] != 0) {
        if (p[4] != room)
            return 0;
        points += 4;
    }
    if (p[3] != 0) {
        if (when->friendship < p[2] || when->friendship > p[3])
            return 0;
        points += 2;
    }
    if (p[5] != 0 && (when->part < 1 || when->part > 3 || !(p[5] >> (when->part - 1) & 1)))
        return 0;
    if (p[6] != 0 && (date < p[6] * 100 + p[7] || date > p[8] * 100 + p[9]))
        return 0;
    if (p[10] != 0) {
        int was = host_event_value(HOST_EVENT_IF_EVENT, p[10] - 1), need = p[11] & 127;

        if ((need >= HOST_EVENT_ANSWER ? was / HOST_EVENT_ANSWER == need / HOST_EVENT_ANSWER : (was & need) != 0) == (p[11] >> 7))
            return 0;
        points += 16;                              /* what has happened counts more than where it is */
    }
    if (p[16] != 0) {
        if (!host_event_value(HOST_EVENT_IF_WORN, p[16] - 1))
            return 0;
        points += 16;                              /* and so does how he looks */
    }
    return points + (p[5] != 0 || p[6] != 0);
}

static int said_face;

unsigned short *host_character_says(int id, int moment, const HostWhen *when, unsigned int which)
{
    const u8 *r = find(id), *list, *p;
    int n, i, k, line, room, best = 0, found = 0, now;

    said_face = 0;
    if (r == 0 || (n = rd16(r + SAYS_AT)) == 0)
        return 0;
    list = file + rd32(r + SAYS_AT + 4);
    line = line_now(r, when);
    room = line >= 0 ? r[PLACES_AT + line * PLACE_BYTES + 2] : 0;
    for (i = 0, p = list; i < n; i++, p += PHRASE_BYTES) {
        now = p[0] == moment ? fits(p, line, room, when) : 0;
        if (now > best) {
            best = now;
            found = 0;
        }
        found += now != 0 && now == best;
    }
    for (i = 0, p = list, k = found ? (int)(which % (unsigned int)found) : 0; i < n && found; i++, p += PHRASE_BYTES)
        if (p[0] == moment && fits(p, line, room, when) == best && k-- == 0) {
            said_face = p[17] < 20 ? p[17] : 0;
            return (unsigned short *)(void *)(file + rd32(p + 12));
        }
    return 0;
}

int host_character_said_face(void) { return said_face; }

