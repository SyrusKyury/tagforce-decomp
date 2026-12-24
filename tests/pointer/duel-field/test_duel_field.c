/* The mouse on the field of a duel: the real scene modes, cursor, action window and card places of the game. */
#include "check.h"
#include "dd_field_ui.h"
#include "host_pointer.h"
#include "host_pointer_duel.h"
#include "host_pointer_field_duel.h"

#define ACCEPT 0x4000
#define CANCEL 0x2000
#define DETAIL 0x1000

extern unsigned int pad[20];           /* game.c: down, trig, release, rep, stick x and y */
extern int last_sound, sounds, flags, answers, engine_mode, no_actions, ended, scrolled, popups, tag, hidden, refused[4], warnings, removed, panel[4];
extern float matrices[3][16];
extern DdCursor dd_cursor;
extern int dd_no_input;
static unsigned int now;
static unsigned int list[64];
static DdCobj cards[64];
static int used;

void dd_mode_init(void);
void dd_mode_set(int m);
void dd_mode_push(int m);
int dd_mode_get(void);
unsigned int *dd_mode_draw(unsigned int *l);
void dd_mode_update(void);
void dd_cursor_init(void);
void dd_cursor_set(int player, int zone, int idx, int save);
void dd_cursor_get(DdLoc *out);
void dd_cursor_lock(int on);
void dd_slot_xform(DdXyzw *pos, DdXyzw *rot, DdPos at);
void dd_act_set_filter(int (*f)(void));
void func_088215A0(void);
void dd_lpp_phase_tick(float dt);
int dd_phase_wish_take(unsigned int offered);
void browse_start(void);
void browse_update(void);
extern int browse_state;
/* the start of DdActMenu in dd_action_menu.c, which no header has */
extern struct { void (*get)(DdLoc *out); int n, act[32], text_w; MenuWidget *w; } dd_act_menu;
int refuse(void);
void mat4_mul(float *r, float *a, float *b);
int dv_08835924(void);

static DdCobj heads[2][16];

DdCobj *dd_zone_list(int player, int zone)
{
    return &heads[player][zone];
}

/* ---- what the engine and the action window were asked ---- */
static DdLoc chosen;
static int n_chosen, action;

void dv_08835F34(int player, int zone, int idx, int act)
{
    chosen.player = player;
    chosen.zone = zone;
    chosen.idx = idx;
    action = act;
    n_chosen++;
}

/* ---- a camera like the game's: above the player's side, looking at the field ---- */
static void camera(float height, float back, float cosine, float sine, float zoom)
{
    float *projection = matrices[0], *view = matrices[1], *model = matrices[2];
    int i;

    for (i = 0; i < 16; i++) {
        projection[i] = view[i] = 0.0f;
        model[i] = i % 5 == 0;
    }
    model[12] = 10.0f;                                    /* so that the order of the three matters */
    model[14] = 6.0f;
    view[0] = 1;
    view[5] = cosine;
    view[6] = sine;
    view[9] = -sine;
    view[10] = cosine;
    view[13] = -height * cosine + back * sine;
    view[14] = -height * sine - back * cosine;
    view[15] = 1;
    projection[0] = zoom;
    projection[5] = zoom * 480.0f / 272.0f;
    projection[10] = -1.02f;
    projection[11] = -1;
    projection[14] = -20;
}

static DdCobj *card(int player, int zone, int idx, float x, float y, float z)
{
    DdCobj *o = &cards[used++], *head = dd_zone_list(player, zone);
    DdPos at = { 0 };

    at.player = player;
    at.zone = zone;
    at.idx = idx;
    dd_slot_xform(&o->pos, &o->rot, at);
    if (zone == 11) {
        DdXyzw to_camera = { 0.38f, 0.0f, 0.0f, 0.925f };  /* the game turns the cards of a hand to the camera */

        o->rot = to_camera;
        o->pos.x = x;
        o->pos.y = y;
        o->pos.z = z;
    }
    o->pos1 = o->pos;
    o->rot1 = o->rot;
    o->loc = at;
    o->uid = used;
    o->prev = head->prev;
    o->next = head;
    o->prev->next = o;
    head->prev = o;
    return o;
}

