/* A lesson of the duel tutorial with the mouse: its script, windows and filter, and the field of the duel, in the order of the game's frame. */
#include "check.h"
#include "dd_field_ui.h"
int memcmp(const void *a, const void *b, unsigned int n);
#include "host_pointer.h"
#include "host_pointer_duel.h"
#include "host_pointer_field_duel.h"

#define ACCEPT 0x4000
#define CANCEL 0x2000

extern unsigned int pad[20];
extern int last_sound, sounds, flags, answers, engine_mode, no_actions, ended, popups, tag, hidden, removed, panel[4], answer, engine_act, fades;
extern float matrices[3][16];
extern unsigned short script[];
extern int dd_no_input, tut_act_kind;
extern int tut_act_saved[4];
static unsigned int now, list[64];
static DdCobj cards[64];
static int used;

/* the lesson, as game.c sees it: its header and that of the field name the same functions differently */
MenuWidget *quit_box(void), *lesson_box(void);
int quitting(void), windows_shown(void), window_slot(void);
void lesson_clear(void);
int tut_get_lock(void), tut_get_state(void), tut_window_busy(int slot);
void tut_set_lock(int on), tut_windows_init(void);

void message(int id, const char *text);
void dd_mode_init(void);
void dd_mode_set(int m);
int dd_mode_get(void);
unsigned int *dd_mode_draw(unsigned int *l);
void dd_mode_update(void);
void dd_cursor_init(void);
void dd_cursor_set(int player, int zone, int idx, int save);
void dd_cursor_get(DdLoc *out);
void dd_cursor_lock(int on);
void dd_slot_xform(DdXyzw *pos, DdXyzw *rot, DdPos at);
void dd_act_set_filter(int (*f)(int, int, int, int));
void dd_input_set(int on);
void dd_lpp_phase_tick(float dt);
void mat4_mul(float *r, float *a, float *b);
void tut_script_load(int lesson);
void tut_frame(void);
int tut_action_filter(int player, int zone, int index, int kind);
int tut_is_finished(void);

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

static int help_open;
int dd_api_menu_state58(void) { return help_open || dd_mode_get() == 5 || dd_mode_get() == 8; }
void dd_api_set_de9c(int off) { dd_input_set(!off); }
void dd_api_view_locs(DdLoc *a, DdLoc *b) { memset(a, 0, sizeof(*a)); memset(b, 0, sizeof(*b)); }

/* ---- a lesson ---- */

static void frame(void)
{
    dd_mode_draw(list);
    pad[2] = pad[3] = 0;
    pad[4] = pad[5] = 0x80;
    sounds = last_sound = 0;
    pad[0] = pad[1] = host_pointer_begin_frame(0, CANCEL, now += 33);
    if (!tut_get_lock())                                  /* the order of libduel_mgr */
        dd_mode_update();
    tut_frame();
    dd_lpp_phase_tick(1.0f / 60);
}

static void pad_frame(unsigned int button)
{
    dd_mode_draw(list);
    pad[2] = pad[3] = 0;
    pad[4] = pad[5] = 0x80;
    pad[0] = pad[1] = host_pointer_begin_frame(0, CANCEL, now += 33) | button;
    if (!tut_get_lock())
        dd_mode_update();
    tut_frame();
    dd_lpp_phase_tick(1.0f / 60);
}

static void frames(int n)
{
    while (n-- > 0)
        frame();
}

static void step(int cmd, int a, int b, int c)
{
    unsigned short *s = script + 1 + 4 * script[0]++;

    s[0] = cmd;
    s[1] = a;
    s[2] = b;
    s[3] = c;
}

static void lesson(void)
{
    int p, z, i;

    host_pointer_post_leave();
    used = 0;
    memset(cards, 0, sizeof(cards));
    for (p = 0; p < 2; p++) {
        for (z = 0; z < 16; z++)
            heads[p][z].next = heads[p][z].prev = &heads[p][z];
    }
    for (i = 0; i < 5; i++)
        card(0, 11, i, -130.0f + 65.0f * i, 200.0f, 440.0f);
    card(0, 2, 0, 0, 0, 0);
    camera(700.0f, 820.0f, 0.77f, 0.64f, 0.8f);
    dd_mode_init();
    dd_mode_set(1);
    dd_cursor_init();
    dd_cursor_lock(0);
    dd_input_set(0);
    flags = 7;
    answers = 1;
    engine_mode = 2;
    no_actions = ended = popups = tag = hidden = fades = 0;
    removed = 2;
    n_chosen = 0;
    panel[2] = 0;
    answer = -1;
    message(1, "ten letters more and");
    message(2, "which\nfirst\nsecond\nthird\nfourth");
    message(3, "a board");
    message(7, "quit");
    dd_act_set_filter(tut_action_filter);
    lesson_clear();
    memset(tut_act_saved, 0, 16);
    tut_act_kind = 0;
    tut_script_load(1);
    tut_windows_init();
    tut_set_lock(1);
}

