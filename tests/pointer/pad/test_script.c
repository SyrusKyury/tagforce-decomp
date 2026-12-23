/* The scripted mouse and the movie frames of platform/pc/pointer.c. */
#include "check.h"
#include "host_pointer.h"

#define CANCEL 0x2000u
#define ACCEPT 0x4000u
#define LEFT HOST_POINTER_LEFT
#define RIGHT HOST_POINTER_RIGHT

static unsigned int ms;

static unsigned int frame(void)
{
    ms += 33;
    return host_pointer_begin_frame(0, CANCEL, ms);
}

static void script(void)
{
    const HostPointer *p = host_pointer();
    int told = shim_messages;

    test_case("H03 script");
    host_pointer_script("2:10,20:1,3:30,40:0:2:-3,6:50,60:0x2:3,9:479,271:5");
    EQUAL(shim_messages, told);
    frame();
    EQUAL(p->active, 0);
    /* the real mouse is ignored */
    host_pointer_post_move(200, 200, 480, 272);
    host_pointer_post_button(LEFT, 1);
    host_pointer_post_wheel(1);
    host_pointer_post_leave();
    frame();
    EQUAL(p->active, 0);
    EQUAL(p->inside, 0);
    frame();
    EQUAL(p->pressed, LEFT);
    EQUAL(p->x, 10);
    EQUAL(p->y, 20);
    frame();
    EQUAL(p->released, LEFT);
    EQUAL(p->pressed, 0);
    EQUAL(p->x, 30);
    EQUAL(p->y, 40);
    EQUAL(p->wheel, -3);
    frame();
    EQUAL(p->wheel, 0);
    EQUAL(p->x, 30);
    frame();
    /* three polls are one long press: one cancel */
    EQUAL((int)frame(), (int)CANCEL);
    EQUAL(p->held, RIGHT);
    EQUAL((int)frame(), 0);
    EQUAL((int)frame(), 0);
    EQUAL(p->held, RIGHT);
    frame();
    EQUAL(p->held, LEFT | HOST_POINTER_MIDDLE);
    EQUAL(p->x, 479);
    EQUAL(p->y, 271);
    frame();
    EQUAL(p->held, 0);
}

/* how many entries are refused */
static int refused(const char *text)
{
    int before = shim_messages;

    host_pointer_script(text);
    return shim_messages - before;
}

static void mistakes(void)
{
    static const char *const bad[] = { "x", "1", "1:2", "1:2,3", "1:2,3:", "1:2,3:4x", "1:480,3:1", "1:2,272:1", "1:-1,3:1", "-1:2,3:1",
                                       "1:2,3:8", "1:2,3:1:0", "1:2,3:1:1:", "1:2,3:0x", "99999999999:2,3:1", "1:2,3:1 ", ":::" };
    const HostPointer *p = host_pointer();
    unsigned int i;

    test_case("H03 mistakes");
    for (i = 0; i < sizeof bad / sizeof *bad; i++) {
        if (refused(bad[i]) != 1)
            check_true(0, bad[i], __FILE__, __LINE__);
    }
    EQUAL(refused("1:2,3:1"), 0);
    EQUAL(refused("0x1:2,3:0x1:0x2:-0x1"), 0);
    EQUAL(refused(""), 0);
    EQUAL(refused(0), 0);
    /* the good entries around a bad one stay */
    EQUAL(refused("0:7,8:1,1:9999,3:1,2:11,12:1"), 1);
    frame();
    EQUAL(p->pressed, LEFT);
    EQUAL(p->x, 7);
    frame();
    EQUAL(p->held, 0);
    frame();
    EQUAL(p->pressed, LEFT);
    EQUAL(p->x, 11);
    host_pointer_script(0);
    host_pointer_enable(0);
    frame();
    host_pointer_enable(1);
    /* back to the real mouse */
    host_pointer_post_move(100, 100, 480, 272);
    host_pointer_post_button(LEFT, 1);
    frame();
    EQUAL(p->pressed, LEFT);
    host_pointer_post_button(LEFT, 0);
    frame();
}

static unsigned int movie(void)
{
    ms += 16;
    return host_pointer_movie_frame(ACCEPT, ms);
}

static void movies(void)
{
    const HostPointer *p = host_pointer();

    test_case("movies");
    EQUAL((int)movie(), 0);
    host_pointer_post_button(LEFT, 1);
    EQUAL((int)movie(), (int)ACCEPT);
    EQUAL((int)movie(), (int)ACCEPT);
    host_pointer_post_button(LEFT, 0);
    EQUAL((int)movie(), 0);
    host_pointer_post_button(LEFT, 1);
    host_pointer_post_button(LEFT, 0);
    host_pointer_post_button(RIGHT, 1);
    host_pointer_post_button(RIGHT, 0);
    host_pointer_post_wheel(2);
    EQUAL((int)movie(), (int)ACCEPT);
    /* the screen after the movie does not get its clicks */
    EQUAL(p->wheel, 0);
    EQUAL((int)frame(), 0);
    EQUAL(p->pressed, 0);
    EQUAL(p->released, 0);
    EQUAL(p->wheel, 0);
    host_pointer_post_button(LEFT, 1);
    frame();
    EQUAL(p->twice, 0);
    host_pointer_post_button(LEFT, 0);
    frame();
    host_pointer_enable(0);
    host_pointer_post_button(LEFT, 1);
    EQUAL((int)movie(), 0);
    host_pointer_enable(1);
}

void suite(void)
{
    script();
    mistakes();
    movies();
}
