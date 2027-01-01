/* Banlists in the game's own code (src/BOOT/inv.c, src/liblimitlist/ll_menu.c) with the files the page makes (make.js). argv[1]: their folder. Each case is a program of its own. */
#include <stdio.h>
int atoi(const char *);
int setenv(const char *, const char *, int);
void exit(int);
#include <string.h>
#include "game.h"
#include "host_cards.h"
#include "host_banlists.h"
#include "key.h"

int inv_get_limit(unsigned short id);
int ll_apply_list(unsigned short choice);
void newgame_init_inventory(void);

/* ---- the rest of the game */
static SysSave save;
SysSave *sysstate_get(void) { return &save; }
const unsigned short card_limit_table[0xA6] = { 4200, 0, 4201, 1 };       /* the list of a new game, invented; the other rows are no card */
int card_index_from_id2(int id) { return id >= 4007 && id < 6958 ? (id - 4000) % 2600 : host_card_slot(id) >= 0 ? 2480 + host_card_slot(id) : 0; }
int card_is_attribute9(int id) { (void)id; return 0; }
int card_get_flag31(int id) { return (id >= 4007 && id < 6590) || host_card_slot(id) >= 0; }
int card_id_remap(int id) { return id; }
int card_attribute_icon_is3(int id) { (void)id; return 0; }
int host_cards_end(void) { return 7002; }
int host_card_number(int slot) { return slot == 2 ? 7000 : slot == 3 ? 7001 : 0; }
int host_card_slot(int id) { return id == 7000 ? 2 : id == 7001 ? 3 : -1; }
int host_card_copies(int id) { return id == 7001 ? 2 : 3; }
int host_card_found(int id) { (void)id; return 1; }
unsigned short *wcsncpy16(unsigned short *d, const unsigned short *s, int n) { int i; for (i = 0; i < n && s[i]; i++) d[i] = s[i]; for (; i < n; i++) d[i] = 0; return d; }
static unsigned short words[3][8] = { { 'S', 'T', 'A', 'R', 'T' }, { 'O', 'T', 'H', 'E', 'R' } };
unsigned short *sysmsg_get(int i) { (void)i; return words[0]; }
unsigned short *table_get_entry(void *t, unsigned int i) { (void)t; (void)i; return words[1]; }
void *llres_get(unsigned short id) { (void)id; return 0; }
static int built;
void ll_build(void) { built++; }

static int named(const char *s) { int i; for (i = 0; s[i]; i++) if (save.player_name[i] != (unsigned char)s[i]) return 0; return save.player_name[i] == 0; }
#define L(id) inv_get_limit(id)
#define CHECK(x) do { if (!(x)) { printf("FAIL %d: %s\n", __LINE__, #x); return 1; } } while (0)
static char path[600];
static void with(const char *folder, const char *name) { snprintf(path, sizeof path, "%s/%s.bin", folder, name); setenv("TAGFORCE_BANLISTS", path, 1); }
static void new_game(void) { memset(&save, 0, sizeof save); newgame_init_inventory(); host_banlist_new_game(); }
static void keep_save(int out, const char *folder) { char p[600]; FILE *f; snprintf(p, sizeof p, "%s/save", folder); f = fopen(p, out ? "wb" : "rb"); if (f == 0 || (out ? fwrite(&save, 1, sizeof save, f) : fread(&save, 1, sizeof save, f)) != sizeof save) exit(3); fclose(f); }

int main(int argc, char **argv)
{
    const char *dir = argv[1];
    int i;

    (void)argc;
    switch (atoi(argv[2])) {
    case 0:                                        /* no file: the game as always, no word in the save */
        new_game();
        CHECK(L(4200) == 0 && L(4201) == 1 && L(4202) == 3 && named("START") && L(7000) == 3 && L(7001) == 2);
        for (i = HOST_BANLIST_WORDS; i < 64; i++)
            CHECK(save.player_name[i] == 0);
        CHECK(host_banlist_count() == 0 && host_banlist_name(2) == 0);
        CHECK(ll_apply_list(1) == 1 && built == 1 && L(0x16E4) == 0 && L(0x0FB8) == 1 && L(0x188C) == 2 && L(4200) == 3 && named("OTHER"));
        CHECK(ll_apply_list(0) == 1 && L(4200) == 0 && L(0x16E4) == 3 && named("START"));
        host_banlist_loaded();
        CHECK(L(4200) == 0);
        keep_save(1, dir);
        break;
    case 1:                                        /* that save, and the other list of the game as the default */
        with(dir, "game");
        keep_save(0, dir);
        host_banlist_loaded();
        CHECK(L(0x16E4) == 0 && L(4200) == 3 && named("Second list of the game"));
        CHECK(host_banlist_count() == 0 && host_banlist_name(2) == 0);
        ll_apply_list(1);
        CHECK(L(0x16E4) == 0 && named("OTHER"));
        ll_apply_list(0);                          /* chosen in the game: the default does not come back at the next start */
        host_banlist_loaded();
        CHECK(L(0x16E4) == 3 && L(4200) == 0 && named("START"));
        keep_save(1, dir);
        break;
    case 2:                                        /* the player's list, not chosen: in the menu of the game, and not put in by itself */
        with(dir, "mine");
        keep_save(0, dir);
        host_banlist_loaded();
        CHECK(L(4200) == 0 && L(4100) == 3);
        CHECK(host_banlist_count() == 1 && host_banlist_key(0) == MINE && host_banlist_key(1) == 0 && host_banlist_name(MINE)[0] == 'M');
        ll_apply_list(2);
        CHECK(L(4200) == 3 && L(4100) == 0 && L(4101) == 1 && L(7000) == 1 && L(7001) == 2 && named("Mine"));
        ll_apply_list(0);
        CHECK(L(4100) == 3 && L(7000) == 3 && L(4200) == 0);
        new_game();
        CHECK(L(4200) == 0 && named("START"));
        break;
    case 3:                                        /* chosen: in a new game, and in a save */
        with(dir, "chosen");
        new_game();
        CHECK(L(4200) == 3 && L(4100) == 0 && L(4101) == 1 && L(7000) == 1 && named("Mine"));
        keep_save(0, dir);
        host_banlist_loaded();
        CHECK(L(4200) == 3 && L(4100) == 0 && named("Mine"));
        keep_save(1, dir);
        break;
    case 4:                                        /* the same list, changed by its author */
        with(dir, "later");
        keep_save(0, dir);
        host_banlist_loaded();
        CHECK(L(4100) == 3 && L(4101) == 3 && L(4102) == 2 && L(7000) == 3 && named("Mine"));
        break;
    case 5:                                        /* both lists of the game changed */
        with(dir, "changed");
        new_game();
        CHECK(L(4200) == 3 && L(4110) == 2 && named("My start") && host_banlist_count() == 1 && host_banlist_name(1)[3] == 's');
        ll_apply_list(1);
        CHECK(L(4111) == 0 && L(4110) == 3 && named("My second"));
        ll_apply_list(0);
        CHECK(L(4111) == 3 && L(4110) == 2 && named("My start"));
        break;
    case 6:                                        /* a list that is not there any more: the limits stay as they are */
        keep_save(0, dir);
        host_banlist_loaded();
        CHECK(L(4100) == 0 && L(4200) == 3 && named("Mine"));
        break;
    case 7:                                        /* a damaged file says so and changes nothing */
        with(dir, "bad");
        new_game();
        CHECK(L(4200) == 0 && named("START") && host_banlist_count() == 0);
        break;
    }
    puts("ok");
    return 0;
}
