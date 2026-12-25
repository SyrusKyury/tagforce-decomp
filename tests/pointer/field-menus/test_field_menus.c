/* The mouse in the windows of the field: PDA, bag, hour picker, the egg, a new card and the prompt over a person. */
#include "check.h"
#include "libfield.h"
#include "host_pointer.h"
#include "host_menu.h"

#define ACCEPT 0x4000
#define CANCEL 0x2000
#define PDA HOST_ZONE('p', 'd', 'a')
#define BAG HOST_ZONE('b', 'a', 'g')
#define HOUR HOST_ZONE('h', 'o', 'u')
#define PROMPT HOST_ZONE('p', 'r', 'o')
enum { ROW, MONTH = 20, DAY = 40, BAR = 100 };

extern unsigned int pad[20];           /* game.c: down, trig, release, rep, stick */
extern int menu_answer, text_asked, day_part, chapter;
extern int sounds, last_sound, volume[3], menus, text_done, language;
static unsigned int now;
static int list[64];
static FieldPda pda;

int fcal_update(void);
void fcal_draw(void);
void fpda_reader_open(void);
int fbag_update(int *picked);
void *fbag_draw(void *l);
void fclk_time_update(void);
void *fclk_time_draw(void *l);
void fegg_roll(void);
void fegg_anim(void);
void fget_card_update(void);
int fdlg_button(PadState *p, unsigned int mask);
void *fdlg_draw_buttons(void *l, unsigned int mask);

static void begin(void)
{
    pad[2] = pad[3] = 0;
    pad[4] = pad[5] = 0x80;
    sounds = last_sound = 0;
    pad[0] = pad[1] = host_pointer_begin_frame(0, CANCEL, now += 100);
}

static void point(int x, int y) { host_pointer_post_move(x, y, 480, 272); }
static void hold(int down) { host_pointer_post_button(HOST_POINTER_LEFT, down); }

static void press(int button)
{
    host_pointer_post_button(button, 1);
    host_pointer_post_button(button, 0);
}

static void click(void) { press(HOST_POINTER_LEFT); }

static void drain(void)
{
    int i;

    for (i = 0; i < 4; i++)
        begin();
}

/* ---- PDA ---- */

static void pda_frame(void)
{
    fcal_draw();
    begin();
    fcal_update();
}

/* The pointer goes to a drawn place; at: how far from its left end, -1 the middle. */
static void pda_go(int id, int at, int press_it)
{
    int x = 0, y = 0, w = 0, h = 0;

    fcal_draw();
    begin();
    CHECK(host_pointer_zone_place(PDA, id, &x, &y, &w, &h));
    point(at < 0 ? x + w / 2 : x + at, y + h / 2);
    if (press_it)
        click();
    pda_frame();
}

static void pda_wheel(int steps)
{
    host_pointer_post_wheel(steps);
    pda_frame();
}

static void page(int state)
{
    drain();
    pda.state = state;
    pda.cursor = 0;
}

static void pda_pages(void)
{
    int i;

    field_pda = &pda;
    pda.gim = list;
    pda.x = pda.x_home = 8;
    test_case("PDA: the pages");
    for (i = 0; i < HOST_ROWS; i++) {
        page(3);
        pda.tab = (i + 1) % HOST_ROWS;
        pda_go(ROW + i, -1, 0);
        CHECK(pda.tab == i && !pda.leaving && last_sound == 0x6212);
        pda_go(ROW + i, -1, 1);
        CHECK(pda.leaving && pda.tab == i && last_sound == 0x6213);
        pda.leaving = 0;
    }
    test_case("PDA: the status page ends with a click");
    page(4);
    pda_frame();
    EQUAL(pda.state, 4);
    click();
    pda_frame();
    EQUAL(pda.state, 2);
    test_case("PDA: two choices");
    page(9);
    pda_go(ROW + 1, -1, 0);
    CHECK(pda.cursor == 1 && !pda.leaving);
    pda_go(ROW + 0, -1, 1);
    CHECK(pda.cursor == 0 && pda.leaving && pda.state == 9);
    pda.leaving = 0;
}

