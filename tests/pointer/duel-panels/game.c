/* What stands around the options and the help of a duel. */
unsigned int pad[24];
int sound, sounds, language = 1, volume[3], written, text_lines = 40, item_lines[4], loads;
static int memory[256];
static unsigned short words[] = { 'a', 'b', 0 };
static unsigned int clock[4];

unsigned int *pad_get(void) { return pad; }
unsigned int *dd_pad(void) { return pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
int region_get(void) { return 1; }
void se_play(int id) { sound = id; sounds++; }
int cfg_get_language(void) { return language; }
void *heap_alloc(void *heap, int size) { (void)heap; return size > (int)sizeof(memory) ? 0 : memory; }
void snd_set_volume(int channel, int v) { volume[channel] = v; }
int cfg_is_mode1(void) { return 0; }
unsigned int cfg_get_byte0_bits4_5(void) { return 1; }
int cfg_get_byte3(int i) { (void)i; return 7; }
#ifndef ANIMATIONS
#define ANIMATIONS 1                                    /* the speed of the animations in the save */
#endif
unsigned int cfg_get_bits_1_3_4(void) { return ANIMATIONS; }
unsigned int cfg_get_flag(int i) { (void)i; return 0; }
void cfg_set_byte0_bit3(int v) { written = 100 + v; }
void cfg_set_byte0_bits4_5(int v) { (void)v; }
void cfg_set_bits_1_3_4(int v) { (void)v; }
void cfg_set_flag(int i, int v) { (void)i; (void)v; }
void *ehp_find(void *pack, const char *name, int *size) { (void)pack; (void)name; (void)size; return memory; }
void *syspack_get(void) { return memory; }
unsigned short *table_get_entry(void *t, unsigned int i) { (void)t; (void)i; return words; }
int font_measure_text(void *t) { (void)t; return 10 << 6; }
int font_line_height(void) { return 14; }
/* the height of a text: the page is 258 wide, an entry of a list less */
int font_wtext_lines(int w, void *t) { (void)t; return w > 0x4000 && w < 0x4100 ? text_lines * 14 << 6 : 20 << 6; }
float ceilf_vfpu(float x) { return (float)(int)(x + 0.999f); }
unsigned int *gfx_get_state(void) { return clock; }
int fade_is_done(void) { return 1; }
int menu_item_is_open(void *m, void *d) { (void)m; (void)d; return 1; }
void htext_loaded(void) { loads++; }
int menu_init() { return 0; }
int menu_add_item() { return 0; }
int menu_free_items() { return 0; }
int fade_start() { return 0; }
int menu_layout() { return 0; }
int wcscpy() { return 0; }
int fade_apply() { return 0; }
int sprintf() { return 0; }
int ehfile_get_size() { return 0; }
int ehfile_read_async_alias() { return 0; }
int menu_item_open() { return 0; }
int menu_item_close() { return 0; }
int fade_start_in() { return 0; }
