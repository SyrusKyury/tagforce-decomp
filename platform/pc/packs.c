/* Booster packs made by the player (optional): reads the file named by $TAGFORCE_PACKS.

   The page makes the file (docs/features/F434/FEATURE.md, 5.3, has the format), but nothing in it is trusted: a wrong file adds no pack, a
   wrong pack is left out alone. Little endian: "TFPK", version, number of packs (u32), then 44 bytes for each pack:
     0 name, 4 message (offsets of UTF-16 texts, ended by 0), 8 cards (offset), 12 pictures (offset, a multiple of 16; 0 = none): four GIM one
       after the other, RGB565: box 128x64, side of the box 32x64, pack 128x256, icon of the shelf 20x40 in one of 32x64
     16 price (u16), 18 cards in one pack, 19 look, 20 how many cards of each rarity (7 u16: Common, Rare, Super, Ultra,
     Ultimate, Secret, Ghost), 34 odds of each rarity for the best card (7 u8), 41 the pack of the game whose place it takes, 1 to 48, 0 for none (u8), 42 zero
   A card is a number of the game or 0x8000 + the slot of a card of the player. The cards are in the order of their rarity.

   A card that is not there now, because its patch was removed, is left out of its pack. What is left has to be a pack that can be opened. */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "host_cards.h"
#include "host_packs.h"

char *getenv(const char *);        /* not <stdlib.h>: see cards.c */
void *__libc_malloc(size_t);
void __libc_free(void *);
int card_get_flag31(int id);
int card_is_attribute9(int id);
int card_id_remap(int id);

#define VERSION 2
#define HEADER_BYTES 12
#define RECORD_BYTES 44
#define FILE_MAX_BYTES (8 * 1024 * 1024)
#define GIM_HEAD 0x80              /* bytes before the pixels */
#define FIRST_ID 4007
#define GAME_ID_END 6958
#define OWN_CARD 0x8000
#define RARITIES 7
#define ODDS 34                     /* in a record */
#define INSTEAD 41
#define FILE_PACKS_MAX (HOST_PACKS_MAX + 48)

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct {
    const u8 *record;
    u16 cards[HOST_PACK_LIST_MAX]; /* those that are there now, in the order of their rarity; a card can be there once in each */
    int n[RARITIES], different;
} Pack;

static u8 *file, *file_block;      /* file: 16-aligned inside file_block, for the pictures */
static u32 file_size;
static int file_tried;
static Pack packs[FILE_PACKS_MAX];
static int count, own;              /* all that can be opened; those on the page of the player, which come first */
static u8 instead[48];               /* of each pack of the game: 1 + the one in its place */
static u8 told[FILE_PACKS_MAX];    /* what is wrong with a pack is said once */

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static u16 rd16(const u8 *p) { return (u16)(p[0] | p[1] << 8); }

/* a UTF-16 text at `off` with least..most characters: even, inside the file, with an end */
static int text_ok(u32 off, int least, int most)
{
    int n;

    if (off < HEADER_BYTES || off & 1)
        return 0;
    for (n = 0; n <= most && off <= file_size && file_size - off >= 2; n++, off += 2)
        if (rd16(file + off) == 0)
            return n >= least;
    return 0;
}

static const u16 picture_size[HOST_PACK_PICTURES][2] = { { 128, 64 }, { 32, 64 }, { 128, 256 }, { 32, 64 } };

/* Picture `which` of the four at `off`; 0 when there is none, or it is not what the page writes. The game reads only what is compared here. */
static u8 *picture(u32 off, int which)
{
    static const u8 blocks[] = { 2, 0, 0, 0 };
    int i;

    if (off == 0)
        return 0;
    for (i = 0; i <= which; i++) {
        u32 w = picture_size[i][0], h = picture_size[i][1], bytes = w * h * 2;
        const u8 *g = file + off;

        if (off < HEADER_BYTES || off & 15 || off > file_size || file_size - off < GIM_HEAD + bytes)
            return 0;
        if (memcmp(g, "MIG.00.1PSP", 11) != 0 || memcmp(g + 0x10, blocks, 4) != 0 || rd32(g + 0x14) != GIM_HEAD + bytes - 0x10 || rd32(g + 0x18) != 0x10
            || rd16(g + 0x20) != 3 || rd32(g + 0x24) != GIM_HEAD + bytes - 0x20 || rd32(g + 0x28) != 0x10 || rd16(g + 0x30) != 4 || rd32(g + 0x34) != GIM_HEAD + bytes - 0x30
            || rd16(g + 0x40) != 0x30 || rd16(g + 0x44) != 0 || rd16(g + 0x46) != 0 || rd16(g + 0x48) != w || rd16(g + 0x4A) != h || rd16(g + 0x4C) != 16
            || rd32(g + 0x58) != 0x30 || rd32(g + 0x5C) != 0x40 || rd32(g + 0x60) != bytes + 0x40 || rd32(g + 0x70) != 0x40)
            return 0;
        if (i == which)
            return file + off;
        off += GIM_HEAD + bytes;
    }
    return 0;
}

