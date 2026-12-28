/* The page of a character of the player in the list of duelists. See figures_test.c. */
#include "check.h"
#include "game.h"
#include "libcharalist.h"

int value_to_tier(int v) { return v == 49 ? 1 : v >= 2 && v < 9 ? 1 : v < 41 ? 2 : 3; }
typedef struct DeckSlotLike { int count; } DeckSlotLike;
void *deck_slot_get(int i);
void shown_now(int *n, int *x, int *y);
unsigned int *cl_draw_bustup(unsigned int *list, ClEntry *e);
void cl_costume_anim(void);
void cl_profile_measure(ClEntry *e);
static unsigned char memory[0x8000];
static int used;
void *heap_alloc(void *h, int n) { void *p = memory + used; (void)h; used += (n + 15) & ~15; return p; }
int deck_slot_get_level(int i) { return i == 49 || i == 5 ? 3 : 0; }
int charmap_lookup(int id, int *rank) { (void)id; *rank = 0; return 0; }
void host_recipes_unlock(void) { }
int font_wtext_lines(int w, unsigned short *t) { (void)w; return t[0] == 'H' ? 0x3000 : 1; }
void list_suite(void);

void list_suite(void)
{
    unsigned int list[4];
    int n, x, y;
    ClEntry *e;

    test_case("page 1: he is there with his dormitory and his text, without a voice test");
    cl.mode = 3;
    cl_list_build();
    EQUAL(cl.count[0], 2); EQUAL(cl.count[1], 0);
    e = cl_entry(0, 1);
    CHECK(e != 0 && e->id == 49 && !e->simple);
    EQUAL(e->u.info->n, 1); EQUAL(e->u.info->rank[0], 2); EQUAL(e->u.info->voice, 0);
    CHECK(e->u.info->text[0] != 0 && e->u.info->text[0][0] == 'H');
    cl_profile_measure(e); EQUAL(cl.scroll_max, 0x3000 - 0x2640);
    test_case("his figure slides in to the right of the text, and no file is read");
    cl_bust.ready = 1;
    cl.anim = 12; shown_now(&n, &x, &y);
    cl_draw_bustup(list, e);
    shown_now(&n, &x, &y); EQUAL(n, 1); EQUAL(x, 262); EQUAL(y, 16);
    cl.cursor[0] = 1; cl_costume_anim();
}
