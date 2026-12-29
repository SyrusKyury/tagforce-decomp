/* Recipes made by the player (optional): reads the file named by $TAGFORCE_RECIPES.

   The page makes the file (platform/web/ui/lib/recipes.js), but nothing in it is trusted: a wrong file adds no recipe, a wrong recipe is left out alone.
   Little endian: "TFRC", version, number of recipes (u32), then RECORD_BYTES for each, the one added last at the end:
     0 number (u16, HOST_RECIPE_FIRST..), 2 character (u8), 3 parts of the story (a bit each), 4 from month, day, 6 to month, day (month 1 is May, 8 December),
     8 flags: 1 unlocked from the start, 10 how many cards: main, extra, side (3 u8; the names are those of RecipeData, where extra is the Side Deck and side the Extra Deck), 14 name (32 u16, ended by 0),
     78 the cards (80 + 15 + 31 u16, each part from its own place).
   A card is a number of the game or 0x8000 + the slot of a card of the player. One that is not there now is left out; with fewer than 40 in the main
   deck the recipe is not there, and the character plays as always. */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "game.h"
#include "host_cards.h"
#include "host_recipes.h"
#include "host_characters.h"

char *getenv(const char *);        /* not <stdlib.h>: see cards.c */
int card_get_flag31(int id);
int card_is_attribute9(int id);
int card_id_remap(int id);
unsigned int card_get_attribute(int id);
void deck_name_set(int i, unsigned short c);
void deck_slot_add_card(int i, unsigned int id);
void deck_slot_set_level(int i, int n);
int deck_slot_get_level(int i);

#define VERSION 1
#define HEADER_BYTES 12
#define RECORD_BYTES 330
#define NAME_AT 14
#define CARDS_AT 78
#define CHARACTERS 0x98
#define GAME_ID_FIRST 4007
#define GAME_ID_END 6958
#define OWN_CARD 0x8000

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct {
    int id, type, parts, from, to, flags;
    unsigned short name[32];
    u16 main[80], extra[15], side[31];
    int n_main, n_extra, n_side;
} Recipe;

static Recipe recipes[HOST_RECIPES_MAX];
static int count, tried;
static volatile int changed;

static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static u16 rd16(const u8 *p) { return (u16)(p[0] | p[1] << 8); }

static int card_ok(u16 c)
{
    return c >= OWN_CARD ? c - OWN_CARD < HOST_CARDS_MAX : c >= GAME_ID_FIRST && c < GAME_ID_END;
}

/* The number card c has now, 0 when it is not there. */
static int card_now(u16 c)
{
    int id = c >= OWN_CARD ? host_card_number(c - OWN_CARD) : c, k;

    for (k = 0; k < 5 && id != 0 && !card_get_flag31(id); k++)       /* a number of the game that this disc has no card for: the same card with another picture */
        id = card_id_remap(id);

    return id != 0 && !card_is_attribute9(id) && card_get_flag31(id) ? id : 0;
}

static int cards(u16 *out, const u8 *from, int n, int most)
{
    int i;

    if (n > most)
        return 0;
    for (i = 0; i < n; i++) {
        out[i] = rd16(from + 2 * i);
        if (!card_ok(out[i]))
            return 0;
    }
    return 1;
}

/* Why record r is no recipe, 0 when it is one. */
static const char *record(Recipe *p, const u8 *r)
{
    int i;

    memset(p, 0, sizeof *p);
    p->id = rd16(r);
    p->type = r[2];
    p->parts = r[3];
    p->from = r[4] * 100 + r[5];
    p->to = r[6] * 100 + r[7];
    p->flags = rd16(r + 8);
    if (p->id < HOST_RECIPE_FIRST || p->id >= HOST_RECIPE_END)
        return "wrong number";
    for (i = 0; i < count; i++)
        if (recipes[i].id == p->id)
            return "its number is there twice";
    if (p->type < 2 || p->type >= CHARACTERS)
        return "wrong character";
    if (p->parts > 7)                              /* 0: only in events of the player */
        return "no part of the story";
    if (r[4] < 1 || r[4] > 8 || r[6] < 1 || r[6] > 8 || r[5] < 1 || r[5] > 31 || r[7] < 1 || r[7] > 31 || p->from > p->to)
        return "wrong dates";
    for (i = 0; i < 32; i++)
        p->name[i] = rd16(r + NAME_AT + 2 * i);
    if (p->name[0] == 0 || p->name[31] != 0)
        return "wrong name";
    p->n_main = r[10];
    p->n_extra = r[11];
    p->n_side = r[12];
    if (p->n_main < 40 || !cards(p->main, r + CARDS_AT, p->n_main, 80) || !cards(p->extra, r + CARDS_AT + 160, p->n_extra, 15) || !cards(p->side, r + CARDS_AT + 190, p->n_side, 30))
        return "wrong deck";
    return 0;
}

