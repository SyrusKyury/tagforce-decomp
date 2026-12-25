/* The options and the help of a duel with the mouse: the real files, over the real list widget. */
#include "check.h"
#include "dd_duelui.h"
#include "host_pointer.h"

#define CANCEL 0x2000
#define OPT HOST_ZONE('o', 'p', 't')
#define GUIDE HOST_ZONE('h', 'g', 'd')
#define PART(row, part) (32 + (row) * 32 + (part))

typedef struct OptValues {
    unsigned char auto_on : 1, speed : 2, mode : 2, flag0 : 1, flag3 : 1, flag2 : 1;
    unsigned char bgm, se, voice;
} OptValues;
extern struct { int full, cursor; OptValues cur, saved; } *options;    /* the start of Options in dd_duel_options.c */
typedef struct { const unsigned short first, last; } Range;
extern struct { int category; void *heap, *frame_gim, *parts_gim, *texts, *pack; int state, focus, cat_cursor, idx_cursor; } help_scene;
extern struct { int state; void *heap, *frame_gim, *parts_gim, *texts, *pack; DdList list; } help_win, help_index;
extern unsigned int pad[24];           /* game.c */
extern int sound, sounds, language, volume[3], written, text_lines;

void opt_init(void *heap, void *pack, int full);
int opt_update(void);
void *opt_draw(void *list);
void hscene_init(int category, void *heap, void *frame_gim, void *texts, void *pack);
int hscene_update(void);
void *hscene_draw(void *dl);
int hidx_cursor(void);
int help_cursor(void);

static unsigned int now;
static unsigned int list[64];

static void press(int button)
{
    host_pointer_post_button(button, 1);
    host_pointer_post_button(button, 0);
}

static void move(int x, int y)
{
    host_pointer_post_move(x, y, 480, 272);
}

static void to(int screen, int id)
{
    int x, y, w, h;

    CHECK(host_pointer_zone_place(screen, id, &x, &y, &w, &h));
    move(x + w / 2, y + h / 2);
}

static void input(void)
{
    unsigned int from_mouse = host_pointer_begin_frame(0, CANCEL, now += 1000);

    memset(pad, 0, sizeof(pad));
    pad[4] = pad[5] = 0x80;
    pad[0] = pad[1] = pad[3] = from_mouse;
    sounds = 0;
}

/* ---- options ---- */

static int option_frame(void)
{
    opt_draw(list);
    input();
    return opt_update();
}

static int option_click(int id)
{
    to(OPT, id);
    option_frame();
    press(HOST_POINTER_LEFT);
    return option_frame();
}

static void option_rows(void)
{
    static const int on_off[4] = { 0, 6, 7, 8 };
    int row, i, x, y, w, h;

    for (language = 0; language < 2; language++) {
        test_case(language ? "options" : "options in Japanese");
        host_pointer_post_leave();
        opt_init(0, list, 0);
        option_frame();
        for (row = 0; row <= 8; row++) {
            if (language && row == 2) {
                CHECK(!host_pointer_zone_place(OPT, 2, &x, &y, &w, &h));
                continue;
            }
            options->cursor = row == 0;
            to(OPT, row);
            EQUAL(option_frame(), 1);
            CHECK(options->cursor == row && sounds == 1);
            option_frame();
            EQUAL(sounds, 0);
        }
        to(OPT, 6);                                       /* the pad goes on from a resting pointer */
        option_frame();
        options->cursor = 0;
        option_frame();
        EQUAL(options->cursor, 0);
        option_click(6);                                  /* the row itself changes nothing */
        EQUAL(options->cur.flag0, 0);
        for (i = 0; i < 4; i++) {
            option_click(PART(on_off[i], 0));
            EQUAL(options->cursor, on_off[i]);
        }
        CHECK(options->cur.auto_on && options->cur.flag0 && options->cur.flag2 && options->cur.flag3);
        option_click(PART(7, 1));
        CHECK(options->cur.flag0 && !options->cur.flag2);
        option_click(PART(1, 1));
        EQUAL(options->cur.speed, 2);
        option_click(PART(5, 0));
        EQUAL(options->cur.mode, 0);
        for (i = language; i < 3; i++) {
            static const int channel[3] = { 2, 0, 1 };
            unsigned char *v = &options->cur.bgm + i;

            option_click(PART(2 + i, 2 + 15));
            CHECK(*v == 15 && volume[channel[i]] == 15);
            host_pointer_post_button(HOST_POINTER_LEFT, 1);
            option_frame();
            to(OPT, PART(2 + i, 2 + 0));
            option_frame();
            CHECK(*v == 0 && volume[channel[i]] == 0);
            to(OPT, PART(2 + i, 2 + 4));
            option_frame();
            EQUAL(*v, 4);
            host_pointer_post_button(HOST_POINTER_LEFT, 0);
            to(OPT, PART(2 + i, 2 + 9));
            option_frame();
            EQUAL(*v, 4);
            host_pointer_post_wheel(1);
            option_frame();
            EQUAL(*v, 5);
        }
        move(20, 20);
        press(HOST_POINTER_LEFT);
        EQUAL(option_frame(), 1);
        test_case("options: the right button keeps them");
        written = 0;
        press(HOST_POINTER_RIGHT);
        EQUAL(option_frame(), 2);
        CHECK(sound == 0x6213 && written == 101 && options->cur.speed == 2);
    }
    language = 1;
    test_case("options in a duel: some rows are not there");
    opt_init(0, list, 1);
    host_pointer_post_leave();
    for (i = 0; i < 4; i++)
        option_frame();
    CHECK(!host_pointer_zone_place(OPT, 0, &x, &y, &w, &h) && !host_pointer_zone_place(OPT, 1, &x, &y, &w, &h));
    option_click(PART(5, 1));
    EQUAL(options->cur.mode, 1);                          /* the place: from the first to the second (include/host_speed.h) */
}

