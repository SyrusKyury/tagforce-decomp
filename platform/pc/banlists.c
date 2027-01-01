/* Lists of forbidden and limited cards made by the player (optional): reads the file named by $TAGFORCE_BANLISTS.

   The page makes the file (platform/web/ui/lib/banlists.js), but nothing in it is trusted: a wrong file adds no list, a wrong list is left out alone.
   Little endian: "TFBL", version, number of lists, key of the default list or 0 (u32), then RECORD_BYTES for each:
     0 key (u32: 1 and 2 are the lists of the game, made again or as they are; the others are made from the id in the patch), 4 cards (offset), 8 how many cards, 12 flags: 1 the
     game has its own name for it (u32), 16 name (32 u16, ended by 0)
   and for each card its number (u16: one of the game or 0x8000 + the slot of a card of the player) and its limit (u16: 0 forbidden, 1 limited, 2 semi-limited).

   The game keeps the limit of each card in the save. Which list they are from is kept there too, in words that the name of the list does not reach, so a list that was changed is
   put in again when the save is read. A card of the player has the limit of the list in use or its own, the lower one. */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "game.h"
#include "host_cards.h"
#include "host_banlists.h"

char *getenv(const char *);        /* not <stdlib.h>: see cards.c */
void *__libc_malloc(size_t);
void __libc_free(void *);
int card_get_flag31(int id);
int card_is_attribute9(int id);
int card_id_remap(int id);
void newgame_init_inventory(void);

#define VERSION 1
#define HEADER_BYTES 16
#define RECORD_BYTES 80
#define NAME_AT 16
#define CARDS_MAX 4096
#define FILE_MAX_BYTES (HEADER_BYTES + HOST_BANLISTS_MAX * (RECORD_BYTES + 4 * CARDS_MAX))
#define GAME_ID_FIRST 4007
#define GAME_ID_END 6958
#define OWN_CARD 0x8000
#define MARK 0xBA71

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct {
    u32 key, flags;
    const u8 *cards;
    int n;
    u16 name[32];
} List;

static List lists[HOST_BANLISTS_MAX];
static int count, tried, there;    /* there: a good file, maybe without lists */
static u32 first_choice;
static u8 limits[8192];

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static u16 rd16(const u8 *p) { return (u16)(p[0] | p[1] << 8); }

/* Why record r is no list, 0 when it is one. */
static const char *record(List *p, const u8 *r, const u8 *file, u32 size)
{
    u32 at = rd32(r + 4), n = rd32(r + 8);
    int i;

    p->key = rd32(r);
    p->flags = rd32(r + 12);
    if (p->key == 0)
        return "wrong key";
    for (i = 0; i < count; i++)
        if (lists[i].key == p->key)
            return "its key is there twice";
    for (i = 0; i < 32; i++)
        p->name[i] = rd16(r + NAME_AT + 2 * i);
    if (p->name[0] == 0 || p->name[31] != 0)
        return "wrong name";
    if (n > CARDS_MAX || at < HEADER_BYTES || at > size || size - at < 4 * n)
        return "wrong number of cards";
    p->cards = file + at;
    p->n = (int)n;
    for (i = 0; i < p->n; i++) {
        u16 c = rd16(p->cards + 4 * i);

        if (rd16(p->cards + 4 * i + 2) > 2 || (c >= OWN_CARD ? c - OWN_CARD >= HOST_CARDS_MAX : c < GAME_ID_FIRST || c >= GAME_ID_END))
            return "wrong card";
    }
    return 0;
}

static void load(void)
{
    const char *path = getenv("TAGFORCE_BANLISTS"), *why = 0;
    u8 *file;
    int fd, got, size = 0, i, n;

    tried = 1;
    if (path == 0 || *path == 0 || (fd = open(path, O_RDONLY)) < 0)
        return;
    file = __libc_malloc(FILE_MAX_BYTES + 1);
    while (file != 0 && size <= FILE_MAX_BYTES && (got = read(fd, file + size, FILE_MAX_BYTES + 1 - size)) > 0)
        size += got;
    close(fd);
    if (file == 0 || size == 0)
        why = "";
    else if (size < HEADER_BYTES || memcmp(file, "TFBL", 4) != 0)
        why = "not a file of banlists";
    else if (rd32(file + 4) != VERSION)
        why = "made for another version";
    else if (size > FILE_MAX_BYTES || rd32(file + 8) > HOST_BANLISTS_MAX || (u32)size < HEADER_BYTES + rd32(file + 8) * RECORD_BYTES)
        why = "wrong size";
    if (why != 0) {
        if (*why != 0)
            fprintf(stderr, "banlists: %s: %s, no list added\n", path, why);
        if (file != 0)
            __libc_free(file);
        return;
    }
    there = 1;
    first_choice = rd32(file + 12);
    n = (int)rd32(file + 8);
    for (i = 0; i < n; i++) {
        why = record(&lists[count], file + HEADER_BYTES + i * RECORD_BYTES, file, (u32)size);
        if (why != 0)
            fprintf(stderr, "banlists: list %d: %s, left out\n", i + 1, why);
        else
            count++;
    }
}

