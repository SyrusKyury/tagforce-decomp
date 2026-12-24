/* The mouse on the screens of the title. The places to click are those that the drawing code of each screen reports. */
#include "check.h"
#include "libtitle.h"
#include "host_pointer.h"

#define CANCEL 0x2000

Title title;
TPartner *tpt;
static unsigned int now;
static int list[64];
/* game.c */
extern PadState pad;
extern int sound, sounds, language, volume[3], moved_menu, random_seat, saved_deck;

/* functions of the title that its header does not declare */
int tdl_partner_input(int cpu);
int tdl_vs_side(void);
int tdl_vs_input(void);
void *tdl_partner_draw(void *l);
void *tdl_vs_draw(void *l);
void tdl_rules_update(void);
void *tdl_rules_draw(void *l);
int tdl_deck_input(int type, int *dk, int *deck);
void *tdl_deck_draw(void *l);
int tcfg_update(void);
void *tcfg_draw(void *l);
void tcfg_create(void *heap, void *pack, int mode);
int tname_button(void);
void *tname_draw(void *l);
void title_newgame_update(void);
void title_logo_update(void);
void text_update(void);
void *text_item(void *l, int i, int x, int y);
int tpanel_update(TPanel *p);
void *ttab_draw(void *l, TTab *t, unsigned short i, int a, int sel);

/* the widget's part of menu_set_cursor */
void menu_state(void *w);
void menu_state(void *w) { ((MenuWidget *)w)->state = 4; }

/* ---- helpers ---- */

static void frame(void)
{
    host_pointer_begin_frame(0, CANCEL, now += 1000);
    pad.b.trig = pad.b.rep = 0;
    sounds = 0;
}

/* The middle of a thing that the last drawing reported; 0 when it is not there. */
static int at(int screen, int id, int *x, int *y)
{
    int w, h;

    if (!host_pointer_zone_place(screen, id, x, y, &w, &h))
        return 0;
    *x += w / 2;
    *y += h / 2;
    return 1;
}

static void over(int x, int y) { host_pointer_post_move(x, y, 480, 272); }

static void press(void)
{
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
}

/* Draws, then starts a frame with the pointer over a thing, and a click when asked. */
static void go(void *(*draw)(void *), int screen, int id, int click)
{
    int x, y;

    draw(list);
    frame();
    CHECK(at(screen, id, &x, &y));
    over(x, y);
    if (click)
        press();
    draw(list);
    frame();
}

static void nowhere(void *(*draw)(void *))
{
    over(1, 1);
    press();
    draw(list);
    frame();
}

/* ---- the panels of the menus ---- */

#define PANEL(i) HOST_ZONE('t', 'm', i)
static int last_menu;
static void *menu_picture(void *l) { return tmenu_draw(l, &title.tm[last_menu]); }

static void menus(void)
{
    int i, r;
    TMenu *m = &title.tm[1];

    test_case("S menus");
    last_menu = 1;
    tmenu_init(m);
    m->n = 4;
    m->state = 3;
    m->done_state = 4;
    m->item[2] = 1;
    m->x = 140;
    m->y = 90;
    m->w = 200;
    m->h = 26;
    for (i = 0; i < 4; i++) {
        m->state = 3;
        m->cursor = i == 0;
        go(menu_picture, PANEL(1), i, 0);
        EQUAL(tmenu_update(m, 1), -1);
        EQUAL(m->cursor, i == 2 ? 0 : i);
        EQUAL(sounds, i != 2);
        go(menu_picture, PANEL(1), i, 1);
        r = tmenu_update(m, 1);
        EQUAL(r, i == 2 ? -1 : i);
        EQUAL(sound, i == 2 ? 0x6215 : 0x6213);
        EQUAL(sounds, 1);
    }
    m->state = 3;
    nowhere(menu_picture);
    EQUAL(tmenu_update(m, 1), -1);
    CHECK(m->state == 3);
    /* a menu behind another one, which only animates */
    go(menu_picture, PANEL(1), 0, 0);
    m->state = 2;
    menu_picture(list);
    frame();
    frame();
    frame();
    menu_picture(list);
    frame();
    EQUAL(host_pointer_zone_at(PANEL(1)), -1);
}

/* ---- press start, logos, new game, name ---- */

