/* Events made by the player (optional): reads the file named by $TAGFORCE_EVENTS.

   The page makes the file (platform/web/ui/lib/events.js), but nothing in it is trusted: a wrong file adds nothing, a wrong event is left out alone.
   Little endian: "TFEV", version 3, number of events (u32), then RECORD_BYTES for each:
     0 number (0..149, its byte in the save), 1 how it begins: 1 the player talks to a character, 2 by itself, 3 he asks a character to be his partner, 2 the character of 1 and 3, 3 parts of the story (a bit each),
     4 first day: month, day, 6 last one, 8 first and 9 last quarter of an hour (1..73), 10 room, 0 for all, 11 days: 1 Monday to Saturday, 2 Sunday,
     12 a character, 0 for none, with 13 the lowest and 14 the highest friendship (1..9), 15 the number of an event that has to be over, 255 for none, 16 what it has to have left:
     bits of HOST_EVENT_*, or with 17 not 0 what it must not have left (u8), 18 1 when it begins only where the player steps into the cells of 52 (begins 2), 19 1: without the exclamation mark over the player, 20 place of the instructions, 24 how many, 28 place of the offsets of the texts, 32 how many,
     36 place of the texts, 40 their size in bytes, 44 place of the entries, 48 how many (u32), 52 first x and z, 54 last x and z of those cells (u8),
     56 place of the conditions, 60 how many (u32), 64 how many of them, the first ones, the event needs to begin, 65 1: one of these is enough, 66 in the calendar: 0 not, 1 on its first day, 2 on all its days, 67 how often it happens: HOST_EVENT_ONCE, AGAIN or MUST (u8),
     68 the number of the text that is its name (u32).
   A condition has CONDITION_BYTES: 0 what it looks at (HOST_EVENT_IF_*), 1 1: it must not be so (u8), 2 who (u16), 4 the least and 8 the most (u32); for an event 4 is what it has to have left: bits of HOST_EVENT_*.
   The offsets are u32 and count letters, the texts are UTF-16 and each ends with 0. An entry is a u32: the instruction where the script goes on, 3 for each duel: won, lost, draw.
   The instructions are those of the game (src/libstory/s_vm.c), 5 u16 each. The first one and that of each entry are not carried out. Of all it has only those of `command` are allowed.
   A card is a number of the game or 0x8000 + the slot of a card of the player. */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "host_cards.h"
#include "host_events.h"
#include "host_pictures.h"
#include "host_recipes.h"
#include "host_styles.h"

char *getenv(const char *);        /* not <stdlib.h>: see cards.c */

#define VERSION 3
#define HEADER_BYTES 12
#define RECORD_BYTES 72
#define CONDITION_BYTES HOST_CONDITION_BYTES
#define CONDITIONS_MAX 400
#define FILE_MAX_BYTES (2 * 1024 * 1024)
#define DEPTH 16
#define OWN_CARD 0x8000

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

static u8 file[FILE_MAX_BYTES + 1] __attribute__((aligned(16)));
static const u8 *events[HOST_EVENTS_MAX];          /* in the order of the file */
static int count, tried;
static u8 rests[HOST_EVENTS_MAX];                 /* one that can happen again has happened, and the player is still there */

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static u16 rd16(const u8 *p) { return (u16)(p[0] | p[1] << 8); }

/* n things of `each` bytes at a place of the file that can be divided by `align` */
static int place_ok(u32 at, u32 n, u32 each, u32 align, u32 size) { return at >= HEADER_BYTES && at % align == 0 && at <= size && n <= (size - at) / each; }

static int dir_ok(int d) { return d >= 0 && d <= 7; }
static int person(int id) { return id >= 1 && id <= 150; }        /* as scripts count them: one less than PlayerSlot.type */

