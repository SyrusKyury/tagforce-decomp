/* Recipes of the player in the game's own code: who plays which deck today, what is loaded, what the lists show. made.h is the file as the page makes it
   (../make.js): 0x163 "June" and 0x165 "Later" of character 5, 0x164 "Always" of 9, open from the start, 0x167 of 7, whose cards are not there. */
#include "check.h"
#include "game.h"
#include "card_db.h"
#include "libstory.h"
#include "host_recipes.h"
#include "made.h"

void recipe_load(int n, RecipeData *out);
unsigned short *recipe_get_name(int n);
unsigned short recipe_get_id(int i);
DeckName *deck_name_get(int i);
DeckSlot *deck_slot_get(int i);
void gamestate_load(const void *src);
int st_chr_deck_find(int i);
int st_chr_deck(int i);
void st_chr_update(int i, int mode);
void st_chr_flag_set(int i, unsigned int bit, int on);
void st_chr_affinity_set(int i, int v);
void st_chr_affinity_add(int i, int d);
int st_chr_affinity(int i);
void st_duel_set_vs(int id, int costume);
void st_duel_set_opp(int id, int costume);
void st_duel_set_args(int a, int b);
void st_duel_set_rule(int mode, unsigned char x, int rule);
void st_duel_set_params_a(int a, int b, int c);
void st_duel_prepare(void);
int list_of(int type);
int listed(int id);
int viewed(int id);
void recipe_viewer_init(int mode, void *p);

/* ---- the file */
static unsigned char file[sizeof made];
static int size = sizeof made, at, there = 1;
char *getenv(const char *name) { return name[9] == 'R' ? "x" : 0; }
int open(const char *path, int mode, ...) { (void)path; (void)mode; at = 0; return there ? 3 : -1; }
int read(int fd, void *out, unsigned long n) { int i; (void)fd; for (i = 0; i < (int)n && at < size; i++) ((unsigned char *)out)[i] = file[at++]; return i; }
int close(int fd) { return fd; }
int memcmp(const void *a, const void *b, unsigned long n) { const unsigned char *x = a, *y = b; for (; n; n--, x++, y++) if (*x != *y) return *x - *y; return 0; }
static void again(void) { int i; for (i = 0; i < (int)sizeof made; i++) file[i] = made[i]; size = sizeof made; there = 1; host_recipes_changed(); }

/* ---- the cards: all of the game are there; of the player the first two, as 6958 and 6959 */
static CardProp prop[3000];
static unsigned short int_id[3000];
static struct CardDb db;
extern struct CardDb *card_db_ptr;
int host_card_number(int slot) { return slot < 2 ? 6958 + slot : 0; }
int host_card_slot(int id) { return id >= 6958 && id < 6960 ? id - 6958 : -1; }
int host_card_copies(int id) { (void)id; return 3; }
int host_card_found(int id) { (void)id; return 0; }
void *host_card_text(int id) { (void)id; return 0; }
int host_in_family(int id, int n) { (void)id; (void)n; return 0; }
void host_cards_install(struct CardDb *d) { (void)d; }
int host_text_instant(void) { return 0; }
void host_pointer_zone(void) {}
void host_pointer_zone_at(void) {}
int host_pointer_take(void) { return 0; }

/* ---- the rest of the game */
static int part = 1;
void se_play_delta(int d) { (void)d; }
int story_mode_get(void) { return part; }
unsigned short *chara_get_name(int i, int j) { static unsigned short name[32] = { 'C' }; (void)i; (void)j; return name; }
void stt_set_c(unsigned short *base, int *off);
unsigned short *wcscpy(unsigned short *d, const unsigned short *s) { int i = -1; do { i++; d[i] = s[i]; } while (s[i]); return d; }
static unsigned char ydc[8 + 2 + 80 + 4];
void *ehp_find(void *pack, const char *name, int flags) { (void)pack; (void)flags; return name[0] == 'R' || name[0] == 'r' ? ydc : 0; }
unsigned short *table_get_entry(void *t, int i) { static unsigned short name[2] = { 'G' }; (void)t; (void)i; return name; }
int sprintf(char *out, const char *format, ...) { int i; for (i = 0; format[i]; i++) out[i] = format[i]; out[i] = 0; return i; }
char *strcpy(char *d, const char *s) { int i = -1; do { i++; d[i] = s[i]; } while (s[i]); return d; }

static ScalDate date;
static int state_now[4];
static unsigned int flags_now[16];
static StoryChrSave saved[150];
static StoryChrFlags seen;
static int params[8];
void scal_bind(ScalDate *date, int *state, unsigned int *flags);
void st_duel_set_params(int *p);
static unsigned short table[] = { 0, 0, 0, 0, 0, 0, 0, 33, 0, 0, 0, 0, 0, 0, 0, 0 };
static int today(int p, int month, int day, int chr) { part = p; date.month = month; date.day = day; return st_chr_deck_find(chr); }