static void first_screens(void)
{
    int x, y;

    test_case("S press start");
    title.sub = 2;
    title.frame = 0;
    over(300, 200);
    frame();
    title_screen_update();
    EQUAL(title.sub, 2);
    press();
    frame();
    title_screen_update();
    EQUAL(title.sub, 3);
    CHECK(title.next_sub == 4);

    test_case("S logos");
    title.skip = title.skippable = 0;
    title.sub = 1;
    press();
    frame();
    title_logo_update();
    EQUAL(title.skip, 0);
    CHECK(host_pointer_take(HOST_POINTER_LEFT));
    title.skippable = 1;
    press();
    frame();
    title_logo_update();
    EQUAL(title.skip, 1);

    test_case("S new game window");
    title.step = 3;
    title.win[0].state = 3;
    title.win[0].def.x = 80;
    title.win[0].def.y = 96;
    title.win[0].def.w = 300;
    title.win[0].def.h = 96;
    moved_menu = 0;
    over(79, 100);
    press();
    frame();
    title_newgame_update();
    EQUAL(moved_menu, 0);
    over(80, 100);
    press();
    frame();
    title_newgame_update();
    EQUAL(moved_menu, 100);
    press();
    frame();
    moved_menu = 0;
    title_newgame_update();
    EQUAL(moved_menu, 0);

    test_case("S name");
    title.sub = 1;
    title.step = 4;
    title.win[0].state = 3;
    title.win[0].def.x = 40;
    title.win[0].def.y = 224;
    title.win[0].def.w = 401;
    title.win[0].def.h = 46;
    title_sprites2[116].w = 130;
    title_sprites2[116].h = 22;
    go(tname_draw, HOST_ZONE('t', 'n', 'm'), 0, 0);
    EQUAL(tname_button(), -1);
    go(tname_draw, HOST_ZONE('t', 'n', 'm'), 0, 1);
    EQUAL(tname_button(), 1);
    go(tname_draw, HOST_ZONE('t', 'n', 'm'), 1, 1);
    EQUAL(tname_button(), 0);
    nowhere(tname_draw);
    EQUAL(tname_button(), -1);
    pad.b.trig = CANCEL;
    EQUAL(tname_button(), 2);
    CHECK(at(HOST_ZONE('t', 'n', 'm'), 0, &x, &y) && x > 175 && y > 197);
}

/* ---- options ---- */

#define CFG HOST_ZONE('t', 'c', 'f')
#define PART(step, part) (32 + (step) * 32 + (part))

static void options(void)
{
    int step, lang, x, y, i;
    TCfg *c;

    for (lang = 0; lang < 2; lang++) {
        test_case(lang ? "S options" : "S options in Japanese");
        language = lang;
        tcfg_create(0, list, 0);
        c = tcfg;
        for (step = 0; step <= 8; step++) {
            if (lang && step == 2) {
                CHECK(!at(CFG, 2, &x, &y));
                continue;
            }
            c->step = step == 0;
            go(tcfg_draw, CFG, step, 0);
            EQUAL(tcfg_update(), 1);
            EQUAL(c->step, step);
            EQUAL(sounds, 1);
        }
        /* a row never leaves or changes a value */
        go(tcfg_draw, CFG, 6, 1);
        EQUAL(tcfg_update(), 1);
        CHECK(c->cur.flag0 == 0);
        for (i = 0; i < 4; i++) {
            static const int on_off[4] = { 0, 6, 7, 8 };

            go(tcfg_draw, CFG, PART(on_off[i], 0), 1);
            tcfg_update();
            EQUAL(c->step, on_off[i]);
        }
        CHECK(c->cur.mode1 && c->cur.flag0 && c->cur.flag2 && c->cur.flag3);
        go(tcfg_draw, CFG, PART(7, 1), 1);
        tcfg_update();
        CHECK(c->cur.flag0 && !c->cur.flag2);
        go(tcfg_draw, CFG, PART(1, 1), 1);
        tcfg_update();
        EQUAL(c->cur.speed, 2);
        go(tcfg_draw, CFG, PART(5, 0), 1);
        tcfg_update();
        EQUAL(c->cur.b134, 0);
        /* volumes: any level at once, also 0, and with the button held */
        for (i = lang; i < 3; i++) {
            static const int channel[3] = { 2, 0, 1 };

            go(tcfg_draw, CFG, PART(2 + i, 2 + 15), 1);
            tcfg_update();
            CHECK(c->cur.vol[i] == 15 && volume[channel[i]] == 15);
            host_pointer_post_button(HOST_POINTER_LEFT, 1);
            go(tcfg_draw, CFG, PART(2 + i, 2 + 0), 0);
            tcfg_update();
            CHECK(c->cur.vol[i] == 0 && volume[channel[i]] == 0);
            go(tcfg_draw, CFG, PART(2 + i, 2 + 4), 0);
            tcfg_update();
            EQUAL(c->cur.vol[i], 4);
            host_pointer_post_button(HOST_POINTER_LEFT, 0);
            go(tcfg_draw, CFG, PART(2 + i, 2 + 9), 0);
            tcfg_update();
            EQUAL(c->cur.vol[i], 4);
            host_pointer_post_wheel(1);
            tcfg_draw(list);
            frame();
            tcfg_update();
            EQUAL(c->cur.vol[i], 5);
        }
        nowhere(tcfg_draw);
        EQUAL(tcfg_update(), 1);
        /* the right button keeps the changes */
        CHECK(host_pointer_begin_frame(0, CANCEL, now += 1000) == 0);
        tcfg_update();
        host_pointer_post_button(HOST_POINTER_RIGHT, 1);
        EQUAL(host_pointer_begin_frame(0, CANCEL, now += 1000), 0);
        EQUAL(tcfg_update(), 2);
        CHECK(c->cur.vol[1] == 5 && volume[0] == 5);
        host_pointer_post_button(HOST_POINTER_RIGHT, 0);
        frame();
    }
    language = 1;
}

