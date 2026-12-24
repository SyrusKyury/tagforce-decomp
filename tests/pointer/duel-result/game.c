/* The game around the start and the result of a duel. */
unsigned int pad[20];
int sounds, title_frame, results[64];
static int list[64], state[512];

unsigned int *pad_get(void) { return pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
void se_play(int id) { (void)id; sounds++; }
int sysvar_get_a98(void) { return 0; }
int cfg_get_language(void) { return 1; }
int sprintf(char *b, const char *f, ...) { (void)f; b[0] = 0; return 0; }
int region_get(void) { return 1; }
void *table_get_entry(void *t, int i) { static unsigned short none[1]; (void)t; (void)i; return none; }
void *ehp_find(void *p, const char *n, int f) { (void)p; (void)n; (void)f; return list; }
void ehf_set_anim(void *e, int from, int to) { (void)e; (void)to; title_frame = from; }
void *game_state_get(void) { return state; }
void *game_state2_get(void) { return results; }
int rand_next(void) { return 3; }
int rand_next_alias(void) { return 3; }
int fade_is_done(void) { return 0; }
int font_measure_text(void *t) { (void)t; return 640; }
int font_measure_wtext(int w, void *t) { (void)w; (void)t; return 14; }
float libm_cosf(float x) { (void)x; return 1.0f; }

int ehf_frame_box(void *e, int frame, int base, int *box)
{
    (void)e;
    if (frame != 0 || base != 0x28)
        return 0;
    box[0] = 100;
    box[1] = 40;
    box[2] = 280;
    box[3] = 160;
    return 1;
}