/* One instruction, on its own. */
static int command(const u8 *c, u32 texts)
{
    int op = rd16(c), a = rd16(c + 2), b = rd16(c + 4), d = rd16(c + 8);

    switch (op) {
    case 0: case 0xC3D9: case 0xC357: case 0xC35A:             /* the end; the end inside an answer; the figures leave; the window closes */
        return 1;
    case 0xC351: case 0xC352:                                  /* a says the text d with the face b, on the left or on the right */
        return person(a) && b >= 1 && b <= 19 && d < (int)texts;
    case 0xC358: case 0xC35B:                                  /* a text without anybody; the answers of a question */
        return d < (int)texts;
    case 0xC35C:                                               /* an answer, or the end of them */
        return (a >= 1 && a <= 5) || a == 11;
    case 0xC3A4: case 0xC3A5:                                  /* b points of friendship more or less */
    case 0xC3C0: case 0xC3C1:                                  /* a comes on the map or goes */
    case 0xC3D7:                                               /* the player knows the name of a */
        return person(a);
    case 0xC3A6: case 0xC3A7:                                  /* money */
        return a > 0;
    case 0xC3B1:                                               /* a card */
        return b == 1 && (a >= OWN_CARD ? a - OWN_CARD < HOST_CARDS_MAX : a >= 4007 && a < 6958);
    case 0xC3BE: case 0xC3BF:                                  /* the picture goes dark or comes back */
        return a <= 600;
    case 0xC3C5: case 0xC3C6: case 0xC3C7:                     /* a duel against a; a Tag Duel; its second opponent */
        return person(a) && b == 0;
    case 0xC3C8:                                               /* the partner; 0 the one he goes around with */
        return (a == 0 || person(a)) && b == 0;
    case 0xC3CC:
        return a == 2 && b == 1 && rd16(c + 6) == 1;
    case 0xC3C2:                                               /* the picture shakes: how long, how much */
        return a >= 1 && a <= 600 && b >= 1 && b <= 4;
    case HOST_OP_JOIN:
        return person(a);
    case HOST_OP_SANDWICH:
        return a >= 1 && a <= 50 && b == 2;
    case HOST_OP_TAKE:
        return b >= 1 && b <= 99 && (a >= OWN_CARD ? a - OWN_CARD < HOST_CARDS_MAX : a >= 4007 && a < 6958);
    case HOST_OP_PLACE:
        return (a == 0 || person(a)) && b < 256 && rd16(c + 6) < 256 && dir_ok(d);
    case HOST_OP_WALK:
        return (a == 0 || person(a)) && b < 256 && rd16(c + 6) < 256 && d <= 3;
    case HOST_OP_TURN:
        return (a == 0 || person(a)) && (dir_ok(b) || (b == 8 && (rd16(c + 6) == 0 || person(rd16(c + 6)))));
    case HOST_OP_GONE:
        return a == 0 || person(a);
    case HOST_OP_WAIT:
        return a <= 600;
    case HOST_OP_MUSIC:
        return a <= 1 || (a == 2 && b >= 1 && b <= 23) || (a == 3 && b < 200);
    case HOST_OP_ROOM:
        return a < 256;
    case HOST_OP_PICTURE:
        return a <= HOST_PICTURES_MAX;
    case HOST_OP_STYLE:
        return a < HOST_STYLES_MAX && b <= 1;
    case HOST_OP_DECK:
        return a >= 1 && a < HOST_RECIPE_END && b <= 2;
    }
    return 0;
}

int host_condition_ok(const u8 *c)
{
    int kind = c[0], who = rd16(c + 2);

    if (kind < 1 || kind >= HOST_EVENT_IF_KINDS || c[1] > 1)
        return 0;
    switch (kind) {
    case HOST_EVENT_IF_EVENT:
        return who < HOST_EVENTS_MAX && rd32(c + 4) >= 1 && rd32(c + 4) <= 5 * HOST_EVENT_ANSWER;
    case HOST_EVENT_IF_STYLE: case HOST_EVENT_IF_WORN:
        return who < HOST_STYLES_MAX && rd32(c + 4) <= rd32(c + 8);
    case HOST_EVENT_IF_SANDWICH:
        return who >= 1 && who <= 50 && rd32(c + 4) <= rd32(c + 8);
    case HOST_EVENT_IF_RANK_WON:
        return who >= 1 && who <= 4 && rd32(c + 4) <= rd32(c + 8);
    case HOST_EVENT_IF_CARD:
        return (who >= OWN_CARD ? who - OWN_CARD < HOST_CARDS_MAX : who >= 4007 && who < 6958) && rd32(c + 4) <= rd32(c + 8);
    case HOST_EVENT_IF_FRIENDSHIP: case HOST_EVENT_IF_STORY: case HOST_EVENT_IF_WON: case HOST_EVENT_IF_LOST: case HOST_EVENT_IF_PARTNER: case HOST_EVENT_IF_KNOWN:
        return who >= 2 && who <= 151 && rd32(c + 4) <= rd32(c + 8);
    }
    return rd32(c + 4) <= rd32(c + 8);
}

