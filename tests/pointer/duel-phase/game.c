/* What stands around the phases of a duel. */
unsigned int pad[24];
int no_input, sounds, last_sound, answer, answers, ended, mode, engine_mode, busy, turn, phase, card, n_boxes, layout, acted, action;
void *phase_panel;
static unsigned int none[24];
static int picture[256];
static unsigned int clock[128];
static char pool[32][24000];
static int taken[32];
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
int dd_mode_get(void) { return mode; }
int dd_mode_push(int m) { mode = m; return 0; }
int dv_08835924(void) { return engine_mode; }
void dv_08836028(void) { ended++; }
int dd_08806BC4(void) { return busy; }
int dv_turn_side(void) { return turn; }
int dv_phase(void) { return phase; }
int dd_mouse_field_ran(void) { return 1; }
int dd_mouse_location(void *out) { (void)out; return card; }
void *dd_ehf_get(int id) { return id == 0x20003 ? phase_panel : 0; }
int ehf_get_frame_count(void *e) { (void)e; return 0; }
unsigned int dv_08835AEC(int player, int zone, int idx) { (void)player; (void)zone; (void)idx; return 1 << 2 | 1 << 3; }
void dd_act(int player, int zone, int idx, int act) { (void)player; (void)zone; (void)idx; acted++; action = act; }
int wcslen(const unsigned short *s) { int n = 0; while (s[n]) n++; return n; }
unsigned short *wcscpy(unsigned short *d, const unsigned short *s) { int i = 0; while ((d[i] = s[i]) != 0) i++; return d; }
int cfg_get_language() { return 0; }
int menu_init() { return 0; }
int menu_item_open() { return 0; }
int dd_mode_set_flag() { return 0; }
int menu_layout() { return 0; }
int menu_item_close() { return 0; }
int menu_remove_item() { return 0; }
int menu_free_items() { return 0; }
int dv_zone_card_id() { return 0; }
int dv_slot_uid() { return 0; }
int dd_is_tag_duel() { return 0; }
int dd_cobj_at() { return 0; }
int dd_slot_xform() { return 0; }
int mat4_mul() { return 0; }
void mat4_transform_vec4(float *out, float *m, float *v) { (void)m; (void)v; out[0] = out[1] = out[2] = 0.0f; out[3] = 1.0f; }
