/* Whole duels in the game's own engine (src/libduel_eng) without the rest of the game: no disc, no screen. A robot answers for both players.
   Used by tests/game-duel/random_duel.c and by the test duels of the card editor's page. */
#ifndef LAB_H
#define LAB_H

/* What happened, for lab_event. A place is player * 16 + zone, the zone as the engine numbers it: 0-4 monsters, 5-9 Spells and Traps, 10 Field
   Spell, 11 hand, 12 extra deck, 13 deck, 14 Graveyard, 15 banished; LAB_NOWHERE for a card that came to be or is gone (a Token). */
enum {
    LAB_TURN,                          /* player, number of the turn */
    LAB_PHASE,                         /* player, 0 draw, 1 Standby, 2 Main 1, 3 battle, 4 Main 2, 5 End */
    LAB_MOVE,                          /* card, place it leaves, place it goes to, 1 face-up + 2 defense */
    LAB_FACE,                          /* card, place, 0, 1 face-up + 2 defense */
    LAB_LP,                            /* player, before, after */
    LAB_USE,                           /* card, player, place: an effect or a Spell or Trap is activated */
    LAB_ATTACK,                        /* card, card it attacks or 0, player */
    LAB_STATS,                         /* card, place, ATK, DEF: they have changed on the field */
    LAB_COUNTERS,                      /* card, place, number */
    LAB_END                            /* 1 the first player wins, 2 the other, 3 nobody; the reason of each (duel_0884D050) */
};
#define LAB_NOWHERE 32

/* The program around it gives these. */
void lab_event(int kind, int a, int b, int c, int d);

typedef struct LabDeck {
    int n_main, n_extra;
    unsigned short main[60], extra[15];
} LabDeck;

/* The cards of the player come from the file of platform/pc/cards.c. type: who answers, 0 the robot as the person does, 1 the computer player. */
void lab_start(const LabDeck decks[2], unsigned int seed, int first, const int type[2]);
/* One step of the engine. 0 the duel goes on, 1 it is over. */
int lab_step(void);
/* 0, or what is wrong with the state of the duel: a card in two places or lost, a number out of its range, a question nobody can answer. */
const char *lab_wrong(void);

#endif
