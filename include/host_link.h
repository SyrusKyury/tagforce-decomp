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

/* src/libduel_eng/duel_net.c has looked at the record of the other player: the next message of the duel can take its place. */
void host_link_read(void);

/* src/libduel_mgr/dmgr_main.c says in every frame of a duel whether this player is asked something. host_link_duel: what it said since the last call,
   0 nothing (no duel, or the game does not run), 1 he is not asked, 2 he is. */
void host_link_asks(int asked);
int host_link_duel(void);
#endif
