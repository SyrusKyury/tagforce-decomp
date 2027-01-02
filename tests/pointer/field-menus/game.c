/* The game around the windows of the field. */
unsigned int pad[20];
int sounds, last_sound, volume[3], menus, text_done, language = 1;
static int list[256];
static int story[64];

unsigned int *pad_get(void) { return pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
int region_get(void) { return 1; }
void se_play(int id) { sounds++; last_sound = id; }
void fld_story_flag(int id, int a) { (void)a; sounds++; last_sound = id; }
void snd_set_volume(int which, int v) { volume[which] = v; }
void menu_open(void *w) { (void)w; menus++; }
int menu_update(void *w) { (void)w; return -1; }
void *table_get_entry(void *t, int i) { static unsigned short none[1]; (void)t; (void)i; return none; }
void *fld_gim_get(int i) { (void)i; return list; }
void *gfx_get_state(void) { static int state[32] = { 0, 60 }; return state; }
int cfg_get_language(void) { return language; }
void *fmsg_def(void) { return list; }
void *fld_story_get(void) { static void *p[32]; int i; for (i = 0; i < 32; i++) p[i] = story; return p; }
int font_measure_text(void *t) { (void)t; return 40 << 6; }
int font_line_height(void) { return 14 << 6; }
int fmsg_done(void) { return text_done; }
int mtx_push() { return 0; }
int lighting_disable() { return 0; }
int mtx_set_mode() { return 0; }
int mtx_identity() { return 0; }
int mtx_ortho() { return 0; }
int mtx_scale3() { return 0; }
int camera_set() { return 0; }
int camera_load_view() { return 0; }
int mtx_translate() { return 0; }
int model_update() { return 0; }
int model_draw() { return 0; }
int mtx_pop() { return 0; }
int sysstate_get_name() { return 0; }
int day_next() { return 0; }
int day_calc() { return 0; }
int sysstate_get_u32_54() { return 0; }
int sysstate2_get_triplet() { return 0; }
int wcscat() { return 0; }
int wcslen() { return 0; }
int menu_reset() { return 0; }
int wcscpy() { return 0; }
int cfg_set_byte0_bit3() { return 0; }
int cfg_set_byte0_bits4_5() { return 0; }
int cfg_set_bits_1_3_4() { return 0; }
int cfg_set_flag() { return 0; }
int chara_get_name() { return 0; }
void *heap_alloc(void *h, int n) { static int block[64]; (void)h; (void)n; return block; }
unsigned int font_sample_glyph_size(void) { return 0x03800380; }
int heap_set_level() { return 0; }
int menu_layout() { return 0; }
int fld_draw_frame() { return 0; }
int fld_draw_cell() { return 0; }
int fld_draw_cell1() { return 0; }
int *fld_item_info(int i) { static int uv[2]; (void)i; return uv; }
int fmsg_set_input() { return 0; }
int fmsg_lock() { return 0; }
/* two events of the player on 6 June */
unsigned short own_events[2][4] = { { 'A' }, { 'B' } };
int own_drawn[2];
unsigned short *host_event_on_day(int month, int day, int n) { return month == 2 && day == 6 && n < 2 ? own_events[n] : 0; }
int font_draw_wtext(int x, int y, int w, unsigned short *text) { int i; (void)x; (void)y; (void)w; for (i = 0; i < 2; i++) own_drawn[i] += text == own_events[i]; return 0; }
/* styles: two whole outfits, the second one locked; two heads, two clothes */
typedef struct HostLook { int made, full, head, clothes, colour, skin, dye; } HostLook;
HostLook worn_now = { 0, 0, 41, 51, 0, 0, 0 };
int host_tint_count(int part) { return 2 + part; }
const char *host_tint(int part, int i, unsigned int *rgb) { (void)rgb; return i >= 0 && i < 2 + part ? "T" : 0; }
int restyled;
static const int style_list[3][2] = { { 0, 2 }, { 41, 42 }, { 51, 52 } };
int wigs, wig_open;      /* hair of the author: number 63 */
int host_look_wig(const HostLook *look) { return look->colour >= 100 ? look->colour - 100 + 60 : 0; }
int host_style_count(int kind) { return kind == 3 ? wigs : 2; }
int host_style_at(int kind, int i) { return kind == 3 ? i < wigs ? 63 : -1 : i < 2 ? style_list[kind][i] : -1; }
unsigned short *host_style_name(int number) { static unsigned short n[2] = { 'N' }; (void)number; return n; }
unsigned short *host_style_hint(int number) { static unsigned short n[2] = { 'H' }; (void)number; return n; }
int host_style_open(int number) { return number == 63 ? wig_open : number != 2; }
int host_style_ready(int number) { (void)number; return 0; }
void host_styles_check(void) { }
void host_look_get(HostLook *out) { *out = worn_now; }
void host_look_set(const HostLook *look) { worn_now = *look; }
static HostLook kept_looks[3]; int kept_there[3];
void host_look_keep(int i, const HostLook *look) { kept_looks[i] = *look; kept_there[i] = 1; }
int host_look_kept(int i, HostLook *out) { *out = kept_looks[i]; return kept_there[i]; }
void *host_style_portrait(void) { return 0; }
int looked_at = -1, greyed;              /* the style that his picture shows, and whether it is grey */
int host_style_consider(int number) { looked_at = number; greyed = 0; return 0; }
void host_style_fade(int which) { greyed = which; }
void *host_style_considered(void) { return 0; }
void *fld_player_get(void) { static int chr[64]; return chr; }
void fld_player_dress(void) { restyled++; }
