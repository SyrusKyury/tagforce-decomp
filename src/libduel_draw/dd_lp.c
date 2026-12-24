// @range 0x08811718-0x0881299C
// @rodata 0x0886FE80-0x0886FF0C
// @data 0x08874FA0-0x08875104
/* The LP and phase panel: the frame (ehf), the names of the duelists, the LP counters counting
   to their new value, turn and card counters, the results of a series of duels, the phase
   animation (states of the phase ehf) and the turn switch. */
#include "dd_d1.h"
#include "allegrex.h"

void *gfx_begin_2d(void *list);
void *gfx_end_2d(void *list);
unsigned int *gfx_get_state(void);
void *ehf_draw(void *list, void *ehf, void *opts);
unsigned int ehf_get_frame_count(void *e);
int ehf_set_frame_alias(void *e, unsigned int frame);
unsigned short *sysmsg_get(int i);
void font_text_set(void *list);
void *font_text_clear(void);
void font_set_size(int w, int h);
unsigned int font_set_color(unsigned int c);
void font_set_flag4(int on);
void font_set_flags(unsigned short flags);
unsigned short font_get_flags(void);
int font_measure_text(unsigned short *text);
int font_draw_text(int x, int y, int w, unsigned short *text);
int font_draw_wtext(int x, int y, int w, unsigned short *text);
void *draw_sprite(void *list, int x, int y, int z, int u, int v, int a, int b);
void *dl_ambient_color(void *list, unsigned int color);
void *dd_sprite_at(void *list, int x, int y, DdUv *uv);
int dd_cobjs_map_get(int side);
void *dd_game_slot(int i);
int dd_input_player(void);
int dd_game_flag119(void);
int dd_series_result(int player, int n);
int dd_08807024(void);
int dd_08806BA4(void);
void *dd_cutin_draw(void *list);
void dd_cutin_update(void);
int hl_allowed(void);
int dv_turn_side(void);
int dv_088FE810(int side);
void *dd_face_panel(void *list, int x, int y, int side);
void *dd_turn_icon(void *list);

extern DdUv dd_uv[86];                 /* 0x0887516C sprites of duel_thing01.gim */

typedef struct DdInt6 {
    int v[6];
} DdInt6;

typedef struct DdInt2 {
    int v[2];
} DdInt2;

DdInt6 dd_lpp_series_x = { { 0x9F, 0xAA, 0xB5, 0x1B8, 0x1C3, 0x1CE } };
DdInt2 dd_lpp_x = { { 0xA6, 0x1B4 } };

void *dd_lpp_frame(void *list);
void *dd_lpp_counters(void *list);
void *dd_lpp_turn(void *list, int x, int y);
void *dd_lpp_count(void *list, int x, int y, int n, int active);
void dd_lpp_count_tick(float dt);
void dd_lpp_turn_tick(float dt);
void dd_lpp_phase_tick(float dt);

