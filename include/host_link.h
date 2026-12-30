#ifndef HOST_LINK_H
#define HOST_LINK_H
/* The port's ad hoc network (platform/pc/adhoc.c): the game's own wireless code, src/BOOT/net_*.c and netsync.c, runs unchanged on
   a link to one other game. Whoever has a link (platform/web/web_link.c: a WebRTC data channel) keeps to this:
     - host_link_out sends one message; the other side gets whole messages, all of them and in their order;
     - host_link_put hands over a message that has come, from any thread;
     - host_link_set says that the link is open: me is 1 for who made the room and 2 for who joined it; 0: closed. */
extern int (*host_link_out)(const void *data, int size);
void host_link_put(const void *data, int size);
void host_link_set(int me);
void host_link_cancel(void);           /* the player does not want to wait for a link any longer */
int host_link_wanted(void);            /* 1 while the game waits for a link, 2 while it uses one, else 0 */

/* The messages of a duel, between src/BOOT/netsync.c and src/libduel_eng/duel_net.c of the two games: all of them, in their order. begin: a new duel (netsync_set_mode);
   next: the size of the oldest one that has not been read, 0 for none. */
void host_duel_begin(void);
int host_duel_send(const void *data, int size);
int host_duel_next(void *data, int room);

/* src/libduel_mgr/dmgr_main.c says in every frame of a duel whether this player is asked something. host_link_duel: what it said since the last call,
   0 nothing (no duel, or the game does not run), 1 he is not asked, 2 he is. */
void host_link_asks(int asked);
int host_link_duel(void);

/* What a duel over the link tells the console (platform/pc/online_watch.c): the engine's state in every frame, and each message (out: 1 to the other side). */
enum { HOST_ONLINE_TURN, HOST_ONLINE_PHASE, HOST_ONLINE_OF, HOST_ONLINE_ME, HOST_ONLINE_ASKED, HOST_ONLINE_SCENE, HOST_ONLINE_COMMAND, HOST_ONLINE_QUEUED, HOST_ONLINE_BUSY, HOST_ONLINE_BUSY2,
       HOST_ONLINE_REMOTE, HOST_ONLINE_MSG, HOST_ONLINE_EV, HOST_ONLINE_CHOICE, HOST_ONLINE_SHOWN, HOST_ONLINE_PICKED, HOST_ONLINE_PART, HOST_ONLINE_STEP, HOST_ONLINE_CHAIN, HOST_ONLINE_CHAIN_OF,
       HOST_ONLINE_CHAIN_YES, HOST_ONLINE_LINKS, HOST_ONLINE_FLAGS, HOST_ONLINE_COUNT = HOST_ONLINE_FLAGS + 3 };
void host_online_step(const int *now);
void host_online_said(int out, const unsigned short *m, int words);
#endif
