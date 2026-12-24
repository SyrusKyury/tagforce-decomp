/* The pointer service, P01 to P12 of docs/features/F335/FEATURE.md. The screens of a test are 960 x 544 windows, so a window
   pixel is half a game pixel. */
#include "check.h"
#include "host_pointer.h"

#define CANCEL 0x2000u
#define LEFT HOST_POINTER_LEFT
#define RIGHT HOST_POINTER_RIGHT

static unsigned int ms;

static unsigned int frame(void)
{
    ms += 33;
    return host_pointer_begin_frame(0, CANCEL, ms);
}

static void move(int x, int y)
{
    host_pointer_post_move(x * 2, y * 2, 960, 544);
}

static void click(int button)
{
    host_pointer_post_button(button, 1);
    host_pointer_post_button(button, 0);
}

/* Every test starts with an idle mouse at (100, 100), after any double click has expired. */
static const HostPointer *begin(const char *name)
{
    test_case(name);
    host_pointer_enable(0);
    frame();
    host_pointer_enable(1);
    move(1, 1);
    frame();
    move(100, 100);
    frame();
    frame();
    frame();
    ms += 1000;
    return host_pointer();
}

static int maps_to(int px, int py, int w, int h, int want_x, int want_y)
{
    int x = -7, y = -7;

    return host_pointer_map(px, py, w, h, &x, &y) == 1 && x == want_x && y == want_y;
}

static int outside(int px, int py, int w, int h)
{
    int x = -7, y = -7;

    return host_pointer_map(px, py, w, h, &x, &y) == 0 && x == -7 && y == -7;
}

static void p01_mapping(void)
{
    test_case("P01 mapping");
    CHECK(maps_to(0, 0, 480, 272, 0, 0));
    CHECK(maps_to(479, 271, 480, 272, 479, 271));
    CHECK(maps_to(123, 45, 480, 272, 123, 45));
    CHECK(maps_to(959, 543, 960, 544, 479, 271));
    CHECK(maps_to(246, 90, 960, 544, 123, 45));
    CHECK(maps_to(1920, 1080, 3840, 2160, 240, 136));
    CHECK(maps_to(3839, 2159 - 0, 3840, 2176, 479, 269));
    /* smaller than the game */
    CHECK(maps_to(120, 68, 240, 136, 241, 137));
}

static void p02_bars(void)
{
    int x, y;

    test_case("P02 black bars");
    /* 1280 x 1024: the picture is 1280 x 725 at y = 149 */
    CHECK(outside(640, 148, 1280, 1024));
    CHECK(maps_to(0, 149, 1280, 1024, 0, 0));
    CHECK(maps_to(1279, 149 + 724, 1280, 1024, 479, 271));
    CHECK(outside(640, 149 + 725, 1280, 1024));
    /* 3000 x 272: the picture is 480 x 272 at x = 1260 */
    CHECK(outside(1259, 10, 3000, 272));
    CHECK(maps_to(1260, 10, 3000, 272, 0, 10));
    CHECK(maps_to(1739, 10, 3000, 272, 479, 10));
    CHECK(outside(1740, 10, 3000, 272));
    CHECK(outside(-1, 0, 480, 272));
    CHECK(outside(0, 0, 1, 1));
    CHECK(outside(0, 0, 0, 272));
    CHECK(outside(0, 0, 480, -5));
    /* every pixel of an odd window stays in the game */
    for (y = 0; y < 333; y++) {
        for (x = 0; x < 501; x++) {
            int gx = 0, gy = 0;

            if (host_pointer_map(x, y, 501, 333, &gx, &gy) && (gx < 0 || gx > 479 || gy < 0 || gy > 271)) {
                CHECK(!"out of the game");
                return;
            }
        }
    }
}

static void p03_short_click(void)
{
    const HostPointer *p = begin("P03 short click");

    EQUAL(p->pressed, 0);
    move(30, 40);
    click(LEFT);
    move(200, 200);
    frame();
    EQUAL(p->pressed, LEFT);
    EQUAL(p->released, LEFT);
    EQUAL(p->held, 0);
    /* where the button went down, not where the mouse went after it */
    EQUAL(p->x, 30);
    EQUAL(p->y, 40);
    frame();
    EQUAL(p->pressed, 0);
    EQUAL(p->released, 0);
    EQUAL(p->x, 200);
    EQUAL(p->y, 200);
    /* a click that nobody took is gone */
    EQUAL(host_pointer_take(LEFT), 0);
}

