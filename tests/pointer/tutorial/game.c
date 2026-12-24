/* What stands around a lesson: the engine and the scene of the field, and the files and windows of the lesson. */

/* ---- the field ---- */

unsigned int pad[20];
int last_sound, sounds, flags, answers, engine_mode, no_actions, ended, scrolled, popups, tag, hidden, warnings, removed, panel[4];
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
int dd_loc_visible(int loc) { (void)loc; return !hidden; }
int dv_zone_card_id(int p, int z, int i) { (void)p; (void)z; (void)i; return 5; }
int dv_n_grave(int p) { return 3 + p; }
int dv_n_f(int p) { return removed + p; }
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

/* ---- the lesson ---- */

int engine_act;
unsigned int dv_08835AEC(int player, int zone, int idx) { (void)zone; (void)idx; return player ? 0 : 1u << engine_act; }
int fades, answer = -1, view[0x1000], requests[0x400];
unsigned short script[1 + 4 * 32];
static unsigned short words[8][64];
static char field_set[] = "[END]";

void message(int id, const char *text)
{
    int i = 0;

    while ((words[id][i] = (unsigned char)text[i]) != 0)
        i++;
}
unsigned short *tut_msg_get(int id) { return words[id]; }
void *tut_duel_commands(int lesson) { (void)lesson; return script; }
char *tut_field_set(int lesson) { (void)lesson; return field_set; }
int wstr_copy(unsigned short *d, int n, const unsigned short *s)
{
    int i = 0;

    while (s[i] != 0 && i < n - 1) {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
    return i;
}
void tut_text_expand(const unsigned short *s, unsigned short *d, int n) { wstr_copy(d, n, s); }
int wcslen(const unsigned short *s) { int n = 0; while (s[n]) n++; return n; }
int font_draw_wtext_ex(int x, int y, int w, int h, const unsigned short *t, int n)
{
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)n;
    return wcslen(t) <= 10 ? wcslen(t) + 1 : 10;
}
int font_line_height(void) { return 14 << 6; }
void vec2_lerp(float *out, const float *a, const float *b, float t) { out[0] = a[0] + t * (b[0] - a[0]); out[1] = a[1] + t * (b[1] - a[1]); }
int region_get(void) { return 1; }
unsigned int cfg_get_byte0_bits4_5(void) { return 0; }
void *duel_get(void) { return view; }
void *duel_get_14a30(void) { return requests; }
unsigned short duel_zone_card_id(int p, int z, int i) { return 1000 + p * 100 + z * 10 + i; }
int duel_hand_uid(int p, int i) { return p * 10 + i; }
int duel_list_card_level(int p, int uid) { (void)p; return uid % 2 ? 7 : 4; }
int duel_w624_get(void) { return answer; }
void duel_w624_set(int v) { answer = v; }
void *tut_heap_get(void) { return view; }
unsigned short *sysmsg_get(int i) { (void)i; return words[7]; }
void fade_start_in(int type, unsigned int color, int frames) { (void)type; (void)color; (void)frames; fades++; }
int fade_is_done(void) { return 1; }
int tut_face_ready(void *f) { (void)f; return 1; }
unsigned short *chara_get_name(int i, int j) { (void)i; (void)j; return words[6]; }
int duel_setup_228_get2() { return 0; }
int sysflag_test() { return 0; }
void *syspack_get(void) { return list; }
void *ehp_find(void *pack, const char *name, int *size) { (void)pack; (void)name; (void)size; return list; }
static char heap[1 << 20];
static int heap_at;
void *heap_alloc(void *h, int n)
{
    void *p = heap + heap_at;

    (void)h;
    heap_at += (n + 15) & ~15;
    if (heap_at > (int)sizeof(heap) - 0x10000)
        heap_at = 0;                   /* nothing lives that long */
    return p;
}
int heap_free(void *h, void *p) { (void)h; (void)p; return 0; }
static unsigned int display[0x8000];
unsigned int *dl_select_layer(int layer, unsigned int *size) { (void)layer; if (size) *size = 0; return display; }
void *dl_alloc_inline(void *l, int bytes) { (void)l; (void)bytes; return display; }
int color_pack() { return 0; }
int heap_set_level() { return 0; }
static unsigned int clock[64];
void *gfx_get_state(void) { clock[0]++; return clock; }
float ceilf_vfpu(float x) { return (float)(int)(x + 0.999f); }
void *color_unpack(void *out, unsigned int c) { (void)c; return out; }
void *vec4_lerp2(void *out, void *a, void *b, float t) { (void)a; (void)b; (void)t; return out; }
int func_088255E8() { return 0; }
int func_08825674() { return 0; }
int func_08825764() { return 0; }
int memcmp(const void *a, const void *b, unsigned int n)
{
    const unsigned char *p = a, *q = b;

    for (; n > 0; n--, p++, q++) {
        if (*p != *q)
            return *p - *q;
    }
    return 0;
}
int card_is_monster() { return 0; }
int duel_player_type_set() { return 0; }
int duel_turn_player_get() { return 0; }
int duel_phase_get() { return 0; }
