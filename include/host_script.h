/* Card scripts written by hand, in the game. platform/pc/card_script.c runs them with the language of duel/lua; include/host_effects.h
   gives them the duel and carries out what they ask for. Only for the port.

   A script says once, when the cards are loaded, what kind of effect it is: that becomes a program like those of the editor
   (include/host_cards.h), so the game knows when, what it costs and which cards can be chosen. Its functions are called later:
   `condition` and the function of a continuous effect must not change anything, and `resolve` answers with a list of operations. */
#ifndef HOST_SCRIPT_H
#define HOST_SCRIPT_H

#define HOST_WHEN_SCRIPT 31        /* first byte of a script in the card file, instead of a program */
#define HOST_VERB_SCRIPT 36        /* an action that only chooses the cards `resolve` gets */
#define HOST_VERB_ALL_MONSTERS 100 /* operations that are no action of the editor */
#define HOST_VERB_ALL_SPELLS 101

/* Byte 1 of a program, beside 1 you may refuse and 2 in both players' turns. */
#define HOST_PROGRAM_NO_LIMIT 4
#define HOST_PROGRAM_CONDITION 8   /* the script has a `condition` */

#define HOST_SCRIPT_CARDS 5
#define HOST_SCRIPT_OPS 16

typedef struct HostPlace {
    int id;
    int player, zone;              /* 0-10 on the field, 0xB hand, 0xC extra deck, 0xD deck, 0xE Graveyard, 0xF banished */
    int face_up, defense;
    int atk, def;                  /* now; 0 where it has none */
} HostPlace;

typedef struct HostWorld {
    int (*find)(int uid, HostPlace *out, int stats);                /* 0: nowhere */
    int (*zone)(unsigned int p, int zones, unsigned short *uids, int room);  /* HOST_ZONE_*, 256 the Field Spell alone */
    int (*fits)(unsigned int p, int self, int uid, const unsigned char *filter, int printed);
    int lp[2];
    int turn, turn_player;
} HostWorld;

typedef struct HostScriptCall {
    const HostWorld *world;
    unsigned int p;                /* the player of the effect */
    int card;                      /* instances */
    int event;                     /* 0 none */
    unsigned int event_side;
    int n_targets, n_picks;
    unsigned short targets[HOST_SCRIPT_CARDS], picks[HOST_SCRIPT_CARDS];
} HostScriptCall;

typedef struct HostScriptOp {
    unsigned char verb, side;
    int n;
    int cards;
    unsigned short uid[16];
} HostScriptOp;

/* The programs of script `blob` for card `slot`, in place i; one more goes into `extra` (0..3, -1 none is free) when the script needs two.
   0 when the game cannot run it: the console says why. */
const unsigned char *host_script_load(int slot, int i, const unsigned char *blob, int extra);
const unsigned char *host_script_program(int slot, int i);
void host_script_forget(void);

/* g: a program of host_script_load. */
int host_script_condition(const unsigned char *g, const HostScriptCall *call);
int host_script_resolve(const unsigned char *g, const HostScriptCall *call, HostScriptOp *ops);  /* how many, -1 when it failed */
void host_script_aura(const unsigned char *g, const HostScriptCall *call, int *atk, int *def);

#endif
