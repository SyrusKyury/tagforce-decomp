/* Tools > Show the opponents' hands (src/libduel_draw/dd_hand.c): every card of the hand lies as it should, also one that is drawn later. */
#include "check.h"
#include "dd_d1.h"
#include "host_observer.h"

volatile int host_hands_shown;
void dd_hand_layout1(int force, int instant);

static DdCobj head, cards[6];
static int count;

DdCobj *dd_zone_list(int player, int zone) { (void)player; (void)zone; return &head; }
int dd_zone_count(int player, int zone) { (void)player; (void)zone; return count; }
int dv_zone_faceup(int player, int zone, int index) { (void)index; return zone == 11 && (player == 0 || host_hands_shown); }     /* as duel_zone_faceup */
void dd_slot_xform(DdXyzw *pos, DdXyzw *rot, DdPos at) { (void)at; memset(pos, 0, sizeof *pos); memset(rot, 0, sizeof *rot); }
void mtx_get_view_dir(DdXyzw *out) { memset(out, 0, sizeof *out); }
void dd_cursor_get(DdLoc *cur) { memset(cur, 0, sizeof *cur); }
void dd_cobj_move(float dur, DdCobj *o, DdXyzw *pos, DdXyzw *rot, int sound) { (void)dur; (void)sound; o->pos1 = *pos; o->rot1 = *rot; }
float dd_move_time(void) { return 0.2f; }
float acosf(float x) { return x; }
int memcmp2(const void *a, const void *b, int n) { const char *x = a, *y = b; while (n-- > 0) if (*x++ != *y++) return 1; return 0; }
float vec3_dot2(DdXyzw *a, DdXyzw *b) { (void)a; (void)b; return 0.0f; }
DdXyzw *vec3_cross(DdXyzw *out, DdXyzw *a, DdXyzw *b) { (void)a; (void)b; return out; }
DdXyzw *vec4_add(DdXyzw *out, DdXyzw *a, DdXyzw *b) { *out = *a; out->x += b->x; return out; }
DdXyzw *vec4_scale(DdXyzw *out, DdXyzw *v, float s) { *out = *v; out->x *= s; return out; }
DdXyzw *quat_mul(DdXyzw *out, DdXyzw *a, DdXyzw *b) { float w = a->w + b->w; *out = *a; out->w = w; return out; }     /* w counts the half turns */
DdXyzw *quat_from_axis_angle(DdXyzw *out, DdXyzw *axis, float angle) { memset(out, 0, sizeof *out); (void)axis; out->w = angle > 3.0f ? 1.0f : 0.0f; return out; }

static void frames(void) { dd_hand_layout1(0, 0); dd_hand_layout1(0, 0); }
static void draws(void)                                        /* as dd_cobj_goto: the card is on its way, with its back up */
{
    DdCobj *o = &cards[count++];

    memset(o, 0, sizeof *o);
    o->home.player = 1;
    o->a7 = 1;
    o->next = &head;
    o->prev = head.prev;
    head.prev->next = o;
    head.prev = o;
    frames();
    o->a7 = 0;                                                 /* it has arrived */
    frames();
}
static int seen(void) { int i, n = 0; for (i = 0; i < count; i++) n += cards[i].rot1.w == 1.0f; return n; }

void suite(void)
{
    int i;

    head.next = head.prev = &head;
    test_case("hidden, as in the game");
    for (i = 0; i < 2; i++) draws();
    EQUAL(seen(), 0);
    test_case("switched on in the duel: those that are there turn over");
    host_hands_shown = 1;
    frames();
    EQUAL(seen(), 2);
    test_case("and each one that is drawn later");
    for (i = 3; i <= 5; i++) { draws(); EQUAL(seen(), i); }
    test_case("switched off: they turn back, and new ones stay hidden");
    host_hands_shown = 0;
    frames();
    EQUAL(seen(), 0);
    draws();
    EQUAL(seen(), 0);
}
