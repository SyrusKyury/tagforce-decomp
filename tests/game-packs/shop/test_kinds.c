/* The shop with packs of the player: src/libshop as the port builds it, with stand-ins for the save, the collection and platform/pc/packs.c.
   (S01 and S03 of docs/features/F434/FEATURE.md) */
#include "check.h"
#include "libshop.h"

ShopState shop;
ShopOpen *shop_open;
static int own_packs, saved[96], states[96], paid, marked = -1, wrong, drawn[8], owned[8192];
static PadState pad;
static unsigned int seed;

/* the save has 48 kinds: any other number is a mistake */
static int kind(int id) { if (id < 0 || id >= 48) wrong++; return id & 63; }
int sysflag_get2(int id) { return states[kind(id)]; }
void sysflag_set2(int id, int v) { states[kind(id)] = v; }
int sysflag_test(unsigned int bit) { (void)bit; return 0; }
unsigned char sysflag_rec_get_byte0(int id) { return saved[kind(id)]; }
void sysflag_rec_set_byte0(int id, unsigned char v) { saved[kind(id)] = v; }
unsigned short *sysflag_rec_get_data(int id) { static unsigned short cycle[64][20]; return cycle[kind(id)]; }
void sysflag_rec_set_u16(int id, int i, unsigned short v) { sysflag_rec_get_data(id)[i] = v; }
void sysstate_set_byte_3e38(int i) { marked = kind(i); }
int sysstate_get_u32_54(int i) { (void)i; return 10000; }
void shop_points_add(int by, int x, int y) { (void)x; (void)y; paid -= by; }

