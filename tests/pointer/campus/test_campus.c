/* The mouse on the campus map: the 14 places, those that the story closes, the rooms of the academy and the ways out. */
#include "check.h"
#include "libfield.h"
#include "host_pointer.h"

#define ACCEPT 0x4000
#define CANCEL 0x2000
#define ACADEMY 4
#define SAVE 0xD

extern unsigned int pad[20];           /* game.c: down, trig, release, rep */
extern int last_sound;
static unsigned int now;

/* where the arrows of the places are drawn, as in f_bmap.c */
static const struct { int x, y; } places[14] = {
    { 122, 91 }, { 127, 148 }, { 206, 166 }, { 275, 177 }, { 211, 87 }, { 90, 130 }, { 32, 155 },
    { 400, 141 }, { 324, 137 }, { 320, 50 }, { 349, 188 }, { 306, 204 }, { 82, 83 }, { 17, 225 }
};

void fbm_update(void);
void fbm_draw(void);

static void frame(void)
{
    pad[2] = pad[3] = 0;
    last_sound = 0;
    pad[0] = pad[1] = host_pointer_begin_frame(0, CANCEL, now += 1000);
    fbm_update();
}

static void point(int place) { host_pointer_post_move(places[place].x + 7, places[place].y - 12, 480, 272); }

static void press(int button)
{
    host_pointer_post_button(button, 1);
    host_pointer_post_button(button, 0);
}

static void open_map(int home, unsigned int blocked)
{
    FieldBm *m = &field_bm;

    host_pointer_post_move(479, 0, 480, 272);
    m->state = 1;
    frame();
    m->loaded = m->active = 1;
    m->arrow[0] = &now;                                   /* game.c knows its size */
    m->cur = m->prev = m->home = home;
    m->move_t = 0.0f;
    m->blocked = blocked;
}

static void settle(void)
{
    int i;

    for (i = 0; i < 30 && field_bm.state == 2; i++)
        frame();
}

static void every_place(void)
{
    static const unsigned int masks[] = { 0, 0x1000, 0x800, 0x1800, 0x0010, 0x0140, 0x3FEF };
    FieldBm *m = &field_bm;
    unsigned int k, home;
    int i;

    for (k = 0; k < sizeof(masks) / sizeof(masks[0]); k++) {
        home = masks[k] & 1 ? ACADEMY : 0;
        for (i = 0; i < 14; i++) {
            test_case("hover");
            open_map(home, masks[k]);
            point(i);
            frame();
            if (masks[k] & 1u << i) {
                CHECK(m->cur == (int)home && m->state == 1);
                frame();
                EQUAL(host_pointer_shown(), HOST_HINT_REFUSED);
                press(HOST_POINTER_LEFT);
                frame();
                CHECK(m->cur == (int)home && m->state == 1 && last_sound == 0x6215);
                continue;
            }
            CHECK(m->cur == i && (m->state == 2 || i == (int)home));
            settle();
            CHECK(m->cur == i && m->state == 1);
            frame();
            EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
            test_case("click");
            open_map(home, masks[k]);
            point(i);
            press(HOST_POINTER_LEFT);
            frame();
            CHECK(m->cur == i && m->prev == i && last_sound == 0x6213);
            EQUAL(m->state, i == SAVE ? 5 : i == ACADEMY ? 3 : 4);
            if (m->state == 4) {
                EQUAL(m->dest, i);
                frame();
                CHECK(!m->active && m->res[0] == 0);
            }
        }
    }
}

static void moving(void)
{
    FieldBm *m = &field_bm;

    test_case("a click while the cursor is on its way");
    open_map(0, 0);
    point(7);
    frame();
    frame();
    EQUAL(m->state, 2);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(m->state == 4 && m->dest == 7);
    open_map(0, 0);
    point(7);
    frame();
    point(8);
    frame();
    settle();
    CHECK(m->cur == 8 && m->state == 1);

    test_case("between two places the nearer one counts");
    open_map(4, 0);
    host_pointer_post_move(111, 79, 480, 272);            /* 18 pixels from place 0, 23 from place 12 */
    frame();
    EQUAL(m->cur, 0);

    test_case("empty places and the pad");
    open_map(0, 0);
    host_pointer_post_move(440, 40, 480, 272);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(m->state == 1 && m->cur == 0);
    /* the pointer rests on a place: the pad goes on from there */
    point(9);
    frame();
    settle();
    pad[0] = pad[1] = 0x40;
    host_pointer_begin_frame(0, CANCEL, now += 1000);
    fbm_update();
    CHECK(m->state == 2 && m->cur != 9);
    settle();
    CHECK(m->state == 1 && m->cur != 9);

    test_case("the right button goes back to the start");
    open_map(3, 0);
    point(10);
    frame();
    settle();
    EQUAL(m->cur, 10);
    press(HOST_POINTER_RIGHT);
    frame();
    frame();
    settle();
    EQUAL(m->cur, 3);

    test_case("other states ignore the mouse");
    open_map(0, 0);
    m->state = 6;
    point(5);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(m->cur == 0 && m->state == 6);
}

/* The list of the rooms is a menu of the game (src/BOOT/menu_widget.c). */
static void rooms(void)
{
    FieldBm *m = &field_bm;
    MenuWidget *w = &m->w;
    int i, x, y;

    test_case("the rooms of the academy");
    open_map(0, 0);
    m->n_people = 1;
    m->people[0] = 2;                                     /* somebody waits in the second room: it is closed */
    point(ACADEMY);
    press(HOST_POINTER_LEFT);
    frame();
    EQUAL(m->state, 3);
    for (i = 0; i < 40 && w->state != 3; i++)
        frame();
    EQUAL(w->state, 3);
    x = w->def.x + 20;
    y = w->def.y + w->def.pad_t;
    host_pointer_post_move(x, y + 25 * 1 + 14, 480, 272);
    press(HOST_POINTER_LEFT);
    frame();
    for (i = 0; i < 40; i++)
        frame();
    EQUAL(m->state, 3);
    host_pointer_post_move(x, y + 25 * 3 + 14, 480, 272);
    frame();
    EQUAL(m->sub, 3);
    press(HOST_POINTER_LEFT);
    for (i = 0; i < 40 && m->state == 3; i++)
        frame();
    CHECK(m->state == 4 && m->dest == 3 + 0xE);
}

void suite(void)
{
    every_place();
    moving();
    rooms();
}