static int condition_holds(const u8 *c)
{
    int who = rd16(c + 2), good;
    u32 v, low = rd32(c + 4);

    if (c[0] == HOST_EVENT_IF_CARD && who >= OWN_CARD)
        who = host_card_number(who - OWN_CARD);
    v = c[0] == HOST_EVENT_IF_CARD && who == 0 ? 0 : (u32)host_event_value(c[0], who);
    if (c[0] == HOST_EVENT_IF_EVENT)
        good = low >= HOST_EVENT_ANSWER ? v / HOST_EVENT_ANSWER == low / HOST_EVENT_ANSWER : (v & low) != 0;
    else
        good = v >= low && v <= rd32(c + 8);
    return good != c[1];
}

int host_conditions_hold(const u8 *rows, int n, int any)
{
    int i;

    for (i = 0; i < n; i++)
        if (condition_holds(rows + CONDITION_BYTES * i) == any)
            return any;
    return !any;
}

/* n conditions of the event from the first-th on. */
static int conditions_hold(const u8 *r, u32 first, u32 n, int any) { return host_conditions_hold(file + rd32(r + 56) + CONDITION_BYTES * first, (int)n, any); }

static const char *check(const u8 *r, u32 size)
{
    u32 code = rd32(r + 20), n = rd32(r + 24), offsets = rd32(r + 28), n_texts = rd32(r + 32), texts = rd32(r + 36), bytes = rd32(r + 40), entries = rd32(r + 44), n_entries = rd32(r + 48), i;
    int answers[DEPTH], depth = 0, i0 = 0, k;     /* i0: a piece has begun and has no end yet */

    if (r[0] >= HOST_EVENTS_MAX)
        return "wrong number";
    for (k = 0; k < count; k++)
        if (events[k][0] == r[0])
            return "its number is there twice";
    if (r[1] < 1 || r[1] > 3 || (r[1] != 2 && (r[2] < 2 || r[2] > 151)) || (r[1] == 3 && r[67] == HOST_EVENT_MUST) || r[3] < 1 || r[3] > 7 || r[11] < 1 || r[11] > 3)
        return "wrong beginning";
    if (r[4] < 1 || r[4] > 8 || r[6] < 1 || r[6] > 8 || r[5] < 1 || r[5] > 31 || r[7] < 1 || r[7] > 31 || r[4] * 100 + r[5] > r[6] * 100 + r[7] || r[8] < 1 || r[9] > 73 || r[8] > r[9])
        return "wrong days";
    if ((r[12] != 0 && (r[12] < 2 || r[12] > 151 || r[13] < 1 || r[13] > r[14] || r[14] > 9)) || (r[15] != 255 && (r[15] >= HOST_EVENTS_MAX || r[16] == 0)))
        return "wrong conditions";
    if (r[18] > 1 || (r[18] == 1 && (r[1] != 2 || r[10] == 0 || r[52] > r[54] || r[53] > r[55])))
        return "wrong place";
    if (!place_ok(code, n, 10, 2, size) || n < 2 || !place_ok(offsets, n_texts, 4, 4, size) || !place_ok(texts, bytes, 1, 4, size) || bytes < 2 || bytes & 1 || rd16(file + texts + bytes - 2) != 0
        || !place_ok(entries, n_entries, 4, 4, size) || n_entries > HOST_EVENT_ENTRIES)
        return "wrong size";
    for (i = 0; i < n_texts; i++)
        if (rd32(file + offsets + 4 * i) >= bytes / 2)
            return "wrong texts";
    if (!place_ok(rd32(r + 56), rd32(r + 60), CONDITION_BYTES, 4, size) || rd32(r + 60) > CONDITIONS_MAX || r[64] > rd32(r + 60) || r[65] > 1 || r[66] > 2 || r[67] > HOST_EVENT_MUST || rd32(r + 68) >= n_texts)
        return "wrong conditions";
    for (i = 0; i < rd32(r + 60); i++)
        if (!host_condition_ok(file + rd32(r + 56) + CONDITION_BYTES * i))
            return "wrong conditions";
    for (i = 1; i < n; i++) {
        const u8 *c = file + code + 10 * i;
        int op = rd16(c), a = rd16(c + 2);

        for (k = 0; k < (int)n_entries; k++)       /* what is there only says that a new piece begins */
            if (rd32(file + entries + 4 * k) == i)
                break;
        if (k < (int)n_entries) {
            if (i0 != 0 || depth != 0)
                return "a piece begins in another one";
            i0 = 1;
            continue;
        }
        if (op == 0xC3CE) {                        /* where it goes on after the duel: three entries of its own */
            for (k = 0; k < 3; k++)
                if (rd16(c + 2 + 2 * k) < HOST_EVENT_AFTER + r[0] * HOST_EVENT_ENTRIES || rd16(c + 2 + 2 * k) >= HOST_EVENT_AFTER + r[0] * HOST_EVENT_ENTRIES + (int)n_entries
                    || (rd16(c + 2 + 2 * k) - HOST_EVENT_AFTER) % HOST_EVENT_ENTRIES % 3 != k)
                    return "a duel that goes nowhere";
            i0 = 1;
            continue;
        }
        if (op == HOST_OP_IF) {
            if (depth == DEPTH || rd16(c + 4) == 0 || (u32)a + rd16(c + 4) > rd32(r + 60) || rd16(c + 6) > 1)
                return "wrong conditions";
            answers[depth++] = -1;
            i0 = 1;
            continue;
        }
        if (op == HOST_OP_ELSE || op == HOST_OP_END) {
            if (depth == 0 || answers[depth - 1] != (op == HOST_OP_ELSE ? -1 : -2))
                return "wrong conditions";
            if (op == HOST_OP_ELSE)
                answers[depth - 1] = -2;
            else
                depth--;
            continue;
        }
        if (!command(c, n_texts))
            return "an instruction that events do not have";
        if (op == 0) {
            if (depth != 0)                        /* the search for another answer would stop there */
                return "an end inside an answer";
            i0 = 0;
            continue;
        }
        i0 = 1;
        if (op == 0xC35C) {
            if (a == 1) {
                if (depth == DEPTH || rd16(c - 10) != 0xC35B)
                    return "wrong answers";
                answers[depth++] = 1;
            } else if (depth == 0 || answers[depth - 1] < 0 || (a != 11 && a != ++answers[depth - 1]))
                return "wrong answers";
            else if (a == 11)
                depth--;
        }
    }
    if (depth != 0 || rd16(file + code + 10 * (n - 1)) != 0)
        return "no end";
    for (k = 0; k < (int)n_entries; k++)
        if (rd32(file + entries + 4 * k) < 1 || rd32(file + entries + 4 * k) >= n)
            return "a duel that goes nowhere";
    return 0;
}

