/* The mouse on the screens of a duel with another player: the rooms, the options of a room, who is in it, the seats of a duel of two and of a tag duel, and the trade of cards.
   The places to click are those that the drawing code of each screen reports. */
#include "check.h"
#include "libtitle.h"
#include "title_mouse.h"

#define CANCEL 0x2000

Title title;
TPartner *tpt;
static unsigned int now;
static int list[64];
/* ../title/game.c */
extern PadState pad;
extern int sound, sounds, menu_answer;
void menu_state(void *w);
void menu_state(void *w) { ((MenuWidget *)w)->state = 4; }

int tfd_config_draw_line(void);
void *tfd_vscpu_draw(void *l);
void tfd_vscpu_init(void);
void tfd_cursor_handler(void);
void *tfd_cursor_draw(void *l);
void tfd_regulation_init(void);
int tfd_regulation_input(void);
void *tfd_regulation_draw(void *l);
int tfd_duelist_enter_init(void);
void *tfd_duelist_draw2(void *l);
int tfd_adhoctop_handler(int tag);
void *tfd_adhoctop_handler2(void *l);
int tfd_lobby_handler(void);
void *tfd_duelinfo_icon(void *l);
int tfd_vscpu_entry_draw(void);

static void frame(void)
{
    host_pointer_begin_frame(0, CANCEL, now += 1000);
    pad.b.trig = pad.b.rep = 0;
    sounds = 0;
}
static void click(void)
{
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
}
static void at(int x, int y, int press)
{
    host_pointer_post_move(x, y, 480, 272);
    if (press)
        click();
    frame();
}
/* Draws, and starts a frame with the pointer over a thing, and a click when asked. 0: it is not there. */
static int go(void *(*draw)(void *), int screen, int id, int press)
{
    int x, y, w, h;

    host_pointer_post_move(0, 271, 480, 272);
    draw(list);
    frame();
    draw(list);
    frame();
    if (!host_pointer_zone_place(screen, id, &x, &y, &w, &h))
        return 0;
    draw(list);
    at(x + w / 2, y + h / 2, press);
    return 1;
}

static void rooms(void)
{
    MenuWidget *w = &title.panel.mw;
    int i;

    test_case("the rooms");
    tfd_vscpu_init();
    title.sub = 4;
    title.step = 11;
    title.panel.f2 = 1;
    title.panel.n = 0;
    w->state = 3;
    menu_answer = -1;
    for (i = 0; i < 8; i++)
        title.duel.list.seat[i].side = i != 2;
    CHECK(go(tfd_vscpu_draw, TFD_SCREEN, TFD_START, 0));
    EQUAL(tfd_config_draw_line(), -1);
    EQUAL(title.u86c, 1);
    CHECK(go(tfd_vscpu_draw, TFD_SCREEN, TFD_START, 1));
    EQUAL(tfd_config_draw_line(), 8 + 1);                 /* a room of one's own */
    at(100, 52 + 43 + 20, 0);
    w->cursor = 1;                                        /* the widget does that (menu_mouse) */
    EQUAL(tfd_config_draw_line(), -1);
    EQUAL(title.u86c, 0);
    at(100, 52 + 43 + 20, 1);
    EQUAL(tfd_config_draw_line(), 1);
    at(100, 52 + 20, 1);                                  /* not where the cursor is */
    EQUAL(tfd_config_draw_line(), -1);
    w->cursor = 2;
    at(100, 52 + 2 * 43 + 20, 1);                         /* an empty place */
    EQUAL(tfd_config_draw_line(), -1);
    EQUAL(sound, 0x6215);
}

static void options(void)
{
    test_case("the options of a room");
    title.sub = 5;
    title.step = 11;
    title.step2 = 4;
    menu_answer = -1;
    CHECK(!go(tfd_cursor_draw, TFD_SCREEN, TFD_START, 1));
    tfd_cursor_handler();
    EQUAL(title.step, 11);
    title.step2 = 6;
    CHECK(go(tfd_cursor_draw, TFD_SCREEN, TFD_START, 0));
    tfd_cursor_handler();
    EQUAL(title.step, 11);
    CHECK(go(tfd_cursor_draw, TFD_SCREEN, TFD_START, 1));
    tfd_cursor_handler();
    EQUAL(title.step, 0x1D);
    EQUAL(title.next_sub, 6);
}

static void members(void)
{
    test_case("who is in the room");
    title.sub = 6;
    tfd_regulation_init();
    title.step = 11;
    title.duel.list.deck[5].on = 1;
    CHECK(go(tfd_regulation_draw, TFD_SCREEN, TFD_PLACE + 5, 0));
    EQUAL(tfd_regulation_input(), -1);
    EQUAL(title.box3.pos, 5);
    EQUAL(sound, 0x6212);
    CHECK(go(tfd_regulation_draw, TFD_SCREEN, TFD_PLACE + 5, 1));
    EQUAL(tfd_regulation_input(), 5);
    CHECK(go(tfd_regulation_draw, TFD_SCREEN, TFD_PLACE + 1, 1));
    EQUAL(tfd_regulation_input(), -1);                    /* nobody there */
    EQUAL(sound, 0x6215);
    CHECK(go(tfd_regulation_draw, TFD_SCREEN, TFD_START, 1));
    EQUAL(tfd_regulation_input(), 9);
    EQUAL(title.u86c, 1);
}