static void p04_repeats(void)
{
    const HostPointer *p = begin("P04 repeats");

    host_pointer_post_button(LEFT, 0);
    frame();
    EQUAL(p->released, 0);
    host_pointer_post_button(LEFT, 1);
    frame();
    EQUAL(p->pressed, LEFT);
    host_pointer_post_button(LEFT, 1);
    frame();
    EQUAL(p->pressed, 0);
    EQUAL(p->held, LEFT);
    host_pointer_post_button(3, 1);
    host_pointer_post_button(HOST_POINTER_WHEEL, 1);
    host_pointer_post_button(0, 1);
    frame();
    EQUAL(p->held, LEFT);
    host_pointer_post_button(LEFT, 0);
    frame();
    EQUAL(p->released, LEFT);
    EQUAL(p->held, 0);
    /* a press on the bars is not for the game, nor is its release */
    host_pointer_post_move(5, 5, 960, 2000);
    click(LEFT);
    frame();
    EQUAL(p->pressed, 0);
    EQUAL(p->released, 0);
    EQUAL(p->inside, 0);
    EQUAL(p->x, 100);
}

static void p05_queue(void)
{
    const HostPointer *p = begin("P05 moves, wheel and a full queue");
    int i, told = shim_messages;

    for (i = 0; i < 1000; i++)
        move(i % 400, 7);
    host_pointer_post_button(LEFT, 1);
    frame();
    EQUAL(p->x, 999 % 400);
    EQUAL(p->pressed, LEFT);
    for (i = 0; i < 1000; i++)
        host_pointer_post_wheel(3);
    frame();
    EQUAL(p->wheel, 8);
    host_pointer_post_wheel(-2);
    host_pointer_post_wheel(1);
    frame();
    EQUAL(p->wheel, -1);
    host_pointer_post_wheel(-2147483647 - 1);
    frame();
    EQUAL(p->wheel, -8);
    host_pointer_post_wheel(2147483647);
    host_pointer_post_wheel(-6);
    frame();
    EQUAL(p->wheel, 2);
    for (i = 0; i < 9; i++)
        host_pointer_post_wheel(-1);
    frame();
    EQUAL(p->wheel, -8);
    frame();
    EQUAL(p->wheel, 0);
    EQUAL(shim_messages, told);

    /* 32 clicks fit */
    host_pointer_post_button(LEFT, 0);
    frame();
    for (i = 0; i < 32; i++)
        click(LEFT);
    frame();
    EQUAL(p->pressed, LEFT);
    EQUAL(shim_messages, told);
    /* and a press that does not fit leaves nothing held */
    host_pointer_post_button(RIGHT, 1);
    for (i = 0; i < 40; i++)
        click(LEFT);
    host_pointer_post_button(LEFT, 1);
    EQUAL((int)frame(), 0);
    EQUAL(p->held, 0);
    EQUAL(p->pressed, 0);
    EQUAL(p->released, 0);
    EQUAL(shim_messages, told + 1);
    host_pointer_post_button(LEFT, 0);
    click(LEFT);
    frame();
    EQUAL(p->pressed, LEFT);
    /* told once */
    for (i = 0; i < 70; i++)
        host_pointer_post_button(LEFT, 1);
    frame();
    EQUAL(shim_messages, told + 1);
}

static void p06_leave(void)
{
    const HostPointer *p = begin("P06 leaving");

    host_pointer_post_button(LEFT, 1);
    frame();
    EQUAL(p->held, LEFT);
    host_pointer_post_leave();
    frame();
    EQUAL(p->held, 0);
    EQUAL(p->released, 0);
    EQUAL(p->inside, 0);
    EQUAL(p->x, 100);
    CHECK(!host_pointer_in(0, 0, 480, 272));
    /* the button comes up somewhere else */
    host_pointer_post_button(LEFT, 0);
    frame();
    EQUAL(p->released, 0);
    /* a whole click before leaving still counts */
    move(50, 50);
    click(LEFT);
    host_pointer_post_leave();
    frame();
    EQUAL(p->pressed, LEFT);
    EQUAL(p->released, LEFT);
    EQUAL(p->x, 50);
}

static void p07_devices(void)
{
    const HostPointer *p = begin("P07 pad, mouse and off");

    EQUAL(p->active, 1);
    host_pointer_begin_frame(0x10, CANCEL, ms);
    EQUAL(p->active, 0);
    CHECK(!host_pointer_in(0, 0, 480, 272));
    /* resting, it stays out of the way */
    frame();
    EQUAL(p->active, 0);
    EQUAL(p->moved, 0);
    move(100, 100);
    frame();
    EQUAL(p->moved, 0);
    EQUAL(p->active, 0);
    move(101, 100);
    frame();
    EQUAL(p->moved, 1);
    EQUAL(p->active, 1);
    /* a click counts without a move, even with a pad button down */
    host_pointer_begin_frame(0x10, CANCEL, ms);
    click(LEFT);
    host_pointer_begin_frame(0x10, CANCEL, ms);
    EQUAL(p->active, 1);
    EQUAL(host_pointer_take(LEFT), 1);

    host_pointer_post_button(LEFT, 1);
    frame();
    host_pointer_enable(0);
    move(10, 10);
    click(RIGHT);
    host_pointer_post_wheel(1);
    EQUAL((int)frame(), 0);
    EQUAL(p->active, 0);
    EQUAL(p->held, 0);
    EQUAL(p->pressed, 0);
    EQUAL(p->released, 0);
    EQUAL(p->wheel, 0);
    /* what happened while it was off does not come back */
    host_pointer_enable(1);
    EQUAL((int)frame(), 0);
    EQUAL(p->active, 0);
    EQUAL(p->moved, 0);
}