/* The row is picked with the pad and the page change waited for. Returns what the menu says at the end. */
static int pick_sound;
static int pda_pick(int row)
{
    int i, r = 0;

    page(3);
    pda.tab = row;
    begin();
    pad[1] = ACCEPT;
    r = fcal_update();
    pick_sound = last_sound;
    for (i = 0; i < 20 && r == 0 && pda.state == 3 && !pda.dlg; i++) {
        begin();
        r = fcal_update();
    }
    if (r == 0) {
        begin();
        r = fcal_update();
    }
    return r;
}

static void pda_save_and_day(void)
{
    static const int opens[] = { 8, 4, 6, 5, 10 };
    int i, x, y, w, h, box = 0;

    test_case("PDA: eight rows");
    page(3);
    pda.tab = 0;
    for (i = 1; i <= HOST_ROWS; i++) {
        begin();
        pad[3] = 0x40;                                                    /* down */
        fcal_update();
        EQUAL(pda.tab, i % HOST_ROWS);
    }
    begin();
    pad[3] = 0x10;
    fcal_update();
    EQUAL(pda.tab, HOST_ROW_LAST);
    drain();
    fcal_draw();
    begin();
    for (i = 0; i < HOST_ROWS; i++) {
        CHECK(host_pointer_zone_place(PDA, ROW + i, &x, &y, &w, &h));
        CHECK(i == 0 || y == box);                                        /* one under the other */
        box = y + h;
    }
    CHECK(box <= pda.y + 4 + 0xD1);                                       /* above the box with the explanation */
    test_case("PDA: the rows of the game open what they did");
    for (i = 0; i < 5; i++) {
        EQUAL(pda_pick(i), 0);
        EQUAL(pda.state, opens[i]);
    }
    test_case("PDA: the last row asks, and yes leaves the game");
    menu_answer = -1;
    EQUAL(pda_pick(HOST_ROW_LAST), 0);
    CHECK(pda.dlg && text_asked == 100);
    menu_answer = 2;
    EQUAL(fcal_update(), 5);
    pda.dlg = 0;
    test_case("PDA: the rows unfold");
    page(2);
    pda.timer = 0;
    for (i = 0; i < 40 && pda.state == 2; i++) {
        fcal_draw();
        begin();
        CHECK(!host_pointer_zone_place(PDA, ROW, &x, &y, &w, &h) || i < 2 || i == 2 * HOST_ROWS);        /* those of the page before go away */
        fcal_update();
    }
    EQUAL(i, 2 * HOST_ROWS + 1);
    test_case("PDA: Save ends the walk at once");
    menu_answer = -1;
    EQUAL(pda_pick(HOST_ROW_SAVE), HOST_MENU_SAVE);
    CHECK(!pda.dlg);
    fcal_draw();
    test_case("PDA: Next day asks");
    EQUAL(pda_pick(HOST_ROW_NEXT_DAY), 0);
    CHECK(pda.dlg && text_asked == 0x67);
    EQUAL(fcal_update(), 0);
    menu_answer = 2;
    EQUAL(fcal_update(), HOST_MENU_NEXT_DAY);
    menu_answer = 3;                                                      /* no */
    EQUAL(fcal_update(), 0);
    CHECK(!pda.dlg && pda.state == 3 && pda.tab == HOST_ROW_NEXT_DAY);
    menu_answer = -1;
    test_case("PDA: no next day where there is no bed");
    for (i = 0; i < 6; i++) {
        day_part = i < 5 ? i : 1;
        chapter = i == 5;
        pda_pick(HOST_ROW_NEXT_DAY);
        EQUAL(pda.dlg, i < 2);
        CHECK(pick_sound == (i < 2 ? 0x6213 : 0x6215));
        pda.dlg = pda.leaving = 0;
        EQUAL(pda_pick(HOST_ROW_SAVE), HOST_MENU_SAVE);                   /* saving is always there */
    }
    day_part = chapter = 0;
}

