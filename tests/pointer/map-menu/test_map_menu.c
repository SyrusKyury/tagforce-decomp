/* The menu that opens on the map with the accept button: the rows of the game, Save and Next day (docs/features/F489). The menu, its window and
   the question are the game's own code. */
#include "check.h"
#include "libfield.h"
#include "host_menu.h"

#define ACCEPT 0x4000
#define CANCEL 0x2000
#define DOWN 0x40

extern unsigned int pad[20];                              /* game.c */
extern int day_part, chapter, bag, text_asked, last_sound, texts_drawn, dim;
extern unsigned short *text_drawn[16];
int host_pointer_begin_frame(unsigned int down, unsigned int cancel, unsigned int ms);
void fld_sctab_open(void);
void fld_sctab_update(int *cmd, int *arg, int *picked);
void fld_sctab_draw(void);
void fld_sctab_reset(void);

int def_y(MenuItemDef *def) { return def->y + def->pad_t; }

static int cmd, arg, picked;
static FieldScTab *const t = &field_scene_tab;

static void frame(unsigned int press)
{
    host_pointer_begin_frame(0, CANCEL, 0);
    pad[0] = pad[1] = pad[3] = press;
    pad[4] = pad[5] = 0x80;
    if (cmd == 6)
        fld_sctab_update(&cmd, &arg, &picked);
    pad[0] = pad[1] = pad[3] = 0;
}

static void rest(void)
{
    int i;

    for (i = 0; i < 40; i++)
        frame(0);
}

static void open(void)
{
    fld_sctab_reset();
    cmd = 6;
    arg = -1;
    last_sound = 0;
    fld_sctab_open();
    rest();
}

static void pick(int row)
{
    open();
    while (row--)
        frame(DOWN);
    frame(ACCEPT);
    rest();
}

static int is(const unsigned short *text, const char *want)
{
    int i;

    for (i = 0; want[i] && text[i] == (unsigned char)want[i]; i++)
        ;
    return text[i] == 0 && want[i] == 0;
}

void suite(void)
{
    /* the rows without the way out: 0 talk, 1 show the deck, 2 the bag, 4 the PDA */
    int out, i;

    for (out = 0; out < 2; out++) {
        ((FieldCtx *)fld_ctx_get())->x14 = !out;
        test_case(out ? "seven rows: the game leaves one of its six out" : "without the way out");
        open();
        EQUAL(t->w1.count, 6 + out);
        CHECK(t->w1.def.y + t->w1.def.h <= 272);
        texts_drawn = dim = 0;
        fld_sctab_draw();
        EQUAL(texts_drawn, 6 + out);
        CHECK(is(text_drawn[4], "Save") && is(text_drawn[5], "Next day") && dim == 0);
        CHECK(t->w1.item_w >= 8 + 8 * 9);                 /* game.c: a letter is 9 pixels */
        test_case("the rows of the game do what they did");
        pick(0);
        CHECK(cmd == 0x17 && arg == 2);
        pick(1);
        CHECK(cmd == 0x17 && arg == 5);
        bag = 0;
        pick(2);
        CHECK(bag == 1 && t->state == 2);
        pick(3);
        EQUAL(cmd, 0xB);
        if (out) {
            pick(6);
            CHECK(t->state == 5 && text_asked == 0x66);
            rest();
            frame(ACCEPT);
            rest();
            CHECK(cmd == 0x17 && arg == 1);
        }
        open();
        frame(CANCEL);
        rest();
        EQUAL(cmd, 0);

        test_case("Save ends the walk");
        for (i = 0; i < 2; i++) {
            day_part = i * 3;                             /* always there */
            pick(4);
            CHECK(cmd == 0x17 && arg == HOST_WALK_SAVE && t->state == 0);
        }
        day_part = 0;

        test_case("Next day asks");
        pick(5);
        CHECK(cmd == 6 && t->state == HOST_TAB_ASKS && text_asked == 0x67);
        rest();
        CHECK(cmd == 6 && t->state == HOST_TAB_ASKS);
        frame(ACCEPT);
        rest();
        CHECK(cmd == 0x17 && arg == HOST_WALK_BED && t->state == 0);
        pick(5);
        frame(CANCEL);
        rest();
        CHECK(cmd == 6 && t->state == 0 && t->w1.cursor == 5);          /* no: back in the menu */
        frame(CANCEL);
        rest();
        EQUAL(cmd, 0);

        test_case("no next day where there is no bed");
        for (i = 0; i < 6; i++) {
            day_part = i < 5 ? i : 1;
            chapter = i == 5;
            pick(5);
            CHECK((t->state == HOST_TAB_ASKS) == (i < 2) && cmd == 6);
            EQUAL(last_sound, i < 2 ? 0x6213 : 0x6215);
            rest();
            if (i < 2) {
                frame(CANCEL);
                rest();
            }
            texts_drawn = dim = 0;
            fld_sctab_draw();
            EQUAL(dim, i >= 2);
        }
        day_part = chapter = 0;
    }
}
