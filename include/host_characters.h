/* Characters made by the player (platform/pc/characters.c): each has one of the 26 numbers the game keeps and never uses. Only for the port. */
#ifndef HOST_CHARACTERS_H
#define HOST_CHARACTERS_H

#define HOST_CHARACTERS_MAX 64          /* 26 of his own, and changes to those of the game */
#define HOST_CHARACTER_PLACES 64       /* lines in the timetable of one */
#define HOST_CHARACTER_NAME_MAX 20

/* id: the number of a character as in PlayerSlot.type and in the save (deck_slots). */
int host_character(int id);                    /* 1 for one of these */
int host_character_changed(int id);            /* 1 for one of the game that the player has changed: his name, pictures, text, places and phrases are asked for below too; what is not changed is 0 */
int host_character_base(int id);               /* the character of the game that lends its model, voice, words and map figure; id itself for the others */
int host_character_rank(int id);               /* 1 red, 2 yellow, 3 blue, 4 teacher, 6 what the lists of the game call those of no dormitory; 0 for its own characters */
int host_character_page(int id);               /* 1 to 3, the page of the list; 0 for the others */
int host_character_open(int id);               /* known from the start: in Free Duel at once */
int host_character_friend(int id);             /* he can become a friend: page 1 */
int host_character_likes(int id, int sandwich); /* what a sandwich (1 to 50) is worth to him, in points of friendship; 0 for the others */
int host_character_taste(int id, int sandwich); /* its group, from 0: HOST_SAYS_FAVOURITE + this is what he says */
unsigned short *host_character_name(int id);   /* UTF-16; 0 for the others */
void *host_character_portrait(int id);         /* a GIM of 64x128: his face, 40x40 at (HOST_FACE_X, HOST_FACE_Y) where the small pictures of the game have it, and once more at (0, HOST_FACE_AGAIN); 0 without one */
#define HOST_FACE_X 5
#define HOST_FACE_Y 13
#define HOST_FACE_SIDE 40
#define HOST_FACE_AGAIN 88
void *host_character_figure(int id);           /* a GIM of 256x256, the big figure of the talks, and of his page when host_look_face(id, HOST_LOOK_PAGE) has none; 0 without one */
unsigned short *host_character_profile(int id); /* the text of his page, UTF-16; 0 without one */

typedef struct HostPlace {
    int room;                                  /* 0: nowhere */
    int x, z, dir, walk;                       /* cell, 0..7, how far he walks around */
} HostPlace;
typedef struct HostWhen {
    int part, month, day;                      /* of the story: 1 to 3; month 1 (May) to 8 (December) */
    int slot, sunday;                          /* 1..73, quarters of an hour from 5:45 */
    int friendship;                            /* 1 to 9: 1 + a level for each 1000 points */
} HostWhen;
/* Where he is then: nowhere outside his days. 0 for the others, and for a changed one when the game keeps him where it wants. */
int host_character_place(int id, const HostWhen *when, HostPlace *out);

/* The talks of ordinary days have the numbers up to this in the timetables; those above belong to scenes of the story. */
#define HOST_TALK_ORDINARY 11

/* What he says in the story, in place of the words he borrows. TALK can depend on the line of the timetable that holds. */
enum { HOST_SAYS_TALK, HOST_SAYS_FIRST, HOST_SAYS_PARTNER, HOST_SAYS_JOINED, HOST_SAYS_GIFT, HOST_SAYS_CHALLENGE, HOST_SAYS_ACCEPT, HOST_SAYS_REFUSE, HOST_SAYS_BEATEN, HOST_SAYS_WON, HOST_SAYS_DRAW,
       HOST_SAYS_FAVOURITE, HOST_SAYS_LOVES, HOST_SAYS_ENJOYS, HOST_SAYS_LIKES, HOST_SAYS_SOSO, HOST_SAYS_DISLIKES, HOST_SAYS_HATES, HOST_SAYS };     /* a sandwich, by how he likes it */
/* One of his phrases for this moment, UTF-16; which: any number, it chooses among those that fit best: made for this line of the timetable, then for this room, then for this
   friendship, then for these days. 0 when he has none. */
unsigned short *host_character_says(int id, int moment, const HostWhen *when, unsigned int which);

/* The expression that goes with the last phrase of host_character_says: 2 to 19 as in the scripts, 0: none was chosen. */
int host_character_said_face(void);

#define HOST_FRIENDSHIP_MOST 8000              /* as deck_slot_set_value */

/* The talk that goes on, for the instructions of its script (src/libstory/s_ev.c). */
void host_talk_begin(int chr, int kind, int ev);
int host_talk_answer(int n);                   /* the player has chosen the answer n of a question, from 1. 1: the script of an event of the player goes on in place of this one */
/* Character `item` says something: his own phrase, 0 when the words of the script hold, HOST_TALK_SILENT when he has said his own already. */
#define HOST_TALK_SILENT ((unsigned short *)-1)
unsigned short *host_talk_words(int item);
/* The Deck Recipe that a script speaks of: his own while he talks with borrowed words, if he has one. */
int host_talk_recipe(int recipe);

/* His figure in a talk, as libstory names it to libfield: the bust-ups of the game have small numbers. */
#define HOST_FIGURE 1000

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
/* The same where the game shows 64 x 64 of a portrait at 165 percent (x - 9, y - 21: dmgr_pt_draw_body, tpt_draw_body): his face fills them. */
#define HOST_PORTRAIT_64(list, id, x, y)                                                                 \
    do {                                                                                                 \
        void *own = host_character_portrait(id);                                                         \
                                                                                                         \
        if (own != 0) {                                                                                  \
            list = dl_ambient_color(list, 0xFFFFFFFF);                                                   \
            list = dl_set_tex_filter(list, 1, 1);                                                        \
            list = gim_set_texture(list, own);                                                           \
            list = draw_set_offsets(list, HOST_FACE_SIDE, HOST_FACE_SIDE, 64, 64);                       \
            return draw_sprite(list, (x) + 9, (y) + 21, 0, 0, HOST_FACE_AGAIN, 0, 0);                    \
        }                                                                                                \
    } while (0)
#endif