static void click(int button)
{
    press(button);
    frame();
}

/* The middle of a button of the box that asks to quit: 2 yes, 3 no. */
static void quit_button(int button)
{
    MenuItemDef *d = &quit_box()->def;

    host_pointer_post_move(d->x + d->w / 2 + (button == 2 ? -0x46 : 10) + 30, menu_cursor_y(&quit_box()->menu, d) + 1 + 10 + 12, 480, 272);
}

static void windows(void)
{
    int i;

    test_case("the talk: a click anywhere writes the text, the next one goes on");
    script[0] = 0;
    step(0x67, 0, 200, 1);
    step(0x67, 5, 3, 1);
    lesson();
    frames(30);
    CHECK(tut_get_state() == 1 && tut_window_busy(3));
    host_pointer_post_move(30, 30, 480, 272);
    for (i = 0; i < 12 && tut_window_busy(3); i++) {
        click(HOST_POINTER_LEFT);
        frame();
    }
    CHECK(i > 0 && i < 12);
    test_case("the board: a click anywhere, once it is open");
    frames(3);
    CHECK(tut_get_state() == 1 && tut_window_busy(8) && window_slot() == 8);
    frames(60);
    CHECK(tut_window_busy(8));                            /* it waits */
    click(HOST_POINTER_LEFT);
    frames(12);
    CHECK(tut_window_busy(8) == 0);
    test_case("the board: a click while it opens is not for it");
    script[0] = 0;
    step(0x67, 5, 3, 1);
    lesson();
    host_pointer_post_move(30, 30, 480, 272);
    frame();
    CHECK(window_slot() == 8 && lesson_box()->state != 3);
    click(HOST_POINTER_LEFT);
    frames(30);
    CHECK(tut_window_busy(8));
    click(HOST_POINTER_LEFT);
    frames(12);
    CHECK(tut_window_busy(8) == 0);
    test_case("the end");
    frames(6);
    CHECK(tut_is_finished() && fades == 1 && ended == 0 && n_chosen == 0);

    test_case("the question: hovering selects, a click answers");
    script[0] = 0;
    step(0x67, 7, 2, 0);
    step(0x67, 5, 3, 1);
    for (i = 0; i < 4; i++) {
        lesson();
        frames(10);
        CHECK(window_slot() == 6 && tut_window_busy(6));
        host_pointer_post_move(0x4F + 60, 0x20 + 0x1C + 1 + 16 * i + 8, 480, 272);
        frame();
        CHECK(lesson_box()->cursor == i && tut_window_busy(6) && answer == -1);
        click(HOST_POINTER_LEFT);
        frames(30);
        CHECK(answer == i + 1);
        CHECK(window_slot() == 8);
        CHECK(tut_window_busy(8));                        /* and the board that follows is not closed by the same click */
    }
    test_case("the question: a click beside the answers, or a right one, is no answer");
    lesson();
    frames(10);
    host_pointer_post_move(20, 200, 480, 272);
    click(HOST_POINTER_LEFT);
    frames(30);
    CHECK(answer == -1 && tut_window_busy(6));
}