static void pda_calendar(void)
{
    int x, y, w, h;

    test_case("PDA: calendar");
    page(5);
    pda.month = 1;                                        /* 30 days, the first in cell 4 */
    pda.day = 10;
    pda_go(DAY + 20, -1, 0);
    CHECK(pda.day == 20 && pda.month == 1 && last_sound == 0x6212);
    pda_go(DAY + 20, -1, 1);
    CHECK(pda.day == 20 && pda.state == 5 && sounds == 0);
    pda_go(MONTH + 3, -1, 0);
    EQUAL(pda.month, 1);
    CHECK(!host_pointer_zone_place(PDA, DAY + 3, &x, &y, &w, &h));      /* before the first of the month */
    pda_go(MONTH + 3, -1, 1);
    CHECK(pda.month == 3 && last_sound == 0x621B);
    pda_go(MONTH + 0, -1, 1);
    EQUAL(pda.month, 0);
    pda_go(MONTH + 0, -1, 1);
    CHECK(pda.month == 0 && sounds == 0);
    pda_wheel(1);
    EQUAL(pda.month, 0);
    pda_wheel(-1);
    EQUAL(pda.month, 1);
    pda_wheel(-1);
    pda_wheel(-1);
    pda_wheel(-1);
    EQUAL(pda.month, 3);
    pda_wheel(1);
    EQUAL(pda.month, 2);
    press(HOST_POINTER_RIGHT);
    pda_frame();
    pda_frame();
    EQUAL(pda.state, 2);
}

static void pda_options(void)
{
    int i;

    test_case("PDA: options");
    language = 1;
    page(10);
    pda.opt_w = 40;
    for (i = 0; i < 9; i++)
        pda.opt[i] = pda.saved[i] = 0;
    menus = 0;
    pda_go(ROW + 5, 20, 0);
    CHECK(pda.cursor == 5 && menus == 1 && pda.opt[5] == 0 && last_sound == 0x6212);
    pda_go(ROW + 5, 20, 1);
    EQUAL(pda.opt[5], 0);                                 /* the name of the option */
    pda_go(ROW + 5, 0xC6, 1);
    EQUAL(pda.opt[5], 1);
    pda_go(ROW + 5, 20, 1);
    EQUAL(pda.opt[5], 1);
    pda_go(ROW + 5, 0xC6, 1);
    pda_go(ROW + 5, 0x90, 1);
    EQUAL(pda.opt[5], 1);
    pda_wheel(1);
    EQUAL(pda.opt[5], 2);
    pda_wheel(-1);
    EQUAL(pda.opt[5], 1);
    /* a switch */
    pda_go(ROW + 7, 0xC0, 1);
    EQUAL(pda.opt[7], 1);
    pda_go(ROW + 7, 0xC0, 1);
    CHECK(pda.opt[7] == 1 && sounds == 0);
    pda_go(ROW + 7, 0x98, 1);
    EQUAL(pda.opt[7], 0);
    /* a gauge: 15 steps of 7 pixels, 97 pixels after the start of the row */
    pda_go(ROW + 3, 97 + 7 * 9 + 3, 1);
    CHECK(pda.opt[3] == 10 && volume[0] == 10 && pda.cursor == 3);
    pda_go(ROW + 3, 97 + 3, 1);
    EQUAL(pda.opt[3], 1);
    pda_go(ROW + 3, 97 - 3, 1);
    CHECK(pda.opt[3] == 0 && volume[0] == 0);
    pda_go(ROW + 4, 97 + 7 * 14 + 3, 1);
    CHECK(pda.opt[4] == 15 && volume[1] == 15 && volume[0] == 0);
    /* dragged: the value follows, also past the row above it */
    pda_go(ROW + 3, 97 + 7 * 4 + 3, 0);
    EQUAL(pda.opt[3], 0);
    hold(1);
    pda_frame();
    EQUAL(pda.opt[3], 5);
    pda_go(ROW + 3, 97 + 7 * 7 + 3, 0);
    EQUAL(pda.opt[3], 8);
    pda_go(ROW + 1, 97, 0);
    CHECK(pda.cursor == 3 && pda.opt[1] == 0);
    hold(0);
    pda_frame();
    press(HOST_POINTER_RIGHT);
    pda_frame();
    CHECK(pda.state == 2 && pda.opt[3] == 8 && last_sound == 0x6213);
}