static void open_duel(int mode)
{
    int p, z, i;

    used = 0;
    memset(cards, 0, sizeof(cards));
    for (p = 0; p < 2; p++) {
        for (z = 0; z < 16; z++) {
            DdCobj *head = dd_zone_list(p, z);

            head->next = head->prev = head;
        }
    }
    for (i = 0; i < 5; i++) {
        card(0, 11, i, -130.0f + 65.0f * i, 200.0f, 440.0f);
        card(1, 11, i, 140.0f - 70.0f * i, 50.0f, -300.0f);
    }
    camera(700.0f, 820.0f, 0.77f, 0.64f, 0.8f);
    dd_mode_init();
    dd_mode_set(1);
    dd_cursor_init();
    dd_cursor_lock(0);
    dd_no_input = 0;
    flags = 0xF;
    flags &= ~8;
    answers = 1;
    engine_mode = mode;
    no_actions = ended = scrolled = popups = tag = hidden = 0;
    removed = 2;
    n_chosen = 0;
    dd_act_set_filter(0);
    host_pointer_post_leave();
}

static int lesson_lock;                /* tut_get_lock: the duel manager does not update the duel */

static void frame(void)
{
    dd_mode_draw(list);
    pad[2] = pad[3] = 0;
    pad[4] = pad[5] = 0x80;
    sounds = last_sound = 0;
    pad[0] = pad[1] = host_pointer_begin_frame(0, CANCEL, now += 33);
    if (!lesson_lock)
        dd_mode_update();                                 /* dd_api_draw */
    dd_lpp_phase_tick(1.0f / 60);                         /* dd_api_update, later in the same frame */
}

static void settle(void)
{
    int i;

    for (i = 0; i < 4; i++)
        frame();
}

static void press(int button)
{
    host_pointer_post_button(button, 1);
    host_pointer_post_button(button, 0);
}

static int pixel(const float p[3], float at[2])
{
    float mvp[16];

    mat4_mul(mvp, matrices[1], matrices[2]);
    mat4_mul(mvp, matrices[0], mvp);
    return host_duel_project(mvp, p, at);
}

static void at_world(float x, float y, float z)
{
    float p[3], at[2];

    p[0] = x;
    p[1] = y;
    p[2] = z;
    CHECK(pixel(p, at));
    host_pointer_post_move((int)at[0], (int)at[1], 480, 272);
}

static void at_place(int player, int zone)
{
    DdPos slot = { 0 };
    DdXyzw pos, rot;

    slot.player = player;
    slot.zone = zone;
    dd_slot_xform(&pos, &rot, slot);
    at_world(pos.x, pos.y, pos.z);
}

static int cursor_is(int player, int zone, int idx)
{
    DdLoc l;

    dd_cursor_get(&l);
    return l.player == player && l.zone == zone && (zone > 11 || l.idx == idx);
}

/* ---- the cases ---- */

