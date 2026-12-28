/* Who wants to know what happens in a duel: platform/pc/duel_log.c. It lies in BOOT with the other settings of the player, because every load of a module
   of the game puts the module's own variables back (platform/pc/module.c). */
#ifndef HOST_OBSERVER_H
#define HOST_OBSERVER_H
enum {
    HOST_WATCH_START,                  /* a new duel: everything is empty */
    HOST_WATCH_STEP,                   /* the duel goes one step on; a: 0 before it, 1 after it, 2 after it and a command was carried out */
    HOST_WATCH_ATTACK,                 /* a: player, b: his zone, c: player who is attacked, d: his zone, 5 without a monster */
    HOST_WATCH_CHOICE                  /* the computer has weighed a move: a: player, b: kind + 8 * argument (host_think.h), c: card, d: points; HOST_WATCH_CHOSEN in a: it makes this one */
};
#define HOST_WATCH_CHOSEN 16
extern void (*host_observer)(int what, int a, int b, int c, int d);
extern volatile int host_hands_shown;  /* to try cards out: the opponents' hands are seen, as with a card that reveals them. No rule asks for it */
extern volatile int host_voices;               /* the voices of the characters are heard in every language, not only in Japanese (src/BOOT/sndapi.c) */
extern volatile int host_computer_tries;       /* the computer tries its moves before it makes one (host_think.h), in place of the game's own computer. Off: the game decides, with its lists of cards */
#endif
