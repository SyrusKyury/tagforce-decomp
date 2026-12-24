/* The menus of the deck editor with the mouse: the whole editor runs, in the order of its own loop, from the double click to the result. */
#include "check.h"
#include "libdeck.h"
#include "menu.h"
#include "host_pointer_deck.h"

#define CANCEL 0x2000
#define TRUNK 3

extern unsigned int pad[20];
extern int sounds, last_sound, partner, name_inputs, info_opened, mark_mode, help_lines;
extern unsigned short *name_target;
extern void (*name_done)(unsigned short *text, int r);
extern struct { unsigned short step; unsigned char focus : 2; unsigned short *order; unsigned char sort : 6, dir : 2; int base_y; MenuWidget *keys, *dirs; } *dk_sort_menu;
extern struct { unsigned short step, sstep; unsigned char focus : 2; unsigned short word[0x20], progress; MenuWidget *menu, *hist, *bar; } *dk_word;
extern MenuWidget dk_popup;
extern struct { int topic; void *a, *b, *c, *d, *e; int state, on_pages, topic_row, page; } dk_help;
extern struct { char before[0xD8]; int scroll, text_h, image_w, image_h, total; } dk_help_text;
int heap_used(void);
void heap_empty(void);
void dk_set_mode(unsigned short mode);
int dk_input(PadBits *pad);
void dk_draw_scene(void);
void *dk_help_draw(void *l);
int dk_help_pages_get_cur(void);
int dk_help_topics_get_cur(void);

static DkEnt ents[6][400];
static unsigned short order[6][400];
static unsigned int now;
static int list[64];

/* a frame is drawn, then the pad is read, then the loop of dk_main.c */
static void frame(void)
{
    if (dkv.help)
        dk_help_draw(list);
    else
        dk_draw_scene();
    pad[4] = pad[5] = 0x80;
    pad[2] = pad[3] = 0;
    sounds = last_sound = 0;
    pad[0] = pad[1] = host_pointer_begin_frame(0, CANCEL, now += 33);
    dk_update();
    dk_input((PadBits *)pad);
}

static void frames(int n)
{
    while (n-- > 0)
        frame();
}

static void move(int x, int y)
{
    host_pointer_post_move(x, y, 480, 272);
}

static void press(int button)
{
    host_pointer_post_button(button, 1);
    host_pointer_post_button(button, 0);
}

/* rests there for a frame, then clicks */
static void click(int x, int y)
{
    now += 5000;
    move(x, y);
    frame();
    press(HOST_POINTER_LEFT);
    frame();
}

static void editor(int mode)
{
    int i, k;

    host_pointer_post_leave();
    heap_empty();
    memset(&dkv, 0, sizeof(dkv));
    memset(dk_lists, 0, 0x3D4);
    for (i = 0; i < 6; i++) {
        DkList *l = &dk_lists[i];

        l->tab = i;
        l->ents = ents[i];
        l->order = order[i];
        l->sort = 1;
        l->n = l->count = l->total = i == 0 ? 42 : i == TRUNK ? 90 : 0;
        for (k = 0; k < l->n; k++) {
            memset(&ents[i][k], 0, 6);
            ents[i][k].id = 1000 * (i + 4) + k;
            ents[i][k].key = 500 - k;
            ents[i][k].count = 1;
            order[i][k] = k;
        }
    }
    partner = 1;
    mark_mode = name_inputs = info_opened = 0;
    dkv.pane[0].list = &dk_lists[0];
    dkv.pane[1].list = &dk_lists[TRUNK];
    menu_init(&dk_menu, 0);
    dk_set_mode(mode);
    dk_state = 0;
    dk_substep = 0;
    dk_help_page = 0;
    memset(&dk_flags, 0, 1);
    frame();
}

/* the action menu, opened by a double click on the third card of the first pane, or beside the cards */
static void action_menu(int mode, int card)
{
    DkLayout *lay;

    editor(mode);
    lay = &dkv.pane[0].lay;
    now += 5000;
    if (!card) {
        dk_lists[0].count = 1;
        dk_lists[0].n = 1;
    }
    if (dkv.pane[0].list_mode)
        move(lay->x + lay->row_x + 20, lay->y + lay->row_y + 2 * lay->row_h + 10);
    else
        move(lay->x + lay->grid_x + 2 * lay->cell_w + 10, lay->y + lay->grid_y + 10);
    frame();
    press(HOST_POINTER_LEFT);
    frame();
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(dk_state == 2 && dk_action != 0);
    frames(14);
    EQUAL(dk_action->menu->state, 3);
}

