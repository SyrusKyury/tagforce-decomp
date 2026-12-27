/* What stands around the questions of a duel. */
unsigned int pad[24];
int no_input, sounds, last_sound, answer, answers, opened_chain, n_choices, bad_choice, n_names;
static unsigned int none[24];
static int picture[256];
static unsigned int clock[128];
static char pool[32][24000];
static int taken[32];
static struct { int pad[3], n; unsigned int e[16][1]; } choices;
static unsigned short words[] = { 'a', 'b', 0 };

unsigned int *pad_get(void) { return pad; }
unsigned int *dd_pad(void)
{
    none[1] = 0;
    return no_input ? none : pad;
}
int dd_input_on(void) { return !no_input; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
void se_play(int id) { sounds++; last_sound = id; }
void dv_w624_set(int v) { answer = v; answers++; }
void *gfx_get_state(void) { clock[0]++; return clock; }
void *dd_gim_get(int id) { (void)id; return picture; }
void *syspack_get(void) { return picture; }
void *ehp_find(void *pack, const char *name, int *size) { (void)pack; (void)name; (void)size; return picture; }
void *dlg_get_text(int id) { (void)id; return words; }
void *dd_text(int id) { (void)id; return words; }
void *dlg_table_sel(int id) { (void)id; return words; }
void *card_db_table_sel(int id) { (void)id; return words; }
void *card_get_name(int id) { (void)id; return words; }
int font_measure_text(void *t) { (void)t; return 40 << 6; }
int font_line_height(void) { return 12 << 6; }
void *dd_heap_get(void) { return pool; }
void *dd_alloc(int n)
{
    int i;

    for (i = 0; i < 32; i++) {
        if (!taken[i] && n <= (int)sizeof(pool[0])) {
            taken[i] = 1;
            return pool[i];
        }
    }
    return 0;
}
int dd_free(void *p)
{
    int i;

    for (i = 0; i < 32; i++) {
        if (p == pool[i])
            taken[i] = 0;
    }
    return 0;
}
#include "host_choices.h"
int own_choices;
void *dv_list2(void)
{
    int i;

    choices.n = n_choices;
    for (i = 0; i < n_choices; i++)
        choices.e[i][0] = (i == bad_choice ? 0 : 0x4000) | (own_choices ? HOST_MENU_TEXT + i : 0);
    return &choices;
}
int func_0882214C() { opened_chain++; return 0; }
int card_get_flag31(int id) { return id < 6000; }
int card_get_sort(int id) { return id; }
int card_get_sort_position(int id) { return id / 100; }
int cfg_get_language() { return 0; }
int dd_mode_push() { return 0; }
int dd_mode_set_flag() { return 0; }
int wcslen(const unsigned short *s) { int n = 0; while (s[n]) n++; return n; }
unsigned short *wcscpy(unsigned short *d, const unsigned short *s) { int i = 0; while ((d[i] = s[i]) != 0) i++; return d; }
int menu_init() { return 0; }
int menu_item_open() { return 0; }
int menu_layout() { return 0; }
int wsprintf() { return 0; }
int menu_item_close() { return 0; }
int menu_remove_item() { return 0; }
int menu_free_items() { return 0; }
int mtx_set_mode() { return 0; }
int mtx_push() { return 0; }
int mtx_identity() { return 0; }
int mtx_ortho() { return 0; }
int mtx_scale3() { return 0; }
void *camera_get(void) { return clock; }
float cosf_vfpu(float x) { (void)x; return 1.0f; }
float sinf_vfpu(float x) { (void)x; return 0.0f; }
int camera_set() { return 0; }
int camera_load_view() { return 0; }
int vec3_normalize() { return 0; }
int mtx_rotate_y() { return 0; }
int mtx_rotate_x() { return 0; }
int dd_model_get() { return 0; }
int mtx_pop() { return 0; }
int sceGeEdramGetAddr() { return 0; }
int dd_wline_draw() { return 0; }
int wcsncpy() { return 0; }
int card_is_attribute9() { return 0; }
int qsort() { return 0; }
int dd_view_x14_set() { return 0; }
int dv_phase() { return 0; }
int dd_is_tag_duel() { return 0; }
