/* Events made by the player (platform/pc/events.c): scenes of the story on some of its days, written in the instructions of the game's own scripts. Only for the port. */
#ifndef HOST_EVENTS_H
#define HOST_EVENTS_H

#define HOST_EVENTS_MAX 150            /* each has a byte of the save */
#define HOST_EVENT_ENTRIES 32          /* where a script goes on after a duel: 3 for each */
#define HOST_EVENT_AFTER 60000         /* + number * HOST_EVENT_ENTRIES + entry: the number the game keeps during a duel; its own are below */

/* An instruction more than the game has, 10 bytes like the others. */
#define HOST_OP_DECK 0xC3F6            /* a deck of the duel that was just prepared: a; b whose: 0 the opponent, 1 the second opponent, 2 the partner */
/* People on the map (host_stage.h). a: who, as scripts count them, 0 the player; b, c: a cell */
#define HOST_OP_PLACE 0xC3F7           /* he stands there, and comes when he is not in the room; d the direction, 0 to 7 */
#define HOST_OP_WALK 0xC3F8            /* d: 1 he runs, 2 the scene goes on meanwhile */
#define HOST_OP_TURN 0xC3F9            /* b: the direction, 8 towards the character c */
#define HOST_OP_GONE 0xC3FA            /* a 0: all that the scene has brought */
#define HOST_OP_WAIT 0xC3FB            /* a frames; 0: until everybody has arrived */
/* Conditions in a scene. An IF goes on right after it when they hold, else after its ELSE; each has an ELSE and an END. */
#define HOST_OP_IF 0xC3FC              /* a: the first condition of the event's list, b: how many, c 1: one of them is enough */
#define HOST_OP_ELSE 0xC3FD
#define HOST_OP_END 0xC3FE
#define HOST_OP_STYLE 0xC3FF           /* something to wear (host_styles.h): a its number, b 1: he puts it on */
#define HOST_OP_MUSIC 0xC400           /* a: 0 that of the room, 1 none, 2 the track b of the game (1 to 23, st_remap_8124b0), 3 the piece b of the author (host_music.h) */
#define HOST_OP_ROOM 0xC401            /* a: another room, in which the scene goes on; 0: the scene is over and the player is on the map of the island */
#define HOST_OP_PICTURE 0xC402         /* a: the picture a - 1 of the author over the whole screen (host_pictures.h), 0: none */
#define HOST_OP_TAKE 0xC403            /* b copies of the card a leave the collection of the player */
#define HOST_OP_JOIN 0xC3F3            /* of the game (op_partner_join): a goes around with the player, who has nobody yet */
#define HOST_OP_SANDWICH 0xC3A1        /* of the game (op_card_del): b 2: the player has one sandwich a less */
#define HOST_EVENT_PARTNER 1000        /* + a character, as HostEventNow.talk: the player has asked him to be his partner */
#define HOST_MARK 15                   /* an exclamation mark, as a kind of bubble (include/host_mark_field.h) */
#define HOST_WALK_EVENT 0x40           /* how a walk ends when an event begins where the player steps (StFreeResult.kind) */

/* What an event leaves in its byte */
enum { HOST_EVENT_SEEN = 1, HOST_EVENT_WON = 2, HOST_EVENT_LOST = 4, HOST_EVENT_ANSWER = 8 /* times the answer to the first question, 1 to 5 */ };

/* How often it happens. ONCE and it is over; AGAIN: as long as its days last, each time the player comes, steps there or talks; MUST: once, and until then the clock stands still */
enum { HOST_EVENT_ONCE, HOST_EVENT_AGAIN, HOST_EVENT_MUST };