static void quit(void)
{
    test_case("the right button asks to quit, and is the answer no");
    script[0] = 0;
    step(0x67, 0, 200, 1);
    step(0x67, 5, 3, 1);
    lesson();
    frames(30);
    host_pointer_post_move(30, 30, 480, 272);
    frame();
    click(HOST_POINTER_RIGHT);
    CHECK(quitting());
    frames(10);
    CHECK(quitting() && quit_box()->button == 3);
    click(HOST_POINTER_LEFT);                             /* beside the buttons: neither an answer nor a click for the text behind */
    frames(10);
    CHECK(quitting() && tut_window_busy(3));
    click(HOST_POINTER_RIGHT);
    frames(30);
    CHECK(!quitting() && tut_get_state() == 1 && tut_get_lock() == 1 && fades == 0);
    test_case("not while the help or a card is open, nor while the duel goes on by itself");
    help_open = 1;
    click(HOST_POINTER_RIGHT);
    help_open = 0;
    frames(2);
    CHECK(!quitting());
    script[0] = 0;
    step(0x67, 29, 1, 0);
    lesson();
    host_pointer_post_move(30, 30, 480, 272);
    frames(8);
    EQUAL(tut_get_state(), 5);
    click(HOST_POINTER_RIGHT);
    frames(2);
    CHECK(!quitting() && popups == 0);
    test_case("the buttons of that box");
    script[0] = 0;
    step(0x67, 0, 200, 1);
    lesson();
    frames(30);
    host_pointer_post_move(30, 30, 480, 272);
    frame();
    click(HOST_POINTER_RIGHT);
    frames(10);
    quit_button(3);
    frame();
    click(HOST_POINTER_LEFT);
    frames(30);
    CHECK(!quitting() && tut_get_state() == 1 && tut_window_busy(3));
    click(HOST_POINTER_RIGHT);
    frames(10);
    quit_button(2);
    frame();
    EQUAL(quit_box()->button, 2);
    click(HOST_POINTER_LEFT);
    frames(30);
    CHECK(tut_is_finished() && fades == 1);
}

static void look(void)
{
    test_case("the middle button shows the duel while it is held");
    script[0] = 0;
    step(0x67, 0, 200, 1);
    lesson();
    frames(30);
    host_pointer_post_move(30, 30, 480, 272);
    frame();
    CHECK(windows_shown());
    host_pointer_post_button(HOST_POINTER_MIDDLE, 1);
    frames(3);
    CHECK(!windows_shown());
    host_pointer_post_button(HOST_POINTER_MIDDLE, 0);
    frames(3);
    CHECK(windows_shown() && tut_get_state() == 1);
}

/* ---- the filter: the same with the pad and with the mouse ---- */

typedef struct Result {
    int n, act, place, wanted, lock, state, mode, saved[4];
} Result;

static void act(int kind, int arg, int zone, int idx, int mouse, Result *r)
{
    script[0] = 0;
    step(0x67, 14, kind, arg);
    lesson();
    frames(8);
    if (mouse) {
        if (zone == 11)
            at_world(-130.0f + 65.0f * idx, 200.0f, 440.0f);
        else
            at_place(0, zone);
        frame();
        press(HOST_POINTER_LEFT);
        pad_frame(0);
    } else {
        dd_cursor_set(0, zone, idx, 0);
        pad_frame(0);
        pad_frame(ACCEPT);
    }
    pad_frame(0);
    memset(r, 0, sizeof(*r));
    r->n = n_chosen;
    r->act = action;
    memcpy(&r->place, &chosen, sizeof(chosen));
    r->wanted = tut_act_kind;
    r->lock = tut_get_lock();
    r->state = tut_get_state();
    r->mode = dd_mode_get();
    memcpy(r->saved, tut_act_saved, sizeof(r->saved));
}

static void filter(void)
{
    static const int zones[3] = { 11, 11, 2 };
    Result with_pad, with_mouse;
    int kind, i, passed = 0, refused = 0, menus = 0;

    test_case("what a lesson asks for: a click does what the button does, no more and no less");
    for (kind = 1; kind <= 22; kind++) {
        for (engine_act = 0; engine_act < 13; engine_act++) {
            for (i = 0; i < 3; i++) {
                act(kind, i == 1 ? 1111 : 0, zones[i], i % 2, 0, &with_pad);
                act(kind, i == 1 ? 1111 : 0, zones[i], i % 2, 1, &with_mouse);
                CHECK(memcmp(&with_pad, &with_mouse, sizeof(with_pad)) == 0);
                passed += with_mouse.n > 0;
                refused += with_mouse.n == 0 && with_mouse.saved[3] != 0;
                menus += with_mouse.mode == 4;
            }
        }
    }
    CHECK(passed > 0);
    CHECK(refused > 0);
    test_case("the right button is the duel's while the player acts");
    script[0] = 0;
    step(0x67, 14, 16, 0);
    lesson();
    frames(8);
    at_place(0, 2);
    frame();
    click(HOST_POINTER_RIGHT);
    CHECK(popups == 1 && !quitting() && ended == 0);
    test_case("no clicks on the field while the lesson explains");
    engine_act = 11;
    script[0] = 0;
    step(0x67, 5, 3, 1);
    lesson();
    frames(8);
    at_place(0, 2);
    frame();
    click(HOST_POINTER_LEFT);
    CHECK(n_chosen == 0 && dd_mode_get() == 1);
}

void suite(void)
{
    windows();
    quit();
    look();
    filter();
}