static FieldPdaLine *no_lines(int id)
{
    static FieldPdaLine end[1];

    (void)id;
    return end;
}

static void pda_mails(void)
{
    static FieldPdaMail mails[9];
    static FieldPdaLine lines[2];
    int i, x, y, w, h;

    test_case("PDA: mails");
    page(6);
    for (i = 0; i < 9; i++)
        mails[i].month = 5;
    pda.mails = mails;
    field_pda_event_get = no_lines;
    pda.count = 9;
    pda.top = pda.sel = 0;
    pda_go(ROW + 3, -1, 0);
    CHECK(pda.sel == 3 && pda.state == 6 && last_sound == 0x6212);
    pda_wheel(-1);
    CHECK(pda.top == 1 && pda.sel == 3);
    pda_wheel(-8);
    EQUAL(pda.top, 4);
    pda_wheel(1);
    EQUAL(pda.top, 3);
    pda_go(BAR, -1, 0);
    EQUAL(pda.top, 3);
    host_pointer_zone_place(PDA, BAR, &x, &y, &w, &h);
    point(x + 2, y);
    pda_frame();
    EQUAL(pda.top, 3);
    hold(1);
    pda_frame();
    EQUAL(pda.top, 0);
    point(x + 2, y + h - 1);
    pda_frame();
    EQUAL(pda.top, 4);
    hold(0);
    pda_frame();
    pda.count = 2;
    pda.top = pda.sel = 0;
    drain();
    fcal_draw();
    begin();
    CHECK(!host_pointer_zone_place(PDA, ROW + 2, &x, &y, &w, &h));
    pda_wheel(-1);
    EQUAL(pda.top, 0);
    pda_go(ROW + 1, -1, 1);
    CHECK(pda.sel == 1 && pda.state == 7);

    test_case("PDA: a mail");
    pda.lines = lines;
    pda.n_lines = 0;
    pda.sub = 1;
    pda.frames = 1000;
    pda.frame = 0;
    pda.lh = 0x400;
    pda.max = 0x1000;
    pda.pos = 0;
    pda.speed = 10;
    pda_frame();
    EQUAL(pda.sub, 1);
    click();
    pda_frame();
    CHECK(pda.sub == 2 && pda.pos == 0x1000 && pda.state == 7);
    pda_wheel(2);
    EQUAL(pda.pos, 0x800);
    pda_wheel(3);
    EQUAL(pda.pos, 0);
    pda_wheel(-8);
    EQUAL(pda.pos, 0x1000);
    pda_frame();
    EQUAL(pda.state, 7);
    click();
    pda_frame();
    EQUAL(pda.state, 6);
}

/* ---- the others ---- */

static void bag_go(int id, int press_it)
{
    int x = 0, y = 0, w = 0, h = 0, picked;

    fbag_draw(list);
    begin();
    CHECK(host_pointer_zone_place(BAG, id, &x, &y, &w, &h));
    point(x + w / 2, y + h / 2);
    if (press_it)
        click();
    fbag_draw(list);
    begin();
    fbag_update(&picked);
}

static void bag(void)
{
    test_case("bag");
    drain();
    field_bag.state = 4;
    field_bag.tab = 1;
    field_bag.sel[0] = field_bag.sel[1] = -1;
    bag_go(0, 0);
    CHECK(field_bag.tab == 1 && field_bag.state == 4);
    bag_go(0, 1);
    CHECK(field_bag.tab == 0 && field_bag.state == 2 && last_sound == 0x621B);
    bag_go(0, 1);
    CHECK(field_bag.tab == 0 && field_bag.state == 2 && sounds == 0);
    bag_go(1, 1);
    CHECK(field_bag.tab == 1 && field_bag.state == 4);
}

static void hour_go(int id)
{
    int x = 0, y = 0, w = 0, h = 0;

    fclk_time_draw(list);
    begin();
    CHECK(host_pointer_zone_place(HOUR, id, &x, &y, &w, &h));
    point(id == 0 ? x + w - 4 : x + w / 2, id == 0 ? y + 4 : y + h / 2);
}

