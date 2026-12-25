/* moves_test NUMBER...   for each number of the option: how many pictures a move of a card takes and in how many of them the duel waits, whether the
   card is then in its place, and the marking of a zone. */
#include "dd_d1.h"
#undef memset
#undef memcpy
#include "tiny.h"

static int option;
unsigned int cfg_get_bits_1_3_4(void) { return option; }
static int waits, over;
void req_flag_set(int i) { waits += i == 0; }
void dd_cobj_tick(DdCobj *o, float dt);
float dd_move_time(void);


int sel_start(int side, int a, int zone, void (*done)(int, int, int));
void sel_begin(void), sel_update(void);
static void chosen(int p, int a, int z) { over = 1; }

void start(int *stack)
{
    static DdCobj card;
    int i, n;

    for (i = 1 + 1; i <= stack[0]; i++) {
        option = ((char *)stack[i])[0] - '0';
        memset(&card, 0, sizeof card);
        card.dur = dd_move_time();
        card.a1 = 1;
        card.pos1.x = 100.0f;
        waits = over = 0;
        for (n = 0; n < 1000 && card.t < card.dur; n++) dd_cobj_tick(&card, 1.0f / 30.0f);
        number(n); say(" "); number(waits); say(" "); number(card.pos.x); say(" ");
        waits = over = 0;
        sel_start(0, 0, 0, chosen);
        sel_begin();
        for (n = 0; n < 1000 && !over; n++) sel_update();
        number(n); say("\n");
    }
    sys(1, 0, 0, 0);
}
