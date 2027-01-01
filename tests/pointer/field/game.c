/* The game around a room. */
unsigned int pad[20];
extern int event_x, event_z, event_kind;
static int list[64];

unsigned int *pad_get(void) { return pad; }
int region_get(void) { return 1; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
int fld_bg_event(int bg, int x, int z) { (void)bg; return x == event_x && z == event_z ? event_kind : 0; }
void *fld_ctx_get(void) { static int ctx[64]; ctx[1] = 1; return ctx; }
void *fld_light_dir(void) { static float v[4]; return v; }
void *fld_gim_get(int i) { (void)i; return list; }

float fld_stick_axis(int v)
{
    int d = v > 0x80 ? v - 0x98 : v - 0x68;

    return (v > 0x80 ? d > 0 : d < 0) ? d / 103.0f : 0.0f;
}

float fld_vec3_len(float *v) { return __builtin_sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
float fabsf_vfpu(float x) { return x < 0.0f ? -x : x; }
float sqrtf_vfpu(float x) { return __builtin_sqrtf(x); }

/* good for the angles of the field, up to 90 degrees */
float sinf(float x)
{
    float q = x * x;

    return x * (1.0f - q / 6.0f * (1.0f - q / 20.0f * (1.0f - q / 42.0f * (1.0f - q / 72.0f))));
}

float cosf(float x)
{
    float q = x * x;

    return 1.0f - q / 2.0f * (1.0f - q / 12.0f * (1.0f - q / 30.0f * (1.0f - q / 56.0f * (1.0f - q / 90.0f))));
}
int item_x = -1, item_z;               /* an item on the floor */
int fld_item_take_a(int x, int z, int take) { (void)take; return x == item_x && z == item_z ? 9 : -1; }
int fld_item_take_b() { return -1; }
int host_event_step(int x, int z) { (void)x; (void)z; return 0; }        /* no events of the player here */

/* What is drawn: the rectangles, and the texts with their place. A letter is 6 pixels wide. */
int rects, rect[64][4], texts, text_at[4][2], layers;
char written[64];
unsigned short *table_get_entry(void *table, int i)
{
    static unsigned short of_game[20][3];

    (void)table;
    of_game[i][0] = '#';
    of_game[i][1] = (unsigned short)('a' + i);
    return i == 10 ? 0 : of_game[i];   /* 10: a text that is missing */
}
void *dl_alloc_inline(void **l, int n) { static char v[256]; (void)l; (void)n; return v; }
void *dl_select_layer(int i, int j) { (void)j; layers = i; return list; }
void *fld_dl_quad(void *l, void *verts)
{
    short *v = verts;
    int *r = rect[rects++ & 63];

    r[0] = v[2];
    r[1] = v[3];
    r[2] = v[8] - v[2];
    r[3] = v[9] - v[3];
    return l;
}
int font_measure_text(unsigned short *t) { int n = 0; while (t[n]) n++; return n * 6 * 64; }
void *font_text_clear(void) { return list; }
void font_draw_text(int x, int y, int w, unsigned short *t)
{
    int n = 0, i;

    (void)w;
    while (written[n])
        n++;
    if (n)
        written[n++] = '|';
    for (i = 0; t[i]; i++)
        written[n++] = (char)t[i];
    written[n] = 0;
    text_at[texts & 3][0] = x >> 6;
    text_at[texts++ & 3][1] = y >> 6;
}

/* the PDA of the HUD: its two plates, from the disc in the game */
typedef struct { short u, v, w, h; int gim; } Cell;
const Cell field_panel_cells[3] = { { 0, 0, 30, 40, 0 }, { 0, 0, 16, 12, 0 }, { 0, 0, 8, 8, 0 } };
const int field_panel_pos[3][2] = { { 0, 0 }, { 20, -6 }, { 22, -4 } };
void *fld_draw_cell1(void *l, int x, int y, int u, int v, int w, int h) { (void)x; (void)y; (void)u; (void)v; (void)w; (void)h; return l; }
int fld_story_flag() { return 0; }
int fpt_update() { return 0; }
int fld_hud_box_close() { return 0; }
int fld_hud_update() { return 0; }
int fget_update() { return 0; }
int fget_done() { return 0; }
int fpt_ready() { return 0; }
int fld_sctab_open() { return 0; }
int fld_chr_kind(int id) { return id == 0x3A ? 2 : id >= 100 && id < 450; }       /* as in f_chrdraw.c */
int fld_load_chr() { return 0; }
int fld_sctab_state() { return 0; }
int charmap_lookup() { return 0; }
int fld_hud_box_open() { return 0; }
int fld_fx_attach() { return 0; }
int fld_fx_kind() { return 0; }
int dl_ambient_color() { return 0; }
int dl_set_tex_filter() { return 0; }
int gim_set_texture() { return 0; }
int fpt_draw() { return 0; }
int fld_hud_draw() { return 0; }
int fget_draw() { return 0; }
int fld_sctab_draw() { return 0; }
int font_set_size() { return 0; }
int font_set_flag4() { return 0; }
int font_text_set() { return 0; }
int font_set_color() { return 0; }
int dl_set_list() { return 0; }
int fdlg_draw_buttons() { return 0; }
/* the player wears what the game gives him */
int ehfile_get_size(int dir, const char *name) { (void)dir; (void)name; return -1; }
int ehfile_read_file_alias(int dir, const char *name, void *buf, int size) { (void)dir; (void)name; (void)buf; (void)size; return -1; }
void host_look_get(int *look) { look[0] = look[1] = 0; }
int host_style_model(int number) { (void)number; return 1; }
unsigned int *host_style_canvas(int which) { (void)which; static unsigned int c[64 * 128]; return c; }
void host_style_drawn(int which, int there) { (void)which; (void)there; }
const char *host_tint(int part, int i, unsigned int *rgb) { (void)part; (void)i; (void)rgb; return 0; }
void host_look_with(int *look, int number) { (void)number; look[0] = look[1] = 0; }
void host_look_pieces(const int *look, int *head, int *body, int *colour) { (void)look; *head = *body = *colour = 0; }