static void load(void)
{
    static u8 file[HEADER_BYTES + HOST_RECIPES_MAX * RECORD_BYTES + 1];
    const char *path = getenv("TAGFORCE_RECIPES"), *why = 0;
    int fd, got, size = 0, i, n;

    tried = 1;
    changed = 0;
    count = 0;
    if (path == 0 || *path == 0 || (fd = open(path, O_RDONLY)) < 0)
        return;
    while (size < (int)sizeof file && (got = read(fd, file + size, sizeof file - size)) > 0)
        size += got;
    close(fd);
    if (size == 0)
        return;
    if (size < HEADER_BYTES || memcmp(file, "TFRC", 4) != 0)
        why = "not a file of recipes";
    else if (rd32(file + 4) != VERSION)
        why = "made for another version";
    else if (rd32(file + 8) > HOST_RECIPES_MAX || size != (int)(HEADER_BYTES + rd32(file + 8) * RECORD_BYTES))
        why = "wrong size";
    if (why != 0) {
        fprintf(stderr, "recipes: %s: %s, no recipe added\n", path, why);
        return;
    }
    n = rd32(file + 8);
    for (i = 0; i < n; i++) {
        why = record(&recipes[count], file + HEADER_BYTES + i * RECORD_BYTES);
        if (why != 0)
            fprintf(stderr, "recipes: recipe %d: %s, left out\n", i + 1, why);
        else
            count++;
    }
    fprintf(stderr, "recipes: %d of %d recipes added\n", count, n);
}

void host_recipes_changed(void) { changed = 1; }

static Recipe *find(int id)
{
    int i;

    if (!tried || changed)
        load();
    if (id < HOST_RECIPE_FIRST || id >= HOST_RECIPE_END)
        return 0;
    for (i = 0; i < count; i++)
        if (recipes[i].id == id)
            return &recipes[i];
    return 0;
}

static int now(const u16 *list, int n, u16 *out)
{
    int i, k = 0;

    for (i = 0; i < n; i++) {
        int id = card_now(list[i]);

        if (id != 0) {
            if (out != 0)
                out[k] = (u16)id;
            k++;
        }
    }
    return k;
}

/* A Fusion Monster in the main deck of the file belongs to the Extra Deck: a deck made outside of the game does not know which cards those are. That is the
   deck of up to 30 cards that RecipeData calls side: the 351 decks of the disc have all their Fusion Monsters there, and none in the one it calls extra. */
static int fusion(int id) { return (card_get_attribute(id) & ~1u) == 2; }

static int sorted(const Recipe *r, u16 *main, u16 *side, int *n_side)
{
    u16 list[80];
    int i, k = 0, e = now(r->side, r->n_side, side), n = now(r->main, r->n_main, list);

    for (i = 0; i < n; i++) {
        if (!fusion(list[i]))
            main[k++] = list[i];
        else if (e < 30)
            side[e++] = list[i];
    }
    *n_side = e;
    return k;
}

static Recipe *there(int id)
{
    u16 main[80], side[31];
    Recipe *r = find(id);
    int e;

    return r != 0 && sorted(r, main, side, &e) >= 40 ? r : 0;
}