static List *find(u32 key)
{
    int i;

    if (!tried)
        load();
    for (i = 0; i < count; i++)
        if (lists[i].key == key)
            return &lists[i];
    return 0;
}

/* The number card c has now, 0 when it is not there. */
static int card_now(u16 c)
{
    int id = c >= OWN_CARD ? host_card_number(c - OWN_CARD) : c, k;

    for (k = 0; k < 5 && id != 0 && !card_get_flag31(id); k++)       /* a number of the game that this disc has no card for: the same card with another picture */
        id = card_id_remap(id);
    return id != 0 && !card_is_attribute9(id) && card_get_flag31(id) ? id : 0;
}

/* ---- the words in the save */
static u16 *words(void) { return sysstate_get()->player_name + HOST_BANLIST_WORDS; }
static u32 word(int i) { u16 *w = words(); return w[2] == MARK ? w[i] | (u32)w[i + 1] << 16 : 0; }
static void keep(int i, u32 key)
{
    u16 *w = words();

    if (w[2] != MARK) {
        memset(w, 0, 5 * sizeof *w);
        w[2] = MARK;
    }
    w[i] = (u16)key;
    w[i + 1] = (u16)(key >> 16);
}
#define DEFAULT 0
#define IN_USE 3

void host_banlist_none(void)
{
    host_banlist_limits = 0;
    if (words()[2] == MARK)
        keep(IN_USE, 0);
}

int host_banlist_apply(unsigned int key)
{
    List *l = find(key);
    int i, id;

    if (l == 0 && key != HOST_BANLIST_START)
        return 0;
    if (l == 0) {
        newgame_init_inventory();
        host_banlist_limits = 0;
    } else {
        memset(limits, 3, sizeof limits);
        for (id = GAME_ID_FIRST; id < host_cards_end(); id++)
            inv_set_limit((u16)id, 3);
        for (i = 0; i < l->n; i++) {
            id = card_now(rd16(l->cards + 4 * i));
            if (id > 0 && id < (int)sizeof limits) {
                limits[id] = (u8)rd16(l->cards + 4 * i + 2);
                inv_set_limit((u16)id, limits[id]);
            }
        }
        host_banlist_limits = limits;
        sysstate_set_player_name(l->name);
    }
    if (there)
        keep(IN_USE, key);
    return 1;
}

void host_banlist_new_game(void)
{
    host_banlist_limits = 0;
    find(0);
    if (!there)
        return;
    if (host_banlist_apply(first_choice != 0 ? first_choice : HOST_BANLIST_START))
        keep(DEFAULT, first_choice);
}

void host_banlist_loaded(void)
{
    u32 now;

    host_banlist_limits = 0;
    find(0);
    if (!there)
        return;
    now = word(IN_USE);
    if (first_choice != word(DEFAULT) && (first_choice == 0 || host_banlist_apply(first_choice)))
        keep(DEFAULT, first_choice);
    if (word(IN_USE) == now && now != 0)
        host_banlist_apply(now);
}

static int own(const List *l) { return l->key > HOST_BANLIST_SECOND; }

int host_banlist_count(void)
{
    int i, n = 0;

    find(0);
    for (i = 0; i < count; i++)
        n += own(&lists[i]);
    return n;
}

unsigned int host_banlist_key(int i)
{
    int k;

    find(0);
    for (k = 0; k < count; k++)
        if (own(&lists[k]) && i-- == 0)
            return lists[k].key;
    return 0;
}

unsigned short *host_banlist_name(unsigned int key)
{
    List *l = find(key);

    return l != 0 && !(l->flags & 1) ? l->name : 0;
}