void suite(void)
{
    RecipeData d;
    GameState g;
    int i;

    for (i = 0; i < 3000; i++) { int_id[i] = i; prop[i].in_game = 1; prop[i].attribute = 1; }
    card_db_ptr = &db; db.prop = prop; db.int_id = int_id; db.sort = int_id;
    for (i = 0; i < 150; i++) st_chr[i].deck = table;
    st_chr_save = saved; st_chr_flags = &seen;
    scal_bind(&date, state_now, flags_now); st_duel_set_params(params);
    { static unsigned short none[4]; static int off[4]; stt_set_c(none, off); }
    again();

    test_case("the deck of the game, and the recipe on its days");
    EQUAL(today(1, 2, 9, 3), 33);
    EQUAL(today(1, 2, 10, 3), 0x163);
    EQUAL(today(1, 2, 19, 3), 0x163);
    EQUAL(today(1, 3, 5, 3), 0x165);               /* both hold: the one added last */
    EQUAL(today(1, 4, 10, 3), 0x165);
    EQUAL(today(1, 4, 11, 3), 33);
    test_case("only in its parts");
    EQUAL(today(2, 2, 15, 3), 33);
    EQUAL(today(2, 4, 2, 3), 0x165);
    EQUAL(today(3, 4, 4, 3), 33);
    test_case("other characters");
    EQUAL(today(3, 8, 31, 7), 0x164);
    EQUAL(today(1, 2, 10, 4), 33);
    test_case("a recipe without its cards, or that is off, is not there");
    EQUAL(today(1, 2, 10, 5), 33);
    CHECK(!host_recipe_there(0x166) && !host_recipe_there(0x167) && recipe_get_name(0x167) == 0 && recipe_get_id(0x167) == 0);

    test_case("its deck and name");
    recipe_load(0x165, &d);
    CHECK(d.n_main == 40 && d.n_extra == 1 && d.n_side == 2);
    CHECK(d.main_ids[0] == 6958 && d.main_ids[1] == 6959 && d.main_ids[2] == 4302 && d.extra_ids[0] == 4321 && d.side_ids[1] == 4323);
    CHECK(recipe_get_name(0x165)[0] == 'L' && recipe_get_name(0x165)[5] == 0 && recipe_get_id(0x165) != 0);
    CHECK(recipe_get_name(33)[0] == 'G' && recipe_get_id(33) != 0);

    test_case("a Fusion Monster in the main deck goes to the Extra Deck");
    prop[int_id[4150 - 4000]].attribute = 3;
    recipe_load(0x168, &d);
    CHECK(d.n_main == 40 && d.n_extra == 2 && d.extra_ids[0] == 4150 && d.extra_ids[1] == 4150 && d.main_ids[39] == 4119);
    CHECK(host_recipe_there(0x168) && !host_recipe_there(0x169));

    test_case("a duel of the story with it; meeting it does not unlock it");
    part = 1; date.month = 2; date.day = 10; saved[3].recipe = st_chr_deck_find(3);
    st_duel_set_vs(4, 1); st_duel_set_args(0, 0); st_duel_set_rule(1, 0, 1); st_duel_set_params_a(1, 2, 3);
    st_duel_prepare();
    CHECK(game_state_get()->slot[1].deck_id == 0x163 && game_state_get()->slot[1].recipe.n_main == 40 && game_state_get()->slot[1].recipe.main_ids[0] == 4100);
    EQUAL(game_state_get()->slot[1].deck_name[0], 'J');
    CHECK(!deck_name_get(0x163)->set && deck_slot_get(5)->count == 0);
    test_case("beating it does");
    host_recipes_beaten(game_state_get());
    CHECK(deck_name_get(0x163)->set && deck_name_get(0x163)->val == 5 && deck_slot_get(5)->count == 1 && deck_slot_get(5)->cards[0] == 0x163);
    test_case("both opponents of a Tag Duel, not the partner");
    g = *game_state_get();
    g.slot[0].deck_id = 0x163; g.slot[1].deck_id = 33; g.slot[3].deck_id = 0x165; g.partner_mode = 1;
    host_recipes_beaten(&g); CHECK(!deck_name_get(0x165)->set);
    g.partner_mode = 2;
    host_recipes_beaten(&g); CHECK(deck_name_get(0x165)->set && !deck_name_get(33)->set);

    test_case("the lists");
    deck_name_get(33)->set = 1; deck_name_get(0x165)->set = 0; deck_name_get(0x167)->set = 1;
    list_of(1);
    CHECK(listed(33) && listed(0x163) && listed(0x164) && !listed(0x165) && !listed(0x167));
    recipe_viewer_init(0, 0);
    CHECK(viewed(33) && viewed(0x163) && viewed(0x164) && !viewed(0x165) && !viewed(0x167));
    test_case("a character whose places in the save are full");
    deck_slot_get(5)->count = 6;
    for (i = 0; i < 6; i++) deck_slot_get(5)->cards[i] = 1 + i;
    list_of(5);
    CHECK(listed(1) && listed(0x163) && !listed(0x164) && !listed(0x165));

    test_case("the decks of the player, for the page");
    {
        SysSave *save = sysstate_get();

        save->deck.n_main = 41; save->deck.main_ids[0] = 4100; save->deck.main_ids[40] = 6959; save->deck.n_extra = 1; save->deck.extra_ids[0] = 4200; save->deck_name[0] = 'O';
        save->recs[2].used = 1; save->recs[2].name[0] = 'S'; save->recs[2].recipe.n_side = 2; save->recs[2].recipe.side_ids[1] = 4300; save->recs[2].recipe.n_main = 200;
        CHECK(host_deck_name(0)[0] == 'O' && host_deck_count(0, 0) == 41 && host_deck_card(0, 0, 0) == 4100 && host_deck_card(0, 0, 40) == 0x8001 && host_deck_card(0, 0, 41) == 0 && host_deck_card(0, 1, 0) == 4200);
        CHECK(host_deck_name(1) == 0 && host_deck_count(1, 0) == 0 && host_deck_card(1, 0, 0) == 0 && host_deck_name(HOST_DECKS) == 0 && host_deck_name(-1) == 0);
        CHECK(host_deck_name(3)[0] == 'S' && host_deck_card(3, 2, 1) == 4300 && host_deck_count(3, 0) == 0);
        CHECK(host_character_name(1) == 0 && host_character_name(0x98) == 0 && host_character_name(5)[0] == 'G');
    }

    test_case("Chazz in Obelisk Blue duels, and stays no friend");
    {
        static unsigned short sche[25 * 8], none[16], step[] = { 1, 1000, 0, 0 };
        static const int event[] = { 20, 49999, 31000 };         /* the refusal, the hours without duels, the duel */
        StoryChrSave *s = &saved[4];

        for (i = 0; i < 3; i++) { sche[i * 25] = i ? 0 : 20; sche[i * 25 + 1] = i ? i * 10 : 1; sche[i * 25 + 8] = sche[i * 25 + 20] = sche[i * 25 + 21] = sche[i * 25 + 22] = event[i]; }
        sche[4 * 25] = 21; sche[4 * 25 + 1] = 1; sche[4 * 25 + 22] = 20;
        st_chr[4].sche = st_chr[5].sche = sche; st_chr[4].step = step;
        st_chr[4].gp = st_chr[4].gs = st_chr[4].gc = st_chr[4].g = st_chr[5].gp = st_chr[5].gs = st_chr[5].gc = st_chr[5].g = none;
        part = 1; s->level = 1; s->look_id = 20; st_chr_flag_set(4, 2, 1); date.slot = 5;
        st_chr_update(4, 1); EQUAL(s->x38, 31000); EQUAL(s->x30, 20);
        st_chr_affinity_set(4, 100); st_chr_affinity_add(4, 300); EQUAL(st_chr_affinity(4), 100);
        st_chr_affinity_add(4, -30); EQUAL(st_chr_affinity(4), 70);
        date.slot = 12; st_chr_update(4, 1); EQUAL(s->x38, 49999);
        date.slot = 5; part = 2; st_chr_update(4, 1); EQUAL(s->x38, 20); part = 1;
        st_chr_flag_set(4, 2, 0); st_chr_update(4, 1); EQUAL(s->x38, 20);
        st_chr_affinity_add(4, 300); EQUAL(st_chr_affinity(4), 370);
        st_chr_flag_set(4, 2, 1); s->look_id = 21; st_chr_update(4, 1); EQUAL(s->x38, 20);
        saved[5].look_id = 20; saved[5].level = 1; st_chr_flag_set(5, 2, 1); st_chr_update(5, 1); EQUAL(saved[5].x38, 20);
    }

    test_case("a save from when the recipe was there");
    saved[3].recipe = 0x163; there = 0; host_recipes_changed();
    EQUAL(st_chr_deck(3), 33);
    CHECK(recipe_get_name(0x163) == 0);
    g.slot[1].deck_id = 0x163;
    gamestate_load(&g);
    EQUAL(game_state_get()->slot[1].recipe.n_main, 0);

    test_case("damaged files add nothing, a damaged recipe is left out alone");
    for (i = 0; i < 12; i++) { again(); file[i] ^= 0x40; CHECK(!host_recipe_there(0x163)); }
    for (size = 0; size < (int)sizeof made; size += 7) { there = 1; host_recipes_changed(); CHECK(!host_recipe_there(0x163)); }
    {
        static const struct { int at, to; } wrong[] = { { 0, 0x62 }, { 1, 2 }, { 2, 1 }, { 2, 0x98 }, { 3, 0 }, { 3, 8 }, { 4, 0 }, { 4, 9 }, { 5, 0 }, { 6, 1 }, { 7, 32 }, { 10, 39 }, { 10, 81 }, { 11, 16 }, { 12, 31 }, { 14, 0 }, { 76, 1 }, { 79, 0 }, { 79, 0x7F }, { 79, 0xFF } };

        for (i = 0; i < (int)(sizeof wrong / sizeof *wrong); i++) {
            again(); file[12 + wrong[i].at] = wrong[i].to;
            check_true(!host_recipe_there(0x163) && host_recipe_there(0x164), "only the damaged one is out", __FILE__, i);
        }
    }
    again();
    CHECK(host_recipe_there(0x163));
}
