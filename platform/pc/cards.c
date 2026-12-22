/* Cards added by the player (optional): reads the file named by $TAGFORCE_CARDS and adds its cards to the game's card database.

   The file is made by the page (platform/web/ui/lib/game_cards.js, which describes the format) and never by hand, but it is
   checked here as a whole before anything uses it: a wrong file adds no card.

   A card keeps a slot, 0..119, given by the page and never reused. The slot decides two things that a save stores:
   - its number, the slot-th free number of the game. card_ids.h lists the numbers no rule of the game mentions, in an order that
     never changes; the ones the disc uses for its own cards are skipped, which gives the same answer for every start of one disc;
   - its row, right after the game's rows, which is also the index of its inventory record.
   So a deck still means the same cards after other cards are added or removed. A deck with a removed card names a number without a
   card, which the game treats as it treats every unknown number: row 0.

   The rows are copies: the tables of the game, which live in the mounted pack, stay as they are. A card without an effect
   word is a Normal Monster for the game; include/host_effects.h carries out the words. */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "card_db.h"
#include "host_cards.h"
#include "card_ids.h"

char *getenv(const char *);        /* not <stdlib.h>: the game has its own rand, with another type */
/* the game defines malloc and free itself (see texmod.c) */
void *__libc_malloc(size_t);
void __libc_free(void *);

#define ROWS HOST_CARDS_LIST
#define FIRST_ID 4000
#define ID_END 8192                /* a card number has 13 bits in the duel */
#define GAME_ID_END 6958           /* CARD_IntID ends here */
#define GIM_BYTES (0x80 + 4096)
#define MEDIUM_BYTES 2048
#define ATLAS_BYTES (0x80 + 512 * 256 * 2)
#define HEADER_BYTES 16
#define RECORD_BYTES 56             /* the last 8 words: word and cost of each effect */
#define FILE_MAX_BYTES (4 * 1024 * 1024)

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

static struct {
    CardProp prop[ROWS];
    u32 password[ROWS];
    u16 sort[ROWS];
    u16 genre[ROWS][3];
    u16 int_id[ID_END - FIRST_ID];
} tables;

static u8 *file, *file_block;      /* file: 16-aligned inside file_block */
static int file_tried;
static int base;                   /* first added row; 0 = no card added */
static signed char slot_of_id[ID_END];         /* slot + 1 */
static const u8 *record_of_slot[HOST_CARDS_MAX];

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static u16 rd16(const u8 *p) { return (u16)(p[0] | p[1] << 8); }

/* a UTF-16 text at `off`: even, inside the file, with an end */
static int text_ok(u32 off, u32 size)
{
    if (off < HEADER_BYTES || off & 1)
        return 0;
    for (; off + 2 <= size; off += 2)
        if (rd16(file + off) == 0)
            return 1;
    return 0;
}

static int block_ok(u32 off, u32 bytes, u32 size)
{
    return off >= HEADER_BYTES && (off & 15) == 0 && off <= size && size - off >= bytes;
}

static int effect_ok(u32 e, u32 cost)
{
    u32 when = HOST_EFFECT_WHEN(e), action = HOST_EFFECT_ACTION(e), n = HOST_COST_AMOUNT(cost);

    if (e == 0)
        return cost == 0;
    if (when == HOST_WHEN_BORROWED)
        return (e & 0xFFF0) == 0 && HOST_EFFECT_AMOUNT(e) >= FIRST_ID && HOST_EFFECT_AMOUNT(e) < GAME_ID_END && cost == 0;
    if (when < 1 || when > HOST_WHEN_FLIPPED || action < 1 || action > HOST_ACTION_CANNOT_ATTACK || HOST_EFFECT_PER(e) > HOST_PER_THEIR_FIELD
        || HOST_EFFECT_AMOUNT(e) < 1 || HOST_EFFECT_AMOUNT(e) > 10000)
        return 0;
    switch (HOST_COST_KIND(cost)) {
    case HOST_COST_NONE: if (n != 0) return 0; break;
    case HOST_COST_LIFE: if (n < 1 || n > 10000) return 0; break;
    case HOST_COST_DISCARD: if (n < 1 || n > 10) return 0; break;
    case HOST_COST_TRIBUTE: if (n != 0 || when != HOST_WHEN_MANUAL) return 0; break;
    default: return 0;
    }
    if (when == HOST_WHEN_ALWAYS && cost != 0)
        return 0;
    return (when == HOST_WHEN_ALWAYS) == (action == HOST_ACTION_ATK || action == HOST_ACTION_DEF || action >= HOST_ACTION_ALL_ATK);
}

