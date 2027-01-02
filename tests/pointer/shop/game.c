/* The game around the shop. The headers of the game are left out: they declare some of these functions in several ways. */
#include "ehsys.h"

PadState pad;
int sound, sounds, sold_out = -1, dialog, scrolled, marked, menu_place, menu_answer = -1, sort_opened, points;
void *memory;
static int list[4096], blocks[16][512], used;
int widget_state(void *w, int state);

PadState *pad_get(void) { return &pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
void se_play(int id) { sound = id; sounds++; }
int cfg_get_language(void) { return 1; }
int shop_own_count;                    /* shop_packs.c is in tests/game-packs */
int shop_pack_can_buy(int pack) { return pack >= 48 + shop_own_count ? 0 : pack == sold_out ? 1 : 2; }
int host_pack_look(int i) { return 47 - i; }
int host_pack_instead(int kind) { (void)kind; return -1; }
void *host_pack_picture(int i, int which) { (void)i; (void)which; return 0; }
int host_card_tile(int id) { (void)id; return -1; }
/* include/host_skins.h, host_foils.h: no card has a skin here */
int host_skin_rarity(int skin) { return skin; }
int host_skin_has(unsigned short id, int skin) { (void)id; return skin == 0; }
int host_skin_find(unsigned short id, int skin) { (void)id; (void)skin; return 0; }
void *host_foil_tile(void *to, int x, int y, int id, unsigned int color) { (void)x; (void)y; (void)id; (void)color; return to; }
int shop_pack_price(int pack) { (void)pack; return 150; }
int sysstate_get_u32_54(int i) { (void)i; return points; }
int shop_bought_total(void) { return 0; }
void shop_dialog_open(int what, int no) { dialog = what; (void)no; }
void shop_ui_scroll_wheel(void *s, int steps) { (void)s; scrolled = steps; }
void *shop_res_get(int i) { (void)i; return list; }
void *shop_str_get(int i) { (void)i; return list; }
void *shop_ehf_get(int i) { (void)i; return 0; }
void *shop_model_get(int i) { (void)i; return list; }
unsigned short *table_get_entry(void *t, int i) { static unsigned short none[1]; (void)t; (void)i; return none; }
unsigned short *shop_pack_name(int i) { return table_get_entry(0, i); }
unsigned short *card_get_name(int i) { return table_get_entry(0, i); }
void *dl_select_layer(int l, void *size) { (void)l; (void)size; return list; }
void *gfx_get_state(void) { static int frame[4] = { 8 }; return frame; }
int font_measure_text(void *t) { (void)t; return 6400; }
int font_line_height(void) { return 640; }
int inv_get_flag7(int id) { (void)id; return 0; }
void inv_set_flag7(int id, int on) { marked = on ? id : -id; }
int inv_get_state(int id) { (void)id; return 1; }
int menu_update(void *w) { (void)w; return menu_answer; }
void menu_set_cursor(void *w, int i) { menu_place = i; widget_state(w, 4); }
void *heap_alloc(void *h, int size) { (void)h; (void)size; if (!used) memory = blocks[0]; return blocks[used++]; }
void *dl_alloc_inline(void **l, int n) { (void)l; (void)n; return blocks[15]; }
int menu_cursor_y(void *m, void *d) { (void)m; (void)d; return 80; }
/* 45 degrees around x, then the place of the shelf (0, -3, -8); shop.rot is left at 0 */
void mtx_get34(float *m)
{
    int i;

    for (i = 0; i < 16; i++)
        m[i] = 0.0f;
    m[0] = m[15] = 1.0f;
    m[5] = m[6] = m[10] = 0.70710678f;
    m[9] = -0.70710678f;
    m[13] = -3.0f;
    m[14] = -8.0f;
}
/* styles (platform/pc/styles.c): 12 heads for sale, number 20 is the first; 22 still needs something, 23 is on sale */
int styles_there, style_his[40], considered;
int host_style_at(int kind, int i) { return kind == 1 && i < styles_there ? 20 + i : -1; }
int host_style_sold(int n) { return n >= 20; }
int host_style_open(int n) { return style_his[n]; }
int host_style_ready(int n) { return !style_his[n] && n != 22; }
int host_style_price(int n) { return n == 23 ? 400 : 1000; }
int host_style_usual_price(int n) { (void)n; return 1000; }
int host_style_on_sale(int n) { return n == 23; }
void host_style_give(int n) { style_his[n] = 1; }
int host_style_consider(int n) { considered = n; return 1; }
void *host_style_considered(void) { return list; }
unsigned short *host_style_name(int n) { static unsigned short s[2]; s[0] = (unsigned short)n; return s; }
unsigned short *host_style_hint(int n) { return host_style_name(n); }
unsigned short *host_style_say(int which) { static unsigned short s[4]; s[which] = (unsigned short)(1 + which); return &s[which]; }
void host_styles_check(void) { }
