/* What the menus, the search and the help of the deck editor ask of the rest of the game. A card's limit, kind and level follow from its
   number. */
typedef struct PadState PadState;
#include "menu.h"

unsigned int pad[20];
int sounds, last_sound, partner = 1, name_inputs, info_opened, mark_mode, help_lines = 40;
void *name_target;
void (*name_done)(unsigned short *text, int r);
static int list[1024];
static unsigned int clock[64], display[0x8000];
static unsigned short words[3] = { 'a', 'b', 0 };

/* one block of the editor's memory under its four names */
__asm__(".bss\n.balign 16\n.globl dk_lists, dk_blk, dk_deck, dk_undo_count\n"
        "dk_lists: dk_blk: dk_deck: .space 0x316\ndk_undo_count: .space 0xBE\n.text\n");

unsigned int *pad_get(void) { return pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
int region_get(void) { return 1; }
int cfg_get_language(void) { return 1; }
void se_play(int id) { sounds++; last_sound = id; }
int partner_count_get(void) { return partner; }
void *dk_res_get(unsigned short id) { (void)id; return list; }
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
void *gfx_get_state(void) { clock[0]++; return clock; }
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
int dk_osk_open(void *text, void *title, int max, void *done)
{
    (void)title;
    (void)max;
    name_inputs++;
    name_target = text;
    name_done = done;
    return 0;
}
int dk_osk_update(int mode) { (void)mode; return 1; }
int color_pack() { return 0; }
int cardinfo_set_lists() { return 0; }
int cardinfo_has_alt_pict() { return 0; }
int inv_get_flag7() { return 0; }
int inv_set_flag7() { return 0; }
int card_get_attribute_icon() { return 0; }
int dk_kind_icon() { return 0; }
int dk_scroll_analog() { return 0; }
int card_get_sort() { return 0; }
int qsort() { return 0; }
int card_get_limit() { return 0; }
int card_get_kind() { return 0; }
int card_get_type() { return 0; }
int card_get_def_q() { return 0; }
int card_get_atk_q() { return 0; }
int card_get_level() { return 0; }
int card_get_flag31() { return 0; }
int card_db_table_sel() { return 0; }
int dlg_table_sel() { return 0; }
int dlg_get_text_bounded() { return 0; }
int wsprintf() { return 0; }
int card_is_monster() { return 0; }
int inv_get_state() { return 0; }
int card_get_genre() { return 0; }
int font_measure_wtext2(int w, int h, void *t) { (void)w; (void)h; (void)t; return 14 << 6; }
int wcslen() { return 0; }
int towupper() { return 0; }
int wtext_strip_tags() { return 0; }
int wtext_strip_tags2() { return 0; }
