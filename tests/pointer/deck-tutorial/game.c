/* What the deck lessons ask of the rest of the game. */
typedef struct PadState PadState;
#include "menu.h"

unsigned int pad[20];
int sounds, last_sound, partner = 1, name_inputs, saved, info_opened, mark_mode, help_lines = 40;
int drawn, card_x[256], card_y[256], card_id[256], bars, bar_x[2], bar_y[2], bar_h[2], bar_pos[2], icon_x[3][2], icon_y[3][2], icons[3], held_id;
static int list[1024];
static unsigned int clock[64], display[0x8000];
static unsigned short words[3] = { 'a', 'b', 0 };

unsigned int *pad_get(void) { return pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
int region_get(void) { return 1; }
int cfg_get_language(void) { return 1; }
void se_play(int id) { sounds++; last_sound = id; }
int partner_count_get(void) { return partner; }
void *dt_res_get(unsigned short id) { (void)id; return list; }
/* a block stays until it is given back (heap_set_level of BOOT gives back one block) */
static int heap[1 << 18];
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
unsigned short *table_get_entry(void *t, unsigned int i) { (void)t; (void)i; return words; }
unsigned short *card_get_desc(int id) { (void)id; return words; }
unsigned short *card_get_name(int id) { (void)id; return words; }
int font_measure_text(void *t) { (void)t; return 20 << 6; }
int font_line_height(void) { return 14 << 6; }
int font_wtext_lines(int w, void *t) { (void)t; return w == 0x4080 ? help_lines * 14 << 6 : 20 << 6; }
float ceilf_vfpu(float x) { return (float)(int)(x + 0.999f); }
float fabsf_vfpu(float x) { return x < 0 ? -x : x; }
void *gfx_get_state(void) { return clock; }
unsigned int *dl_select_layer(int layer, unsigned int *size) { (void)layer; if (size) *size = 0; return display; }
void *dl_alloc_inline(void *l, int bytes) { (void)l; (void)bytes; return display; }
void *color_unpack(void *out, unsigned int c) { (void)c; return out; }
void *vec4_lerp2(void *out, void *a, void *b, float t) { (void)a; (void)b; (void)t; return out; }
void *syspack_get(void) { return list; }
void *ehp_find(void *pack, const char *name, int *size) { (void)pack; (void)name; (void)size; return list; }
int fade_is_done(void) { return 1; }
int cfg_get_byte0_hi2(void) { return mark_mode; }
void cfg_set_byte0_hi2(int v) { mark_mode = v; }
void cardinfo_open(void) { info_opened++; }
int cardinfo_update(void) { return 1; }
/* what is drawn of button.gim: the sprites, with their place in the picture */
int sprites, sprite[64][6];
static int sprite_w, sprite_h;
void *draw_set_offsets(void *l, int tw, int th, int w, int h) { (void)tw; (void)th; sprite_w = w; sprite_h = h; return l; }
void *draw_sprite(void *l, int x, int y, int z, int u, int v, int a, int b)
{
    int *s = sprite[sprites < 63 ? sprites++ : 63];

    (void)z;
    (void)a;
    (void)b;
    s[0] = x;
    s[1] = y;
    s[2] = sprite_w;
    s[3] = sprite_h;
    s[4] = u;
    s[5] = v;
    return l;
}
int memcmp(const void *a, const void *b, unsigned int n)
{
    const unsigned char *p = a, *q = b;

    for (; n > 0; n--, p++, q++) {
        if (*p != *q)
            return *p - *q;
    }
    return 0;
}
unsigned short *wcscpy(unsigned short *d, const unsigned short *s) { int i = 0; while ((d[i] = s[i]) != 0) i++; return d; }
int sceUtilityOskInitStart(void *p) { (void)p; name_inputs++; return 0; }
int sceUtilityOskGetStatus(void) { return 3; }
int sceUtilityOskShutdownStart(void) { return 0; }
int sceGuSync(int a, int b) { (void)a; (void)b; return 0; }
void cfg_set_bits_1_0_2(int v) { (void)v; saved++; }
void *dt_draw_card_pict(void *l, int x, int y, int shadow, unsigned int color, unsigned short *e, void *g, void *a, void *t)
{
    (void)color;
    (void)g;
    (void)a;
    (void)t;
    (void)shadow;
    card_x[drawn] = x;
    card_y[drawn] = y;
    card_id[drawn++] = held_id = *e;
    return l;
}
void *dt_draw_scrollbar(void *l, int x, int y, int h, int pos)
{
    bar_x[bars] = x;
    bar_y[bars] = y;
    bar_h[bars] = h;
    bar_pos[bars++] = pos;
    return l;
}
void *font_text_clear(void) { return display; }
int font_measure_wtext2(int w, int h, void *t) { (void)w; (void)h; (void)t; return 14 << 6; }
int qsort() { return 0; }
int dt_sort_key() { return 0; }
int card_get_sort() { return 0; }
int card_get_attribute_icon() { return 0; }
int dt_kind_icon() { return 0; }
int cfg_get_byte0_bits4_5() { return 0; }
int cardlist_init() { return 0; }
int cardlist_build() { return 0; }
int inv_get_flag7() { return 0; }
int card_get_type() { return 0; }
int card_get_kind() { return 0; }
int card_get_atk_q() { return 0; }
int card_get_def_q() { return 0; }
int card_get_level() { return 0; }
int card_attribute_icon_is3() { return 0; }
int dt_scroll_analog() { return 0; }
int card_is_monster() { return 0; }
int card_get_prop5_hi() { return 0; }
int card_info_fill() { return 0; }
int card_get_flag31() { return 0; }
int card_get_sort_position() { return 0; }
int card_top_get_letter() { return 0; }
int sysflag_test() { return 0; }
int card_get_limit() { return 3; }
int wsprintf() { return 0; }
int card_same_name() { return 0; }
int color_pack() { return 0; }
int wcslen() { return 0; }
int card_db_table_sel() { return 0; }
int towupper() { return 0; }
int wtext_strip_tags() { return 0; }
int wtext_strip_tags2() { return 0; }
int wcscmp() { return 0; }
int dlg_table_sel() { return 0; }
