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
extern int keypad;
void *res_get(int id) { (void)id; return list + keypad; }     /* another keypad is another file */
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

int keypad;                            /* how the keys light up: 0 larger than the key, 1 only the number, 2 with a lamp that blinks */

/* The keypad: enter on top, three keys wide, then 1 2 3, 4 5 6, 7 8 9, clear 0 back. A key at rest is 30 pixels wide. */
static void key_middle(int k, int *x, int *y)
{
    int row = k == 12 ? 0 : k == 0 || k >= 10 ? 4 : (k - 1) / 3 + 1;
    int col = k == 12 || k == 0 ? 1 : k == 10 ? 0 : k == 11 ? 2 : (k - 1) % 3;

    *x = 320 + col * 40;
    *y = 60 + row * 40;
}

/* bases: the key at rest, then other lit keys, in which the lamp is as it is here */
int ehf_frame_own_box(void *e, int frame, const int *bases, int n, int *box)
{
    int k = frame / 30, half = keypad == 1 ? 6 : 25, x, y, i, lamp = 1;

    (void)e;
    if (frame != k * 30 + 8 || k > 12 || bases[0] != k * 30)
        return 0;
    for (i = 1; i < n; i++) {
        if (bases[i] % 30 != 8 || bases[i] > 368 || bases[i] == frame)
            return 0;
        lamp = 0;
    }
    boxes_asked++;
    key_middle(k, &x, &y);
    box[0] = x - half - (k == 12 && keypad != 1 ? 40 : 0);
    box[1] = y - half;
    box[2] = 2 * (x - box[0]);
    box[3] = 2 * half;
    if (keypad == 2 && lamp) {                       /* beside the keypad, at (40, 250) */
        box[2] += box[0] - 40;
        box[0] = 40;
        box[3] = 250 - box[1];
    }
    return 1;
}

int ehf_frame_box(void *e, int frame, int base, int *box) { return ehf_frame_own_box(e, frame, &base, 1, box); }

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

/* no characters of the player here: tests/pointer/figures has one */
int host_character(int id) { (void)id; return 0; }
int host_character_rank(int id) { (void)id; return 0; }
void *host_character_figure(int id) { (void)id; return 0; }
void *host_look_face(int id, int face) { (void)id; (void)face; return 0; }
void *host_character_portrait(int id) { (void)id; return 0; }
unsigned short *host_character_profile(int id) { (void)id; return 0; }