/* ---- decks ---- */

#define DECKS HOST_ZONE('t', 'd', 'k')

static void decks(void)
{
    int dk = -1, deck = -1, i;
    TExtList *e = &title.duel.tail.ext;

    test_case("S deck choice");
    e->type = 1;
    title.u86c = 0;
    title.u86d = 3;
    title.u874 = 51;
    title.u879 = 6;
    title.arg = 12;
    title.u878 = 2;
    e->nrecipe = 3;
    for (i = 0; i < 51; i++) {
        e->saved[i].ok = i != 13;
        e->saved[i].id = i;
    }
    go(tdl_deck_draw, DECKS, 15, 0);
    EQUAL(tdl_deck_input(1, &dk, &deck), -1);
    CHECK(title.arg == 15 && title.u878 == 5);
    host_pointer_post_wheel(-3);
    tdl_deck_draw(list);
    frame();
    EQUAL(tdl_deck_input(1, &dk, &deck), -1);
    CHECK(title.arg == 18 && title.u878 == 5);
    for (i = 0; i < 8; i++) {
        host_pointer_post_wheel(-8);
        tdl_deck_draw(list);
        frame();
        tdl_deck_input(1, &dk, &deck);
    }
    CHECK(title.arg == 50 && title.u878 == 5 && sounds == 0);
    go(tdl_deck_draw, DECKS, 47, 1);
    EQUAL(tdl_deck_input(1, &dk, &deck), 47);
    CHECK(dk == 0 && deck == 47);
    title.arg = 12;
    title.u878 = 2;
    go(tdl_deck_draw, DECKS, 13, 1);
    EQUAL(tdl_deck_input(1, &dk, &deck), -1);
    EQUAL(sound, 0x6215);
    nowhere(tdl_deck_draw);
    EQUAL(tdl_deck_input(1, &dk, &deck), -1);
    go(tdl_deck_draw, DECKS, 1000, 1);
    EQUAL(tdl_deck_input(1, &dk, &deck), -1);
    CHECK(title.u86c == 1 && title.u874 == 3);
    /* a character's decks: one list, no header to click */
    e->type = 7;
    title.u86c = 0;
    title.u86d = 1;
    title.u874 = title.u879 = 2;
    title.arg = title.u878 = 0;
    e->recipe[1].id = 44;
    go(tdl_deck_draw, DECKS, 1, 1);
    EQUAL(tdl_deck_input(7, &dk, &deck), 1);
    EQUAL(deck, 44);
    EQUAL(host_pointer_zone_place(DECKS, 1000, &i, &i, &i, &i), 0);
}

/* ---- free duel ---- */

#define DUEL HOST_ZONE('t', 'd', 'l')

