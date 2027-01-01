/* What the player wears (platform/pc/styles.c): a whole costume, or a head, its colour and clothes that go together. Only for the port. */
#ifndef HOST_STYLES_H
#define HOST_STYLES_H

#define HOST_STYLES_MAX 160            /* each has a cell of the save */
enum { HOST_STYLE_FULL, HOST_STYLE_HEAD, HOST_STYLE_CLOTHES, HOST_STYLE_KINDS };
#define HOST_STYLE_COLOURS 10          /* of every head */
#define HOST_STYLE_SPRITE 0x7000       /* the number of a model made of a head and clothes, for charmap_lookup2 */

typedef struct HostLook {
    int made;                          /* 1: of pieces */
    int full, head, clothes;           /* numbers of styles */
    int colour;
} HostLook;

/* The cell of a style in the save (src/BOOT/save.c): 1 it was unlocked; the upper byte of the first five is what he wears. It lies where the game keeps nothing. */
unsigned short *host_style_cell(int number);

int host_style_count(int kind);
int host_style_at(int kind, int i);    /* its number, in the order of the file; -1 past the end */
unsigned short *host_style_name(int number);
unsigned short *host_style_hint(int number);     /* what it needs, in words; 0 when nothing is said */
int host_style_open(int number);       /* he can wear it */
/* Full: a character of the game, or 1 the player himself. Head: 0 to 9. Clothes: 0 red, 1 yellow, 2 blue, 3 those of the girls. */
int host_style_model(int number);

void host_styles_check(void);          /* unlocks those whose conditions hold now; they stay unlocked */
void host_look_get(HostLook *out);     /* only what there is and may be worn, else what he had at the beginning */
void host_look_set(const HostLook *look);
int host_style_worn(int number);
/* The pieces of HOST_STYLE_SPRITE, as charmap_lookup2 gives those of a student. */
void host_style_pieces(int *head, int *body, int *colour);

/* His portrait, 51 x 84 as those of the students: made by the map (include/host_style_field.h) each time he changes. 0 for the picture of the game. */
void *host_style_portrait(void);
unsigned int *host_style_canvas(void); /* 64 x 128 pixels of it, RGBA; host_style_drawn says that they are there */
void host_style_drawn(int there);
#endif
