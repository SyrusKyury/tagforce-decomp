/* The phase panel, the phase question and the action window with the mouse: the real files over a made-up panel. */
#include "check.h"
#include "dd_field_ui.h"
#include "host_pointer.h"
#include "host_pointer_phase.h"

#define ACCEPT 0x4000
#define CANCEL 0x2000

extern unsigned int pad[24];           /* game.c: down, trig, release, rep */
extern int no_input, sounds, last_sound, answer, answers, ended, mode, engine_mode, busy, turn, phase, card, n_boxes, layout, acted, action;
static unsigned int now;
static unsigned int list[64];
static MenuWidget *w;

void dd_lpp_phase_tick(float dt);
void func_08821D20(unsigned short *text, unsigned int mask);
int func_08825674(void);
int func_08825728(void);
int func_08825764(void);
void func_08825778(void);
void func_08825588(void);
MenuWidget *func_08825818(void);
void *func_088255E8(void *dl);
void func_08820F88(void *src);

static unsigned short text[] = { 'q', 0 };

/* menu.c: a window that is open at once, with a line of text of 24 pixels */
int menu_add_item(Menu *m, MenuItemDef *def)
{
    static MenuItem item;

    memset(&item, 0, sizeof(item));
    item.def = def;
    m->items[0] = &item;
    return 1;
}

int menu_cursor_y(Menu *m, MenuItemDef *def)
{
    (void)m;
    return def->y + def->pad_t + 5 + (def->text != 0 ? 24 : 0);
}

int menu_item_is_open(Menu *m, MenuItemDef *def)
{
    (void)m;
    (void)def;
    return 1;
}

/* What the panel of each layout shows. The six phases stand at x = 170 + 40 * i, 32 wide.
   0: a dark and a lit picture of each; 1: a lit picture over a fixed panel; 2: from top to bottom, dark and lit;
   3: only the name of the phase, always at one place; 4: a frame is missing; 5: the animation covers the screen; 6: nothing;
   7: names that lie half over each other */
int ehf_frame_box(void *ehf, int frame, int base, int box[4])
{
    static const int start[6] = { 0x12, 0x36, 0x5A, 0x7E, 0xA2, 0xC6 };
    int i, a = -1, b = -1, x0, x1;

    (void)ehf;
    n_boxes++;
    for (i = 0; i < 6; i++) {
        if (frame >= start[i] && frame <= start[i] + 0x1F)
            a = i;
        if (base >= start[i] && base <= start[i] + 0x1F)
            b = i;
    }
    CHECK(a >= 0 && (base == -1 || b >= 0) && a != b);
    if (layout == 6)
        return 0;
    if (base < 0) {
        box[0] = layout == 5 ? 0 : 160;
        box[1] = layout == 5 ? 0 : layout == 2 ? 60 : 120;
        box[2] = layout == 5 ? 480 : layout == 2 ? 40 : 260;
        box[3] = layout == 5 ? 272 : layout == 2 ? 64 : 24;
        return 1;
    }
    if (layout == 4 && a == 5)
        return 0;
    if (layout == 3)
        a = b = 2;
    if (layout == 1)
        b = a;
    x0 = a < b ? a : b;
    x1 = a < b ? b : a;
    if (layout == 2) {
        box[0] = 160;
        box[1] = 62 + 10 * x0;
        box[2] = 40;
        box[3] = 10 * (x1 - x0) + 8;
    } else {
        int step = layout == 7 ? 8 : 40;

        box[0] = 170 + step * x0;
        box[1] = 122;
        box[2] = step * (x1 - x0) + 32;
        box[3] = 20;
    }
    return 1;
}

static void frame(void)
{
    unsigned int from_mouse;

    if (mode == 4 && func_08825728())
        func_088255E8(list);
    from_mouse = host_pointer_begin_frame(0, CANCEL, now += 33);
    memset(pad, 0, sizeof(pad));
    pad[4] = pad[5] = 0x80;
    pad[0] = pad[1] = from_mouse;
    sounds = 0;
    if (mode == 4 && func_08825674()) {
        func_08825778();
        func_08825588();
        mode = 1;
    }
    dd_lpp_phase_tick(1.0f / 60);
}

static void frames(int n)
{
    while (n-- > 0)
        frame();
}

static void click(int x, int y)
{
    host_pointer_post_move(x, y, 480, 272);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    frame();
}

static void open_duel(int how, int in_phase, int in_mode)
{
    static int panel[8][4];            /* another animation for each duel */
    static int duels;

    extern void *phase_panel;

    phase_panel = panel[duels++ & 7];
    layout = how;
    phase = in_phase;
    engine_mode = in_mode;
    mode = 1;
    no_input = busy = turn = card = ended = answers = 0;
    answer = -1;
    n_boxes = 0;
    w = func_08825818();
    host_pointer_post_leave();
    dd_phase_wish_take(0);
    frames(40);
}

