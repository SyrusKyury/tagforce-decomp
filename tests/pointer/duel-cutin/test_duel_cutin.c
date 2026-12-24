/* The pictures over a duel: the banner at its end waits for the player, and a click has to be enough. */
#include "check.h"
#include "dd_field_ui.h"
#include "host_pointer.h"

#define CANCEL 0x2000

void dd_cutin_init(void);
void dd_cutin_update(void);
void dd_cutin_play(DdCutinDesc *d);
int dd_cutin_looping(void);

/* the animation: a frame number between a first and a last one, of 100 frames */
static int frame_now, from, to, watched, ended;
static int pad[20];
static unsigned int now;

int *dd_pad(void) { return pad; }
int ehf_get_frame_count(void *e) { (void)e; return frame_now; }
int ehf_get_data_ptr(void *e) { (void)e; return 100; }
void ehf_get_size(void *e, int *first, int *last) { (void)e; *first = from; *last = to; }
int ehf_set_frame_alias(void *e, int f) { (void)e; frame_now = f; return 0; }
int ehf_set_anim(void *e, int first, int last) { (void)e; from = first; to = last < 0 ? 100 : last; return 0; }
int sysvar_get_a98(void) { return watched; }
int cfg_get_bits_1_3_4(void) { return 0; }
int dd_scene_flags(int a, int b) { (void)a; (void)b; return 1; }
static void over(int arg) { ended += arg; }

static void frames(int n)
{
    while (n-- > 0) {
        pad[1] = (int)host_pointer_begin_frame(0, CANCEL, now += 33);
        dd_cutin_update();
    }
}

/* the banner of dd_ev_02, or a picture that goes by */
static void play(int waits)
{
    DdCutinDesc d;

    memset(&d, 0, sizeof(d));
    d.ehf = &frame_now;
    d.end = -1;
    d.loop_from = waits ? 0x32 : 0;
    d.loop_to = waits ? 0x46 : 0;
    d.done = over;
    d.done_arg = 1;
    host_pointer_post_leave();
    frames(1);
    dd_cutin_init();
    ended = watched = 0;
    dd_cutin_play(&d);
}

static void press(int button)
{
    host_pointer_post_move(200, 100, 480, 272);
    host_pointer_post_button(button, 1);
    host_pointer_post_button(button, 0);
}

void suite(void)
{
    int button;

    test_case("the banner waits");
    play(1);
    frames(60);
    CHECK(dd_cutin_looping());
    host_pointer_post_move(200, 100, 480, 272);
    frames(500);
    CHECK(dd_cutin_looping() && !ended);
    test_case("a click ends it, and so does the right button");
    for (button = HOST_POINTER_LEFT; button <= HOST_POINTER_RIGHT; button++) {
        play(1);
        frames(60);
        press(button);
        frames(1);
        CHECK(!dd_cutin_looping() && !ended);
        frames(60);
        EQUAL(ended, 1);
    }
    test_case("not before it waits, and the click is left for others");
    play(1);
    frames(10);
    press(HOST_POINTER_LEFT);
    frames(1);
    CHECK(host_pointer_take(HOST_POINTER_LEFT));
    frames(50);
    CHECK(dd_cutin_looping());
    test_case("a picture that goes by does not take clicks");
    play(0);
    frames(10);
    press(HOST_POINTER_LEFT);
    frames(1);
    CHECK(host_pointer_take(HOST_POINTER_LEFT) && !ended);
    test_case("a duel that others watch goes on by itself");
    play(1);
    watched = 1;
    frames(60);
    press(HOST_POINTER_LEFT);
    frames(1);
    CHECK(dd_cutin_looping() && host_pointer_take(HOST_POINTER_LEFT));
    frames(300);
    EQUAL(ended, 1);
}