int inv_get_state(unsigned short id) { return owned[id] > 0; }
int inv_get_count(unsigned short id) { return owned[id] + (id == 4012 ? 3 : 0); }     /* 4012: three from the start, never found */
/* the skins: a bit for each of a card, src/BOOT/inv.c */
static int skins[8192], last_skin;
int host_skin_has(unsigned short id, int skin) { return skin == 0 || (skins[id] >> skin & 1); }
int host_skin_find(unsigned short id, int skin) { int is_new = skin > 0 && !host_skin_has(id, skin); if (skin > 0) skins[id] |= 1 << skin; return is_new; }
int host_skin_rarity(int skin) { return skin; }
int host_foil_as;
void *host_foil_tile(void *list, int x, int y, int id, unsigned int color) { (void)x; (void)y; (void)id; (void)color; return list; }
int card_get_flag31(int id) { return id != 0; }
unsigned int rand_next_alias(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
void deck_cur_get_u16_0(short *out) { *out = 0; }
int host_card_slot(int id) { (void)id; return -1; }        /* no card of the player here */
unsigned short deck_slot_get_value(int i) { (void)i; return 0; }
unsigned short inv_collection_permille(void) { return 0; }
int day_next(void) { return 0; }
unsigned char *sysstate2_get_ptr_51c(void) { static unsigned char none[4096]; return none; }
int value_to_tier(int v) { (void)v; return 0; }

/* the packs of the player: i has the cards 4010 + 10 i, + 1, + 2 */
int host_packs(void) { return own_packs; }
static int changed_kind = -1;                          /* this one of the game is pack 5 of the player */
int host_pack_instead(int kind) { return kind == changed_kind ? 5 : -1; }
unsigned short *host_pack_name(int i) { static unsigned short name[48][2]; name[i][0] = 'A' + i; return name[i]; }
unsigned short *host_pack_message(int i) { return host_pack_name(i) + 1; }
int host_pack_price(int i) { return 100 + i; }
int host_pack_size(int i) { (void)i; return 3; }
int host_pack_look(int i) { return 40 + i; }
static char own_picture[4];
void *host_pack_picture(int i, int which) { return i == 2 ? &own_picture[which] : 0; }        /* only the last pack has pictures */
int host_pack_complete(int i, int (*has)(unsigned short, int)) { int k, n = 0; for (k = 0; k < 3; k++) n += has(4010 + 10 * i + k, k == 2 ? last_skin : 0) > 0; return n * 100 / 3; }
int host_pack_open(int i, unsigned short *out, unsigned char *skins, unsigned int (*rnd)(void)) { int k; (void)rnd; drawn[i]++; for (k = 0; k < 3; k++) { out[k] = 4010 + 10 * i + k; skins[k] = k == 2 ? last_skin : 0; } return 3; }
int host_card_tile(int id) { return id == 4011 ? 39105 : -1; }

PadState *pad_get(void) { return &pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
void se_play(int id) { (void)id; }
static char memory[1 << 16] __attribute__((aligned(16)));
static int used;
void *heap_alloc(void *h, int n) { void *p = memory + used; (void)h; used += (n + 15) & ~15; return p; }
void *malloc(unsigned long n) { return heap_alloc(0, n); }
int partner_count_get(void) { return 0; }
/* the files of the shop, as shop_main.c keeps them: all are there, and empty */
extern struct ShopFileOfTest { unsigned short id, pack; void *data; const char *name; } shop_packs[2], shop_strs[7];
/* only for "box_tex%02d.iff" and the like */
int sprintf(char *out, const char *format, ...)
{
    __builtin_va_list list;
    int n, k = 0;

    __builtin_va_start(list, format);
    n = __builtin_va_arg(list, int);
    __builtin_va_end(list);

    for (; *format; format++) {
        if (*format != '%') {
            out[k++] = *format;
            continue;
        }
        format += 3;
        out[k++] = '0' + n / 10;
        out[k++] = '0' + n % 10;
    }
    out[k] = 0;
    return k;
}
int strcmp(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return *a - *b; }
char *strcpy(char *to, const char *from) { char *p = to; while ((*p++ = *from++) != 0) ; return to; }
char *strrchr_str(char *s, int c) { char *r = 0; for (; *s; s++) if (*s == c) r = s; return r; }
static char asked[64];
void *ehp_find(void *pack, const char *name, int *size) { int i; (void)pack; (void)size; for (i = 0; (asked[i] = name[i]) != 0; i++) ; return asked; }

void shop_packs_refresh(void);
void shop_pack_open(int pack, unsigned short *out);
void shop_stock_save(void);
int shop_pack_can_buy(unsigned short pack);
unsigned short shop_pack_price(unsigned short pack);
int shop_pack_n_cards(unsigned short pack);
unsigned char shop_pack_get_complete(unsigned short pack);
unsigned short *shop_pack_name(unsigned short pack);
unsigned short *shop_pack_msg(unsigned short pack, unsigned short alt);
unsigned short shop_pack_rank(unsigned short pack);
int shop_bought_total(void);
void shop_buy_step(void);
void shop_result_update(void);
int shop_open_next_kind(int kind);
void *shop_box_tex_get(const char *name, int pack);
unsigned short shop_ui_sort_key(unsigned short id, unsigned short *tab);

extern short shop_rarity_slots[4];
static ShopCardList lists[4];
static unsigned short commons[] = { 5000, 5001, 5002, 5003, 5004, 5005 };

static void buy(int pack)
{
    int i;

    shop.pack = pack;
    shop.state = 4;
    shop.step = 0;
    for (i = 0; i < 50 && shop.step < 3; i++)
        shop_buy_step();
    CHECK(shop.step == 3);
}

static int bought_line(int id, int pack)
{
    int i;

    for (i = 0; i < shop.n_items; i++)
        if (shop.items[i].id == id && shop.items[i].pack == pack)
            return shop.items[i].count;
    return 0;
}

void suite(void)
{
    static ShopOpen opening;
    static int file[256];
    int i;

    for (i = 0; i < 7; i++)
        shop_strs[i].data = file;
    shop_packs[0].data = shop_packs[1].data = file;

    shop_rarity_slots[1] = 14;
    shop_rarity_slots[2] = 4;
    shop_rarity_slots[3] = 2;
    lists[0].ids = commons;
    lists[0].n = 6;
    for (i = 0; i < 48; i++) {
        shop_pack_defs[i].lists = lists;
        shop_pack_defs[i].n_cards = 5;
        shop_pack_defs[i].price = 200;
        states[i] = 2;
        saved[i] = 0x55;
    }

    test_case("without packs of the player");
    shop_packs_refresh();
    CHECK(shop_own_count == 0 && shop_pack_can_buy(48) == 0 && shop_pack_can_buy(47) == 2 && shop_open_next_kind(3) == -1);
    CHECK(shop.stock[47] == 0x55 && shop_own_stock[0] == 0);

    test_case("what the shop says of them");
    own_packs = 3;
    shop_packs_refresh();
    CHECK(shop_pack_can_buy(48) == 2 && shop_pack_can_buy(50) == 2 && shop_pack_can_buy(51) == 0);
    CHECK(shop_pack_price(49) == 101 && shop_pack_n_cards(49) == 3 && shop_pack_name(49)[0] == 'B' && shop_pack_msg(49, 0) == shop_pack_msg(49, 1) && shop_pack_msg(49, 0)[0] == 0);
    CHECK(shop_pack_price(5) == 200 && shop_pack_n_cards(5) == 5);
    EQUAL(shop_pack_rank(49), 5);
    EQUAL(shop_pack_get_complete(48), 33);                 /* 4012 is there from the start */
    owned[4010] = 1;
    EQUAL(shop_pack_get_complete(48), 33);                 /* counted when the shelf is made */
    shop_packs_refresh();
    EQUAL(shop_pack_get_complete(48), 66);

    test_case("one of the game that the player has changed");
    changed_kind = 9; states[9] = 1; owned[4060] = 1;
    shop_packs_refresh();
    CHECK(shop_pack_price(9) == 105 && shop_pack_n_cards(9) == 3 && shop_pack_name(9)[0] == 'F' && shop_pack_can_buy(9) == 1 && shop.stock[9] == 0x55 && shop_pack_get_complete(9) == 33);
    CHECK(shop_pack_price(8) == 200 && shop_pack_n_cards(8) == 5);
    { unsigned short got[10]; shop_pack_open(9, got); CHECK(got[0] == 4060 && drawn[5] == 1 && wrong == 0); }
    changed_kind = -1; states[9] = 2; drawn[5] = 0; shop_packs_refresh();

    test_case("buying");
    paid = 0;
    shop.cur = 9;
    buy(49);
    CHECK(paid == 101 && shop.spent == 101 && marked == -1);
    CHECK(shop_own_stock[1] == 0xA9 && shop_own_bought[1] == 1 && shop_own_stock[0] == 0xAA);
    buy(49);
    shop.cur = 0x82;
    buy(49);
    CHECK(shop_own_stock[1] == 0x98 && shop_own_bought[1] == 3);
    shop.cur = 0;
    shop_own_stock[2] = 0x01;                              /* the last one of a kind */
    shop.back = 0;
    buy(50);
    CHECK(shop_own_stock[2] == 0 && shop.back == 1);
    shop.back = 0;
    shop.cur = 4;
    buy(7);
    CHECK(marked == 7 && shop.stock[7] == 0x54 && shop.bought[7] == 1);
    EQUAL(shop_bought_total(), 5);
    for (i = 0; i < 48; i++)
        CHECK(i == 7 || (shop.stock[i] == 0x55 && shop.bought[i] == 0));

    test_case("the save has the packs of the game only");
    shop_stock_save();
    CHECK(saved[7] == 0x54 && saved[8] == 0x55 && saved[48] == 0 && saved[49] == 0);
    EQUAL(wrong, 0);

    test_case("opening");
    CHECK(shop_open_next_kind(-1) == 7 && shop_open_next_kind(7) == 49 && shop_open_next_kind(49) == 50 && shop_open_next_kind(50) == -1);
    shop_open = &opening;
    opening.pack.kind = 7;
    shop_result_update();
    CHECK(shop.state == 9 && shop.n_items == 5 + 3 + 3 && drawn[0] == 0 && drawn[1] == 3 && drawn[2] == 1);
    CHECK(bought_line(4020, 49) == 3 && bought_line(4032, 50) == 1 && bought_line(4020, 50) == 0 && shop.n_owned == 5 + 9 + 3);
    EQUAL(wrong, 0);

    test_case("a card with a rarity: its skin is found, and a line of its own");
    last_skin = 5;
    shop.bought[7] = shop_own_bought[2] = 0;
    shop_own_bought[1] = 1;
    opening.pack.kind = 49;
    opening.opened = 0;
    shop_open = &opening;
    owned[4020] = owned[4021] = owned[4022] = 1;
    shop_packs_refresh();
    EQUAL(shop_pack_get_complete(49), 66);                 /* all three cards, but not in this rarity */
    shop_result_update();
    CHECK(skins[4022] == 1 << 5 && skins[4020] == 0 && bought_line(4022, 49) == 3);
    CHECK(shop.items[shop.n_items - 1].id == 4022 && shop.items[shop.n_items - 1].pad8 == 5 && shop.items[shop.n_items - 1].count == 1);
    shop_packs_refresh();
    EQUAL(shop_pack_get_complete(49), 100);
    last_skin = 6;                                         /* the next pack has the same card in another rarity */
    shop_open = &opening;
    opening.pack.kind = 49;
    opening.opened = 0;
    shop_result_update();
    CHECK(shop.items[shop.n_items - 1].id == 4022 && shop.items[shop.n_items - 1].pad8 == 6 && shop.items[shop.n_items - 1].count == 1 && shop.items[shop.n_items - 2].count == 1);
    { static unsigned short rare[] = { 5006 }; lists[3].ids = rare; lists[3].n = 1; }
    for (i = 0; i < 6; i++)
        owned[commons[i]] = 1;
    owned[5006] = 1;
    shop_packs_refresh();
    EQUAL(shop_pack_get_complete(3), 85);                  /* a pack of the game: the Ultra card has to be found as Ultra */
    host_skin_find(5006, 3);
    shop_packs_refresh();
    EQUAL(shop_pack_get_complete(3), 100);

    test_case("pictures");
    CHECK(shop_box_tex_get("box_tex01.iff", 49) != 0);
    EQUAL(asked[7] * 256 + asked[8], '4' * 256 + '1');     /* the look of the pack: 41 */
    CHECK(shop_box_tex_get("box_tex01.iff", 50) == &own_picture[0] && shop_box_tex_get("box_side01.iff", 50) == &own_picture[1] && shop_box_tex_get("pack_tex01.iff", 50) == &own_picture[2]);
    CHECK(shop_box_tex_get("pack_tex00.iff", 50) == &own_picture[2]);
    CHECK(shop_box_tex_get("box_tex01.iff", 49) != &own_picture[0]);
    shop_box_tex_get("pack_tex01.iff", 5);
    EQUAL(asked[8] * 256 + asked[9], '0' * 256 + '5');
    { unsigned short table[] = { 2, 4000, 4011 }; CHECK(shop_ui_sort_key(4011, table) == 39105 && shop_ui_sort_key(4000, table) == 0); }
}
