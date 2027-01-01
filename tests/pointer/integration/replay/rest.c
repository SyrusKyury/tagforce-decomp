/* What the screens ask of the game when all of their buttons are used, beyond what their suites have. Both versions of a screen get the
   same answers. Weak: a suite that has its own keeps it. */
typedef struct Vec2 { float x, y; } Vec2;
#define NONE(name) __attribute__((weak)) int name(); int name() { return 0; }

__attribute__((weak)) float sqrtf_vfpu(float x);
__attribute__((weak)) float cosf_vfpu(float x);
__attribute__((weak)) Vec2 *vec2_sub(Vec2 *to, const Vec2 *a, const Vec2 *b);
__attribute__((weak)) float vec2_dot(const Vec2 *a, const Vec2 *b);
__attribute__((weak)) Vec2 *vec2_normalize(Vec2 *to, const Vec2 *a);

float sqrtf_vfpu(float x)
{
    __asm__("fsqrt" : "+t"(x));
    return x;
}

float cosf_vfpu(float x)
{
    __asm__("fcos" : "+t"(x));
    return x;
}

Vec2 *vec2_sub(Vec2 *to, const Vec2 *a, const Vec2 *b)
{
    to->x = a->x - b->x;
    to->y = a->y - b->y;
    return to;
}

float vec2_dot(const Vec2 *a, const Vec2 *b) { return a->x * b->x + a->y * b->y; }

Vec2 *vec2_normalize(Vec2 *to, const Vec2 *a)
{
    float n = sqrtf_vfpu(a->x * a->x + a->y * a->y);

    to->x = n > 0 ? a->x / n : 0;
    to->y = n > 0 ? a->y / n : 0;
    return to;
}

__attribute__((weak)) int cardinfo_update();
int cardinfo_update() { return 1; }        /* the card was closed again */

NONE(card_get_genre)
NONE(card_get_kind)
NONE(card_get_limit)
NONE(card_get_sort_position)
NONE(card_same_name)
NONE(card_top_get_letter)
NONE(cardinfo_draw)
NONE(cardinfo_has_alt_pict)
NONE(cardinfo_open)
NONE(cardinfo_set_lists)
NONE(dd_cursor_nearest_hand)
NONE(dd_cursor_nearest_slot)
NONE(dd_mode_set_flag)
NONE(dk_fmenu_open)
NONE(dk_sort_value)
NONE(dlg_get_text_bounded)
NONE(dlg_table_sel)
NONE(ds_sort_key)
NONE(dt_pack_free)
NONE(dv_zone_c_uid)
NONE(dv_zone_d_uid)
NONE(ehfile_get_size)
NONE(ehfile_read_async_alias)
NONE(ehfile_request_module)
NONE(fabsf_vfpu)
NONE(fld_sctab_update)
NONE(fld_walk_cancel)
NONE(func_088255E8)
NONE(func_08825674)
NONE(func_08825764)
NONE(heap_free_block)
NONE(inv_get_flag7)
NONE(inv_set_flag7)
NONE(msd_open)
NONE(pad_get_repeat)
NONE(pad_set_repeat)
NONE(pad_set_repeat_from_fps)
NONE(sc_kind_icon)
NONE(sprintf)
NONE(sysflag_test)
NONE(wcscmp)

/* the skins of a card, only in the version of now (include/host_skins.h): it has none */
NONE(host_skin_next)
NONE(host_skin_worn)
NONE(host_skin_wear)