/* What a condition looks at. who: a character (2 to 151), the number of an event, or a card; the others have none. */
enum { HOST_EVENT_IF_FRIENDSHIP = 1, HOST_EVENT_IF_STORY /* his level: 1 + how many of his own scenes are over */, HOST_EVENT_IF_EVENT, HOST_EVENT_IF_DATE /* month * 100 + day */, HOST_EVENT_IF_TIME /* 1 to 73 */, HOST_EVENT_IF_MONEY,
       HOST_EVENT_IF_CARD, HOST_EVENT_IF_WON /* duels against him */, HOST_EVENT_IF_LOST, HOST_EVENT_IF_PARTNER, HOST_EVENT_IF_KNOWN, HOST_EVENT_IF_CHANCE /* 1 to 100 */, HOST_EVENT_IF_MEDALS, HOST_EVENT_IF_RANK_WON /* who: 1 red, 2 yellow, 3 blue, 4 teachers; duels won against all of them */, HOST_EVENT_IF_STYLE /* who: a style (host_styles.h); he can wear it */, HOST_EVENT_IF_WORN, HOST_EVENT_IF_SANDWICH /* who: a sandwich, 1 to 50 */,
       HOST_EVENT_IF_KINDS };

typedef struct HostEventNow {
    int part, month, day, slot, sunday;    /* as HostWhen (host_characters.h) */
    int room;
    int x, z;                              /* the cell of the player, x -1 when he has not walked yet: nothing begins on a place then */
    int talk;                              /* the character the player talks to, 0: he walks around; see HOST_EVENT_PARTNER */
    unsigned char *seen;                   /* the bytes of the events */
    int stride;                            /* from one to the next */
    int (*friendship)(int item);           /* 1 to 9 */
} HostEventNow;

/* Somebody of an event that waits in a room now stands there and nowhere else. 1: where, in out (room, x, z, direction); 2: nowhere, he only speaks in it. 0: nothing is asked of him. */
int host_event_calls(const HostEventNow *now, int item, int *out);
/* An event waits for the player to talk to him. */
int host_event_waits(const HostEventNow *now, int item);
/* Whether the event of this script shows its mark when it begins. */
int host_event_marked(const void *script);
/* The script of the event that begins now, 0 for none; it counts as seen from here on. */
void *host_event_now(const HostEventNow *now);
/* The player has gone out of the room (x -1) or stands in this cell: what has happened there and can happen again waits again. */
void host_event_left(int x, int z);
/* The room in which the n-th event waits that shows a mark and has not happened yet; 0: no more. where: the room of somebody now, 0 for none */
int host_event_place(const HostEventNow *now, int n, int (*where)(int item));
/* An event that has to happen today, between now and the quarter of an hour `to` (73: the end of the day): the quarter where it begins, 0 for none. reach: whether the player can come to this
   character, or with item 0 into this room, for one that he cannot reach stops nothing. name: that of the event. */
int host_event_must(const HostEventNow *now, int to, int (*reach)(int item, int room), const unsigned short **name);
/* A script that only says that this event comes first. */
void *host_event_notice(const unsigned short *name);
/* One that begins on a place of the room would begin now. It does not count as seen. */
int host_event_here(const HostEventNow *now);
/* The same for the cell where the player is now; asked while he walks (src/libfield/f_scene.c). */
int host_event_step(int x, int z);
/* A list of conditions as the files have them (platform/pc/events.c). */
#define HOST_CONDITION_BYTES 12
int host_condition_ok(const unsigned char *row);
int host_conditions_hold(const unsigned char *rows, int n, int any);
/* src/libstory/s_ev.c: what that is now. For an event: what it has left (HOST_EVENT_*), 0 before it has happened. */
int host_event_value(int kind, int who);
/* script[pc] is an IF or an ELSE of an event: the instruction before the one that comes next. */
int host_event_branch(const void *script, int pc);
/* The calendar of the PDA: the name of the n-th event that is marked on that day of the story, 0 when there are not so many. */
unsigned short *host_event_calendar(int part, int month, int day, int n);
unsigned short *host_event_on_day(int month, int day, int n);      /* the same for the part of now */
/* The one that goes on after a duel. after: what the game kept; result: 1 won, 2 lost, else a draw. 0: not one of these. */
void *host_event_after(int after, int result, unsigned char *seen, int stride);
/* script is one of these: its texts, as st_text_at wants them. */
int host_event_texts(const void *script, int *offsets, int *texts);
/* The answer to a question of script, from 1. */
void host_event_answer(const void *script, int n, unsigned char *seen, int stride);

#endif
