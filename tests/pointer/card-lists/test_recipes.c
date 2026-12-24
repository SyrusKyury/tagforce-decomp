#include "librecipe_viewer.h"
#include "screens.h"

#define PARTS HOST_ZONE('r', 'v', 'w')
enum { ROW, TAB = 10, BAR = 20, CARD = 32 };

void recipe_viewer_draw(void);
int recipe_viewer_update(void);
void rv_select(void);

/* A saved deck: 16 cards in the main deck, 9 in the side deck and 2 in the extra deck, numbered from the number of the deck. */
SaveRec *sysstate_rec_get(int deck)
{
    static SaveRec rec;
    int i;

    rec.used = 1;
    rec.recipe.n_main = 16;
    rec.recipe.n_side = 9;
    rec.recipe.n_extra = 2;
    for (i = 0; i < 16; i++)
        rec.recipe.main_ids[i] = 5000 + deck + i;
    for (i = 0; i < 9; i++)
        rec.recipe.side_ids[i] = 5100 + i;
    for (i = 0; i < 2; i++)
        rec.recipe.extra_ids[i] = 5200 + i;
    return &rec;
}

void recipe_load(int n, RecipeData *d)
{
    *d = sysstate_rec_get(n)->recipe;
}

static void step(int press, int wheel)
{
    if (press)
        click();
    if (wheel)
        host_pointer_post_wheel(wheel);
    recipe_viewer_draw();
    frame();
    recipe_viewer_update();
}

static void go(int id, int press, int wheel)
{
    rv.shown = 60;
    menus = 0;
    recipe_viewer_draw();
    CHECK(at_zone(PARTS, id));
    step(press, wheel);
}

void recipe_screen(void)
{
    int i;

    test_case("recipe viewer: the list");
    rv.mode = 0;
    rv.state = 3;
    rv.tab = 0;
    rv.n_recipes = 3;
    rv.scroll.max = 0x2000;
    rv_select();
    go(ROW + 4, 0, 0);
    CHECK(rv.pos[0].cursor == 0 && sounds == 0);          /* hovering does not change the deck */
    go(ROW + 4, 1, 0);
    CHECK(rv.pos[0].cursor == 4 && rv.osk == 0 && menus == 0 && rv.grid.c.main[0].id == 5000 + 4);
    go(ROW + 4, 1, 0);
    CHECK(menus == 1);
    rv.osk = 0;
    go(ROW + 4, 0, -2);
    CHECK(rv.pos[0].top == 2 && rv.pos[0].cursor == 2 && rv.grid.c.main[0].id == 5000 + 4);
    go(ROW + 4, 0, -8);
    CHECK(rv.pos[0].top == 10 && rv.pos[0].cursor == 0 && rv.grid.c.main[0].id == 5000 + 10);
    for (i = 0; i < 6; i++)
        go(ROW + 4, 0, -8);
    EQUAL(rv.pos[0].top, 42);
    point(288, 45);
    hold(1);
    step(0, 0);
    EQUAL(rv.pos[0].top, 0);
    point(288, 45 + 213);
    step(0, 0);
    EQUAL(rv.pos[0].top, 42);
    hold(0);
    point(288, 45);
    step(0, 0);
    EQUAL(rv.pos[0].top, 42);
    point(50, 100);
    step(1, -1);
    CHECK(rv.scroll.pos == 0x400 && rv.pos[0].top == 42);

    test_case("recipe viewer: the cards");
    go(CARD + 1 * 32 + 3, 0, 0);
    CHECK(rv.state == 4 && rv.grid.row == 1 && rv.grid.col == 3 && !rv.info && rv.scroll.card == rv.grid.c.main[10].id);
    go(CARD + 4 * 32 + 6, 0, 0);
    CHECK(rv.grid.row == 4 && rv.grid.col == 6);
    go(CARD + 5 * 32 + 1, 0, 0);
    CHECK(rv.grid.row == 5 && rv.grid.col == 1);
    go(CARD + 6 * 32 + 1, 0, 0);
    CHECK(rv.grid.row == 6 && rv.grid.col == 1 && rv.scroll.card == rv.grid.c.extra[1].id);
    go(CARD + 6 * 32 + 1, 0, 0);
    EQUAL(sounds, 0);
    point(400, 140);                                      /* no card there */
    i = rv.scroll.pos;
    step(1, -1);
    CHECK(rv.state == 4 && !rv.info && rv.scroll.pos == (unsigned int)i);
    go(CARD + 0 * 32 + 2, 1, 0);
    CHECK(rv.info && rv.grid.row == 0 && rv.grid.col == 2);
    rv.info = 0;
    go(ROW + 2, 0, 0);
    EQUAL(rv.state, 4);
    go(ROW + 2, 1, 0);
    CHECK(rv.state == 3 && rv.pos[0].cursor == 2 && menus == 0);
    go(CARD + 0 * 32 + 2, 1, 0);                          /* straight from the list */
    CHECK(rv.info && rv.state == 4);
    rv.info = 0;

    test_case("recipe viewer: tabs");
    go(TAB + 1, 0, 0);
    EQUAL(rv.tab, 0);
    go(TAB + 1, 1, 0);
    CHECK(rv.tab == 1 && rv.state == 3 && last_sound == 0x621B);
    CHECK(!at_zone(PARTS, TAB + 2));
    go(ROW + 2, 0, -3);
    EQUAL(rv.pos[1].top, 0);
    go(TAB + 0, 1, 0);
    EQUAL(rv.tab, 0);
    rv.mode = 1;                                          /* saving: the player's decks only */
    for (i = 0; i < 4; i++)
        step(0, 0);
    CHECK(!at_zone(PARTS, TAB));
}