/* draws the whole panel on layer 6 */
void dd_lpp_draw(void)
{
    DdInt6 sx;
    int opts[26];                      /* 26 words on the stack, only 24 cleared */
    int flags;
    unsigned short *name;
    int w;
    void *list;
    void *gim;
    int p;
    int n;
    int r;
    int s;
    int pct;
    int *row;

    memset(opts, 0, 0x60);
    opts[0] = *gfx_get_state();
    list = dl_select_layer(6, 0);
    list = gfx_begin_2d(list);
    list = dd_lpp_frame(list);
    list = dd_cutin_draw(list);
    list = gfx_end_2d(list);
    dl_set_list(list);
    list = dl_select_layer(6, 0);
    flags = font_get_flags();
    font_text_set(list);
    font_set_size(12, 12);
    font_set_color(0xFFFFFFFF);
    font_set_flag4(1);
    font_draw_wtext(0x3480, 0x40, 0x1580, dd_game_slot(dd_cobjs_map_get(0)));
    name = dd_game_slot(dd_cobjs_map_get(1));
    w = font_measure_text(name) >> 6;
    w = ALLEGREX_MIN(w, 0x57);
    font_draw_wtext((0x1A2 - w) * 64, 0x40, (w + 2) * 64, name);
    list = font_text_clear();
    font_set_flags(flags);
    dl_set_list(list);
    list = dl_select_layer(6, 0);
    gim = dd_gim_get(0x40006);
    if (gim)
        list = gim_set_texture(list, gim);
    list = dd_lpp_counters(list);
    list = dd_lpp_turn(list, 0x12E, 8);
    list = dd_lpp_count(list, 0xBF, 0xF, dv_088FE810(0), !(dd_input_player() != 0));
    list = dd_lpp_count(list, 0x186, 0xF, dv_088FE810(1), dd_input_player());
    list = dl_ambient_color(list, 0xFFFFFFFF);
    if (dd_game_flag119() != 0) {
        list = dd_sprite_at(list, 0xA0, 0xF, &dd_uv[0x21]);
        list = dd_sprite_at(list, 0x1BD, 0xF, &dd_uv[0x21]);
    } else {
        sx = dd_lpp_series_x;
        for (p = 0, row = sx.v; p < 2; p++, row += 3) {
            for (n = 0; n < 3; n++) {
                r = dd_series_result(p, n);
                if (r == -1)
                    continue;
                switch (r) {
                case 0:
                    s = 0x1E;
                    break;
                case 1:
                    s = 0x1F;
                    break;
                case 2:
                    s = 0x20;
                    break;
                }
                list = dd_sprite_at(list, row[n], 0xF, &dd_uv[s]);
            }
        }
    }
    pct = dd_08807024();
    if (pct > 0x46)
        list = dd_sprite_at(list, 0x73, 2, &dd_uv[0x44]);
    else if (pct > 0x1E)
        list = dd_sprite_at(list, 0x73, 2, &dd_uv[0x45]);
    else if (pct >= 1)
        list = dd_sprite_at(list, 0x73, 2, &dd_uv[0x46]);
    else if (pct == 0)
        list = dd_sprite_at(list, 0x73, 2, &dd_uv[0x47]);
    if (hl_allowed()) {
        unsigned short *msg;

        gim = dd_gim_get(0x4001F);
        if (gim)
            list = gim_set_texture(list, gim);
        list = draw_set_offsets(list, 0x2B, 0xC, 0x2B, 0xC);
        list = draw_sprite(list, 0x197, 0x104, 0, 0, 0x34, 0, 0);
        msg = sysmsg_get(0x15);
        font_text_set(list);
        font_set_size(11, 11);
        font_set_color(0xFFFFFFFF);
        font_draw_text(0x70C0, 0x4100, 0x740, msg);
        list = font_text_clear();
    }
    list = dd_face_panel(list, 0x93, 0x1B, 0);
    list = dd_face_panel(list, 0x196, 0x1B, 1);
    list = dd_turn_icon(list);
    dl_set_list(list);
}

/* the phase panel (ehf 0x20003) */
void *dd_lpp_phase_draw(void *list)
{
    int opts[24];
    void *e;

    memset(opts, 0, 0x60);
    opts[0] = *gfx_get_state();
    list = gfx_begin_2d(list);
    e = dd_ehf_get(0x20003);
    if (e)
        list = ehf_draw(list, e, opts);
    return gfx_end_2d(list);
}

void dd_lpp_update(float dt)
{
    dd_cutin_update();
    dd_lpp_count_tick(dt);
    dd_lpp_turn_tick(dt);
    dd_lpp_phase_tick(dt);
    dd_lpp.frame = (unsigned int)((float)dd_lpp.frame + dt * 30.0f);
}

/* LP of player p (now: no count) */
void dd_lpp_set(int p, int lp, int now)
{
    DdLpp *l = &dd_lpp;

    dd_lpp.lp_to[p] = lp;
    if (now)
        l->lp[p] = lp;
}

int dd_lpp_get(int p)
{
    return dd_lpp.lp_to[p];
}

void dd_lpp_add(int p, int d)
{
    DdLpp *l = &dd_lpp;

    if ((dd_lpp.lp_to[p] += d) < 0)
        l->lp_to[p] = 0;
}

/* turn of side `side` (now: no animation) */
void dd_lpp_turn_set(int side, int now)
{
    DdLpp *l = &dd_lpp;

    dd_lpp.turn = side;
    dd_lpp.phase = 7;
    if (now)
        l->turn_shown = side;
}

void dd_lpp_phase_set(int phase, int now)
{
    DdLpp *l = &dd_lpp;
    void *e;

    dd_lpp.phase = phase;
    if (now) {
        l->phase_state = 0x1A;
        e = dd_ehf_get(0x20003);
        if (e)
            ehf_set_frame_alias(e, 0x20E);
    }
}

