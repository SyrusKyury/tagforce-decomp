/* The whole duels of tests/game-duel/random_duel.c with the game's queue of scenes: each card has every video.
   random_scenes CARDS_FILE CARDS SEED DUELS        one line per duel as there, with the number of videos of all duels so far before the next one */
#include "lab.h"
static void with_scenes(void);
#define start start_of_the_random_duels
#define lab_start(deck, seed, first, type) (lab_start(deck, seed, first, type), with_scenes())
#include "../../game-duel/random_duel.c"
#undef start
#undef lab_start
#include "scenes.h"

void duel_host_cb_set(void (*cb)(void));
extern void (*duel_host_cb)(void);
static void (*player)(void);                                             /* the answers of lab.c */
static void host_with_scenes(void)
{
    draw();
    player();
    dmgr_event_dispatch();
    shown[0] = 0;
}
static void with_scenes(void)
{
    if (player != 0 && duel_host_cb != host_with_scenes) { say("videos "); number(plays); say("\n"); }
    player = duel_host_cb;
    duel_host_cb_set(host_with_scenes);
    dmgr_event_reset();
}

void start(int *stack)
{
    header.kind = 5;
    header.partner_mode = 1;
    header.slot[0].type = 1;
    header.slot[1].type = header.slot[2].type = header.slot[3].type = 5;
    start_of_the_random_duels(stack);
}
