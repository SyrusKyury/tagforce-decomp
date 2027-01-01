/* A player for the game's shop and password machine: card_db.c, inv.c, src/libshop and src/libpassword as the port builds them, with
   platform/pc/cards.c and packs.c. The disc (invented), cards.bin, packs.bin and the save are files of the folder it runs in; test_whole.py
   makes them and writes the orders to a file. Each order prints its answers on one line after "=":
     K            packs of the player that are sold, points paid until now
     S slot       number of the card in this slot
     C id         copies in the collection, and 1 when the card can be rented
     B kind       buys one pack: 1 when the shop sold it
     O            opens what was bought and takes it home: id:kind:copies ...
     P password   types it: the number of the card, 0 when the machine does not know it
     N n          rents n cards: how many are rented, how many have the right number and state, and how many there are after all but one are given back
     D id         a recipe with this card four times and 4017 twice: which of them it shows as owned
     W            writes the save */
#include "check.h"
#include "libshop.h"
#undef RES_BG
#include "libpassword.h"

ShopState shop;
ShopOpen *shop_open;
PasswordState pw;
extern struct ShopFileOfTest { unsigned short id, pack; void *data; const char *name; } shop_packs[2], shop_strs[7];
extern short shop_rarity_slots[4];
void shop_packs_refresh(void);
void shop_buy_step(void);
void shop_result_update(void);
void shop_items_commit(void);
void st_check(void);
int st_found(void);
int card_db_load(void);
extern int card_db_ready;
int shop_pack_can_buy(unsigned short pack);
int shop_open_next_kind(int kind);
int inv_get_count(unsigned short id);
int inv_get_bit0(unsigned short id);
#include "host_cards.h"
#include "host_unlock.h"
void shim_unexpected(const char *name);
int host_packs(void);
int host_card_number(int slot);

static int sys(int n, int a, int b, int c)
{
    int r;

    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "b"(a), "c"(b), "d"(c) : "memory");
    return r;
}
int open(const char *path, int flags, ...) { return sys(5, (int)path, flags, 0644); }
int read(int fd, void *p, unsigned long n) { return sys(3, fd, (int)p, n); }
long lseek(int fd, long to, int from) { return sys(19, fd, to, from); }
int close(int fd) { return sys(6, fd, 0, 0); }
static void out(const char *s) { int n = 0; while (s[n]) n++; sys(4, 1, (int)s, n); }
static void number(int v, const char *after)
{
    char b[12];
    int i = 11;
    unsigned int u = v < 0 ? -v : v;

    b[i] = 0;
    do b[--i] = '0' + u % 10; while (u /= 10);
    if (v < 0) b[--i] = '-';
    out(b + i);
    out(after);
}

static char memory[24 << 20] __attribute__((aligned(16)));
static int used;
void *__libc_malloc(unsigned long n) { void *p = memory + used; used += (n + 31) & ~15; if (used > (int)sizeof(memory)) shim_unexpected("malloc"); return p; }
void __libc_free(void *p) { (void)p; }
void *malloc(unsigned long n) { return __libc_malloc(n); }
void *heap_alloc(void *h, int n) { (void)h; return __libc_malloc(n); }
void *memcpy(void *d, const void *s, unsigned int n) { unsigned int i; for (i = 0; i < n; i++) ((char *)d)[i] = ((const char *)s)[i]; return d; }
void *memset(void *d, int c, unsigned int n) { unsigned int i; for (i = 0; i < n; i++) ((char *)d)[i] = c; return d; }
int memcmp(const void *a, const void *b, unsigned int n) { const unsigned char *x = a, *y = b; for (; n; n--, x++, y++) if (*x != *y) return *x - *y; return 0; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a - *b; }
char *strcpy(char *to, const char *from) { char *p = to; while ((*p++ = *from++) != 0) ; return to; }
char *strcat(char *to, const char *from) { char *p = to; while (*p) p++; strcpy(p, from); return to; }