/* phase animation state of `phase` for side `side` */
void dd_lpp_phase_state(int side, int phase)
{
    DdLpp *l = &dd_lpp;

    switch (phase) {
    default:
        l->phase_state = 1;
        break;
    case 1:
        l->phase_state = 3;
        break;
    case 2:
        l->phase_state = 5;
        break;
    case 3:
        l->phase_state = 7;
        break;
    case 4:
        l->phase_state = 9;
        break;
    case 5:
        l->phase_state = 11;
        break;
    case 7:
        l->phase_state = 0x1A;
        break;
    }
    if (side == 1 && phase != 7)
        l->phase_state += 13;
}

/* number n (0..99999) right-aligned at x+32, digits of the LP font */
void *dd_lpp_digits(void *list, int x, int y, int n)
{
    int dx;

    if (n < 0)
        n = 0;
    if (n > 99999)
        n = 99999;
    dx = x + 32;
    do {
        list = dd_sprite_at(list, dx, y, &dd_uv[n % 10 + 0x22]);
        n /= 10;
        dx -= 8;
        if (n <= 0)
            break;
    } while (dx >= x);
    return list;
}

/* card count of a deck (blinking under 31) with its icon */
void *dd_lpp_count(void *list, int x, int y, int n, int active)
{
    int v = n;
    int dx;
    int first;
    int d;

    if (n < 0)
        return list;
    if (n > 999)
        v = 999;
    if (active == 0)
        list = dl_ambient_color(list, 0x80FFFFFF);
    else if (v > 30)
        list = dl_ambient_color(list, 0xFFFFFFFF);
    else if (*gfx_get_state() >> 3 & 1)
        list = dl_ambient_color(list, 0xFF00FFFF);
    else
        list = dl_ambient_color(list, 0xFF000000);
    list = dd_sprite_at(list, x, y, &dd_uv[0x37]);
    dx = x + 0x29;
    first = 1;
    do {
        d = v % 10;
        if (first || d != 0 || v != 0)
            list = dd_sprite_at(list, dx, y, &dd_uv[d + 0x2D]);
        first = 0;
        v /= 10;
        dx -= 8;
    } while (v > 0 && dx >= x);
    return list;
}

/* turn number centred at x */
void *dd_lpp_turn(void *list, int x, int y)
{
    int n = dd_08806BA4();
    int dx;
    int first;
    int d;

    if (n > 999)
        n = 999;
    list = dl_ambient_color(list, 0xFFFFFFFF);
    if (n >= 100)
        dx = x + 16;
    else if (n >= 10)
        dx = x + 12;
    else
        dx = x + 8;
    first = 1;
    do {
        d = n % 10;
        if (first || d != 0 || n != 0)
            list = dd_sprite_at(list, dx, y, &dd_uv[d + 0x22]);
        first = 0;
        n /= 10;
        dx -= 8;
    } while (n > 0 && dx >= x);
    return list;
}

/* the LP of both players */
void *dd_lpp_counters(void *list)
{
    DdInt2 x = dd_lpp_x;
    int p;
    int lp;
    int *px;
    DdLpp *l = &dd_lpp;

    list = dd_sprite_at(list, 0x98, 1, &dd_uv[0x54]);
    list = dd_sprite_at(list, 0x9F, 1, &dd_uv[0x55]);
    list = dd_sprite_at(list, 0x1A6, 1, &dd_uv[0x54]);
    list = dd_sprite_at(list, 0x1AD, 1, &dd_uv[0x55]);
    for (p = 0, px = x.v; p < 2; p++, px++) {
        lp = l->lp[p];
        list = dl_ambient_color(list, 0xFF00FFFF);
        list = dd_lpp_digits(list, *px, 1, lp);
    }
    return list;
}

/* LP counting to their new value in 60 frames */
void dd_lpp_count_tick(float dt)
{
    DdLpp *l = &dd_lpp;
    int p;
    int f;

    if (!(dt > 0.0f))
        return;
    for (p = 0; p < 2; p++) {
        if (l->lp[p] == l->lp_to[p])
            continue;
        if (l->lp_to[p] != l->lp_dest[p]) {
            l->lp_t0[p] = *gfx_get_state();
            l->lp_dest[p] = l->lp_to[p];
            l->lp_from[p] = l->lp[p];
        }
        f = *gfx_get_state() - l->lp_t0[p];
        if (f >= 60)
            l->lp[p] = l->lp_to[p];
        else
            l->lp[p] = (l->lp_from[p] * (60 - f) + l->lp_dest[p] * f) / 60;
    }
}

