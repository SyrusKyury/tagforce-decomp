/* Characters made by the player (platform/pc/characters.c): each has one of the 26 numbers the game keeps and never uses. Only for the port. */
#ifndef HOST_CHARACTERS_H
#define HOST_CHARACTERS_H

#define HOST_CHARACTERS_MAX 26
#define HOST_CHARACTER_PLACES 64       /* lines in the timetable of one */
#define HOST_CHARACTER_NAME_MAX 20

/* id: the number of a character as in PlayerSlot.type and in the save (deck_slots). */
int host_character(int id);                    /* 1 for one of these */
int host_character_base(int id);               /* the character of the game that lends its model, voice, words and map figure; id itself for the others */
int host_character_rank(int id);               /* 1 red, 2 yellow, 3 blue, 4 teacher; 0 for the others */
int host_character_page(int id);               /* 1 to 3, the page of the list; 0 for the others */
int host_character_open(int id);               /* known from the start: in Free Duel at once */
unsigned short *host_character_name(int id);   /* UTF-16; 0 for the others */
void *host_character_portrait(int id);         /* a GIM of 64x128 with the picture in its corner, 51x84; 0 without one */

typedef struct HostPlace {
    int room;                                  /* 0: nowhere */
    int x, z, dir, walk;                       /* cell, 0..7, how far he walks around */
} HostPlace;
typedef struct HostWhen {
    int part, month, day;                      /* of the story: 1 to 3; month 1 (May) to 8 (December) */
    int slot, sunday;                          /* 1..73, quarters of an hour from 5:45 */
} HostWhen;
/* Where he is then: nowhere outside his days. 0 for the others. */
int host_character_place(int id, const HostWhen *when, HostPlace *out);

/* What he says in the story, in place of the words he borrows. TALK can depend on the line of the timetable that holds. */
enum { HOST_SAYS_TALK, HOST_SAYS_FIRST, HOST_SAYS_PARTNER, HOST_SAYS_JOINED, HOST_SAYS_GIFT, HOST_SAYS_CHALLENGE, HOST_SAYS_ACCEPT, HOST_SAYS_REFUSE, HOST_SAYS_BEATEN, HOST_SAYS_WON, HOST_SAYS_DRAW, HOST_SAYS };
/* One of his phrases for this moment, UTF-16; which: any number, it chooses among them. 0 when he has none. */
unsigned short *host_character_says(int id, int moment, const HostWhen *when, unsigned int which);

/* The talk that goes on, for the instructions of its script (src/libstory/s_ev.c). */
void host_talk_begin(int chr, int kind, int ev);
void host_talk_answer(int n);                  /* the player has chosen the answer n of a question, from 1 */
/* Character `item` says something: his own phrase, 0 when the words of the script hold, HOST_TALK_SILENT when he has said his own already. */
#define HOST_TALK_SILENT ((unsigned short *)-1)
unsigned short *host_talk_words(int item);
/* The Deck Recipe that a script speaks of: his own while he talks with borrowed words, if he has one. */
int host_talk_recipe(int recipe);

/* Where the player stands on the map, for the button of the page that keeps places. It lies in BOOT, see host_observer.h. The last one is the room as libstory
   knows it; libfield copies it to the first one while the player is on the map. */
extern volatile int host_here[7];              /* room (0: not on the map), x, z, dir, hour, minute, room of the story */

/* At the top of the four functions that draw a portrait at `scale` percent: the picture of one of these, as the whole pictures of the game are drawn. */
#define HOST_PORTRAIT(list, id, x, y, scale)                                                             \
    do {                                                                                                 \
        void *own = host_character_portrait(id);                                                         \
                                                                                                         \
        if (own != 0) {                                                                                  \
            list = dl_ambient_color(list, 0xFFFFFFFF);                                                   \
            list = dl_set_tex_filter(list, 1, 1);                                                        \
            list = gim_set_texture(list, own);                                                           \
            list = draw_set_offsets(list, 51, 84, (scale) * 51 / 100, (scale) * 84 / 100);               \
            return draw_sprite(list, x, (y) - (scale) * 6 / 100, 0, 0, 0, 0, 0);                         \
        }                                                                                                \
    } while (0)
#endif
