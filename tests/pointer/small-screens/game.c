/* The game around the small screens. */
unsigned int pad[20];
int sounds, last_sound, started_module, waited, boxes_asked;
void (*every_frame)(void);
static int list[256];

unsigned int *pad_get(void) { return pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
void se_play(int id) { sounds++; last_sound = id; }
void labo_main(void);
void run_labo(void) { labo_main(); }
void sys_frame_wait(void) { every_frame(); }
void sys_state_set_callbacks(int a, void *b, void *c) { (void)a; (void)b; (void)c; }
int ehfile_request_module(int a, const char *name, void *done, int b)
{
    static const char *first;

    (void)a; (void)done; (void)b;
    if (!first)
        first = name;
    started_module = (int)(name - first) / 32;
    return 0;
}
void *ehp_find(void *p, const char *n, int *s) { (void)p; (void)n; (void)s; return list; }
void *res_get(int id) { (void)id; return list; }
void *cm_res_get(int id) { (void)id; return list; }
void *cl_res_get(int id) { (void)id; return list; }
void *tlres_get(int id) { (void)id; return list; }
void *drec_get_file(int id) { (void)id; return list; }
void *table_get_entry(void *t, int i) { static unsigned short none[1]; (void)t; (void)i; return none; }
void *card_get_name(int id) { static unsigned short name[2] = { 'A', 0 }; (void)id; return name; }
void *gfx_get_state(void) { static int state[32] = { 0, 60 }; return state; }
void *gfx_get_draw_info(void) { return list; }
int cfg_get_byte3_b(int i) { (void)i; return 0; }
int snd_count_se(void) { return 0; }
int cfg_get_language(void) { return 1; }

/* The keypad: enter on top, then 1 2 3, 4 5 6, 7 8 9, clear 0 back. A light is larger than its key. */
int ehf_frame_box(void *e, int frame, int base, int *box)
{
    int k = base / 30;
    int row = k == 12 ? 0 : k == 0 || k >= 10 ? 4 : (k - 1) / 3 + 1;
    int col = k == 12 || k == 0 ? 1 : k == 10 ? 0 : k == 11 ? 2 : (k - 1) % 3;

    (void)e;
    if (frame != base + 8)
        return 0;
    boxes_asked++;
    box[0] = 320 + col * 40 - 25;
    box[1] = 60 + row * 40 - 25;
    box[2] = box[3] = 50;
    return 1;
}

int ehf_get_frame_count(void *e) { (void)e; return 390; }
void ehf_get_size(void *e, int *w, int *h) { (void)e; *w = *h = 100; }
void inv_adjust_count(int id, int dir) { (void)id; (void)dir; }
int sprintf(char *b, const char *f, ...) { (void)f; b[0] = 0; return 0; }
void *chara_get_name(int i, int j) { (void)i; (void)j; return card_get_name(0); }
int partner_table_lookup(int a, int b, int c, void *d) { (void)a; (void)b; (void)c; (void)d; return 0; }
int wsprintf() { return 0; }
int deck_slot_get_level() { return 0; }
int sysstate2_rec_get_u16() { return 0; }
int cl_bustup_get() { return 0; }
