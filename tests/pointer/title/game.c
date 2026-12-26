/* The game around the title. The headers of the game are left out: they declare some of these functions in several ways. */
#include "ehsys.h"

#define CANCEL 0x2000
#define ACCEPT 0x4000

PadState pad;
int sound, sounds, language = 1, volume[3], moved_menu, menu_answer = -1, random_seat, saved_deck;
static int list[64];
void menu_state(void *w);

PadState *pad_get(void) { return &pad; }
unsigned short region_pick_value(int cancel) { return cancel ? CANCEL : ACCEPT; }
void se_play(int id) { sound = id; sounds++; }
int cfg_get_language(void) { return language; }
unsigned int region_get(void) { return 1; }
int title_ehf_frame(int i) { (void)i; return 0; }
void title_goto_fade(short a, short b, short c) { (void)a; (void)b; (void)c; }
void *heap_alloc(void *heap, int size) { static int memory[64]; (void)heap; (void)size; return memory; }
void snd_set_volume(int channel, int v) { volume[channel] = v; }
int cfg_is_mode1(void) { return 0; }
unsigned int cfg_get_byte0_bits4_5(void) { return 1; }
unsigned int cfg_get_byte3(int i) { (void)i; return 7; }
int cfg_get_bits_1_3_4(void) { return 1; }
int cfg_get_flag(int i) { (void)i; return 0; }
void cfg_set_byte0_bit3(int v) { (void)v; }
void cfg_set_byte0_bits4_5(int v) { (void)v; }
void cfg_set_bits_1_3_4(int v) { (void)v; }
void cfg_set_flag(int i, int v) { (void)i; (void)v; }
unsigned short *title_msg(int id) { static unsigned short none[1]; (void)id; return none; }
char *title_sprite_name(int i) { (void)i; return "x"; }
char *title_sprite_gim(void *t, int i) { (void)t; (void)i; return "x"; }
void *title_pack(void) { return list; }
void *ehp_find(void *a, const char *b, int c) { (void)b; (void)c; return a; }
unsigned short *table_get_entry(void *t, int i) { static unsigned short none[1]; (void)t; (void)i; return none; }
unsigned short *sysstate_get_name(void) { return title_msg(0); }
int font_measure_text(const unsigned short *t) { (void)t; return 640; }
int tcfade_step(void *f) { (void)f; return 0; }
void tcfade_init(void *f, unsigned int *c, unsigned int to, int n) { (void)f; (void)c; (void)to; (void)n; }
void tcfade_start(void *f) { (void)f; }
void title_ehf_load(int a, int b, int c, int d) { (void)a; (void)b; (void)c; (void)d; }
void title_ehf_anim(int a, int b, int c, int d) { (void)a; (void)b; (void)c; (void)d; }
unsigned int pad_get_repeat(void) { return 0; }
void pad_set_repeat(int d, int r) { (void)d; (void)r; }
void pad_set_repeat_from_fps(void) { }
void tpt_get_ent(short *e, int i) { int k; for (k = 0; k < 8; k++) e[k] = 0; e[0] = i == 0 ? 1 : 5; }
void tpt_set_name(short i, int k, int t, int s, int d, void *n) { (void)i; (void)k; (void)t; (void)s; (void)d; (void)n; random_seat++; }
int title_any_deck(void) { return 0; }
unsigned short *chara_get_name(int set, int id) { (void)set; (void)id; return title_msg(0); }
unsigned short *card_get_name(int id) { (void)id; return title_msg(0); }
unsigned short *recipe_get_name(int id) { (void)id; return title_msg(0); }
void *deck_slot_get(int type) { static int none[64]; (void)type; return none; }
int inv_get_bit7_default1(unsigned short id) { (void)id; return 0; }
void inv_set_bit7(unsigned short id) { saved_deck = id; }
void inv_adjust_count(unsigned short id, int n) { (void)id; (void)n; }
void *sysstate_rec_get(int i) { static int none[1024]; (void)i; return none; }
void deck_name_copy_out(unsigned short *n) { n[0] = 0; }
void title_msg_center(int x, int w, int a, int id, unsigned short **t, int *tx, int *tw) { (void)a; (void)id; *t = title_msg(0); *tx = x; *tw = w; }
int menu_update(void *w) { (void)w; return menu_answer; }
void menu_set_cursor(void *w, int i) { moved_menu = 100 + i; menu_state(w); }
void menu_draw(void **dl, void *w) { (void)dl; (void)w; }
void *tcfade_draw(void *l) { return l; }
void title_load_confirm(void) { }
void title_goto_fade_n(int a, int b, int c, int d) { (void)a; (void)b; (void)c; (void)d; }

/* The recipes of the player (platform/pc/recipes.c, tests/game-recipes): none here. */
void host_recipes_unlock(void);
int host_recipe_of(int id);
int host_recipe_open(int id);
void host_recipes_unlock(void) {}
int host_recipe_of(int id) { (void)id; return 0; }
int host_recipe_open(int id) { (void)id; return 0; }