/* the panel frame (ehf 0x20002), grey in a tag duel */
void *dd_lpp_frame(void *list)
{
    int opts[24];
    void *e = dd_ehf_get(0x20002);

    if (e == 0)
        return list;
    memset(opts, 0, 0x60);
    opts[0] = *gfx_get_state();
    if (dd_game_flag119()) {
        opts[3] |= 8;
        opts[12] = 0xFFFFFFEF;
        opts[13] = 0xFFFFFFFF;
    }
    return ehf_draw(list, e, opts);
}

/* turn switch animation of the panel frame */
void dd_lpp_turn_tick(float dt)
{
    DdLpp *l = &dd_lpp;
    void *e = dd_ehf_get(0x20002);
    int f;

    if (e == 0)
        return;
    switch (l->turn_shown) {
    case 0:
    case 1:
        if (l->turn_shown != l->turn) {
            l->turn_shown = -1;
            ehf_set_frame_alias(e, 0x79);
        }
        break;
    case -1:
        if ((int)ehf_get_frame_count(e) > 0x80) {
            if ((l->turn_shown = l->turn) == 0)
                ehf_set_frame_alias(e, 0);
            else
                ehf_set_frame_alias(e, 0x82);
        }
        break;
    }
    f = ehf_get_frame_count(e);
    switch (l->turn_shown) {
    case 0:
        if (f > 0x77)
            ehf_set_frame_alias(e, 0);
        break;
    case 1:
        if (f > 0xF9)
            ehf_set_frame_alias(e, 0x82);
        break;
    case -1:
        if (f > 0x80)
            ehf_set_frame_alias(e, 0x79);
        break;
    }
}

int dd_lpp_phase_of[27] = {
    7, 0, 7, 1, 7, 2, 7, 3, 7, 4, 7, 5, 7, 7, 0, 7, 1, 7, 2, 7, 3, 7, 4, 7, 5, 7, 7,
};

typedef struct DdRange {
    int start;
    int end;
} DdRange;

DdRange dd_lpp_phase_frames[27] = {
    { 0x00, 0x11 }, { 0x12, 0x31 }, { 0x32, 0x36 }, { 0x36, 0x55 }, { 0x56, 0x5A }, { 0x5A, 0x79 },
    { 0x7A, 0x7E }, { 0x7E, 0x9D }, { 0x9E, 0xA2 }, { 0xA2, 0xC1 }, { 0xC2, 0xC6 }, { 0xC6, 0xE5 },
    { 0xE6, 0x107 }, { 0x108, 0x119 }, { 0x11A, 0x139 }, { 0x13A, 0x13E }, { 0x13E, 0x15D },
    { 0x15E, 0x162 }, { 0x162, 0x181 }, { 0x182, 0x186 }, { 0x186, 0x1A5 }, { 0x1A6, 0x1AA },
    { 0x1AA, 0x1C9 }, { 0x1CA, 0x1CE }, { 0x1CE, 0x1ED }, { 0x1EE, 0x20F }, { 0x20E, 0x20F },
};

#ifndef __MWERKS__
/* ---- the mouse on the phase panel ---- */
#include "host_ehf.h"
#include "host_pointer.h"
#include "host_pointer_field_duel.h"
#include "host_pointer_phase.h"

#define PHASES 6
#define WISH_FRAMES 90                 /* the engine asks for the phase at once; after this long it is about something else */

int dd_mode_get(void);
int dd_input_on(void);
int dd_08806BC4(void);
int dv_08835924(void);
void dv_08836028(void);
int dv_phase(void);
int se_play(int id);

typedef struct PhasePlaces {
    void *ehf;                         /* the animation they belong to */
    int step;                          /* pairs of phases compared so far; -1 done */
    int found;                         /* the places are known */
    int box[PHASES][4];                /* x0, y0, x1, y1 */
    int lit[PHASES][4];                /* the same from the comparisons, not finished before step -1 */
    int all[4];                        /* x, y, w, h of the panel; w 0: not known */
} PhasePlaces;

