/* Host characterization only. Link the original placement and target functions.
 * A matching legacy reference after four transitions is a limitation to record,
 * never an acceptance criterion for new instance handles. */
#include "duel.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

Duel duel;
DuelChain duel_chain;

void duel_place_monster(unsigned int player, int zone, DuelCard *card, unsigned short position, int up);
void duel_088A8BB0(DuelAct *action, unsigned int player, int zone);
int duel_088A9008(DuelAct *action, int index, unsigned int *location);

void duel_bzero(void *buffer, int length) {
    memset(buffer, 0, (size_t)length);
}

/* No field notifications in this isolated test. */
void duel_088DF554(unsigned int player, int zone, unsigned int event, int value) {
    (void)player;
    (void)zone;
    (void)event;
    (void)value;
}

int main(void) {
    DuelAct action = {0};
    DuelCard source = {.id = 4007, .uid_hi = 1};
    unsigned int location = 0;
    DuelCard *occupant = &duel.players[0].field[2].card;

    duel_place_monster(0, 2, &source, 0, 1);
    duel_088A8BB0(&action, 0, 2);
    assert(duel_088A9008(&action, 0, &location) == 1);
    assert(location == 0x0200);
    assert(duel_088A9008(&action, 1, NULL) == 0);
    location = 0;
    occupant->id = 0;
    assert(duel_088A9008(&action, 0, &location) == 0);
    assert(location == 0x0200); /* Coordinates were written even on rejection. */
    DuelCard other = source;
    other.uid_hi = 2;
    /* First placement of a different copy has the same placement count. */
    duel_place_monster(0, 2, &other, 0, 1);
    assert(duel_088A9008(&action, 0, NULL) == 0);

    for (int repeat = 1; repeat <= 4; ++repeat) {
        duel_place_monster(0, 2, &source, 0, 1);
        int accepted = duel_088A9008(&action, 0, NULL);
        printf("additional placements %d, legacy reference accepted %d\n", repeat, accepted);
        assert(accepted == (repeat == 4));
    }
    return 0;
}