static void p08_take(void)
{
    const HostPointer *p = begin("P08 one click, one use");

    click(LEFT);
    host_pointer_post_wheel(2);
    frame();
    EQUAL(host_pointer_take(LEFT | HOST_POINTER_WHEEL), 0);
    EQUAL(host_pointer_take(0), 0);
    EQUAL(host_pointer_take(LEFT), 1);
    EQUAL(host_pointer_take(LEFT), 0);
    EQUAL(host_pointer_advance(), 0);
    EQUAL(host_pointer_take(HOST_POINTER_LEFT_UP), 1);
    EQUAL(host_pointer_take(HOST_POINTER_LEFT_UP), 0);
    EQUAL(p->wheel, 2);
    EQUAL(host_pointer_take(HOST_POINTER_WHEEL), 1);
    EQUAL(host_pointer_take(HOST_POINTER_WHEEL), 0);
    click(HOST_POINTER_MIDDLE);
    frame();
    EQUAL(host_pointer_advance(), 0);
    EQUAL(host_pointer_take(HOST_POINTER_MIDDLE), 1);
    click(LEFT);
    frame();
    EQUAL(host_pointer_advance(), 1);
    EQUAL(host_pointer_advance(), 0);

    begin("P08 double click");
    click(LEFT);
    frame();
    EQUAL(p->twice, 0);
    move(103, 97);
    click(LEFT);
    frame();
    EQUAL(p->twice, 1);
    click(LEFT);
    frame();
    EQUAL(p->twice, 0);
    move(108, 97);
    click(LEFT);
    frame();
    EQUAL(p->twice, 0);
    ms += 401 - 33;
    click(LEFT);
    frame();
    EQUAL(p->twice, 0);
    ms += 400 - 33;
    click(LEFT);
    frame();
    EQUAL(p->twice, 1);
    click(LEFT);
    frame();
    click(HOST_POINTER_MIDDLE);
    frame();
    EQUAL(p->twice, 0);
    /* the clock wraps */
    ms = 0u - 50u;
    click(LEFT);
    frame();
    click(LEFT);
    frame();
    EQUAL(p->twice, 1);
}

static void p09_right_click(void)
{
    const HostPointer *p = begin("P09 right click");

    host_pointer_post_button(RIGHT, 1);
    EQUAL((int)frame(), (int)CANCEL);
    /* it became the button, so it is not a click as well */
    EQUAL(host_pointer_take(RIGHT), 0);
    EQUAL((int)frame(), 0);
    EQUAL(p->held, RIGHT);
    host_pointer_post_button(RIGHT, 0);
    EQUAL((int)frame(), 0);
    /* two clicks in two frames are two presses for the pad */
    click(RIGHT);
    EQUAL((int)frame(), (int)CANCEL);
    click(RIGHT);
    EQUAL((int)frame(), 0);
    EQUAL((int)frame(), (int)CANCEL);
    EQUAL((int)frame(), 0);

    begin("P09 owned");
    host_pointer_own(RIGHT);
    click(RIGHT);
    EQUAL((int)frame(), 0);
    EQUAL(host_pointer_take(RIGHT), 1);
    /* the claim was for one frame */
    click(RIGHT);
    EQUAL((int)frame(), (int)CANCEL);
    frame();
    host_pointer_own(LEFT);
    click(RIGHT);
    EQUAL((int)frame(), (int)CANCEL);
    /* on the bars it does nothing */
    frame();
    host_pointer_post_move(5, 5, 960, 2000);
    click(RIGHT);
    EQUAL((int)frame(), 0);
}

