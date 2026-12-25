#include "libpassword.h"
#include "screens.h"

void st_intro(void);
void st_input(void);
void st_check(void);
int st_found(void);
int st_not_found(void);
int st_quit(void);
extern int boxes_asked, keypad;

/* The key that the cursor goes to when the pointer comes to (x, y); -1 when it stays. */
static int key_at_point(int x, int y)
{
    point(5, 5);
    frame();
    st_input();
    point(x, y);
    frame();
    st_input();
    frame();                                              /* the hint of a frame shows in the next */
    return host_pointer_shown() == HOST_HINT_CLICKABLE ? key_at(pw.cur.col, pw.cur.row) : -1;
}

/* Every point of the keys, also between them and at their edges. */
static void every_point(void)
{
    static const int keys[5][3] = { { KEY_ENTER, KEY_ENTER, KEY_ENTER }, { 1, 2, 3 }, { 4, 5, 6 }, { 7, 8, 9 }, { KEY_CLEAR, 0, KEY_BACK } };
    int x, y, wrong;

    pw.ndigits = 0;
    for (keypad = 0; keypad < 3; keypad++) {
        for (wrong = 0, y = 41; y < 239; y++) {
            for (x = 301; x < 419; x += 2) {
                if ((x + 1) % 40 < 3 || (y - 37) % 40 < 5)
                    continue;                             /* the border itself */
                if (keypad == 1 && y < 80 && (x < 341 || x > 379))
                    continue;                             /* only the middle of the enter key lights up */
                wrong += key_at_point(x, y) != keys[(y - 40) / 40][(x - 300) / 40];
            }
        }
        EQUAL(wrong, 0);
        EQUAL(key_at_point(200, 150), -1);
        EQUAL(key_at_point(50, 240), -1);                 /* the lamp */
        EQUAL(key_at_point(426, 140), -1);
    }
    keypad = 0;
}

/* The keys as game.c places them: enter on top, then 1 2 3, 4 5 6, 7 8 9, clear 0 back, 40 pixels each. */
static void key(int k, int press)
{
    int row = k == KEY_ENTER ? 0 : k == 0 || k >= KEY_CLEAR ? 4 : (k - 1) / 3 + 1;
    int col = k == KEY_ENTER || k == 0 ? 1 : k == KEY_CLEAR ? 0 : k == KEY_BACK ? 2 : (k - 1) % 3;

    point(320 + col * 40, 60 + row * 40);
    if (press)
        click();
    frame();
    st_input();
}

static void text_step(int step, int start)
{
    pw.step = step;
    pw.timer = start;
    pw.typing = 0;
}

void password_screens(void)
{
    int i;

    test_case("password: the keypad");
    pw.scene = 2;
    pw.ndigits = 0;
    pw.cur.row = 2;
    pw.cur.col = 0;
    for (i = 0; i <= KEY_ENTER; i++) {
        key(i, 0);
        EQUAL(key_at(pw.cur.col, pw.cur.row), i);
        CHECK(pw.ndigits == 0 && pw.scene == 2);
    }
    EQUAL(boxes_asked, 13);                     /* the slow question only once */
    for (i = 1; i <= 7; i++) {
        key(i, 1);
        CHECK(pw.ndigits == i && pw.digits[i - 1] == i);
    }
    key(KEY_BACK, 1);
    EQUAL(pw.ndigits, 6);
    point(100, 200);
    click();
    frame();
    st_input();
    EQUAL(pw.ndigits, 6);
    key(0, 1);
    key(8, 1);
    CHECK(pw.ndigits == 8 && pw.digits[6] == 0 && pw.digits[7] == 8);
    key(5, 1);                                            /* full: a digit does nothing */
    CHECK(pw.ndigits == 8 && pw.cur.row == 0);
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_REFUSED);
    key(KEY_CLEAR, 1);
    EQUAL(pw.ndigits, 0);
    /* resting on a key does not take the cursor from the pad */
    key(5, 0);
    frame();
    pad[3] = 0x20;
    st_input();
    frame();
    st_input();
    EQUAL(key_at(pw.cur.col, pw.cur.row), 6);
    /* between two lights the nearer key counts */
    point(320 + 18, 100);
    frame();
    st_input();
    EQUAL(key_at(pw.cur.col, pw.cur.row), 1);
    test_case("password: every point of the keypad, however the keys light up");
    every_point();
    key(KEY_ENTER, 1);
    EQUAL(pw.scene, 3);

    test_case("password: texts and questions");
    point(10, 10);
    pw.scene = 1;
    text_step(1, 0);
    pw.typing = 1;
    pw.text_skip = 0;
    pw.text_len = 100;
    pw.text_pos = 0;
    frame();
    st_intro();
    CHECK(!pw.text_skip && pw.scene == 1);
    click();
    frame();
    st_intro();
    CHECK(pw.text_skip && pw.scene == 2);
    pw.text_skip = 0;
    text_step(7, 0);
    click();
    frame();
    CHECK(st_found() == 0 && pw.step == 7);               /* beside the text */
    point(150, 150);
    click();
    frame();
    st_found();
    CHECK(pw.step == 8 || pw.scene != 4);
    text_step(3, 0);
    frame();
    st_not_found();
    EQUAL(pw.step, 3);
    click();
    frame();
    st_not_found();
    CHECK(pw.step != 3);
    text_step(2, 0);
    click();
    frame();
    CHECK(st_quit() != 0 || pw.step != 2);
}
