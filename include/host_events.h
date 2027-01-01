/* Events made by the player (platform/pc/events.c): scenes of the story on some of its days, written in the instructions of the game's own scripts. Only for the port. */
#ifndef HOST_EVENTS_H
#define HOST_EVENTS_H

#define HOST_EVENTS_MAX 150            /* each has a byte of the save */
#define HOST_EVENT_ENTRIES 32          /* where a script goes on after a duel: 3 for each */
#define HOST_EVENT_AFTER 60000         /* + number * HOST_EVENT_ENTRIES + entry: the number the game keeps during a duel; its own are below */

/* An instruction more than the game has, 10 bytes like the others. */
#define HOST_OP_DECK 0xC3F6            /* the deck of the opponent of the duel that was just prepared: a */
/* People on the map (host_stage.h). a: who, as scripts count them, 0 the player; b, c: a cell */
#define HOST_OP_PLACE 0xC3F7           /* he stands there, and comes when he is not in the room; d the direction, 0 to 7 */
#define HOST_OP_WALK 0xC3F8            /* d: 1 he runs, 2 the scene goes on meanwhile */
#define HOST_OP_TURN 0xC3F9            /* b: the direction, 8 towards the character c */
#define HOST_OP_GONE 0xC3FA            /* a 0: all that the scene has brought */
#define HOST_OP_WAIT 0xC3FB            /* a frames; 0: until everybody has arrived */
#define HOST_WALK_EVENT 0x40           /* how a walk ends when an event begins where the player steps (StFreeResult.kind) */

/* What an event leaves in its byte */
enum { HOST_EVENT_SEEN = 1, HOST_EVENT_WON = 2, HOST_EVENT_LOST = 4, HOST_EVENT_ANSWER = 8 /* times the answer to the first question, 1 to 5 */ };

typedef struct HostEventNow {
    int part, month, day, slot, sunday;    /* as HostWhen (host_characters.h) */
    int room;
    int x, z;                              /* the cell of the player, x -1 when he has not walked yet: nothing begins on a place then */
    int talk;                              /* the character the player talks to, 0: he walks around */
    unsigned char *seen;                   /* the bytes of the events */
    int stride;                            /* from one to the next */
    int (*friendship)(int item);           /* 1 to 9 */
} HostEventNow;

/* The script of the event that begins now, 0 for none; it counts as seen from here on. */
void *host_event_now(const HostEventNow *now);
/* One that begins on a place of the room would begin now. It does not count as seen. */
int host_event_here(const HostEventNow *now);
/* The same for the cell where the player is now; asked while he walks (src/libfield/f_scene.c). */
int host_event_step(int x, int z);
/* The one that goes on after a duel. after: what the game kept; result: 1 won, 2 lost, else a draw. 0: not one of these. */
void *host_event_after(int after, int result, unsigned char *seen, int stride);
/* script is one of these: its texts, as st_text_at wants them. */
int host_event_texts(const void *script, int *offsets, int *texts);
/* The answer to a question of script, from 1. */
void host_event_answer(const void *script, int n, unsigned char *seen, int stride);

#endif