static void load(void)
{
    const char *path = getenv("TAGFORCE_PACKS"), *why = 0;
    int fd, got, size = 0;

    file_tried = 1;
    if (path == 0 || *path == 0 || (fd = open(path, O_RDONLY)) < 0)
        return;
    file_block = __libc_malloc(FILE_MAX_BYTES + 1 + 16);
    if (file_block != 0)
        file = file_block + (16 - ((size_t)file_block & 15));
    while (file != 0 && size <= FILE_MAX_BYTES && (got = read(fd, file + size, FILE_MAX_BYTES + 1 - size)) > 0)
        size += got;
    close(fd);
    if (file == 0 || size == 0)
        why = "";
    else if (size > FILE_MAX_BYTES)
        why = "too large";
    else if (size < HEADER_BYTES || memcmp(file, "TFPK", 4) != 0)
        why = "not a pack file";
    else if (rd32(file + 4) != VERSION)
        why = "made for another version";
    else if (rd32(file + 8) > FILE_PACKS_MAX || (u32)size < HEADER_BYTES + rd32(file + 8) * RECORD_BYTES)
        why = "wrong number of packs";
    file_size = (u32)size;
    if (why == 0)
        return;
    if (*why != 0)
        fprintf(stderr, "packs: %s: %s, no pack added\n", path, why);
    if (file != 0)
        __libc_free(file_block);
    file = 0;
}

/* The number a card of the file has now, 0 when it is not there; -1 when it cannot be in a pack. */
static int card_now(u16 card)
{
    int id = card, k;

    if (card >= OWN_CARD) {
        if (card - OWN_CARD >= HOST_CARDS_MAX)
            return -1;
        id = host_card_number(card - OWN_CARD);
        if (id == 0)
            return 0;
    } else if (id < FIRST_ID || id >= GAME_ID_END) {
        return -1;
    }
    for (k = 0; k < 5 && !card_get_flag31(id); k++)       /* a number that this disc has no card for: the same card with another picture */
        id = card_id_remap(id);
    if (card_is_attribute9(id))
        return -1;
    return card_get_flag31(id) ? id : 0;
}

/* Fills p from the record r; 0 when the pack can be sold, else why not. */
static const char *check(Pack *p, const u8 *r)
{
    u32 at = rd32(r + 8), all = 0, odds = 0;
    int k, i, j, id, n = 0, first;

    if (!text_ok(rd32(r), 1, HOST_PACK_NAME_MAX) || !text_ok(rd32(r + 4), 0, HOST_PACK_MESSAGE_MAX))
        return "wrong text";
    if (r[18] < 1 || r[18] > HOST_PACK_CARDS_MAX || r[19] >= 48 || r[INSTEAD] > 48)
        return "wrong values";
    for (k = 0; k < RARITIES; k++)
        all += rd16(r + 20 + 2 * k);
    if (rd32(r + 12) != 0 && picture(rd32(r + 12), HOST_PACK_PICTURES - 1) == 0)
        return "wrong pictures";
    if (all > HOST_PACK_LIST_MAX || at < HEADER_BYTES || at & 1 || at > file_size || file_size - at < 2 * all)
        return "wrong list of cards";
    p->record = r;
    p->different = 0;
    for (k = 0; k < RARITIES; k++) {
        p->n[k] = 0;
        first = n;
        for (i = rd16(r + 20 + 2 * k); i > 0; i--, at += 2) {
            id = card_now(rd16(file + at));
            if (id < 0)
                return "a card that cannot be in a pack";
            if (id == 0)
                continue;
            for (j = 0; j < n && p->cards[j] != id; j++)
                ;
            if (j < n && j >= first)
                return "a card twice in one rarity";
            p->different += j == n;
            p->cards[n++] = (u16)id;
            p->n[k]++;
        }
        odds += r[ODDS + k];
        if (r[ODDS + k] != 0 && p->n[k] == 0)
            return "a rarity with odds and no card that is there";
    }
    if (odds == 0)
        return "no odds";
    if (p->different < r[18])
        return "fewer different cards than one pack has";
    if (r[18] > 1 && p->n[0] == 0 && r[INSTEAD] == 0)
        return "no Common card";
    return 0;
}

/* the name for a message: what is not ASCII becomes a question mark */
static void name_of(const u8 *r, char *out)
{
    u32 at = rd32(r);
    int n = 0;

    if (text_ok(at, 1, HOST_PACK_NAME_MAX))
        for (; rd16(file + at) != 0; at += 2)
            out[n++] = rd16(file + at) >= 32 && rd16(file + at) < 127 ? (char)rd16(file + at) : '?';
    out[n] = 0;
}