static void hover(void)
{
    int p, z, i;

    test_case("D05 every place of the field");
    open_duel(2);
    settle();
    for (p = 0; p < 2; p++) {
        for (z = 0; z < 16; z++) {
            if (z == 11)
                continue;
            at_place(p, z);
            frame();
            CHECK(cursor_is(p, z, 0));
            CHECK(n_chosen == 0 && dd_mode_get() == 1);
        }
    }
    test_case("an empty pile keeps its place");
    removed = 0;
    at_place(0, 7);
    frame();
    at_place(0, 15);
    frame();
    CHECK(cursor_is(0, 15, 0) && last_sound == 0x6212);
    test_case("D05 the cards of both hands");
    for (i = 0; i < 5; i++) {
        at_world(-130.0f + 65.0f * i, 200.0f, 440.0f);
        frame();
        CHECK(cursor_is(0, 11, i) && last_sound == 0x6212);
        frame();
        EQUAL(sounds, 0);
        at_world(140.0f - 70.0f * i, 50.0f, -300.0f);
        frame();
        CHECK(cursor_is(1, 11, i));
    }
    at_world(140.0f, 50.0f, -300.0f);                     /* from card to card of one hand */
    frame();
    CHECK(cursor_is(1, 11, 0) && last_sound == 0x6212);
    test_case("the card of the cursor stands higher and keeps its place");
    at_world(0.0f, 200.0f, 440.0f);
    frame();
    CHECK(cursor_is(0, 11, 2));
    cards[4].pos.y += 15.0f;                              /* what dd_hand_layout0 does */
    cards[4].pos.z -= 10.0f;
    cards[4].pos1 = cards[4].pos;
    at_world(0.0f, 200.0f - 27.0f, 440.0f + 30.0f);       /* the lower end of where it was */
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(cursor_is(0, 11, 2) && dd_mode_get() == 4);
    test_case("a card that lies across");
    open_duel(2);
    {
        DdCobj *o = card(0, 2, 0, 0, 0, 0);
        DdXyzw across = { 0.0f, 0.70710678f, 0.0f, 0.70710678f };

        o->rot = across;
        settle();
        at_world(-40.0f, 0.0f, 85.0f);                    /* outside of an upright card */
        frame();
        CHECK(cursor_is(0, 2, 0));
        dd_cursor_set(0, 7, 0, 0);
        at_world(0.0f, 0.0f, 85.0f + 40.0f);              /* outside of this one */
        frame();
        CHECK(cursor_is(0, 7, 0));
    }
    test_case("the pad goes on from a resting pointer");
    open_duel(2);
    settle();
    at_place(0, 2);
    frame();
    frame();
    dd_cursor_set(0, 7, 0, 0);
    frame();
    CHECK(cursor_is(0, 7, 0));
    test_case("a place the engine locks");
    at_place(0, 3);
    dd_cursor_lock(1);
    frame();
    CHECK(cursor_is(0, 7, 0));
}

static void hints(void)
{
    test_case("what the pointer tells");
    open_duel(2);
    settle();
    at_place(0, 2);
    frame();
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    no_actions = 1;                                       /* nothing to do there, and no card that is open to the player */
    hidden = 1;
    at_world(140.0f, 50.0f, -300.0f);
    frame();
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_NORMAL);
    hidden = 0;
    frame();
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    hidden = 1;
    answers = 0;
    frame();
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_BUSY);
}

static void clicks(void)
{
    test_case("D06 a click opens the actions of that place");
    open_duel(2);
    settle();
    at_place(0, 3);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(cursor_is(0, 3, 0) && dd_mode_get() == 4 && last_sound == 0x6216 && n_chosen == 0);
    test_case("D06 a place without actions refuses");
    open_duel(2);
    no_actions = hidden = 1;
    settle();
    at_place(1, 8);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(dd_mode_get() == 1 && last_sound == 0x6215 && n_chosen == 0);
    test_case("D07 a target is chosen at once");
    open_duel(5);
    no_actions = 11;                                      /* the engine asks for a target: the only action is to choose */
    hidden = 1;
    settle();
    at_place(1, 1);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(n_chosen == 1 && action == 11 && chosen.player == 1 && chosen.zone == 1 && dd_mode_get() == 1);
    frame();
    EQUAL(n_chosen, 1);
    test_case("D08 the filter of the tutorial decides");
    open_duel(5);
    no_actions = 11;
    hidden = 1;
    settle();
    dd_act_set_filter(refuse);                            /* game.c */
    at_place(1, 1);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(n_chosen == 0 && refused[0] == 1 && refused[1] == 1 && refused[3] == 11);
    test_case("beside the field nothing happens");
    open_duel(2);
    settle();
    host_pointer_post_move(20, 20, 480, 272);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(dd_mode_get() == 1 && sounds == 0 && cursor_is(0, 7, 0));
}