static void two(void)
{
    test_case("a duel of two");
    title.sub = 8;
    title.step = 11;
    title.u86c = 0;
    title.u86d = 2;
    title.u3450 = 0;
    CHECK(go(tfd_duelist_draw2, TDL_SCREEN, TDL_SEAT + 1, 0));
    EQUAL(tfd_duelist_enter_init(), -1);
    EQUAL(title.u86c, 1);
    CHECK(go(tfd_duelist_draw2, TDL_SCREEN, TDL_SEAT, 1));
    EQUAL(tfd_duelist_enter_init(), 0);
    tfd_duelist_draw2(list);
    at(0x147 + 10, 0xF2 + 10, 1);                         /* the button below */
    EQUAL(tfd_duelist_enter_init(), 1);
    CHECK(go(tfd_duelist_draw2, TDL_SCREEN, TDL_SEAT + 1, 1));
    EQUAL(tfd_duelist_enter_init(), 1);
}

static void tag(void)
{
    TDuelCfg *d = &title.duel;

    test_case("a tag duel of two");
    title.sub = 9;
    title.step = 11;
    title.step2 = 0;
    title.arg = 1;
    title.u86c = 0;
    title.u86d = 2;
    d->list.n = 2;
    d->u001 = 0;
    d->u004 = 2;
    CHECK(go(tfd_adhoctop_handler2, TFD_SCREEN, TFD_SEAT + 3, 0));
    EQUAL(tfd_adhoctop_handler(1), -1);
    EQUAL(title.arg, 3);
    CHECK(go(tfd_adhoctop_handler2, TFD_SCREEN, TFD_SEAT + 2, 1));       /* the other player's */
    EQUAL(tfd_adhoctop_handler(1), -1);
    EQUAL(title.arg, 3);
    CHECK(go(tfd_adhoctop_handler2, TFD_SCREEN, TFD_SEAT + 1, 1));       /* first there, then taken */
    EQUAL(tfd_adhoctop_handler(1), -1);
    EQUAL(title.arg, 1);
    frame();
    EQUAL(tfd_adhoctop_handler(1), 1);
    EQUAL(title.step2, 1);
    frame();
    title.step2 = 0;                                                     /* once */
    title.arg = 1;
    EQUAL(tfd_adhoctop_handler(1), -1);
    title.step2 = 1;
    title.arg = 0;

    d->u004b4 = 1;
    d->list.deck[0].side = 0;
    d->list.deck[2].side = 2;
    CHECK(go(tfd_adhoctop_handler2, TFD_SCREEN, TFD_CHOICE + 3, 0));
    EQUAL(tfd_adhoctop_handler(1), -1);
    EQUAL(title.arg, 3);
    CHECK(go(tfd_adhoctop_handler2, TFD_SCREEN, TFD_CHOICE + 1, 1));
    EQUAL(tfd_adhoctop_handler(1), 4);
    EQUAL(title.arg, 1);
    CHECK(go(tfd_adhoctop_handler2, TFD_SCREEN, TFD_START, 0));
    EQUAL(tfd_adhoctop_handler(1), -1);
    EQUAL(title.u86c, 1);
    CHECK(go(tfd_adhoctop_handler2, TFD_SCREEN, TFD_START, 1));
    EQUAL(tfd_adhoctop_handler(1), 5);
}

static void trade(void)
{
    test_case("a trade of cards");
    title.sub = 14;
    title.u86c = 0;
    title.u87a = 0;
    title.arg = 0;
    CHECK(go(tfd_duelinfo_icon, TFD_SCREEN, TFD_CARD + 3, 1));
    EQUAL(tfd_lobby_handler(), 3);
    CHECK(go(tfd_duelinfo_icon, TFD_SCREEN, TFD_CARD + 7, 1));
    EQUAL(tfd_lobby_handler(), -1);                       /* the other player's cards */
    EQUAL(title.arg, 7);
    CHECK(go(tfd_duelinfo_icon, TFD_SCREEN, TFD_GIVE, 1));
    EQUAL(tfd_lobby_handler(), 1);
    CHECK(go(tfd_duelinfo_icon, TFD_SCREEN, TFD_LEAVE, 1));
    EQUAL(tfd_lobby_handler(), -1);
    EQUAL(title.u87a, 1);
    CHECK(!go(tfd_duelinfo_icon, TFD_SCREEN, TFD_GIVE, 1));
    CHECK(go(tfd_duelinfo_icon, TFD_SCREEN, TFD_SURE, 1));
    EQUAL(tfd_lobby_handler(), -2);

    test_case("a text that waits");
    frame();
    EQUAL(tfd_vscpu_entry_draw(), 0);
    at(200, 100, 1);
    EQUAL(tfd_vscpu_entry_draw(), 1);
}

void suite(void)
{
    static TPartner partner;

    tpt = &partner;
    rooms();
    options();
    members();
    two();
    tag();
    trade();
}