static void free_duel(void)
{
    int i;

    test_case("S partner");
    title.step = 9;
    title.u3450 = 0;
    title.u86c = 0;
    title.u86d = 4;
    for (i = 3; i >= 0; i--) {
        go(tdl_partner_draw, DUEL, i, 0);
        EQUAL(tdl_partner_input(1), -1);
        EQUAL(title.u86c, i);
        EQUAL(sounds, 1);
        go(tdl_partner_draw, DUEL, i, 1);
        EQUAL(tdl_partner_input(1), i);
    }
    nowhere(tdl_partner_draw);
    EQUAL(tdl_partner_input(1), -1);
    random_seat = 0;
    go(tdl_partner_draw, DUEL, 31, 1);
    EQUAL(tdl_partner_input(1), -1);
    CHECK(title.u3450 == 1 && random_seat == 1);
    title.u3450 = 2;                    /* while the names spin nothing is taken */
    go(tdl_partner_draw, DUEL, 2, 1);
    EQUAL(tdl_partner_input(1), -1);
    CHECK(title.u86c == 0 && title.u3450 == 3);
    title.u3450 = 0;

    test_case("S side");
    title.step2 = 0;
    title.arg = 0;
    title.u874 = 2;
    title.u86c = 0;
    go(tdl_vs_draw, DUEL, 21, 0);
    EQUAL(tdl_vs_side(), -1);
    EQUAL(title.arg, 1);
    go(tdl_vs_draw, DUEL, 21, 1);
    EQUAL(tdl_vs_side(), 1);
    go(tdl_vs_draw, DUEL, 20, 1);
    EQUAL(tdl_vs_side(), 0);
    nowhere(tdl_vs_draw);
    EQUAL(tdl_vs_side(), -1);

    test_case("S versus");
    title.step2 = 1;
    title.u874 = 8;
    for (i = 0; i < 8; i++) {
        title.arg = i ? 0 : 1;
        title.u86c = 0;
        go(tdl_vs_draw, DUEL, i, 0);
        EQUAL(tdl_vs_input(), -1);
        CHECK(title.arg == i && title.u86c == 0 && sounds == 1);
        go(tdl_vs_draw, DUEL, i, 1);
        EQUAL(tdl_vs_input(), 0);
        EQUAL(title.arg, i);
    }
    go(tdl_vs_draw, DUEL, 30, 1);
    EQUAL(tdl_vs_input(), 1);
    CHECK(title.arg == 7);
    go(tdl_vs_draw, DUEL, 0, 0);
    tdl_vs_input();
    random_seat = 0;
    go(tdl_vs_draw, DUEL, 31, 1);
    EQUAL(tdl_vs_input(), -1);
    CHECK(title.u3450 == 1 && random_seat == 1);
    title.u3450 = 0;

    test_case("S rules");
    title.step = 9;
    title.step2 = 5;
    title.win[0].state = 3;
    moved_menu = 0;
    nowhere(tdl_rules_draw);
    tdl_rules_update();
    EQUAL(moved_menu, 0);
    go(tdl_rules_draw, DUEL, 32, 1);
    tdl_rules_update();
    EQUAL(moved_menu, 100);
    title.step2 = 4;
    for (i = 0; i < 4; i++) {
        tdl_rules_draw(list);
        frame();
    }
    EQUAL(host_pointer_zone_at(DUEL), -1);
}

/* ---- panels with tabs, and the list of extra cards ---- */

static void *tabs(void *l)
{
    TPanel *p = &title.panel;
    int i;

    for (i = 0; i < p->n; i++)
        l = ttab_draw(l, &p->tab[i], i, 0, p->cur == i);
    return l;
}

static void *rows(void *l)
{
    int i;

    for (i = 0; i < 8; i++)
        l = text_item(l, i, 5, 55 + 23 * i);
    return l;
}

static void panels(void)
{
    static TExtCard cards[8];
    TPanel *p = &title.panel;
    int i;

    test_case("S tabs");
    p->n = 3;
    p->cur = 0;
    p->f2 = 0;
    for (i = 0; i < 3; i++) {
        p->tab[i].x = 10 + 100 * i;
        p->tab[i].y = 20;
        p->tab[i].w = 90;
        p->tab[i].h = 18;
    }
    go(tabs, HOST_ZONE('t', 'a', 'b'), 2, 0);
    tpanel_update(p);
    EQUAL(p->cur, 0);
    go(tabs, HOST_ZONE('t', 'a', 'b'), 2, 1);
    tpanel_update(p);
    EQUAL(p->cur, 2);
    nowhere(tabs);
    tpanel_update(p);
    EQUAL(p->cur, 2);

    test_case("S extra cards");
    title.sub = 7;
    title.duel.tail.ext.n = 8;
    title.duel.tail.ext.card = cards;
    for (i = 0; i < 8; i++)
        cards[i].id = 500 + i;
    p->f2 = 1;
    p->mw.cursor_w = 300;
    p->mw.item_h = 23;
    p->mw.scroll = 0;
    p->mw.cursor = 3;
    saved_deck = 0;
    go(rows, HOST_ZONE('t', 'x', 'r'), 3, 0);
    text_update();
    EQUAL(saved_deck, 0);
    go(rows, HOST_ZONE('t', 'x', 'r'), 3, 1);
    text_update();
    EQUAL(saved_deck, 503);
    saved_deck = 0;
    nowhere(rows);
    text_update();
    EQUAL(saved_deck, 0);
}

void suite(void)
{
    menus();
    first_screens();
    options();
    decks();
    free_duel();
    panels();
}