/* the middle of item i of a list window */
static void to_item(MenuWidget *m, int i, int *x, int *y)
{
    *x = m->def.x + m->def.pad_l + 4 + 40;
    *y = menu_cursor_y(&m->menu, &m->def) + 1 + m->item_h * i + m->item_h / 2;
}

/* the same in the action menu, with its two rules */
static void to_action(int k, int *x, int *y)
{
    to_item(dk_action->menu, dk_action->no_ent ? k - 2 : k, x, y);
    *y += (k > 1 && !dk_action->no_ent ? 4 : 0) + (k > 4 ? 4 : 0);
}

static void pick(int k)
{
    int x, y;

    to_action(k, &x, &y);
    click(x, y);
}

static void pick_sub(int i)
{
    int x, y;

    to_item(dk_action->sub, i, &x, &y);
    click(x, y);
}

static void actions(void)
{
    int i, x, y, card;

    test_case("the action menu: every item, by where it is drawn");
    for (card = 0; card < 2; card++) {
        for (i = card ? 0 : 2; i < 7; i++) {
            action_menu(5, card);
            to_action(i, &x, &y);
            move(x, y - 8);
            frame();
            EQUAL(dk_action->menu->cursor, i - (card ? 0 : 2));
            move(x, y + 8);
            frame();
            EQUAL(dk_action->menu->cursor, i - (card ? 0 : 2));
            frame();
            EQUAL(host_pointer_shown(), i > 4 && card ? HOST_HINT_REFUSED : HOST_HINT_CLICKABLE);
        }
    }
    action_menu(5, 1);
    move(dk_action->menu->def.x + 14, dk_action->menu->def.y + 40);
    dk_action->menu->cursor = 4;
    frame();
    EQUAL(dk_action->menu->cursor, 4);                    /* on the picture of the card, no item */

    test_case("what each item does");
    pick(0);
    frames(16);
    CHECK(info_opened == 1 && dk_state == 2);
    frames(20);
    pick(1);
    frames(14);
    CHECK(dk_state == 2 && dk_action->step == 0);
    pick(5);
    EQUAL(last_sound, 0x6215);                            /* no filter */
    pick(6);
    EQUAL(last_sound, 0x6215);                            /* nothing to take back */
    CHECK(dk_state == 2 && dk_action->step == 0);
    test_case("a click beside closes it, a right one too");
    click(20, 250);
    EQUAL(last_sound, 0x6214);
    frames(20);
    CHECK(dk_state == 0 && dk_action == 0);
    action_menu(5, 1);
    press(HOST_POINTER_RIGHT);
    frame();
    EQUAL(last_sound, 0x6214);
    frames(20);
    CHECK(dk_state == 0 && dkv.popup == 0);

    test_case("the deck's operations: a click beside goes back to the menu");
    action_menu(5, 1);
    pick(3);
    frames(30);
    CHECK(dk_action->step == 2 && dk_action->sub->state == 3);
    click(20, 250);
    EQUAL(last_sound, 0x6214);
    frames(20);
    CHECK(dk_state == 2 && dk_action->step == 0 && dk_action->sub == 0);
    pick(3);
    frames(30);
    pick_sub(4);
    frames(30);
    CHECK(name_inputs == 1 && name_target == (unsigned short *)dk_deck_name);
    test_case("the deck is cleared by the mouse alone, and the undo history with it");
    action_menu(5, 1);
    pick(3);
    frames(30);
    pick_sub(3);
    frames(50);
    CHECK(dk_state == 0 && dk_lists[0].n == 0);
}

