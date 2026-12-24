/* What stands around the card list of a duel: the engine offers the cards 100, 101, ... */
unsigned int pad[24];
int no_input, sounds, last_sound, tag, shown, pushed, card_of_info, opened, item_h[8];
static unsigned int none[24];
static int picture[256];
static unsigned int clock[128];
static char pool[32][24000];
static int taken[32];
static unsigned short words[] = { 'a', 'b', 0 };

unsigned int *pad_get(void) { return pad; }
unsigned int *dd_pad(void)
{
    none[1] = 0;
    return no_input ? none : pad;
}
int dd_input_on(void) { return !no_input; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
void se_play(int id) { sounds++; last_sound = id; }
void *gfx_get_state(void) { clock[0]++; return clock; }
void *dd_gim_get(int id) { (void)id; return picture; }
void *syspack_get(void) { return picture; }
void *ehp_find(void *pack, const char *name, int *size) { (void)pack; (void)name; (void)size; return picture; }
void *dlg_get_text(int id) { (void)id; return words; }
void *dd_text(int id) { (void)id; return words; }
int font_measure_text(void *t) { (void)t; return 40 << 6; }
int font_line_height(void) { return 12 << 6; }
void *dd_heap_get(void) { return pool; }
void *dd_alloc(int n)
{
    int i;

    for (i = 0; i < 32; i++) {
        if (!taken[i] && n <= (int)sizeof(pool[0])) {
            taken[i] = 1;
            return pool[i];
        }
    }
    return 0;
}
int dd_free(void *p)
{
    int i;

    for (i = 0; i < 32; i++) {
        if (p == pool[i])
            taken[i] = 0;
    }
    return 0;
}
int wcslen(const unsigned short *s) { int n = 0; while (s[n]) n++; return n; }
unsigned short *wcscpy(unsigned short *d, const unsigned short *s) { int i = 0; while ((d[i] = s[i]) != 0) i++; return d; }
void dd_info_select(int uid) { shown = uid; }
void dd_mode_push(int m) { pushed = m; }
void dd_mode_set_card(int id) { card_of_info = id; }
void opt_open(void) { opened = 1; }
void hl_open(void) { opened = 2; }
int hl_allowed(void) { return 1; }
int dd_is_tag_duel(void) { return tag; }
int duel_0884C830(int id) { return 100 + id; }
int card_get_attribute_icon(int id) { return id % 3 == 0 ? 7 : id % 3 == 1 ? 0 : 8; }
int card_get_sort(int id) { return 1000 - id; }
int font_get_cursor_x(void) { return 230 << 6; }
/* a small sort: n entries of 8 bytes */
void qsort(void *base, unsigned int n, unsigned int size, int (*cmp)(const void *, const void *))
{
    unsigned int i, k, *v = base;

    (void)size;
    for (i = 1; i < n; i++) {
        for (k = i; k > 0 && cmp(&v[(k - 1) * 2], &v[k * 2]) > 0; k--) {
            unsigned int a = v[k * 2], b = v[k * 2 + 1];

            v[k * 2] = v[k * 2 - 2];
            v[k * 2 + 1] = v[k * 2 - 1];
            v[k * 2 - 2] = a;
            v[k * 2 - 1] = b;
        }
    }
}
int menu_init() { return 0; }
int menu_item_open() { return 0; }
int menu_layout() { return 0; }
int cfg_get_language() { return 0; }
int dv_0884C8E4() { return 0; }
int dd_card_texture() { return 0; }
int card_get_name() { return 0; }
int card_get_atk_q() { return 0; }
int card_get_def_q() { return 0; }
int card_get_level() { return 0; }
int card_get_prop5_hi() { return 0; }
int card_get_attribute() { return 0; }
int func_088212C4() { return 0; }
int menu_item_close() { return 0; }
int wtext_from_int() { return 0; }
int menu_remove_item() { return 0; }
int menu_free_items() { return 0; }