static void load(void)
{
    const char *path = getenv("TAGFORCE_EVENTS"), *why = 0;
    int fd, got, size = 0;
    u32 i;

    tried = 1;
    if (path == 0 || *path == 0 || (fd = open(path, O_RDONLY)) < 0)
        return;
    while (size <= FILE_MAX_BYTES && (got = (int)read(fd, file + size, (size_t)(FILE_MAX_BYTES + 1 - size))) > 0)
        size += got;
    close(fd);
    if (size == 0)
        return;
    if (size < HEADER_BYTES || size > FILE_MAX_BYTES || memcmp(file, "TFEV", 4) != 0)
        why = "not a file of events";
    else if (rd32(file + 4) != VERSION)
        why = "made for another version";
    else if (rd32(file + 8) > HOST_EVENTS_MAX || (u32)size < HEADER_BYTES + rd32(file + 8) * RECORD_BYTES)
        why = "wrong size";
    if (why != 0) {
        fprintf(stderr, "events: %s: %s, no event added\n", path, why);
        return;
    }
    for (i = 0; i < rd32(file + 8); i++) {
        const u8 *r = file + HEADER_BYTES + i * RECORD_BYTES;

        why = check(r, (u32)size);
        if (why != 0)
            fprintf(stderr, "events: number %d: %s, left out\n", r[0], why);
        else
            events[count++] = r;
    }
}

