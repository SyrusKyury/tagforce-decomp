/* What a move in the deck editor asks of the rest of the game. The number of a card says what it is: ending in 9 a card of the other deck
   (attribute icon 3), in 8 a forbidden one, in 7 a limited one, in 6 a semi-limited one. */
typedef struct PadState PadState;
#include "menu.h"

unsigned int pad[20];
int sounds, last_sound, partner, action, forbidden_allowed, menu_result, pict_x, pict_y, pict_id, items;
extern unsigned short dk_state;
static int list[256];

/* one block of the editor's memory under its four names */
__asm__(".bss\n.balign 16\n.globl dk_lists, dk_blk, dk_deck, dk_undo_count\n"
        "dk_lists: dk_blk: dk_deck: .space 0x316\ndk_undo_count: .space 0xBE\n.text\n");

unsigned int *pad_get(void) { return pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
void se_play(int id) { sounds++; last_sound = id; }
int partner_count_get(void) { return partner; }
void *dk_res_get(unsigned short id) { (void)id; return list; }
/* a block stays until it is given back (heap_set_level of BOOT gives back one block) */
static int heap[1 << 14];
static int heap_blocks;
void heap_empty(void) { heap[0] = (int)sizeof(heap) / 4; heap[1] = heap_blocks = 0; }
void *heap_alloc(void *h, int n)
{
    int size = (n + 15) / 16 * 4 + 2, i;

    (void)h;
    for (i = 0; i < (int)sizeof(heap) / 4; i += heap[i]) {
        while (!heap[i + 1] && i + heap[i] < (int)sizeof(heap) / 4 && !heap[i + heap[i] + 1])
            heap[i] += heap[i + heap[i]];
        if (heap[i + 1] || heap[i] < size + 2)
            continue;
        heap[i + size] = heap[i] - size;
        heap[i + size + 1] = 0;
        heap[i] = size;
        heap[i + 1] = 1;
        heap_blocks++;
        return heap + i + 2;
    }
    return 0;
}
int heap_used(void) { return heap_blocks; }
int heap_set_level(void *h, void *p) { (void)h; ((int *)p)[-1] = 0; heap_blocks--; return 1; }
int card_get_attribute_icon(int id) { return id % 10 == 9 ? 3 : 0; }
int card_get_limit(int id) { return id % 10 == 8 ? 0 : id % 10 == 7 ? 1 : id % 10 == 6 ? 2 : 3; }
int sysflag_test(unsigned int bit) { (void)bit; return forbidden_allowed; }
int card_same_name(int a, int b) { (void)a; (void)b; return 0; }
unsigned short *table_get_entry(void *t, unsigned int i) { (void)t; (void)i; return (unsigned short *)list; }
unsigned short *card_get_desc(int id) { (void)id; return (unsigned short *)list; }
int menu_add_item(Menu *m, MenuItemDef *d)
{
    static MenuItem item;
    int i;

    for (i = 0; i < 16; i++)
        m->items[i] = &item;
    item.def = d;
    item.counter = 9;
    items++;
    return 1;
}
int menu_remove_item(Menu *m, MenuItemDef *d) { (void)m; items -= d != 0; return 1; }
int menu_item_open(Menu *m, MenuItemDef *d) { (void)m; (void)d; return 1; }
int menu_item_close(Menu *m, MenuItemDef *d) { (void)m; (void)d; return 1; }
int menu_item_is_open(Menu *m, MenuItemDef *d) { (void)m; (void)d; return 1; }
int menu_update(MenuWidget *w) { (void)w; return menu_result; }
void dk_action_open(void *e) { (void)e; action++; }
void *dk_draw_card_pict(void *l, int x, int y, int shadow, unsigned int color, unsigned short *e, void *g, void *a, void *t)
{
    (void)shadow;
    (void)color;
    (void)g;
    (void)a;
    (void)t;
    pict_x = x;
    pict_y = y;
    pict_id = *e;
    return l;
}
int dk_scroll_analog() { return 0; }
void *gfx_get_state(void) { return list; }
int dk_kind_icon() { return 0; }
int wcscpy() { return 0; }
void menu_open(MenuWidget *w) { (void)w; }
void menu_draw(void **l, MenuWidget *w) { (void)l; (void)w; }
void menu_reset(MenuWidget *w) { (void)w; }
int wsprintf() { return 0; }
void menu_layout(void **l, Menu *m) { (void)l; (void)m; }
int memcmp(const void *a, const void *b, unsigned int n)
{
    const unsigned char *p = a, *q = b;

    for (; n > 0; n--, p++, q++) {
        if (*p != *q)
            return *p - *q;
    }
    return 0;
}
