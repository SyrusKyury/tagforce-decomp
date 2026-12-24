/* The game around the campus map. */
unsigned int pad[20] = { 0, 0, 0, 0, 0x80, 0x80 };
int last_sound;
static int list[256];

unsigned int *pad_get(void) { return pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
void se_play(int id) { last_sound = id; }
void fld_story_flag(int id, int a) { (void)a; last_sound = id; }
void *table_get_entry(void *t, int i) { static unsigned short none[1]; (void)t; (void)i; return none; }
void *fld_gim_get(int i) { (void)i; return list; }
void *gfx_get_state(void) { static int state[32] = { 0, 60 }; return state; }
int cfg_get_language(void) { return 1; }

/* The arrow stands on its place and its middle is 12 pixels above and 7 to the right. */
int ehf_frame_box(void *e, int frame, int base, int *box)
{
    (void)e; (void)frame;
    if (base != -1)
        return 0;
    box[0] = 0;
    box[1] = -24;
    box[2] = 14;
    box[3] = 24;
    return 1;
}
int fld_ctx_get() { return 0; }
int vec2_lerp() { return 0; }
int fld_heap_get() { return 0; }
int menu_init() { return 0; }
int menu_add_item() { return 0; }
int menu_cursor_y(void *m, short *def) { (void)m; return def[7] + 5; }
int syspack_get() { return 0; }
int menu_item_open() { return 0; }
int fld_stick_axis() { return 0; }
int fld_vec3_len() { return 0; }
int msd_update() { return 0; }
int menu_item_is_open(void *m, void *d) { (void)m; (void)d; return 1; }
int menu_item_close() { return 0; }
int menu_remove_item() { return 0; }
int menu_free_items() { return 0; }