static const u8 *find(int number)
{
    int i;

    if (!tried)
        load();
    for (i = 0; i < count; i++)
        if (events[i][0] == number)
            return events[i];
    return 0;
}

static const u8 *owner(const void *script);

/* The numbers the player's cards have now go into the instructions; a card that is not there is not given: the picture stays as it is instead. */
static void *ready(const u8 *r, u32 first)
{
    u32 i, n = rd32(r + 24);
    u8 *code = file + rd32(r + 20);

    for (i = 1; i < n; i++) {
        u8 *c = code + 10 * i;

        if ((rd16(c) == 0xC3B1 || rd16(c) == HOST_OP_TAKE) && rd16(c + 2) >= OWN_CARD) {
            int id = host_card_number(rd16(c + 2) - OWN_CARD);

            if (id != 0) {
                c[2] = (u8)id;
                c[3] = (u8)(id >> 8);
            } else {
                c[0] = 0x5A;                       /* 0xC35A: the window closes */
                fprintf(stderr, "events: number %d gives or takes a card that is not there\n", r[0]);
            }
        }
    }
    return code + 10 * first;
}

/* calm: also while it rests. */
static int fits_(const u8 *r, const HostEventNow *now, int calm)
{
    int date = now->month * 100 + now->day, was, level;

    if (now->talk != (r[1] == 1 ? r[2] : r[1] == 3 ? r[2] + HOST_EVENT_PARTNER : 0))
        return 0;
    if (r[67] == HOST_EVENT_AGAIN ? rests[r[0]] && !calm : now->seen[r[0] * now->stride] & HOST_EVENT_SEEN)
        return 0;
    if (now->part < 1 || now->part > 3 || !(r[3] >> (now->part - 1) & 1) || date < r[4] * 100 + r[5] || date > r[6] * 100 + r[7])
        return 0;
    if (now->slot < r[8] || now->slot > r[9] || (r[10] != 0 && r[10] != now->room) || !(r[11] & (now->sunday ? 2 : 1)))
        return 0;
    if (r[18] && (now->x < r[52] || now->x > r[54] || now->z < r[53] || now->z > r[55]))
        return 0;
    if (r[12] != 0) {
        level = now->friendship(r[12]);
        if (level < r[13] || level > r[14])
            return 0;
    }
    if (r[15] != 255) {
        was = now->seen[r[15] * now->stride];
        if (!(was & HOST_EVENT_SEEN))
            return 0;
        if (r[16] >= HOST_EVENT_ANSWER ? ((was / HOST_EVENT_ANSWER == r[16] / HOST_EVENT_ANSWER) == (r[17] != 0)) : (((was & r[16]) != 0) == (r[17] != 0)))
            return 0;
    }
    return r[64] == 0 || conditions_hold(r, 0, r[64], r[65]);
}

static int fits(const u8 *r, const HostEventNow *now) { return fits_(r, now, 0); }

/* Everything but where the player is holds. */
static int waits(const u8 *r, const HostEventNow *now)
{
    HostEventNow there = *now;

    there.talk = r[1] == 1 ? r[2] : r[1] == 3 ? r[2] + HOST_EVENT_PARTNER : 0;
    if (r[10] != 0)
        there.room = r[10];
    if (r[18]) {
        there.x = r[52];
        there.z = r[53];
    }
    return fits_(r, &there, 1);
}

int host_event_waits(const HostEventNow *now, int item)
{
    int i;

    find(0);
    for (i = 0; i < count; i++)
        if (events[i][1] == 1 && events[i][2] == item && (events[i][10] == 0 || events[i][10] == now->room) && waits(events[i], now))
            return 1;
    return 0;
}