static void undo(void)
{
    int side, n;

    test_case("the last move is taken back from the action menu");
    action_menu(5, 1);
    click(20, 250);
    frames(20);
    dkv.side = 0;
    n = dk_lists[0].n;
    side = dk_flight_quick();
    CHECK(side == 1);
    frames(20);
    CHECK(dk_lists[0].n == n - 1 && dk_undo_count == 1 && dk_state == 0);
    now += 5000;
    move(dkv.pane[0].lay.x + 20, dkv.pane[0].lay.y + 20);
    frame();
    press(HOST_POINTER_LEFT);
    frame();
    press(HOST_POINTER_LEFT);
    frames(15);
    CHECK(dk_state == 2);
    pick(6);
    frames(60);
    CHECK(dk_state == 0 && dk_lists[0].n == n && dk_undo_count == 0);
}

static void layouts(void)
{
    int i, x, y;

    test_case("the layout picker: resting shows, a click keeps, a click beside brings back");
    for (i = 0; i < 8; i++) {
        action_menu(5, 1);
        pick(4);
        frames(30);
        CHECK(dk_action->step == 3 && dk_action->sub->state == 3 && dk_action->sub->cursor == 5);
        x = dk_action->sub->def.x + dk_action->sub->def.pad_l + 4 + i % 4 * 36 + 16;
        y = menu_cursor_y(&dk_action->sub->menu, &dk_action->sub->def) + 1 + i / 4 * 20 + 8;
        move(x, y);
        frame();
        CHECK(dkv.mode == i && dk_action->step == 3);
        frame();
        EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
        if (i % 2) {
            press(HOST_POINTER_LEFT);
            frame();
            EQUAL(last_sound, 0x6213);
            frames(50);
            CHECK(dkv.mode == i && dk_state == 0);
        } else {
            click(20, 250);
            EQUAL(last_sound, 0x6214);
            frames(20);
            CHECK(dkv.mode == 5 && dk_state == 2 && dk_action->step == 0);
        }
    }
}

static void marks(void)
{
    int x, y;

    test_case("the marks: the pick, and yes in the question after it");
    action_menu(5, 1);
    pick(2);
    frames(30);
    pick_sub(3);
    frames(50);
    CHECK(dk_action->step == 4 && dk_action->sub->state == 3);
    pick_sub(2);
    frames(50);
    EQUAL(dk_action->step, 5); EQUAL(dk_action->sub->state, 3); EQUAL(mark_mode, 0);
    x = dk_action->sub->def.x + dk_action->sub->def.w / 2 - 0x46 + 30;
    y = menu_cursor_y(&dk_action->sub->menu, &dk_action->sub->def) + 1 + 10 + 12;
    click(x, y);
    frames(50);
    CHECK(mark_mode == 2 && dk_state == 0);
}

static void sorting(void)
{
    MenuWidget *keys;
    int i, x, y;

    test_case("the sort menu: resting sorts, the direction stands beside, a click keeps it");
    action_menu(5, 1);
    pick(2);
    frames(30);
    pick_sub(0);
    frames(40);
    CHECK(dk_state == 3 && dk_sort_menu->keys->state == 3);
    keys = dk_sort_menu->keys;
    for (i = 8; i >= 0; i--) {
        to_item(keys, i, &x, &y);
        move(x, y);
        frame();
        CHECK(keys->cursor == i && dk_lists[0].sort == i + 1);
    }
    to_item(keys, 3, &x, &y);
    move(x, y);
    frame();
    frame();
    to_item(dk_sort_menu->dirs, 1, &x, &y);
    move(x, y);
    frame();
    CHECK(dk_sort_menu->focus == 1 && dk_sort_menu->dirs->cursor == 1 && keys->cursor == 3);
    CHECK(dk_lists[0].sort == 4 && dk_lists[0].dir == 1 && dk_state == 3);
    CHECK(keys->no_cancel == 0 && dk_sort_menu->dirs->no_cancel == 1);
    to_item(keys, 2, &x, &y);
    move(x, y);
    frame();
    CHECK(dk_sort_menu->focus == 0 && keys->cursor == 2 && keys->no_cancel == 1 && dk_sort_menu->dirs->no_cancel == 0);
    press(HOST_POINTER_LEFT);
    frame();
    EQUAL(last_sound, 0x6213);
    frames(30);
    CHECK(dk_state == 0 && dk_lists[0].sort == 3 && dk_lists[0].dir == 1);
    test_case("a click beside both restores the order");
    action_menu(5, 1);
    pick(2);
    frames(30);
    pick_sub(0);
    frames(40);
    to_item(dk_sort_menu->keys, 6, &x, &y);
    move(x, y);
    frame();
    EQUAL(dk_lists[0].sort, 7);
    click(20, 250);
    EQUAL(last_sound, 0x6214);
    frames(30);
    CHECK(dk_state == 0 && dk_lists[0].sort == 1 && dk_lists[0].order[5] == 5);
}

