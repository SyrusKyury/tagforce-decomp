/* What the editor's panes ask of the rest of the game. Drawing a card, an icon or a scroll bar notes where it was put. */
unsigned int pad[20];
int sounds, last_sound, partner, drawn, bars, sorted, sorted_dir, opened, opened_on;
int card_x[128], card_y[128], card_id[128], bar_x[2], bar_y[2], bar_h[2], bar_pos[2], bar_first[2], bar_total[2];
int icon_x[3][2], icon_y[3][2], icons[3];
extern unsigned short dk_state;
static int list[256];

typedef struct Ent { unsigned short id, key; unsigned char count, marked; } Ent;

unsigned int *pad_get(void) { return pad; }
unsigned short region_pick_value(int cancel) { return cancel ? 0x2000 : 0x4000; }
void se_play(int id) { sounds++; last_sound = id; }
int partner_count_get(void) { return partner; }
void *dk_res_get(unsigned short id) { (void)id; return list; }
void *dk_draw_card_pict(void *l, int x, int y, int shadow, unsigned int color, Ent *e, void *g, void *a, void *t)
{
    (void)shadow;
    (void)color;
    (void)g;
    (void)a;
    (void)t;
    card_x[drawn] = x;
    card_y[drawn] = y;
    card_id[drawn++] = e->id;
    return l;
}
void *dk_draw_scrollbar(void *l, int x, int y, int h, int pos, int first, int total, int frame, void *gim)
{
    (void)frame;
    (void)gim;
    bar_x[bars] = x;
    bar_y[bars] = y;
    bar_h[bars] = h;
    bar_pos[bars] = pos;
    bar_first[bars] = first;
    bar_total[bars++] = total;
    return l;
}
static void *icon(int which, void *l, int x, int y)
{
    icon_x[which][icons[which]] = x;
    icon_y[which][icons[which]++] = y;
    return l;
}
void *dk_draw_sort_icon(void *l, int v, int x, int y) { return v ? icon(0, l, x, y) : l; }
void *dk_draw_dir_icon(void *l, int v, int x, int y) { (void)v; return icon(1, l, x, y); }
void *dk_draw_filter_icon(void *l, int v, int x, int y) { (void)v; return icon(2, l, x, y); }
void *dk_draw_digits(void *l) { return l; }
void *dk_draw_flag_icon(void *l) { return l; }
void *dk_draw_num_text(void *l) { return l; }
void *dk_draw_row_frame(void *l) { return l; }
void *dk_draw_card_marks(void *l) { return l; }
void *dk_draw_counters(void *l) { return l; }
void *dk_draw_level(void *l) { return l; }
void *dk_draw_stat(void *l) { return l; }
void *dk_draw_type_icon(void *l) { return l; }
void *dk_draw_attr_icon(void *l) { return l; }
void *dk_draw_kind_icon(void *l) { return l; }
unsigned short *card_get_desc(int id) { (void)id; return (unsigned short *)list; }
void dk_list_sort(void *l, int sort, int dir) { (void)l; sorted = sort; sorted_dir = dir; }
/* the windows of the editor: which one opened, and on what */
void dk_action_open(Ent *e) { opened = 2; opened_on = e ? e->id : 0; dk_state = 2; }
void dk_sort_menu_open(void) { opened = 3; dk_state = 3; }
void dk_fmenu_open(void) { opened = 4; dk_state = 4; }
int card_get_attribute_icon() { return 0; }
int cfg_get_language() { return 0; }
int card_get_name() { return 0; }
int card_get_type() { return 0; }
int card_get_kind() { return 0; }
int card_get_atk_q() { return 0; }
int card_get_def_q() { return 0; }
int card_get_level() { return 0; }
int card_attribute_icon_is3() { return 0; }
int dk_list_count_fixed() { return 0; }
int dk_list_count_id() { return 0; }
int inv_get_flag7() { return 0; }
int inv_get_state() { return 0; }
int dk_scroll_analog() { return 0; }
int cfg_get_byte0_hi2() { return 0; }
int card_is_monster() { return 0; }