static void p10_areas(void)
{
    begin("P10 areas");
    CHECK(host_pointer_in(100, 100, 1, 1));
    CHECK(!host_pointer_in(99, 100, 1, 1));
    CHECK(!host_pointer_in(100, 99, 1, 1));
    CHECK(!host_pointer_in(101, 100, 5, 5));
    CHECK(!host_pointer_in(100, 101, 5, 5));
    CHECK(!host_pointer_in(100, 100, 0, 5));
    CHECK(!host_pointer_in(100, 100, 5, -1));
    CHECK(host_pointer_in(-20, -20, 2147483647, 2147483647));
    EQUAL(host_pointer_grid(100, 100, 10, 10, 3, 4), 0);
    EQUAL(host_pointer_grid(80, 70, 10, 10, 3, 4), 11);
    EQUAL(host_pointer_grid(90, 91, 10, 10, 3, 4), 1);
    EQUAL(host_pointer_grid(70, 70, 10, 10, 3, 4), -1);
    EQUAL(host_pointer_grid(80, 60, 10, 10, 3, 4), -1);
    EQUAL(host_pointer_grid(101, 100, 10, 10, 3, 4), -1);
    EQUAL(host_pointer_grid(100, 100, 0, 10, 3, 4), -1);
    EQUAL(host_pointer_grid(100, 100, 10, 10, 3, 0), -1);
}

static void p11_hints(void)
{
    begin("P11 hints");
    host_pointer_hint(HOST_HINT_CLICKABLE);
    host_pointer_hint(HOST_HINT_BUSY);
    host_pointer_hint(99);
    host_pointer_hint(-3);
    EQUAL(host_pointer_shown(), HOST_HINT_NORMAL);
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_NORMAL);
    host_pointer_hint(HOST_HINT_REFUSED);
    host_pointer_hint(HOST_HINT_DRAGGING);
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_DRAGGING);
    host_pointer_begin_frame(0x10, CANCEL, ms);
    host_pointer_hint(HOST_HINT_CLICKABLE);
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_HIDDEN);
    move(120, 100);
    frame();
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_NORMAL);
    host_pointer_enable(0);
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_HIDDEN);
    host_pointer_enable(1);
}

static void p12_zones(void)
{
    static const int BAG = HOST_ZONE('b', 'a', 'g'), MAP = HOST_ZONE('m', 'a', 'p');
    int i, x = -7, y = -7, w = -7, h = -7;

    begin("P12 clickable places");
    host_pointer_zone(BAG, 3, 90, 90, 20, 20);
    host_pointer_zone(BAG, 4, 100, 100, 5, 5);
    host_pointer_zone(MAP, 1, 300, 90, 20, 20);
    EQUAL(host_pointer_zone_at(BAG), -1);          /* not drawn yet for the player */
    frame();
    EQUAL(host_pointer_zone_at(BAG), 4);           /* the later one is on top */
    EQUAL(host_pointer_zone_at(MAP), -1);
    CHECK(host_pointer_zone_place(BAG, 3, &x, &y, &w, &h) && x == 90 && y == 90 && w == 20 && h == 20);
    x = -7;
    CHECK(!host_pointer_zone_place(MAP, 3, &x, &y, &w, &h) && x == -7);
    /* two frames without drawing, then they are gone */
    frame();
    frame();
    EQUAL(host_pointer_zone_at(BAG), 4);
    frame();
    EQUAL(host_pointer_zone_at(BAG), -1);
    /* a new frame replaces all of the old one */
    host_pointer_zone(BAG, 3, 90, 90, 20, 20);
    frame();
    host_pointer_zone(MAP, 9, 0, 0, 480, 272);
    frame();
    EQUAL(host_pointer_zone_at(BAG), -1);
    EQUAL(host_pointer_zone_at(MAP), 9);
    /* covered by another screen */
    host_pointer_zone(BAG, 3, 90, 90, 20, 20);
    host_pointer_zone(MAP, 0, 100, 0, 1, 272);
    frame();
    EQUAL(host_pointer_zone_at(BAG), -1);
    EQUAL(host_pointer_zone_at(MAP), 0);
    /* nothing under a pointer that is not in use */
    host_pointer_begin_frame(0x10, CANCEL, ms);
    EQUAL(host_pointer_zone_at(MAP), -1);
    move(101, 101);
    /* wrong values and too many */
    host_pointer_zone(MAP, 1, 0, 0, 1, 1);
    host_pointer_zone(BAG, -1, 90, 90, 20, 20);
    host_pointer_zone(BAG, 5, 90, 90, 0, 20);
    host_pointer_zone(BAG, 6, 90, 90, 20, -4);
    frame();
    EQUAL(host_pointer_zone_at(BAG), -1);
    for (i = 0; i < 300; i++)
        host_pointer_zone(BAG, i, 90, 90, 20, 20);
    frame();
    EQUAL(host_pointer_zone_at(BAG), 255);
    frame();
    frame();
    frame();
}

void suite(void)
{
    p01_mapping();
    p02_bars();
    p03_short_click();
    p04_repeats();
    p05_queue();
    p06_leave();
    p07_devices();
    p08_take();
    p09_right_click();
    p10_areas();
    p11_hints();
    p12_zones();
}