static void filter_menu(int kind)
{
    int x, y;

    action_menu(5, 1);
    pick(2);
    frames(30);
    pick_sub(1);
    frames(40);
    CHECK(dk_state == 4 && dk_fmenu->step == 0 && dk_fmenu->kinds->state == 3);
    to_item(dk_fmenu->kinds, kind, &x, &y);
    click(x, y);
    frames(30);
    CHECK(dk_fmenu->step == 1 && menu_item_is_open(&dk_fmenu->vals->menu, &dk_fmenu->vals->def));
}

static void value(int i, int *x, int *y)
{
    MenuWidget *m = dk_fmenu->vals;

    *x = m->def.x + m->def.pad_l + 4 + i % m->count * m->item_w + 12;
    *y = menu_cursor_y(&m->menu, &m->def) + 1 + i / m->count * m->item_h + 12;
}

static void filters(void)
{
    int kind, i, n, x, y;
    MenuItemDef *d;

    test_case("the filter: every value of every kind");
    for (kind = 0; kind < 7; kind++) {
        filter_menu(kind);
        n = dk_filter_defs[kind + 1].last - dk_filter_defs[kind + 1].first + 1 - (kind == 6);
        for (i = 0; i < n; i++) {
            int v = dk_filter_defs[kind + 1].first + i;

            value(i, &x, &y);
            click(x, y);
            CHECK(dk_fmenu->mask[v >> 5] == 1u << (v & 31) && dk_fmenu->mask[!(v >> 5)] == 0);
            CHECK(dk_fmenu->col + dk_fmenu->page * dk_fmenu->vals->count == i && dk_fmenu->sub == 0);
            click(x, y);
            EQUAL(dk_fmenu->mask[v >> 5], 0);
        }
        value(n, &x, &y);                                 /* no value there, and in some kinds no cell */
        d = &dk_fmenu->vals->def;
        if (n % dk_fmenu->vals->count) {
            click(x, y);
            CHECK(dk_fmenu->mask[0] == 0 && dk_fmenu->mask[1] == 0 && dk_fmenu->sub == 0);
        }
        value(0, &x, &y);
        click(x, y);
        /* OK is drawn 60 wide in the middle between the margins (dk_draw_fmenu_values) */
        x = d->x + d->pad_l + 4;
        x += (d->x + d->w - x - d->pad_r - 5 - 60) / 2;
        y = d->y + d->h - d->pad_b - 5 - 24;
        move(kind % 2 ? x - 3 : x + 62, y + 12);
        frame();
        CHECK(dk_fmenu->page != 0xF);
        click(kind % 2 ? x + 2 : x + 57, kind % 3 ? y + 2 : y + 21);
        EQUAL(last_sound, 0x6213);
        frames(60);
        CHECK(dk_state == 0 && dkv.popup == 6 && dk_lists[0].filter == kind + 1);
        frames(20);
        /* the message has one button, in its middle */
        click(dk_popup.def.x + dk_popup.def.w / 2, menu_cursor_y(&dk_popup.menu, &dk_popup.def) + 1 + 10 + 12);
        frames(30);
        CHECK(dkv.popup == 0 && dk_state == 0);
    }
    test_case("a click beside the values goes back to the kinds, and there out");
    filter_menu(1);
    click(20, 250);
    EQUAL(last_sound, 0x6214);
    frames(30);
    CHECK(dk_state == 4 && dk_fmenu->step == 0);
    click(20, 250);
    frames(30);
    CHECK(dk_state == 0 && dk_lists[0].filter == 0 && dkv.popup == 0);
    test_case("resting on a value moves the cursor, and the pad goes on from there");
    filter_menu(1);
    value(7, &x, &y);
    move(x, y);
    frame();
    CHECK(dk_fmenu->col + dk_fmenu->page * 5 == 7 && last_sound == 0x6212 && dk_fmenu->mask[0] == 0);
    dk_fmenu->col = 0;
    frame();
    EQUAL(dk_fmenu->col, 0);
}

