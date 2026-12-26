/* Recipes made by the player (optional): reads the file named by $TAGFORCE_RECIPES.

   The page makes the file (platform/web/ui/lib/recipes.js), but nothing in it is trusted: a wrong file adds no recipe, a wrong recipe is left out alone.
   Little endian: "TFRC", version, number of recipes (u32), then RECORD_BYTES for each, the one added last at the end:
     0 number (u16, HOST_RECIPE_FIRST..), 2 character (u8), 3 parts of the story (a bit each), 4 from month, day, 6 to month, day (month 1 is May, 8 December),
     8 flags: 1 unlocked from the start, 10 how many cards: main, extra, side (3 u8; the names are those of RecipeData), 14 name (32 u16, ended by 0),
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

char *getenv(const char *);        /* not <stdlib.h>: see cards.c */
int card_get_flag31(int id);
int card_is_attribute9(int id);
unsigned int card_get_attribute(int id);
void deck_name_set(int i, unsigned short c);
void deck_slot_add_card(int i, unsigned int id);
unsigned short *chara_get_name(int i, int j);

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
    int id = c >= OWN_CARD ? host_card_number(c - OWN_CARD) : c;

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
    if (p->parts == 0 || p->parts > 7)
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

/* A Fusion Monster in the main deck of the file belongs to the Extra Deck: a deck made outside of the game does not know which cards those are. */
static int fusion(int id) { return (card_get_attribute(id) & ~1u) == 2; }

static int sorted(const Recipe *r, u16 *main, u16 *extra, int *n_extra)
{
    u16 list[80];
    int i, k = 0, e = now(r->extra, r->n_extra, extra), n = now(r->main, r->n_main, list);

    for (i = 0; i < n; i++) {
        if (!fusion(list[i]))
            main[k++] = list[i];
        else if (e < 15)
            extra[e++] = list[i];
    }
    *n_extra = e;
    return k;
}

static Recipe *there(int id)
{
    u16 main[80], extra[15];
    Recipe *r = find(id);
    int e;

    return r != 0 && sorted(r, main, extra, &e) >= 40 ? r : 0;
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
    d->n_main = sorted(r, d->main_ids, d->extra_ids, &e);
    d->n_extra = e;
    d->n_side = now(r->side, r->n_side, d->side_ids);
}

int host_recipe_today(int type, int part, int month, int day)
{
    int i, date = month * 100 + day;

    find(0);
    for (i = count - 1; i >= 0; i--)
        if (recipes[i].type == type && part >= 1 && part <= 3 && (recipes[i].parts >> (part - 1) & 1) && date >= recipes[i].from && date <= recipes[i].to
            && there(recipes[i].id) != 0)
            return recipes[i].id;
    return 0;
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
}

void host_recipes_beaten(void *setup)
{
    GameState *g = setup;

    unlock(g->slot[1].deck_id);                    /* the opponents, also in a Tag Duel; 2 is the player or empty, 0 his partner or himself */
    if (g->partner_mode == 2)
        unlock(g->slot[3].deck_id);
}

/* ---- the decks of the player */
static const RecipeData *deck(int i, unsigned short **name)
{
    SysSave *s = sysstate_get();

    if (i < 0 || i >= HOST_DECKS || (i > 0 && !s->recs[i - 1].used))
        return 0;
    if (name != 0)
        *name = i == 0 ? s->deck_name : s->recs[i - 1].name;
    return i == 0 ? &s->deck : &s->recs[i - 1].recipe;
}

unsigned short *host_deck_name(int i)
{
    unsigned short *name = 0;

    return deck(i, &name) != 0 ? name : 0;
}

int host_deck_count(int i, int which)
{
    const RecipeData *d = deck(i, 0);
    unsigned int n = d == 0 ? 0 : which == 0 ? d->n_main : which == 1 ? d->n_extra : d->n_side;

    return n <= (which == 0 ? 80u : which == 1 ? 15u : 30u) ? (int)n : 0;
}

int host_deck_card(int i, int which, int n)
{
    const RecipeData *d = deck(i, 0);
    int id;

    if (n < 0 || n >= host_deck_count(i, which))
        return 0;
    id = which == 0 ? d->main_ids[n] : which == 1 ? d->extra_ids[n] : d->side_ids[n];
    return host_card_slot(id) >= 0 ? OWN_CARD + host_card_slot(id) : id;
}

unsigned short *host_character_name(int type)
{
    unsigned short *name = type >= 2 && type < CHARACTERS ? chara_get_name(0, type) : 0;

    return name != 0 && name[0] != 0 ? name : 0;
}
