/* The 3D field behind the cards (src/libduel_draw/dd_field.c) with Field Spells of the player, which have no background on the disc. */
#include "check.h"
#include "dd_d1.h"

#define OWN 4011                       /* a card of the player; 0x1323 and 0x169F are Field Spells of the game */

void dd_field_init(void);
void dd_field_update(float dt);
int dd_field_set(int id);
int dd_field_cur_id(void);

static int loaded[2], used[2] = { -1, -1 }, wrong, transitions;
static void (*waiting[4])(void);
static int model[64];

int host_card_slot(int id) { return id == OWN ? 7 : -1; }
/* the two places of dd_cache.c: a background is there one call after it was asked for */
void *dd_bg_get(int id)
{
    int i;

    if (id != 0 && id != 0x1323 && id != 0x169F)
        wrong++;                       /* a file that is not on the disc */
    for (i = 0; i < 2; i++)
        if (used[i] == id)
            return loaded[i]++ ? model : 0;
    for (i = 0; i < 2; i++)
        if (used[i] < 0) {
            used[i] = id;
            loaded[i] = 0;
            return 0;
        }
    return 0;
}
void dd_bg_release(int id) { int i; for (i = 0; i < 2; i++) if (used[i] == id) used[i] = -1; }
int dd_bg_filelist(int id, int *a, int *b, int *c, int *d) { (void)id; *a = *b = *c = *d = 1; return 1; }
void dd_fx_transition(int kind, int id, void (*cb)(void), int arg) { (void)id; (void)arg; waiting[kind] = cb; transitions++; }
unsigned int *gfx_get_state(void) { static unsigned int s[4] = { 0, 1 }; return s; }
Model *model_load(void *data, void **anims) { (void)data; (void)anims; return (Model *)model; }
float model_anim_frame(Model *m) { (void)m; return 0.0f; }
void dd_field_on_clear(void) { dd_field.cleared = 1; }
void dd_field_on_load(void) { dd_field.loaded = 1; }

static void frames(int n)
{
    int k;

    while (n--) {
        dd_field_update(1.0f);
        for (k = 0; k < 2; k++) {
            void (*cb)(void) = waiting[k];

            waiting[k] = 0;
            if (cb)
                cb();
        }
    }
}

static int shown(void)
{
    DdFieldSlot *s = &dd_field.slot[dd_field.cur];

    return s->state == 3 && s->model && dd_field.slot[1 - dd_field.cur].state == 0 ? s->id : -1;
}

void suite(void)
{
    int before;

    test_case("the game's own Field Spells");
    dd_field_init();
    frames(10);
    EQUAL(shown(), 0);
    dd_field_set(0x1323);
    frames(10);
    EQUAL(shown(), 0x1323);
    dd_field_set(0x169F);
    frames(10);
    EQUAL(shown(), 0x169F);
    dd_field_set(0);
    frames(10);
    EQUAL(shown(), 0);

    test_case("one of the player leaves the usual field, and so does its end");
    before = transitions;
    dd_field_set(OWN);
    frames(10);
    EQUAL(shown(), 0);
    dd_field_set(0);
    frames(10);
    CHECK(shown() == 0 && transitions == before);
    dd_field_set(0x1323);
    frames(10);
    EQUAL(shown(), 0x1323);

    test_case("one of the player after one of the game");
    dd_field_set(OWN);
    frames(10);
    EQUAL(shown(), 0);

    test_case("several in one moment");
    dd_field_set(0x1323);
    dd_field_set(OWN);
    dd_field_set(0);
    frames(30);
    EQUAL(shown(), 0);
    dd_field_set(0x1323);
    frames(1);
    dd_field_set(OWN);
    dd_field_set(0x169F);
    frames(30);
    EQUAL(shown(), 0x169F);
    EQUAL(wrong, 0);
}