#define X(p) (170 + 40 * (p) + 16)

static void panel(void)
{
    static const int kinds[] = { 0, 1 };
    int k, p;

    test_case("one click on a phase, with both kinds of panels");
    for (k = 0; k < 2; k++) {
        for (p = 0; p < 6; p++) {
            open_duel(kinds[k], 2, 2);
            EQUAL(n_boxes, 31);
            click(X(p), 130);
            CHECK(ended == 1 && last_sound == 0x6213);
            func_08821D20(text, 1 << 2 | 1 << 3 | 1 << 5);
            if (p == 3 || p == 5) {
                CHECK(answers == 1 && answer == p && mode == 1);
            } else {
                CHECK(answers == 0 && mode == 4);          /* the engine does not offer it: the window */
            }
            frames(3);
            EQUAL(ended, 1);
        }
    }
    test_case("the places are as wide as the pictures");
    for (k = 0; k < 2; k++) {
        open_duel(kinds[k], 2, 2);
        click(170 + 40 * 5, 130);
        EQUAL(dd_phase_wish_take(~0u), 5);
        open_duel(kinds[k], 2, 2);
        click(170 + 40 * 5 + 31, 130);
        EQUAL(dd_phase_wish_take(~0u), 5);
        open_duel(kinds[k], 2, 2);
        click(170 + 40 * 3 + 35, 130);                    /* between two phases: the question */
        CHECK(ended == 1 && dd_phase_wish_take(~0u) == -1);
        open_duel(kinds[k], 2, 2);
        click(170 + 40 * 3 + 31, 130);
        EQUAL(dd_phase_wish_take(~0u), 3);
        open_duel(kinds[k], 2, 2);
        click(400, 200);
        EQUAL(ended, 0);
    }
    test_case("the ends do not reach over their neighbour");
    open_duel(0, -1, 2);
    click(X(1), 130);
    EQUAL(dd_phase_wish_take(~0u), 1);
    open_duel(0, -1, 2);
    click(X(0), 130);
    EQUAL(dd_phase_wish_take(~0u), 0);
    test_case("from top to bottom");
    open_duel(2, 2, 2);
    click(180, 62 + 50 + 4);
    EQUAL(dd_phase_wish_take(~0u), 5);
    open_duel(2, 2, 2);
    click(180, 62 + 30 + 4);
    EQUAL(dd_phase_wish_take(~0u), 3);
    test_case("an animation that does not tell the places: six equal parts of the panel");
    for (k = 0; k < 3; k++) {
        static const int kinds_without[] = { 3, 4, 7 };

        for (p = 3; p < 6; p++) {
            open_duel(kinds_without[k], 2, 2);
            click(160 + 260 * p / 6 + 2, 130);
            CHECK(ended == 1 && dd_phase_wish_take(~0u) == p);
            open_duel(kinds_without[k], 2, 2);
            click(160 + 260 * (p + 1) / 6 - 2, 130);
            EQUAL(dd_phase_wish_take(~0u), p);
        }
    }
    test_case("something large is in the animation too");
    open_duel(5, 2, 2);
    click(X(5), 130);
    CHECK(ended == 1 && dd_phase_wish_take(~0u) == 5);
    open_duel(5, 2, 2);
    click(X(5), 200);
    EQUAL(ended, 0);
    test_case("nothing to see");
    open_duel(6, 2, 2);
    click(X(5), 130);
    EQUAL(ended, 0);
    test_case("the end of the battle");
    open_duel(0, 3, 3);
    click(X(4), 130);
    func_08821D20(text, 8 | 0x10 | 0x20);
    CHECK(answer == 4);
}

static void wishes(void)
{
    test_case("a wish that is not asked for in time");
    open_duel(0, 2, 2);
    click(X(5), 130);
    engine_mode = 0;
    frames(89);
    EQUAL(dd_phase_wish_take(1 << 5), 5);
    EQUAL(dd_phase_wish_take(1 << 5), -1);                /* once */
    open_duel(0, 2, 2);
    click(X(5), 130);
    engine_mode = 0;
    frames(95);
    EQUAL(dd_phase_wish_take(1 << 5), -1);
    test_case("another question comes first");
    open_duel(0, 2, 2);
    click(X(5), 130);
    mode = 2;
    dd_lpp_phase_tick(0);
    mode = 1;
    frame();
    EQUAL(dd_phase_wish_take(1 << 5), -1);
    test_case("the phase or the player changed");
    open_duel(0, 2, 2);
    click(X(5), 130);
    phase = 3;
    EQUAL(dd_phase_wish_take(1 << 5), -1);
    open_duel(0, 2, 2);
    click(X(5), 130);
    phase = 3;
    frame();
    phase = 2;
    EQUAL(dd_phase_wish_take(1 << 5), -1);
    open_duel(0, 2, 2);
    click(X(5), 130);
    turn = 1;
    frame();
    turn = 0;
    EQUAL(dd_phase_wish_take(1 << 5), -1);
}