static char *name_is(const char *name, const char *want, char *file) { return strcmp(name, want) == 0 ? file : 0; }
char *getenv(const char *name) { char *f = name_is(name, "TAGFORCE_CARDS", "cards.bin"); return f ? f : name_is(name, "TAGFORCE_PACKS", "packs.bin"); }

static void *file(const char *name, int needed)
{
    int fd = open(name, 0), got;
    char *p = memory + used;

    if (fd < 0) {
        if (needed) shim_unexpected(name);
        return 0;
    }
    while ((got = read(fd, memory + used, 1 << 20)) > 0) used += got;
    used = (used + 31) & ~15;
    return p;
}

/* the save, the disc, the player's button and the numbers of chance */
static char save[1 << 17] __attribute__((aligned(16)));
static PadState pad;
static unsigned int seed;
static int paid, states[48], saved[48];
void *sysstate_get(void) { return save; }
int ehp_mount(void (*cb)(void *), void *pack) { (void)cb; (void)pack; return 1; }
void *ehp_find(void *pack, const char *name, int *size) { (void)pack; (void)size; return file(name, 1); }
int cfg_get_language(void) { return 1; }
PadState *pad_get(void) { pad.b.trig = 0x4000; return &pad; }                /* always pressed: the texts go on */
unsigned int rand_next_alias(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
void shop_points_add(int by, int x, int y) { (void)x; (void)y; paid -= by; }

/* the 48 records of the shop in the save: another kind stops the test */
static int kind(int i) { if (i < 0 || i >= 48) shim_unexpected("the save with a kind of the player"); return i; }
int sysflag_get2(int i) { return states[kind(i)]; }
void sysflag_set2(int i, int v) { states[kind(i)] = v; }
int sysflag_test(unsigned int bit) { (void)bit; return 0; }
unsigned char sysflag_rec_get_byte0(int i) { return saved[kind(i)]; }
void sysflag_rec_set_byte0(int i, unsigned char v) { saved[kind(i)] = v; }
unsigned short *sysflag_rec_get_data(int i) { static unsigned short cycle[48][20]; return cycle[kind(i)]; }
void sysflag_rec_set_u16(int i, int n, unsigned short v) { sysflag_rec_get_data(i)[n] = v; }
void sysstate_set_byte_3e38(int i) { kind(i); }
int sysstate_get_u32_54(int i) { (void)i; return 10000; }
int day_next(void) { return 0; }
int value_to_tier(int v) { (void)v; return 0; }
unsigned char *sysstate2_get_ptr_51c(void) { static unsigned char none[4096]; return none; }

int sysvar_get_a8c(void) { return 0; }
/* no scripts written by hand here */
void host_script_forget(void) {}
void *host_script_load(void) { return 0; }
void *host_script_program(void) { return 0; }
/* what else the shelf asks: no deck, a new collection */
void deck_cur_get_u16_0(short *to) { *to = 0; }
unsigned short deck_slot_get_value(int i) { (void)i; return 0; }
unsigned short inv_collection_permille(void) { return 0; }

/* the texts of the password machine: three signs each, their words do not matter */
int wtext_count_tags(unsigned short *s) { (void)s; return 3; }

static void shelf(void)
{
    static unsigned short commons[] = { 4400, 4403, 4404, 4405, 4408, 4410 };
    static ShopCardList lists[4];
    static int empty[1024];
    int i;

    for (i = 0; i < 7; i++) shop_strs[i].data = empty;
    shop_packs[0].data = shop_packs[1].data = empty;
    shop_rarity_slots[1] = 14; shop_rarity_slots[2] = 4; shop_rarity_slots[3] = 2;
    lists[0].ids = commons; lists[0].n = 6;
    for (i = 0; i < 48; i++) {
        shop_pack_defs[i].lists = lists; shop_pack_defs[i].n_cards = 5; shop_pack_defs[i].price = 200;
        states[i] = 2; saved[i] = 0x55;
    }
    shop_packs_refresh();
}

static int buy(int pack)
{
    int i;

    if (!shop_pack_can_buy(pack)) return 0;
    shop.pack = pack;
    shop.cur = 0;
    shop.state = 4;
    shop.step = 0;
    for (i = 0; i < 100 && shop.state == 4 && shop.step < 3; i++) shop_buy_step();
    return shop.step == 3;
}

static void open_all(void)
{
    static ShopOpen opening;
    int i;

    shop_open = &opening;
    opening.pack.kind = shop_open_next_kind(-1);
    shop_result_update();
    shop_items_commit();
    for (i = 0; i < shop.n_items; i++) {
        number(shop.items[i].id, ":");
        number(shop.items[i].pack, ":");
        number(shop.items[i].count, i + 1 < shop.n_items ? " " : "");
    }
    out("\n");
}

static int type(int password)
{
    int i;

    memset(&pw, 0, sizeof(pw));
    pw.scene = 3;
    for (i = 7; i >= 0; i--, password /= 10) pw.digits[i] = password % 10;
    for (i = 0; i < 5000 && pw.scene == 3; i++) st_check();
    if (pw.scene != 4) return pw.scene == 5 ? 0 : -1;
    for (i = 0; i < 5000 && pw.step < 5; i++) st_found();
    return pw.step == 5 ? pw.card_id : -1;
}

int partner_count_get(void);
void partner_count_set(unsigned short v);
unsigned short partner_id_get(int i);
void partner_id_set(int i, unsigned short v);
int partner_state_get(int i);
void partner_state_set(int i, unsigned short v);
int recipe_shows(int id, int which, int *owned);

static void rent(int n)
{
    int i, right = 0;

    partner_count_set(n);
    for (i = 0; i < n; i++) partner_id_set(i, 4007 + i * 50), partner_state_set(i, i % 4);
    for (i = 0; i < partner_count_get(); i++) right += partner_id_get(i) == 4007 + i * 50 && partner_state_get(i) == i % 4;
    number(partner_count_get(), " ");
    number(right, " ");
    partner_count_set(1);
    number(partner_count_get(), "\n");
}

static void recipe(int id)
{
    int i, owned[6];

    for (i = recipe_shows(id, id, owned) - 1; i >= 0; i--) number(owned[i], "");
    out(" ");
    for (i = recipe_shows(id, 4017, owned) - 1; i >= 0; i--) number(owned[i], "");
    out("\n");
}

void suite(void)
{
    char *order, *before = file("save.bin", 0);
    int n, fd;

    if (before) memcpy(save, before, sizeof(save));
    card_db_ready = 1;
    CHECK(card_db_load() == 1);
    shelf();
    order = file("orders", 1);
    while (*order) {
        char what = *order++;

        for (n = 0; *order && *order != '\n'; order++) if (*order >= '0' && *order <= '9') n = n * 10 + *order - '0';
        if (*order) order++;
        if (what != 'W') out("= ");
        if (what == 'K') { number(host_packs(), " "); number(paid, "\n"); }
        if (what == 'S') number(host_card_number(n), "\n");
        if (what == 'C') { number(inv_get_count(n), " "); number(inv_get_bit0(n), "\n"); }
        if (what == 'B') number(buy(n), "\n");
        if (what == 'O') open_all();
        if (what == 'P') number(type(n), "\n");
        if (what == 'N') rent(n);
        if (what == 'U') number(host_unlock(host_card_number, HOST_CARDS_MAX), "\n");
        if (what == 'X') {                                 /* the skins it has, the worn one, those before and after it, and after putting on Secret, which it may not have */
            int k, mask = 0;

            for (k = 1; k < HOST_SKINS; k++) mask |= host_skin_has(n, k) << (k - 1);
            number(mask, " ");
            number(host_skin_worn(n), " ");
            number(host_skin_next(n, 0, -1), " ");
            number(host_skin_next(n, 6, -1), " ");
            number(host_skin_next(n, 3, 1), " ");
            host_skin_wear(n, HOST_SKIN_SECRET);
            number(host_skin_worn(n), "\n");
        }
        if (what == 'D') recipe(n);
        if (what == 'W') { fd = open("save.bin", 01 | 0100 | 01000); sys(4, fd, (int)save, sizeof(save)); close(fd); }
    }
}