static PhasePlaces places;
static struct { int phase, from, age; } wish = { -1, 0, 0 };

/* a frame in the middle of the time that `phase` is lit in the player's own turn */
static int lit_frame(int phase)
{
    const DdRange *r = &dd_lpp_phase_frames[phase * 2 + 1];

    return (r->start + r->end) / 2;
}

/* The boxes at the ends still have their neighbour in them: a comparison shows the lit phase and the one that is dark instead. */
static void cut_neighbour(int *box, const int *other, int axis)
{
    int before = other[axis] - box[axis], after = box[axis + 2] - other[axis + 2];

    if (other[axis] >= box[axis + 2] || other[axis + 2] <= box[axis])
        return;
    if (before >= after)
        box[axis + 2] = other[axis];
    else
        box[axis] = other[axis + 2];
}

/* 1 when the six boxes are apart along one axis and large enough for a pointer */
static int places_good(void)
{
    int (*b)[4] = places.lit;
    int dx = b[4][0] - b[1][0], dy = b[4][1] - b[1][1], axis, i, k;

    axis = dx * dx < dy * dy;
    cut_neighbour(b[0], b[1], axis);
    cut_neighbour(b[5], b[4], axis);
    for (i = 0; i < PHASES; i++) {
        if (b[i][2] - b[i][0] < 6 || b[i][3] - b[i][1] < 6)
            return 0;
        for (k = 0; k < i; k++) {
            int lo = b[i][axis] > b[k][axis] ? b[i][axis] : b[k][axis];
            int hi = b[i][axis + 2] < b[k][axis + 2] ? b[i][axis + 2] : b[k][axis + 2];

            if ((hi - lo) * 4 > b[i][axis + 2] - b[i][axis])
                return 0;
        }
    }
    return 1;
}

/* The panel of the game is a row of six equal boxes (seen in the game), so without better knowledge each phase has a sixth of it. */
static void split_panel(void)
{
    int i;

    for (i = 0; i < PHASES; i++) {
        places.box[i][0] = places.all[0] + places.all[2] * i / PHASES;
        places.box[i][1] = places.all[1];
        places.box[i][2] = places.all[0] + places.all[2] * (i + 1) / PHASES;
        places.box[i][3] = places.all[1] + places.all[3];
    }
}

/* Q2: where the phases are. The animation tells it: what is different between the panel with one phase lit and with another one. Every
   frame compares one pair, because a comparison plays the animation from its start. */
static void find_places(void *e)
{
    int i, k, n, box[4];

    if (places.ehf != e) {
        memset(&places, 0, sizeof(places));
        places.ehf = e;
        /* all of the animation, when that has the shape of a panel and nothing else is in it */
        if (ehf_frame_box(e, lit_frame(2), -1, box) && box[3] <= 64 && box[2] > box[3] * 3) {
            places.found = 1;
            memcpy(places.all, box, sizeof(box));
            split_panel();
        }
        return;
    }
    if (places.step < 0)
        return;
    i = places.step / (PHASES - 1);
    k = places.step % (PHASES - 1);
    if (!ehf_frame_box(e, lit_frame(i), lit_frame(k < i ? k : k + 1), box)) {
        places.step = -1;
        return;
    }
    box[2] += box[0];
    box[3] += box[1];
    for (n = 0; n < 2; n++) {
        if (k == 0 || box[n] > places.lit[i][n])
            places.lit[i][n] = box[n];
        if (k == 0 || box[n + 2] < places.lit[i][n + 2])
            places.lit[i][n + 2] = box[n + 2];
    }
    if (++places.step == PHASES * (PHASES - 1)) {
        places.step = -1;
        if (places_good()) {
            places.found = 1;
            memcpy(places.box, places.lit, sizeof(places.box));
        }
    }
}

/* the phase under the pointer; PHASES: somewhere on the panel; -1: not on it */
static int phase_at(void)
{
    int i;

    for (i = 0; places.found && i < PHASES; i++) {
        const int *b = places.box[i];

        if (host_pointer_in(b[0], b[1], b[2] - b[0], b[3] - b[1]))
            return i;
    }
    if (places.all[2] != 0 && host_pointer_in(places.all[0], places.all[1], places.all[2], places.all[3]))
        return PHASES;
    return -1;
}