static void word_window(int with_words)
{
    unsigned short *words = (unsigned short *)((char *)dk_lists + 0x116);

    action_menu(5, 1);
    if (with_words) {
        words[0] = 'x';
        words[32] = 'y';
        words[64] = 'z';
    }
    pick(2);
    frames(30);
    pick_sub(2);
    frames(40);
    CHECK(dk_state == 5 && dk_word->step == 0);
}

static void searching(void)
{
    int x, y, fx, fy;

    test_case("the search: a click on the field asks for the word, one on OK searches");
    word_window(0);
    fx = dk_word->menu->def.x + dk_word->menu->def.pad_l + 4;
    fy = menu_cursor_y(&dk_word->menu->menu, &dk_word->menu->def) + 1;
    click(fx + 100, fy + 12);
    CHECK(name_inputs == 1 && name_target == dk_word->word && dk_word->focus == 0);
    dk_word->word[0] = 'q';
    name_done(dk_word->word, 1);
    frames(3);
    EQUAL(dk_word->focus, 2);
    move(fx + 10, fy + 12);
    frame();
    EQUAL(dk_word->focus, 0);
    move(fx + 0xD6 + 30, fy + 12);
    frame();
    CHECK(dk_word->focus == 2 && last_sound == 0x6212 && dk_word->step == 0);
    press(HOST_POINTER_LEFT);
    frame();
    EQUAL(last_sound, 0x6213);
    frames(80);
    CHECK(dk_state == 0 && dkv.popup == 6 && dk_lists[0].filter == 8);
    test_case("the last words: a click on one takes it");
    word_window(1);
    CHECK(dk_word->hist != 0);
    to_item(dk_word->hist, 1, &x, &y);
    now += 5000;
    move(x, y);
    press(HOST_POINTER_LEFT);                             /* without resting there first */
    frame();
    frames(12);
    CHECK(dk_word->word[0] == 'y' && dk_word->focus == 2 && dk_word->step == 0);
    to_item(dk_word->hist, 2, &x, &y);
    move(x, y);
    frame();
    frame();
    CHECK(dk_word->step == 1 && dk_word->hist->cursor == 2);
    move(fx + 100, fy + 12);                              /* back to the field */
    frame();
    CHECK(dk_word->step == 0 && dk_word->focus == 0 && dk_word->hist->no_cancel == 0 && dk_word->hist->cursor == 3);
    test_case("a click beside closes the search, also from the words");
    to_item(dk_word->hist, 0, &x, &y);
    move(x, y);
    frame();
    EQUAL(dk_word->step, 1);
    click(20, 250);
    EQUAL(last_sound, 0x6214);
    frames(30);
    CHECK(dk_state == 0 && dk_word == 0 && dk_lists[0].filter == 0);
}

static void help_open(int lines)
{
    editor(5);
    help_lines = lines;
    now += 5000;
    move(300, 100);
    frame();
    press(HOST_POINTER_MIDDLE);
    frame();
    EQUAL(dk_help_page, 0xFF);
    while (dk_help.state != 1)
        frame();
    frame();
    frame();
    CHECK(dkv.help && dk_help.on_pages == 1 && dk_help_pages_get_cur() == 0);
}

static void help_click(int x, int y)
{
    move(x, y);
    frame();
    press(HOST_POINTER_LEFT);
    frame();
}

