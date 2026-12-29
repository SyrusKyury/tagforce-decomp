/* The game around the three card lists. */
unsigned int pad[20];
int sounds, last_sound, menus, anim_from;
static int list[256];

unsigned int *pad_get(void) { return pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
void se_play(int id) { sounds++; last_sound = id; }
void *table_get_entry(void *t, int i) { static unsigned short none[1]; (void)t; (void)i; return none; }
void *ca_res_get(int id) { (void)id; return list; }
void *llres_get(int id) { (void)id; return list; }
void *rvres_get(int id) { (void)id; return list; }
void *card_get_name(int id) { static unsigned short name[2] = { 'A', 0 }; (void)id; return name; }
void *gfx_get_state(void) { static int state[32] = { 0, 60 }; return state; }
int cfg_get_language(void) { return 1; }
void ehf_set_anim(void *e, int from, int to) { (void)e; (void)to; anim_from = from; }
int card_get_sort(int id) { return id; }
int host_card_slot(int id) { (void)id; return -1; }       /* no card of the player here */
int card_get_attribute_icon(int id) { (void)id; return 0; }

void qsort(void *base, unsigned int n, unsigned int size, int (*cmp)(const void *, const void *))
{
    unsigned short *a = base, t;
    unsigned int i, k;

    (void)size;                        /* card numbers only */
    for (i = 1; i < n; i++)
        for (k = i; k > 0 && cmp(&a[k - 1], &a[k]) > 0; k--)
            t = a[k], a[k] = a[k - 1], a[k - 1] = t;
}
int ca_gfx_begin3d() { return 0; }
int mtx_set_mode() { return 0; }
int ca_book_draw() { return 0; }
int ca_pages_draw() { return 0; }
void *cardlist_build(void *l, void *panel) { (void)panel; return l; }
int memcmp(const void *a, const void *b, unsigned int n)
{
    const unsigned char *p = a, *q = b;

    for (; n > 0; n--, p++, q++)
        if (*p != *q)
            return *p - *q;
    return 0;
}
unsigned short card_top_count(void) { return 27; }
void *heap_alloc(void *h, int n) { static int block[2][1024]; static int turn; (void)h; (void)n; return block[turn++ & 1]; }
int heap_set_level() { return 0; }
void menu_open(void *w) { (void)w; menus++; }
int inv_get_hi() { return 0; }
int card_top_get_letter() { return 0; }
int menu_update() { return 0; }
int sysstate_get_player_name_ptr() { return 0; }
int card_get_type() { return 0; }
int card_get_kind() { return 0; }
int card_get_atk_q() { return 0; }
int card_get_def_q() { return 0; }
int card_get_level() { return 0; }
int card_attribute_icon_is3() { return 0; }
int deck_count() { return 0; }
int partner_count_get() { return 0; }
int inv_get_count() { return 0; }
int ll_menu_draw() { return 0; }
int rv_file_index() { return 0; }
int rv_partner_count() { return 0; }
int rv_kind_icon() { return 0; }
int inv_get_bit3() { return 0; }
int card_get_limit() { return 0; }
int recipe_get_name() { return 0; }
int chara_get_name() { return 0; }