int host_event_calls(const HostEventNow *now, int item, int *out)
{
    int i, speaks;
    u32 k;

    find(0);
    for (i = 0; i < count; i++) {
        const u8 *r = events[i], *c = file + rd32(r + 20);

        if (r[1] == 3 || r[10] == 0 || !waits(r, now))
            continue;
        for (k = 1, c += 10, speaks = 0; k < rd32(r + 24); k++, c += 10) {
            int op = rd16(c);

            if (rd16(c + 2) + 1 != item)           /* scripts count one less */
                continue;
            if (op == HOST_OP_PLACE) {
                out[0] = r[10];
                out[1] = rd16(c + 4);
                out[2] = rd16(c + 6);
                out[3] = rd16(c + 8) | 1;
                return 1;
            }
            speaks |= op == 0xC351 || op == 0xC352 || op == 0xC3C5 || op == 0xC3C6 || op == 0xC3C7 || op == 0xC3C8;
        }
        if (speaks && !(r[1] == 1 && r[2] == item))      /* who is talked to stays where he is */
            return 2;
    }
    return 0;
}

int host_event_marked(const void *script) { const u8 *r = owner(script); return r != 0 && !r[19]; }

int host_event_branch(const void *script, int pc)
{
    const u8 *r = owner(script), *c = (const u8 *)script + 10 * pc;
    int op = rd16(c), end, depth = 0;

    if (r == 0 || (op == HOST_OP_IF && conditions_hold(r, rd16(c + 2), rd16(c + 4), rd16(c + 6))))
        return pc;
    end = op == HOST_OP_IF ? HOST_OP_ELSE : HOST_OP_END;
    for (;;) {                                     /* check() has seen that it is there */
        pc++;
        c += 10;
        op = rd16(c);
        if (depth == 0 && op == end)
            return pc;
        depth += (op == HOST_OP_IF) - (op == HOST_OP_END);
    }
}

unsigned short *host_event_calendar(int part, int month, int day, int n)
{
    static const u8 before[8] = { 0, 31, 61, 92, 123, 153, 184, 214 };      /* days since 1 May, a Monday */
    int i, date = month * 100 + day;

    find(0);
    if (part < 1 || part > 3 || month < 1 || month > 8)
        return 0;
    for (i = 0; i < count; i++) {
        const u8 *r = events[i];

        if (r[66] == 0 || !(r[3] >> (part - 1) & 1) || date < r[4] * 100 + r[5] || date > r[6] * 100 + r[7])
            continue;
        if (r[66] == 1 ? date != r[4] * 100 + r[5] : !(r[11] & ((before[month - 1] + day) % 7 == 0 ? 2 : 1)))
            continue;
        if (n-- == 0)
            return (unsigned short *)(void *)(file + rd32(r + 36) + 2 * rd32(file + rd32(r + 28) + 4 * rd32(r + 68)));
    }
    return 0;
}

void *host_event_now(const HostEventNow *now)
{
    int i;

    find(0);
    for (i = 0; i < count; i++)
        if (fits(events[i], now)) {
            u8 *left = &now->seen[events[i][0] * now->stride], again = events[i][67] == HOST_EVENT_AGAIN;

            *left = HOST_EVENT_SEEN | (again ? *left & HOST_EVENT_WON : 0);      /* once won it stays so */
            rests[events[i][0]] = again && events[i][1] == 2;
            fprintf(stderr, "events: number %d begins\n", events[i][0]);
            return ready(events[i], 0);
        }
    return 0;
}

void host_event_left(int x, int z)
{
    int i;

    for (i = 0; i < count; i++) {
        const u8 *r = events[i];

        if (x < 0 || (r[18] && (x < r[52] || x > r[54] || z < r[53] || z > r[55])))
            rests[r[0]] = 0;
    }
}