static void not_now(void)
{
    test_case("a card on the panel wins");
    open_duel(0, 2, 2);
    card = 1;
    click(X(3), 130);
    EQUAL(ended, 0);
    test_case("only when the player may act in a phase");
    open_duel(0, 2, 5);                                   /* the engine waits for a target */
    click(X(3), 130);
    EQUAL(ended, 0);
    open_duel(0, 2, 2);
    busy = 1;
    click(X(3), 130);
    EQUAL(ended, 0);
    open_duel(0, 2, 2);
    turn = 1;
    click(X(3), 130);
    EQUAL(ended, 0);
    open_duel(0, 2, 2);
    no_input = 1;
    click(X(3), 130);
    EQUAL(ended, 0);
    open_duel(0, 2, 2);
    mode = 5;
    click(X(3), 130);
    EQUAL(ended, 0);
    test_case("not with the click that closed a window");
    open_duel(0, 2, 2);
    mode = 5;
    frame();
    mode = 1;
    click(X(3), 130);
    EQUAL(ended, 0);
    click(X(3), 130);
    EQUAL(ended, 1);
    test_case("the pointer");
    open_duel(0, 2, 2);
    host_pointer_post_move(X(3), 130, 480, 272);
    frames(2);
    CHECK(host_pointer_shown() == HOST_HINT_CLICKABLE && ended == 0);
    host_pointer_post_move(400, 200, 480, 272);
    frames(2);
    EQUAL(host_pointer_shown(), HOST_HINT_NORMAL);
}

static void question(void)
{
    int x, y;

    test_case("the question itself");
    open_duel(0, 2, 2);
    func_08821D20(text, 1 << 2 | 1 << 3 | 1 << 5);
    frames(3);
    CHECK(func_08825764());
    x = w->def.x + w->def.pad_l + 4 + 5;
    y = w->def.y + w->def.pad_t + 5 + 24 + 15;
    host_pointer_post_move(x + 40 * 5 + 10, y, 480, 272);
    frame();
    EQUAL(w->cursor, 5);
    click(x + 40 * 4 + 10, y);                            /* not offered */
    frames(20);
    EQUAL(answers, 0);
    click(x + 40 * 3 + 10, y);
    frames(20);
    CHECK(answers == 1 && answer == 3);
    test_case("the right button stays in the phase");
    open_duel(0, 2, 2);
    func_08821D20(text, 1 << 2 | 1 << 3 | 1 << 5);
    frames(3);
    click(x + 40 * 5 + 10, 5);
    host_pointer_post_button(HOST_POINTER_RIGHT, 1);
    host_pointer_post_button(HOST_POINTER_RIGHT, 0);
    frames(20);
    CHECK(answers == 0 && mode == 1);                    /* the engine keeps the phase without an answer */
}

static void place(DdLoc *out)
{
    memset(out, 0, sizeof(*out));
    out->zone = 2;
}

static void action_window(void)
{
    struct { void (*get)(DdLoc *out); } src;

    test_case("the actions of a card");
    src.get = place;
    open_duel(0, 2, 2);
    acted = 0;
    func_08820F88(&src);
    mode = 4;
    frames(3);
    CHECK(func_08825764());
    click(w->def.x + 20, w->def.y + w->def.pad_t + 5 + 15 + 7);
    frames(20);
    CHECK(acted == 1 && action == 3 && mode == 1);
    test_case("a click beside them closes the window");
    open_duel(0, 2, 2);
    acted = 0;
    func_08820F88(&src);
    mode = 4;
    frames(3);
    click(w->def.x - 5, w->def.y + 10);
    CHECK(last_sound == 0x6214);
    frames(10);
    CHECK(acted == 0 && mode == 1 && w->pad == 0 && ended == 0);
    test_case("a click on the edge does not");
    func_08820F88(&src);
    mode = 4;
    frames(3);
    click(w->def.x + 1, w->def.y + 1);
    frames(10);
    CHECK(acted == 0 && mode == 4);
}

void suite(void)
{
    panel();
    wishes();
    not_now();
    question();
    action_window();
}