/* ---- help ---- */

static int help_frame(void)
{
    hscene_draw(list);
    input();
    return hscene_update();
}

static void help_frames(int n)
{
    while (n-- > 0)
        help_frame();
}

static void help_open_at(int lines)
{
    text_lines = lines;
    host_pointer_post_leave();
    hscene_init(1, list, list, list, list);               /* category 1: entries 31 to 58 */
    help_frames(4);
    CHECK(help_scene.state == 1 && help_scene.focus == 1);
}

static void help_page(void)
{
    int i;
    extern struct { char before[0xD8]; int scroll, text_h, image_w, image_h, total_h; } help_text;

    test_case("help: a click selects an entry, the way over them does not");
    help_open_at(40);
    move(60, 32 + 20 * 3 + 5);
    help_frame();
    CHECK(hidx_cursor() == 0 && sounds == 0);
    help_frame();
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    press(HOST_POINTER_LEFT);
    help_frame();
    CHECK(hidx_cursor() == 3 && help_scene.idx_cursor == 3 && sound == 0x6212);
    move(60, 32 + 20 * 5 + 5);
    help_frame();
    EQUAL(hidx_cursor(), 3);
    move(62, 32 + 20 * 5 + 5);
    host_pointer_post_wheel(-1);
    help_frame();
    CHECK(hidx_cursor() == 4 && sounds == 1 && help_text.scroll == 0 && host_pointer()->wheel == 0);
    host_pointer_post_wheel(8);
    help_frame();
    EQUAL(hidx_cursor(), 0);
    host_pointer_post_wheel(-1);
    help_frame();
    EQUAL(hidx_cursor(), 1);
    host_pointer_post_wheel(1);
    help_frame();
    host_pointer_post_wheel(1);
    help_frame();
    CHECK(hidx_cursor() == 0 && sounds == 0);
    for (i = 0; i < 4; i++) {
        host_pointer_post_wheel(-8);
        help_frame();
    }
    EQUAL(hidx_cursor(), 27);
    help_index.list.cursor = 4;
    pad[0] = 0;
    test_case("help: a press of the pad is not lost while the pointer moves");
    hscene_draw(list);
    move(61, 32 + 20 * 5 + 5);
    input();
    pad[3] = 0x40;
    hscene_update();
    CHECK(hidx_cursor() > 4);
    i = hidx_cursor();

    test_case("help: the page");                          /* 570 high, 195 of them to see */
    help_text.scroll = 0;
    move(300, 100);
    host_pointer_post_wheel(-1);
    help_frame();
    CHECK(help_text.scroll == -32 && hidx_cursor() == i);
    host_pointer_post_wheel(8);
    help_frame();
    EQUAL(help_text.scroll, 0);
    host_pointer_post_wheel(-8);
    help_frame();
    host_pointer_post_wheel(-8);
    help_frame();
    EQUAL(help_text.scroll, 195 - 570);
    move(465, 38 + 97);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    help_frame();
    CHECK(help_text.scroll < -180 && help_text.scroll > -196);
    move(300, 300 - 60);                                  /* still held */
    help_frame();
    EQUAL(help_text.scroll, 195 - 570);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    move(300, 60);
    help_frame();
    EQUAL(help_text.scroll, 195 - 570);
    help_open_at(5);                                      /* a short page */
    move(465, 100);
    press(HOST_POINTER_LEFT);
    host_pointer_post_wheel(-1);
    help_frame();
    EQUAL(help_text.scroll, 0);
    help_frame();
    EQUAL(host_pointer_shown(), HOST_HINT_NORMAL);
}

static void help_topics(void)
{
    test_case("help: the caption opens the topics");
    help_open_at(5);
    to(GUIDE, 7);
    press(HOST_POINTER_LEFT);
    help_frames(4);
    CHECK(help_scene.focus == 0 && help_cursor() == 1);
    move(200, 34 + 20 * 4 + 5);
    help_frame();
    CHECK(help_cursor() == 4 && help_scene.focus == 0);
    press(HOST_POINTER_LEFT);
    help_frames(16);
    CHECK(help_scene.focus == 1 && help_scene.category == 4);
    test_case("help: the wheel on the topics");           /* beside the window the entries are behind it, and do not move */
    help_open_at(5);
    to(GUIDE, 7);
    press(HOST_POINTER_LEFT);
    help_frames(4);
    move(20, 100);
    host_pointer_post_wheel(-1);
    help_frame();
    EQUAL(hidx_cursor(), 0);
    press(HOST_POINTER_RIGHT);
    help_frames(16);
    EQUAL(help_scene.focus, 1);
    test_case("help: a click beside the topics closes them");
    to(GUIDE, 7);
    press(HOST_POINTER_LEFT);
    help_frames(4);
    move(200, 34 + 20 * 2 + 5);
    help_frame();
    move(20, 100);
    press(HOST_POINTER_LEFT);
    help_frames(16);
    CHECK(help_scene.focus == 1 && help_scene.category == 1 && help_scene.state == 1);
    test_case("help: leaving");
    to(GUIDE, 8);
    help_frame();
    help_frame();
    CHECK(help_scene.state == 1 && host_pointer_shown() == HOST_HINT_CLICKABLE);
    press(HOST_POINTER_LEFT);
    help_frame();
    EQUAL(help_scene.state, 2);
    help_open_at(5);
    move(300, 100);
    press(HOST_POINTER_RIGHT);
    help_frame();
    EQUAL(help_scene.state, 2);
}

void suite(void)
{
    option_rows();
    help_page();
    help_topics();
}