static void help(void)
{
    int i, x, y, w, h;

    test_case("the help: a click selects a page, the way over them does not");
    help_open(40);
    move(60, 32 + 20 * 3 + 5);
    frame();
    CHECK(dk_help_pages_get_cur() == 0 && sounds == 0);
    frame();
    EQUAL(host_pointer_shown(), HOST_HINT_CLICKABLE);
    press(HOST_POINTER_LEFT);
    frame();
    CHECK(dk_help_pages_get_cur() == 3 && dk_help.page == 3 && last_sound == 0x6212);
    move(60, 32 + 20 * 1 + 5);
    host_pointer_post_wheel(-8);
    frame();
    CHECK(dk_help_pages_get_cur() == 4 && dk_help_text.scroll == 0);     /* the topic has five */
    move(62, 32 + 20 * 1 + 5);
    host_pointer_post_wheel(-1);
    frame();
    CHECK(dk_help_pages_get_cur() == 4 && dk_help_text.scroll == 0 && sounds == 0);
    host_pointer_post_wheel(8);
    frame();
    EQUAL(dk_help_pages_get_cur(), 0);
    test_case("the help: the text and its scroll bar");
    move(300, 100);
    host_pointer_post_wheel(-1);
    frame();
    CHECK(dk_help_text.scroll == -32 && dk_help_pages_get_cur() == 0);
    host_pointer_post_wheel(8);
    frame();
    EQUAL(dk_help_text.scroll, 0);
    move(465, 38 + 97);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    frame();
    CHECK(dk_help_text.scroll < -150 && dk_help_text.scroll > 195 - dk_help_text.total);
    move(300, 250);
    frame();
    EQUAL(dk_help_text.scroll, 195 - dk_help_text.total);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    move(300, 60);
    frame();
    EQUAL(dk_help_text.scroll, 195 - dk_help_text.total);
    test_case("the help: the topics, from their caption");
    CHECK(host_pointer_zone_place(HOST_ZONE('d', 'k', 'h'), 1, &x, &y, &w, &h));
    help_click(x + w / 2, y + h / 2);
    for (i = 0; i < 14; i++)
        frame();
    CHECK(dk_help.on_pages == 0);
    CHECK(!host_pointer_zone_place(HOST_ZONE('d', 'k', 'h'), 1, &x, &y, &w, &h));
    move(200, 34 + 20 * 4 + 5);
    frame();
    EQUAL(dk_help_topics_get_cur(), 4);
    host_pointer_post_wheel(-8);                          /* eleven topics of 20 pixels, and room for 199: the list moves up by 21 */
    frame();
    EQUAL(dk_help_topics_get_cur(), 10);
    frame();
    move(200, 34 + 5);
    frame();
    EQUAL(dk_help_topics_get_cur(), 1);
    host_pointer_post_wheel(8);
    frame();
    move(200, 34 + 20 * 4 + 6);
    frame();
    EQUAL(dk_help_topics_get_cur(), 4);
    move(20, 60);
    host_pointer_post_wheel(-1);
    frame();
    CHECK(dk_help_pages_get_cur() == 0 && dk_help_topics_get_cur() == 4);
    move(200, 34 + 20 * 4 + 5);
    press(HOST_POINTER_LEFT);
    for (i = 0; i < 30; i++)
        frame();
    CHECK(dk_help.on_pages == 1 && dk_help.topic == 13 + 4);
    CHECK(host_pointer_zone_place(HOST_ZONE('d', 'k', 'h'), 1, &x, &y, &w, &h));
    help_click(x + w / 2, y + h / 2);
    for (i = 0; i < 14; i++)
        frame();
    help_click(20, 200);                                  /* beside the topics */
    for (i = 0; i < 30; i++)
        frame();
    CHECK(dk_help.on_pages == 1 && dk_help.topic == 13 + 4 && dk_help.state == 1);
    test_case("the help: leaving");
    CHECK(host_pointer_zone_place(HOST_ZONE('d', 'k', 'h'), 2, &x, &y, &w, &h));
    help_click(x + w / 2, y + h / 2);
    for (i = 0; i < 30; i++)
        frame();
    CHECK(!dkv.help && dk_help_page == 0 && dk_state == 0 && dkv.popup == 0);
    help_open(5);
    press(HOST_POINTER_RIGHT);
    for (i = 0; i < 30; i++)
        frame();
    CHECK(!dkv.help && dk_help_page == 0 && dkv.popup == 0);
}

void suite(void)
{
    actions();
    undo();
    layouts();
    marks();
    sorting();
    filters();
    searching();
    help();
}