int host_recipe_there(int id) { return there(id) != 0; }
unsigned short *host_recipe_name(int id) { Recipe *r = there(id); return r != 0 ? r->name : 0; }
int host_recipe_of(int id) { Recipe *r = there(id); return r != 0 ? r->type : 0; }
int host_recipe_open(int id) { Recipe *r = there(id); return r != 0 && (r->flags & 1); }

void host_recipe_deck(int id, void *out)
{
    RecipeData *d = out;
    Recipe *r = there(id);
    int e;

    memset(d, 0, sizeof *d);
    if (r == 0)
        return;
    d->n_main = sorted(r, d->main_ids, d->side_ids, &e);
    d->n_side = e;
    d->n_extra = now(r->extra, r->n_extra, d->extra_ids);
}

int host_recipe_today(int type, int part, int month, int day)
{
    int i, date = month * 100 + day;

    find(0);
    for (i = count - 1; i >= 0; i--)
        if (recipes[i].type == type && part >= 1 && part <= 3 && (recipes[i].parts >> (part - 1) & 1) && date >= recipes[i].from && date <= recipes[i].to
            && there(recipes[i].id) != 0)
            return recipes[i].id;
    for (i = count - 1; i >= 0 && host_character(type); i--)      /* one of the player has no deck of the game: on the other days too he plays one of these */
        if (recipes[i].type == type && recipes[i].parts != 0 && there(recipes[i].id) != 0)
            return recipes[i].id;
    return 0;
}

/* In the console: the deck a character brings to a duel of the story, and for each of the player's decks for him what it is made for and how much of it is there. */
void host_recipe_tell(int type, int part, int month, int day, int deck)
{
    u16 main[80], side[31];
    int i, k, e, left;

    find(0);
    for (i = k = 0; i < count; i++)
        k += recipes[i].type == type;
    if (k == 0)
        return;
    fprintf(stderr, "recipes: duel with character %d in part %d, month %d (1 is May), day %d: deck %d%s\n", type, part, month, day, deck, deck >= HOST_RECIPE_FIRST ? ", yours" : ", the game's");
    for (i = 0; i < count; i++) {
        const Recipe *r = &recipes[i];

        if (r->type != type)
            continue;
        fprintf(stderr, "recipes: deck %d is for part%s%s%s, %d/%d to %d/%d (month/day), with %d of the 40 cards its main deck needs", r->id, r->parts & 1 ? " 1" : "", r->parts & 2 ? " 2" : "", r->parts & 4 ? " 3" : "",
            r->from / 100, r->from % 100, r->to / 100, r->to % 100, sorted(r, main, side, &e));
        for (k = 0, left = 12; k < r->n_main && left > 0; k++)
            if (card_now(r->main[k]) == 0 && (k == 0 || r->main[k] != r->main[k - 1])) {
                fprintf(stderr, "%s%s%d", left == 12 ? "; not there: " : ", ", r->main[k] >= OWN_CARD ? "your card " : "", r->main[k] >= OWN_CARD ? r->main[k] - OWN_CARD : r->main[k]);
                left--;
            }
        fprintf(stderr, "\n");
    }
}

static void unlock(int id)
{
    int type = host_recipe_of(id);

    if (type != 0) {
        deck_name_set(id, (unsigned short)type);
        deck_slot_add_card(type, id);
    }
}

void host_recipes_unlock(void)
{
    int id;

    for (id = HOST_RECIPE_FIRST; id < HOST_RECIPE_END; id++)
        if (host_recipe_open(id))
            unlock(id);
    for (id = 2; id < CHARACTERS; id++)            /* with a deck he can be chosen in Free Duel from the start */
        if (host_character_open(id) && host_recipe_today(id, 0, 0, 0) != 0) {
            unlock(host_recipe_today(id, 0, 0, 0));
            if (deck_slot_get_level(id) < 2)
                deck_slot_set_level(id, 2);
        }
}

void host_recipes_beaten(void *setup)
{
    GameState *g = setup;

    unlock(g->slot[1].deck_id);                    /* the opponents, also in a Tag Duel; 2 is the player or empty, 0 his partner or himself */
    if (g->partner_mode == 2)
        unlock(g->slot[3].deck_id);
}