static void hour_frame(void)
{
    fclk_time_draw(list);
    begin();
    fclk_time_update();
}

static void hour(void)
{
    FieldHourMenu *m = &field_hour_menu;
    int i;

    test_case("hour picker");
    drain();
    m->state = 3;
    m->min_sel = 40;
    m->sel = 41;
    m->w[1].def.x = 0xB9;
    m->w[1].def.y = 0x78;
    m->w[1].def.w = 0xE2;
    m->w[1].def.h = 0x53;
    hour_go(2);
    hour_frame();
    EQUAL(m->sel, 41);
    click();
    hour_frame();
    CHECK(m->sel == 42 && last_sound == 0x6212);
    hour_frame();
    EQUAL(m->sel, 42);
    hold(1);
    hour_frame();
    EQUAL(m->sel, 43);
    for (i = 0; i < 14; i++)
        hour_frame();
    EQUAL(m->sel, 43);
    for (i = 0; i < 8; i++)
        hour_frame();
    EQUAL(m->sel, 45);
    hold(0);
    hour_frame();
    EQUAL(m->sel, 45);
    hour_go(1);
    click();
    hour_frame();
    EQUAL(m->sel, 44);
    hour_go(0);
    click();
    hour_frame();
    EQUAL(m->sel, 44);
    host_pointer_post_wheel(-1);
    hour_frame();
    EQUAL(m->sel, 45);
    for (i = 0; i < 9; i++) {
        host_pointer_post_wheel(1);
        hour_frame();
    }
    EQUAL(m->sel, 40);
}

static void egg_and_card(void)
{
    static int items[3] = { 1, 2, 3 };

    test_case("egg");
    drain();
    field_egg.items = items;
    field_egg.n_items = 3;
    field_egg.state = 2;
    begin();
    fegg_roll();
    EQUAL(field_egg.state, 2);
    point(300, 50);
    click();
    begin();
    fegg_roll();
    EQUAL(field_egg.state, 3);
    field_egg.step = 3;
    field_egg.count = 0;
    click();
    begin();
    fegg_anim();
    EQUAL(field_egg.step, 3);                             /* the model is still turning */
    field_egg.count = 0x5A;
    begin();
    fegg_anim();
    EQUAL(field_egg.step, 3);
    click();
    begin();
    fegg_anim();
    EQUAL(field_egg.step, 4);

    test_case("a new card");
    drain();
    field_get.kind = 2;
    field_get.step = 2;
    begin();
    fget_card_update();
    click();
    begin();
    fget_card_update();
    CHECK(field_get.step == 2 && host_pointer_take(HOST_POINTER_LEFT));      /* the message window takes the click */
    press(HOST_POINTER_RIGHT);
    begin();
    fget_card_update();
    CHECK(field_get.step == 3 && pad[1] == 0);
}

static void prompts(void)
{
    static const struct { int x, y; } text[4] = { { 66, 75 }, { 66, 20 }, { 24, 47 }, { 109, 47 } };
    int i;

    test_case("the prompt over a person");
    for (i = 0; i < 4; i++) {
        drain();
        fdlg_draw_buttons(list, 1u << i);
        point(0xA0 + text[i].x + 10, 0x91 + text[i].y + 6);
        begin();
        EQUAL(fdlg_button((PadState *)pad, 1u << i), -1);
        fdlg_draw_buttons(list, 1u << i);
        click();
        begin();
        EQUAL(fdlg_button((PadState *)pad, 1u << i), i);
        /* the same place without its text */
        drain();
        fdlg_draw_buttons(list, 15 & ~(1u << i));
        click();
        begin();
        EQUAL(fdlg_button((PadState *)pad, 15 & ~(1u << i)), -1);
    }
}

void suite(void)
{
    pda_pages();
    pda_save_and_day();
    pda_calendar();
    pda_options();
    pda_mails();
    bag();
    hour();
    egg_and_card();
    prompts();
}
