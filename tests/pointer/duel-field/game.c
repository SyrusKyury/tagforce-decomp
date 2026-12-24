/* The engine and the scene around the field. */
unsigned int pad[20];
int last_sound, sounds, flags, answers, engine_mode, no_actions, ended, scrolled, popups, tag, hidden, refused[4], warnings, removed, panel[4];
float matrices[3][16];                 /* projection, view and model, by the mode of the matrix stack */
static int mode;
static int list[256];

unsigned int *pad_get(void) { return pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
void se_play(int id) { sounds++; last_sound = id; }
void mtx_set_mode(int m) { mode = m; }
void mtx_get34(float *m) { int i; for (i = 0; i < 16; i++) m[i] = matrices[mode][i]; }
int dd_scene_flags(int a, int b) { int old = flags & a; if (b == 0) flags &= ~a; if (b > 0) flags |= a; return old; }
int dd_08806BC4(void) { return flags & 8 ? 2 : !answers; }
int dd_is_tag_duel(void) { return tag; }
int dd_cobjs_idle(void) { return 1; }
int dv_08835924(void) { return engine_mode; }
void dv_08836028(void) { ended++; }
void dd_info_scroll(int d) { scrolled = d; }
void popup_open(void *a) { (void)a; popups++; }
unsigned int dv_08835AEC(int player, int zone, int idx) { (void)player; (void)zone; (void)idx; return no_actions ? no_actions == 11 ? 1u << 11 : 0 : 3; }
int dd_loc_visible(int loc) { (void)loc; return !hidden; }
int dv_zone_card_id(int p, int z, int i) { (void)p; (void)z; (void)i; return 5; }
int dv_n_grave(int p) { return 3 + p; }
int dv_n_f(int p) { return removed + p; }
int refuse(int player, int zone, int idx, int act) { refused[0] = player; refused[1] = zone; refused[2] = idx; refused[3] = act; return 0; }
void *dd_gim_get(int id) { (void)id; return list; }
int font_measure_text(void *t) { (void)t; return 640; }

/* the vector functions of src/BOOT/vfpu_*.c: columns first; mat4_mul gives a * b, so b applies first */
void mat4_mul(float *out, float *a, float *b)
{
    float r[16];
    int c, i, k;

    for (c = 0; c < 4; c++) {
        for (i = 0; i < 4; i++) {
            r[c * 4 + i] = 0.0f;
            for (k = 0; k < 4; k++)
                r[c * 4 + i] += a[k * 4 + i] * b[c * 4 + k];
        }
    }
    for (i = 0; i < 16; i++)
        out[i] = r[i];
}
void mat4_transform_vec4(float *out, float *m, float *v)
{
    float r[4];
    int i;

    for (i = 0; i < 4; i++)
        r[i] = m[i] * v[0] + m[4 + i] * v[1] + m[8 + i] * v[2] + m[12 + i] * v[3];
    for (i = 0; i < 4; i++)
        out[i] = r[i];
}
void quat_mul(float *out, float *a, float *b)
{
    float x = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], y = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
    float z = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], w = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];

    out[0] = x;
    out[1] = y;
    out[2] = z;
    out[3] = w;
}
float dd_stack_y(int n) { return n <= 0 ? 0.0f : n * 45.822002f / 120.0f + 0.204f; }
int dprintf(int fd, const char *format, ...) { warnings += fd == 2 && format != 0; return 0; }
int dv_slot_uid() { return 0; }
int cfg_get_language() { return 0; }
int dd_bin_get() { return 0; }
int table_get_entry() { return 0; }
int func_08825824() { return 0; }
int req_flag_get() { return 0; }
int func_08825580() { return 0; }
int req_flag_set() { return 0; }
int func_088259FC() { return 0; }
int func_088259E4() { return 0; }
int func_08825A08() { return 0; }
int func_08825B7C() { return 0; }
int dd_view_x10_set() { return 0; }
int dv_hand_uid() { return 0; }
int dd_info_select_uid() { return 0; }
int func_0882308C() { return 0; }
int func_08823328() { return 0; }
void *func_08823310(void) { return list; }
int func_088232E0(void) { return 1; }
int opt_start() { return 0; }
int opt_draw_layer() { return 0; }
int opt_tick() { return 0; }

/* the phase panel, when a test has one: the animation has no picture for each phase */
void *dd_ehf_get(int id) { return id == 0x20003 && panel[2] ? panel : 0; }
int ehf_get_frame_count(void *e) { (void)e; return 0; }
int ehf_frame_box(void *e, int frame, int base, int box[4])
{
    int i;

    (void)e;
    (void)frame;
    for (i = 0; i < 4; i++)
        box[i] = panel[i];
    return base < 0;
}
int dd_input_on(void) { return 1; }
int dv_phase(void) { return 2; }
int dv_turn_side(void) { return 0; }
