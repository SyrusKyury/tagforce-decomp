/* The mouse at the start of a duel (rock-paper-scissors, who goes first) and on its result. */
#include "check.h"
#include "libduel_mgr.h"
#include "host_pointer.h"

#define CANCEL 0x2000

extern unsigned int pad[20];           /* game.c: down, trig, release, rep */
extern int sounds, title_frame, asked, results[64];
static DmgrJk jk;
static DmgrRes res;
static unsigned int now;
static int list[64];

void dmgr_jk_pick(void);
void dmgr_jk_choose(void);
unsigned int *dmgr_jk_draw_cards(unsigned int *l);
void dmgr_res_input(void);
int dmgr_result_update(void);
unsigned int *dmgr_res_draw_footer(unsigned int *l);

#define HANDS HOST_ZONE('d', 'j', 'k')
#define FOOTER HOST_ZONE('d', 'r', 'f')

static void frame(void)
{
    host_pointer_begin_frame(0, CANCEL, now += 1000);
    pad[1] = pad[3] = 0;
    sounds = 0;
}

static void press(void)
{
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
}

static void go(unsigned int *(*draw)(unsigned int *), int screen, int id, int click)
{
    int x, y, w, h;

    draw((unsigned int *)list);
    frame();
    CHECK(host_pointer_zone_place(screen, id, &x, &y, &w, &h));
    host_pointer_post_move(x + w / 2, y + h / 2, 480, 272);
    if (click)
        press();
    draw((unsigned int *)list);
    frame();
}

static void beside(unsigned int *(*draw)(unsigned int *), int x, int y)
{
    host_pointer_post_move(x, y, 480, 272);
    press();
    draw((unsigned int *)list);
    frame();
}

static void hands(void)
{
    int i;

    test_case("rock-paper-scissors");
    dmgr_jk = &jk;
    for (i = 0; i < 3; i++) {
        jk.card[0][i].on = jk.card[1][i].on = 1;
        jk.card[0][i].cur.x = 140 + 100 * i;
        jk.card[0][i].cur.y = 0xD2;
        jk.card[1][i].cur.x = 140 + 100 * i;
        jk.card[1][i].cur.y = 60;
        jk.card[0][i].cur.w = jk.card[1][i].cur.w = 100;
    }
    for (i = 2; i >= 0; i--) {
        jk.sub = 1;
        go(dmgr_jk_draw_cards, HANDS, i, 0);
        dmgr_jk_pick();
        CHECK(jk.pick[0] == i && jk.sub == 1 && sounds == 1);
    }
    /* the cards of the opponent */
    beside(dmgr_jk_draw_cards, 240, 60);
    dmgr_jk_pick();
    CHECK(jk.pick[0] == 0 && jk.sub == 1);
    go(dmgr_jk_draw_cards, HANDS, 1, 1);
    dmgr_jk_pick();
    CHECK(jk.pick[0] == 1 && jk.sub == 4 && jk.anim[0] != 0);
}

static void order(void)
{
    test_case("who goes first");
    jk.state = 9;
    jk.won = 1;
    jk.choice = 0;
    jk.timer = 0;
    frame();
    dmgr_jk_choose();                   /* tells where the choices are */
    host_pointer_post_move(240, 20, 480, 272);          /* outside the text of the animation, game.c: 100, 40, 280, 160 */
    press();
    frame();
    dmgr_jk_choose();
    CHECK(jk.choice == 0 && jk.state == 9);
    host_pointer_post_move(240, 150, 480, 272);
    frame();
    dmgr_jk_choose();
    CHECK(jk.choice == 1 && title_frame == 0x28 && jk.state == 9);
    host_pointer_post_move(240, 60, 480, 272);
    press();
    frame();
    dmgr_jk_choose();
    CHECK(jk.choice == 0 && jk.state == 10);
    /* the computer chooses: the mouse does nothing */
    jk.state = 9;
    jk.won = 0;
    jk.timer = 0;
    jk.target = 1;
    press();
    frame();
    dmgr_jk_choose();
    EQUAL(jk.state, 9);
}

static void pages(void)
{
    static unsigned short lines[20];
    int i;

    test_case("result pages");
    dmgr_res = &res;
    for (i = 0; i < 20; i++)
        lines[i] = 1;
    for (i = 0; i < 4; i++) {
        res.tabs[i].count = 20;
        res.tabs[i].lines = lines;
    }
    res.total[0] = res.total[1] = res.total[2] = 5;
    res.state = 2;
    res.tab = 0;
    go(dmgr_res_draw_footer, FOOTER, 1, 0);
    dmgr_res_input();
    CHECK(res.tab == 0 && res.state == 2);
    go(dmgr_res_draw_footer, FOOTER, 1, 1);
    dmgr_res_input();
    CHECK(res.tab == 1 && res.state == 4 && res.slide == 1);
    res.state = 2;
    host_pointer_post_wheel(-1);
    frame();
    dmgr_res_input();
    EQUAL(res.tabs[1].scroll, 1);
    host_pointer_post_wheel(1);
    frame();
    dmgr_res_input();
    EQUAL(res.tabs[1].scroll, 0);
    go(dmgr_res_draw_footer, FOOTER, 0, 1);
    dmgr_res_input();
    CHECK(res.tab == 0 && res.state == 4 && res.slide == 0);
    res.state = 2;
    beside(dmgr_res_draw_footer, 240, 120);
    dmgr_res_input();
    EQUAL(res.state, 2);
    go(dmgr_res_draw_footer, FOOTER, 2, 1);
    dmgr_res_input();
    CHECK(res.state == 5 && res.tab == 0);

    test_case("result picture");
    res.state = 7;
    res.menu_kind = 0;
    frame();
    dmgr_result_update();
    EQUAL(res.state, 7);
    host_pointer_post_move(240, 120, 480, 272);
    press();
    frame();
    dmgr_result_update();
    EQUAL(res.state, 8);
}

void suite(void)
{
    hands();
    order();
    pages();
}