static const char *problem(u32 size)
{
    u32 n, i, k;
    u8 used[HOST_CARDS_MAX] = { 0 };

    if (size < HEADER_BYTES || memcmp(file, "TFGC", 4) != 0)
        return "not a card file";
    if (rd32(file + 4) != 3)
        return "made for another version";
    n = rd32(file + 8);
    if (n < 1 || n > HOST_CARDS_MAX || size < HEADER_BYTES + n * RECORD_BYTES)
        return "wrong number of cards";
    if (!block_ok(rd32(file + 12), ATLAS_BYTES, size))
        return "wrong small pictures";
    for (i = 0; i < n; i++) {
        const u8 *r = file + HEADER_BYTES + i * RECORD_BYTES;

        if (r[0] >= HOST_CARDS_MAX || used[r[0]]++)
            return "wrong slot";
        if (r[1] < 1 || r[1] > 12 || r[2] < 1 || r[2] > 20 || r[3] < 1 || r[3] > 7 || rd16(r + 4) > 0x1FF || rd16(r + 6) > 0x1FF)
            return "wrong values";
        if (!text_ok(rd32(r + 8), size) || !text_ok(rd32(r + 12), size))
            return "wrong text";
        if (!block_ok(rd32(r + 16), GIM_BYTES, size) || !block_ok(rd32(r + 20), MEDIUM_BYTES, size))
            return "wrong picture";
        for (k = 0; k < HOST_EFFECTS; k++)
            if (!effect_ok(rd32(r + 24 + 8 * k), rd32(r + 28 + 8 * k)))
                return "wrong effect";
    }
    return 0;
}

static void load(void)
{
    const char *path = getenv("TAGFORCE_CARDS"), *why;
    int fd, got, size = 0;

    file_tried = 1;
    if (path == 0 || *path == 0 || (fd = open(path, O_RDONLY)) < 0)
        return;
    file_block = __libc_malloc(FILE_MAX_BYTES + 32);
    if (file_block != 0) {
        memset(file_block, 0, FILE_MAX_BYTES + 32);
        file = file_block + (16 - ((size_t)file_block & 15));
        while (size <= FILE_MAX_BYTES && (got = read(fd, file + size, FILE_MAX_BYTES + 1 - size)) > 0)
            size += got;
    }
    close(fd);
    if (file == 0)
        return;
    why = size > FILE_MAX_BYTES ? "too large" : problem(size);
    if (why != 0) {
        fprintf(stderr, "cards: %s: %s, no card added\n", path, why);
        __libc_free(file_block);
        file = file_block = 0;
    }
}

/* The free numbers of this disc, in the order of the table. */
static int free_numbers(const u16 *int_id, u16 *out)
{
    unsigned i;
    int n = 0;

    for (i = 0; i < sizeof card_ids / sizeof card_ids[0] && n < HOST_CARDS_MAX; i++)
        if (card_ids[i] != 0 && int_id[card_ids[i] - FIRST_ID] == 0)
            out[n++] = card_ids[i];
    return n;
}

/* Rows of the game's tables: one more than the last row a number leads to. */
static int count_rows(const u16 *int_id)
{
    int i, rows = 0;

    for (i = 0; i < GAME_ID_END - FIRST_ID; i++)
        if (int_id[i] >= rows)
            rows = int_id[i] + 1;
    return rows;
}

void host_cards_install(CardDb *db)
{
    u16 numbers[HOST_CARDS_MAX];
    int i, n, count, records, added = 0;

    base = 0;
    memset(slot_of_id, 0, sizeof slot_of_id);
    memset(record_of_slot, 0, sizeof record_of_slot);
    if (!file_tried)
        load();
    if (db->prop == 0 || db->int_id == 0 || db->password == 0 || db->sort == 0 || db->genre == 0)
        return;
    /* also without cards: a deck can name a card of a patch that is not there now, past the end of the game's table */
    memset(&tables, 0, sizeof tables);
    memcpy(tables.int_id, db->int_id, (GAME_ID_END - FIRST_ID) * sizeof(u16));
    db->int_id = tables.int_id;
    records = count_rows(tables.int_id);
    if (file == 0 || records > ROWS - HOST_CARDS_MAX)
        return;
    memcpy(tables.prop, db->prop, records * sizeof(CardProp));
    memcpy(tables.password, db->password, records * sizeof(u32));
    memcpy(tables.sort, db->sort, records * sizeof(u16));
    memcpy(tables.genre, db->genre, records * sizeof tables.genre[0]);
    n = free_numbers(tables.int_id, numbers);
    count = (int)rd32(file + 8);
    for (i = 0; i < count; i++) {
        const u8 *r = file + HEADER_BYTES + i * RECORD_BYTES;
        CardProp *p = &tables.prop[records + r[0]];

        if (r[0] >= n)             /* this disc has fewer free numbers than expected */
            continue;
        p->unk0 = numbers[r[0]];
        p->atk = rd16(r + 4);
        p->def = rd16(r + 6);
        p->in_game = 1;
        p->attribute = rd32(r + 24) != 0;          /* 0 Normal Monster, 1 Effect Monster */
        p->kind = r[3];
        p->level = r[1];
        p->type = r[2];
        tables.int_id[numbers[r[0]] - FIRST_ID] = (u16)(records + r[0]);
        slot_of_id[numbers[r[0]]] = (signed char)(r[0] + 1);
        record_of_slot[r[0]] = r;
        added++;
    }
    db->prop = tables.prop;
    db->password = tables.password;
    db->sort = tables.sort;
    db->genre = tables.genre[0];
    base = records;
    fprintf(stderr, "cards: %d of %d cards added\n", added, count);
}

