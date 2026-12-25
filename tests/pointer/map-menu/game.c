/* The game around the menu of the map. */
unsigned int pad[20];
int day_part, chapter, bag, text_asked, last_sound, texts_drawn, dim;
unsigned short *text_drawn[16];
static int list[4096], block[64], color;

unsigned int *pad_get(void) { return pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
int region_get(void) { return 1; }
void se_play(int id) { last_sound = id; }
void fld_story_flag(int id, int a) { (void)id; (void)a; }
int cfg_get_language(void) { return 1; }
int fld_day_part(void) { return day_part; }
int st_sv_alt(void) { return chapter; }
void *fld_ctx_get(void) { return block; }
void *fld_heap_get(void) { return block; }
void *fld_gim_get(int i) { (void)i; return list; }
unsigned short *table_get_entry(void *table, int i)
{
    static unsigned short text[128][2];

    (void)table;
    text_asked = i;
    text[i & 127][0] = '#';
    return text[i & 127];
}
void fbag_init(void) { bag++; }
int fbag_update(int *picked) { (void)picked; return 0; }
void *fbag_draw(void *l) { return l; }
void *fld_player_get(void) { static float player[64]; return player; }
int fld_bg_id(void) { return 1; }
int fld_bg_event(int bg, int x, int z) { (void)bg; (void)x; (void)z; return 0; }

/* the parts under the menu widget */
void *syspack_get(void) { return 0; }
unsigned int *gfx_get_state(void) { static unsigned int state[2] = { 8, 60 }; return state; }
int menu_init() { return 0; }
int menu_add_item() { return 0; }
int menu_free_items() { return 0; }
int menu_item_open() { return 0; }
int menu_remove_item() { return 0; }
int menu_item_close() { return 0; }
int menu_item_is_open() { return 1; }
void menu_item_rect(void *m, void *def, int *x, int *y, int *w, int *h) { (void)m; (void)def; *x = *y = 0; *w = *h = 100; }
int menu_layout() { return 0; }
int menu_update_items() { return 0; }
int def_y(void *def);                                      /* test_map_menu.c */
int menu_cursor_y(void *m, void *def) { (void)m; return def_y(def) + 4; }

void *dl_select_layer(int i, int j) { (void)i; (void)j; return list; }
int font_measure_text(unsigned short *t) { int n = 0; while (t[n]) n++; return n * 9 * 64; }
int font_measure_wtext(int a, unsigned short *t) { (void)a; return font_measure_text(t) >> 6; }
int font_line_height(void) { return 15 << 6; }
void *font_text_clear(void) { return list; }
void font_set_color(unsigned int c) { color = c >> 24; }
void font_draw_text(int x, int y, int w, unsigned short *t)
{
    (void)x;
    (void)y;
    (void)w;
    dim += color != 0xFF;
    text_drawn[texts_drawn++ & 15] = t;
}