int host_event_place(const HostEventNow *now, int n, int (*where)(int item))
{
    int i, room;

    find(0);
    for (i = 0; i < count; i++) {
        const u8 *r = events[i];

        if (r[1] == 3 || (r[1] == 2 && r[19]) || now->seen[r[0] * now->stride] & HOST_EVENT_SEEN || !waits(r, now))
            continue;
        room = r[10] != 0 ? r[10] : r[1] == 1 ? where(r[2]) : 0;
        if (room != 0 && n-- == 0)
            return room;
    }
    return 0;
}

int host_event_must(const HostEventNow *now, int to, int (*reach)(int item, int room), const unsigned short **name)
{
    int i, best = 0;

    find(0);
    for (i = 0; i < count; i++) {
        const u8 *r = events[i];
        HostEventNow then = *now;

        if (r[67] != HOST_EVENT_MUST)
            continue;
        then.slot = now->slot < r[8] ? r[8] : now->slot;
        if (then.slot > to || (best != 0 && then.slot >= best) || !waits(r, &then) || !reach(r[1] == 1 ? r[2] : 0, r[10]))
            continue;
        best = then.slot;
        *name = (const unsigned short *)(const void *)(file + rd32(r + 36) + 2 * rd32(file + rd32(r + 28) + 4 * rd32(r + 68)));
    }
    return best;
}

/* The words of host_event_notice, as the texts of an event. */
static u16 notice[3][5], notice_text[128];
static u32 notice_at[1];

void *host_event_notice(const unsigned short *name)
{
    static const char after[] = "\" comes first.\nUntil then the clock stands still.";
    int i, n = 0;

    notice_text[n++] = '"';
    for (i = 0; name[i] != 0 && i < 40; i++)
        notice_text[n++] = name[i];
    for (i = 0; after[i] != 0; i++)
        notice_text[n++] = (u8)after[i];
    notice_text[n] = 0;
    notice[0][0] = 1;
    notice[1][0] = 0xC358;
    return notice;
}

int host_event_here(const HostEventNow *now)
{
    int i;

    find(0);
    for (i = 0; i < count; i++)
        if (events[i][18] && fits(events[i], now))
            return 1;
    return 0;
}

void *host_event_after(int after, int result, unsigned char *seen, int stride)
{
    int number = (after - HOST_EVENT_AFTER) / HOST_EVENT_ENTRIES, entry = (after - HOST_EVENT_AFTER) % HOST_EVENT_ENTRIES;
    const u8 *r = after >= HOST_EVENT_AFTER ? find(number) : 0;

    if (r == 0 || (u32)entry >= rd32(r + 48))
        return 0;
    if (rd16(file + rd32(r + 20) + 10 * rd32(file + rd32(r + 44) + 4 * (u32)entry) + 2) != 1)      /* 1: it has to be won, so this one does not count */
        seen[number * stride] |= result == 1 ? HOST_EVENT_WON : result == 2 ? HOST_EVENT_LOST : 0;
    return ready(r, rd32(file + rd32(r + 44) + 4 * (u32)entry));
}

/* The event that script lies in. */
static const u8 *owner(const void *script)
{
    const u8 *p = script;
    int i;

    for (i = 0; i < count; i++)
        if (p >= file + rd32(events[i] + 20) && p < file + rd32(events[i] + 20) + 10 * rd32(events[i] + 24))
            return events[i];
    return 0;
}

int host_event_texts(const void *script, int *offsets, int *texts)
{
    const u8 *r = script != 0 ? owner(script) : 0;

    if (script == notice) {
        if (offsets != 0)
            *offsets = (int)(long)notice_at;
        if (texts != 0)
            *texts = (int)(long)notice_text;
        return 1;
    }
    if (r == 0)
        return 0;
    if (offsets != 0)
        *offsets = (int)(long)(file + rd32(r + 28));
    if (texts != 0)
        *texts = (int)(long)(file + rd32(r + 36));
    return 1;
}

void host_event_answer(const void *script, int n, unsigned char *seen, int stride)
{
    const u8 *r = owner(script);

    if (r != 0 && n >= 1 && n <= 5 && seen[r[0] * stride] < HOST_EVENT_ANSWER)
        seen[r[0] * stride] |= (u8)(n * HOST_EVENT_ANSWER);
}