int host_packs(void)
{
    u32 i;

    if (!file_tried)
        load();
    count = own = 0;
    memset(instead, 0, sizeof instead);
    for (i = 0; file != 0 && i < 2 * rd32(file + 8); i++) {      /* first those of the player, then those that take the place of one of the game */
        u32 at = i % rd32(file + 8);
        const u8 *r = file + HEADER_BYTES + at * RECORD_BYTES;
        const char *why;
        char name[HOST_PACK_NAME_MAX + 1];

        if ((r[INSTEAD] != 0) != (i >= rd32(file + 8)))
            continue;
        why = r[INSTEAD] == 0 && own == HOST_PACKS_MAX ? "there is no room on the shelf" : check(&packs[count], r);
        if (why == 0) {
            count++;
            if (r[INSTEAD] == 0)
                own++;
            else
                instead[r[INSTEAD] - 1] = (u8)count;         /* the last one counts */
        } else if (!told[at]) {
            told[at] = 1;
            name_of(r, name);
            fprintf(stderr, "packs: %s (%d): %s, not in the shop\n", name, (int)at + 1, why);
        }
    }
    return own;
}

int host_pack_instead(int kind) { return kind >= 0 && kind < 48 ? instead[kind] - 1 : -1; }

static const Pack *pack(int i) { return i >= 0 && i < count ? &packs[i] : 0; }

unsigned short *host_pack_name(int i) { return pack(i) ? (unsigned short *)(file + rd32(pack(i)->record)) : 0; }
unsigned short *host_pack_message(int i) { return pack(i) ? (unsigned short *)(file + rd32(pack(i)->record + 4)) : 0; }
int host_pack_price(int i) { return pack(i) ? rd16(pack(i)->record + 16) : 0; }
int host_pack_size(int i) { return pack(i) ? pack(i)->record[18] : 0; }
int host_pack_look(int i) { return pack(i) ? pack(i)->record[19] : 0; }
void *host_pack_picture(int i, int which) { return pack(i) && which >= 0 && which < HOST_PACK_PICTURES ? picture(rd32(pack(i)->record + 12), which) : 0; }

int host_pack_complete(int i, int (*owned)(unsigned short id, int skin))
{
    const Pack *p = pack(i);
    int k, j, all = 0, have = 0;

    if (p == 0)
        return 0;
    for (k = 0; k < RARITIES; k++)
        for (j = 0; j < p->n[k]; j++)
            have += owned(p->cards[all++], k) > 0;
    return have * 100 / all;
}

/* Where the k-th card from `from` on is that is not in out[0..n-1], in any rarity. -1 past the end. */
static int left(const Pack *p, int from, int to, int k, const u16 *out, int n)
{
    int i, j;

    for (i = from; i < to; i++) {
        for (j = 0; j < n && out[j] != p->cards[i]; j++)
            ;
        if (j == n && k-- == 0)
            return i;
    }
    return -1;
}

/* how many are left there */
static int how_many(const Pack *p, int from, int to, const u16 *out, int n)
{
    int k = 0;

    while (left(p, from, to, k, out, n) >= 0)
        k++;
    return k;
}

/* The rarity of the card at place `at` of the list. */
static int rarity_at(const Pack *p, int at)
{
    int k;

    for (k = 0; at >= p->n[k]; k++)
        at -= p->n[k];
    return k;
}

int host_pack_open(int i, unsigned short *out, unsigned char *skins, unsigned int (*rnd)(void))
{
    const Pack *p = pack(i);
    int size, n, k, all = 0, from = 0, room;
    u32 odds = 0, at;
    int best;

    if (p == 0)
        return 0;
    size = p->record[18];
    for (k = 0; k < RARITIES; k++) {
        odds += p->record[ODDS + k];
        all += p->n[k];
    }
    at = rnd() % odds;
    for (k = 0; at >= p->record[ODDS + k]; k++) {
        at -= p->record[ODDS + k];
        from += p->n[k];
    }
    best = from + (int)(rnd() % (u32)p->n[k]);
    /* the best one is in out[0] while the others are drawn, so that none of them is the same */
    out[0] = p->cards[best];
    for (n = 1; n < size; n++) {
        int end = p->n[0];

        room = how_many(p, 0, end, out, n);
        if (room == 0)
            room = how_many(p, 0, end = all, out, n);
        from = left(p, 0, end, (int)(rnd() % (u32)room), out, n);
        out[n] = p->cards[from];
        skins[n] = (unsigned char)rarity_at(p, from);
    }
    out[0] = out[size - 1];
    skins[0] = skins[size - 1];
    out[size - 1] = p->cards[best];
    skins[size - 1] = (unsigned char)rarity_at(p, best);
    return size;
}