static void right_button(void)
{
    int mode;

    test_case("D09 the right button in each mode of the engine");
    for (mode = 0; mode <= 12; mode++) {
        open_duel(mode);
        settle();
        at_place(0, 2);
        frame();
        press(HOST_POINTER_RIGHT);
        frame();
        if (mode >= 4 && mode <= 10) {
            CHECK(ended == 1 && popups == 0);
        } else {
            CHECK(ended == 0 && popups == 1 && cursor_is(0, 2, 0));
        }
        CHECK(n_chosen == 0);
        settle();
        CHECK(ended + popups == 1);
    }
    test_case("D09 it opens the card under the pointer");
    open_duel(2);
    settle();
    at_place(1, 4);
    press(HOST_POINTER_RIGHT);
    frame();
    CHECK(popups == 1 && cursor_is(1, 4, 0));
}

static void switched_off(void)
{
    test_case("D10 the other player decides");
    open_duel(2);
    answers = 0;
    settle();
    at_place(0, 2);
    press(HOST_POINTER_LEFT);
    press(HOST_POINTER_RIGHT);
    frame();
    CHECK(dd_mode_get() == 1 && popups == 0 && ended == 0 && n_chosen == 0 && cursor_is(0, 2, 0));
    test_case("D10 no input: replays and the demonstration");
    open_duel(2);
    dd_no_input = 1;
    settle();
    at_place(0, 2);
    press(HOST_POINTER_LEFT);
    press(HOST_POINTER_RIGHT);
    host_pointer_post_wheel(1);
    frame();
    CHECK(cursor_is(0, 7, 0) && dd_mode_get() == 1 && scrolled == 0 && popups == 0 && ended == 0);
    {
        DdLoc at;

        CHECK(!dd_mouse_location(&at));
    }
    test_case("D10 the field is not drawn");
    open_duel(2);
    settle();
    flags |= 8;
    frame();
    at_place(0, 2);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(cursor_is(0, 7, 0) && dd_mode_get() == 1);
    {
        DdLoc at;

        CHECK(!dd_mouse_location(&at));                   /* for the other users of it */
    }
    test_case("D10 a camera that cannot be used");
    open_duel(2);
    settle();
    at_place(0, 2);
    memset(matrices, 0, 16 * sizeof(float));
    frame();
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(cursor_is(0, 7, 0) && dd_mode_get() == 1);
    frame();
    EQUAL(warnings, 1);                                   /* said once */
    test_case("a camera that has the middle of the field behind it, as in a scene");
    open_duel(2);
    camera(100.0f, -60.0f, 0.94f, 0.34f, 0.8f);
    settle();
    at_place(1, 7);
    frame();
    CHECK(cursor_is(0, 7, 0));
}

static void wheel(void)
{
    test_case("the wheel scrolls the card text");
    open_duel(2);
    settle();
    at_place(0, 2);
    frame();
    host_pointer_post_wheel(-2);
    frame();
    EQUAL(scrolled, 0x800);
    host_pointer_post_wheel(1);
    frame();
    EQUAL(scrolled, -0x400);
    test_case("in another mode only over the text");
    dd_mode_push(9);
    scrolled = 0;
    at_place(0, 2);
    host_pointer_post_wheel(-1);
    frame();
    EQUAL(scrolled, 0);
    host_pointer_post_move(100, 200, 480, 272);
    frame();
    host_pointer_post_wheel(-1);
    frame();
    EQUAL(scrolled, 0x400);
}