int dd_phase_wish_take(unsigned int offered)
{
    int phase = wish.phase;

    wish.phase = -1;
    return phase >= 0 && (offered >> phase & 1) && wish.from == dv_phase() ? phase : -1;
}

/* A click on the panel ends what the player does now, as cancel does, and the engine asks for the next phase. A later phase is kept
   for that question. */
static void phase_mouse(void *e)
{
    static int field;                  /* the player was on the field in the last frame too: this is not the click that closed a window */
    int mode = dv_08835924(), was = field, at;
    DdLoc loc;

    find_places(e);
    field = dd_mouse_field_ran() && dd_mode_get() == 1;
    if (wish.phase >= 0 && (!field || wish.from != dv_phase() || dv_turn_side() != 0 || ++wish.age > WISH_FRAMES))
        wish.phase = -1;
    if (!dd_input_on() || !field || !was || dd_08806BC4() != 0 || dv_turn_side() != 0 || (mode != 2 && mode != 3))
        return;
    at = phase_at();
    if (at < 0 || dd_mouse_location(&loc))
        return;                        /* a card lies on it: dd_m1_update */
    host_pointer_hint(HOST_HINT_CLICKABLE);
    if (!host_pointer_take(HOST_POINTER_LEFT))
        return;                        /* dd_m1_update was here first and leaves a click that is on no card */
    wish.phase = at < PHASES && at > dv_phase() ? at : -1;
    wish.from = dv_phase();
    wish.age = 0;
    se_play(0x6213);
    dv_08836028();
}
#endif

/* state machine of the phase panel: plays each phase in turn up to the current one */
void dd_lpp_phase_tick(float dt)
{
    DdLpp *l = &dd_lpp;
    void *e = dd_ehf_get(0x20003);
    int f;

    if (e == 0)
        return;
#ifndef __MWERKS__
    phase_mouse(e);
#endif
    f = ehf_get_frame_count(e);
    switch (l->phase_state) {
    case 0: case 2: case 4: case 6: case 8: case 10:
    case 13: case 15: case 17: case 19: case 21: case 23:
        if (f >= dd_lpp_phase_frames[l->phase_state].end) {
            l->phase_state++;
            if (l->phase != dd_lpp_phase_of[l->phase_state] || (l->turn == 0 && l->phase_state >= 13) ||
                (l->turn == 1 && l->phase_state < 13))
                l->phase_state++;
            ehf_set_frame_alias(e, dd_lpp_phase_frames[l->phase_state].start);
        }
        break;
    case 12:
        if (f >= dd_lpp_phase_frames[l->phase_state].end) {
            if (l->phase == 7) {
                ehf_set_frame_alias(e, dd_lpp_phase_frames[l->phase_state].end - 1);
            } else {
                l->phase_state = 13;
                ehf_set_frame_alias(e, dd_lpp_phase_frames[13].start);
            }
        }
        break;
    case 25:
        if (f >= dd_lpp_phase_frames[l->phase_state].end) {
            if (l->phase == 7) {
                ehf_set_frame_alias(e, dd_lpp_phase_frames[l->phase_state].end - 1);
            } else {
                l->phase_state = 0;
                ehf_set_frame_alias(e, dd_lpp_phase_frames[0].start);
            }
        }
        break;
    case 1: case 3: case 5: case 7: case 9: case 11:
    case 14: case 16: case 18: case 20: case 22: case 24:
        if (l->phase != dd_lpp_phase_of[l->phase_state] ||
            ((l->turn != 0 || l->phase_state >= 13) && (l->turn != 1 || l->phase_state < 13))) {
            l->phase_state++;
            ehf_set_frame_alias(e, dd_lpp_phase_frames[l->phase_state].start);
        }
        break;
    case 26:
        if (l->phase != dd_lpp_phase_of[l->phase_state]) {
            if (dv_turn_side() == 0)
                l->phase_state = 0;
            else
                l->phase_state = 13;
            ehf_set_frame_alias(e, dd_lpp_phase_frames[l->phase_state].start);
        }
        break;
    }
    f = ehf_get_frame_count(e);
    switch (l->phase_state) {
    case 1: case 3: case 5: case 7: case 9: case 11:
    case 14: case 16: case 18: case 20: case 22: case 24: case 26:
        if (f >= dd_lpp_phase_frames[l->phase_state].end)
            ehf_set_frame_alias(e, dd_lpp_phase_frames[l->phase_state].start);
        break;
    }
}