int host_card_slot(int id)
{
    return id > 0 && id < ID_END ? slot_of_id[id] - 1 : -1;
}

unsigned short *host_card_text(int row, int desc)
{
    const u8 *r = base != 0 && row >= base && row < base + HOST_CARDS_MAX ? record_of_slot[row - base] : 0;

    return r != 0 ? (unsigned short *)(file + rd32(r + (desc ? 12 : 8))) : 0;
}

void *host_card_picture(int id, int medium)
{
    int slot = host_card_slot(id);

    return slot >= 0 ? file + rd32(record_of_slot[slot] + (medium ? 20 : 16)) : 0;
}

int host_card_tile(int id)
{
    int slot = host_card_slot(id);

    return slot >= 0 ? HOST_CARDS_TILE_PAGE * 391 + slot : -1;
}

void *host_card_atlas(int page)
{
    return base != 0 && page == HOST_CARDS_TILE_PAGE ? file + rd32(file + 12) : 0;
}

unsigned int host_card_effect_at(int id, int i)
{
    int slot = host_card_slot(id);

    return slot >= 0 ? rd32(record_of_slot[slot] + 24 + 8 * i) : 0;
}

static int is_flip(int moment)
{
    return moment == HOST_MOMENT_FLIP_SUMMON || moment == HOST_MOMENT_FLIPPED_POSITION || moment == HOST_MOMENT_FLIPPED || moment == HOST_MOMENT_FLIPPED_BATTLE;
}

/* The effect of a card for a moment, -1 when it has none. */
static int find_effect(int id, int moment)
{
    int i;

    for (i = 0; i < HOST_EFFECTS; i++) {
        int fits = 0;

        switch (HOST_EFFECT_WHEN(host_card_effect_at(id, i))) {
        case HOST_WHEN_NORMAL_SUMMON: fits = moment == HOST_MOMENT_NORMAL_SUMMON; break;
        case HOST_WHEN_SUMMON: fits = moment >= HOST_MOMENT_NORMAL_SUMMON && moment <= HOST_MOMENT_SPECIAL_SUMMON; break;
        case HOST_WHEN_DESTROYED_BATTLE: fits = moment == HOST_MOMENT_BATTLE; break;
        case HOST_WHEN_MANUAL: fits = moment == HOST_MOMENT_MANUAL; break;
        case HOST_WHEN_ALWAYS: fits = moment == HOST_MOMENT_ALWAYS; break;
        case HOST_WHEN_ATTACKS: fits = moment == HOST_MOMENT_ATTACK; break;
        case HOST_WHEN_TO_GRAVEYARD: fits = moment == HOST_MOMENT_BATTLE || (moment >= HOST_MOMENT_FROM_FIELD && moment <= HOST_MOMENT_SENT); break;
        case HOST_WHEN_STANDBY: fits = moment == HOST_MOMENT_STANDBY; break;
        case HOST_WHEN_FLIPPED: fits = is_flip(moment); break;
        }
        if (fits)
            return i;
    }
    return -1;
}

unsigned int host_card_effect(int id, int moment)
{
    int i = find_effect(id, moment);

    return i >= 0 ? host_card_effect_at(id, i) : 0;
}

unsigned int host_card_cost(int id, int moment)
{
    int i = find_effect(id, moment);

    return i >= 0 ? rd32(record_of_slot[host_card_slot(id)] + 28 + 8 * i) : 0;
}

int host_card_flips(int id)
{
    return HOST_EFFECT_WHEN(host_card_effect(id, HOST_MOMENT_FLIPPED)) == HOST_WHEN_FLIPPED;
}

int host_card_effect_donor(int id)
{
    int i;

    for (i = 0; i < HOST_EFFECTS; i++) {
        u32 e = host_card_effect_at(id, i);

        if (HOST_EFFECT_WHEN(e) == HOST_WHEN_BORROWED)
            return (int)HOST_EFFECT_AMOUNT(e);
    }
    return id;
}