/* the panel between the two sides of the field: six boxes, 32 pixels each */
static void phases(void)
{
    DdLoc at;
    float middle[3] = { 0.0f, 0.0f, 0.0f }, p[2];
    int i;

    test_case("a click on the phases, which the field sees first");
    for (i = 3; i < 6; i++) {
        open_duel(2);
        CHECK(pixel(middle, p));
        panel[0] = (int)p[0] - 96;
        panel[1] = (int)p[1] - 6;
        panel[2] = 192;
        panel[3] = 12;
        for (at.idx = 0; at.idx < 40; at.idx++)
            frame();
        host_pointer_post_move(panel[0] + 32 * i + 16, panel[1] + 6, 480, 272);
        frame();
        frame();
        CHECK(!dd_mouse_location(&at));
        EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
        press(HOST_POINTER_LEFT);
        frame();
        CHECK(ended == 1 && dd_mode_get() == 1 && dd_phase_wish_take(~0u) == i);
        settle();
        EQUAL(ended, 1);
    }
    test_case("no click on the phases while a lesson locks the duel");
    lesson_lock = 1;
    frame();
    host_pointer_post_move(panel[0] + 32 * 4 + 17, panel[1] + 6, 480, 272);
    frame();
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_NORMAL);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(ended == 1 && dd_phase_wish_take(~0u) == -1);
    lesson_lock = 0;
    settle();
    EQUAL(ended, 1);
    test_case("a click on a card is not one on the phases");
    open_duel(2);
    for (i = 0; i < 40; i++)
        frame();
    at_place(0, 2);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(ended == 0 && dd_mode_get() == 4);
    panel[2] = 0;
}

/* Q4: the action window puts its tab over the card by the same matrices. */
static void window(void)
{
    static const float cameras[4][5] = { { 700, 820, 0.77f, 0.64f, 0.8f }, { 1100, 300, 0.27f, 0.96f, 0.9f }, { 500, 900, 0.9f, 0.436f, 0.8f }, { 900, 900, 0.707f, 0.707f, 1.0f } };
    static MenuWidget widget;
    int c, p, z, seen = 0;
    DdLoc at;

    test_case("Q4 the same place as the action window, with every camera");
    for (c = 0; c < 4; c++) {
        for (p = 0; p < 2; p++) {
            for (z = 0; z < 16; z++) {
                int x, y;

                if (z == 11)
                    continue;
                open_duel(2);
                camera(cameras[c][0], cameras[c][1], cameras[c][2], cameras[c][3], cameras[c][4]);
                for (x = 0; x < 2; x++)                   /* a hand would lie over some places */
                    heads[x][11].next = heads[x][11].prev = &heads[x][11];
                memset(&widget, 0, sizeof(widget));
                widget.def.w = 8;
                dd_cursor_set(p, z, 0, 0);
                dd_act_menu.get = dd_cursor_get;
                dd_act_menu.w = &widget;
                frame();
                func_088215A0();
                x = widget.def.x + widget.def.w / 2;
                y = widget.def.y + 20;
                if (widget.def.x <= 148 || widget.def.x >= 472 || widget.def.y <= 0 || y >= 272)
                    continue;                             /* the window is kept on the screen and does not tell the place */
                dd_cursor_set(p, z == 7 ? 6 : 7, 0, 0);
                host_pointer_post_move(x, y, 480, 272);
                frame();
                CHECK(dd_mouse_location(&at) && at.player == p && at.zone == z);
                seen++;
            }
        }
    }
    CHECK(seen > 60);
}

static void browsing(void)
{
    test_case("looking at the field during a question");
    open_duel(2);
    settle();
    browse_start();
    dd_mode_draw(list);
    at_place(1, 9);
    host_pointer_begin_frame(0, CANCEL, now += 33);
    pad[0] = pad[1] = pad[2] = pad[3] = 0;
    browse_update();
    CHECK(cursor_is(1, 9, 0) && browse_state == 1);
    press(HOST_POINTER_RIGHT);
    pad[1] = host_pointer_begin_frame(0, CANCEL, now += 33);
    browse_update();
    pad[1] = host_pointer_begin_frame(0, CANCEL, now += 33);
    browse_update();
    CHECK(browse_state == 0);
}

void suite(void)
{
    hover();
    hints();
    clicks();
    right_button();
    switched_off();
    wheel();
    phases();
    window();
    browsing();
}
