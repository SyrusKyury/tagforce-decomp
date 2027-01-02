/* What the player wears (platform/pc/styles.c): a whole costume, or a head, its colour and clothes that go together. Only for the port. */
#ifndef HOST_STYLES_H
#define HOST_STYLES_H

#define HOST_STYLES_MAX 160            /* each has a cell of the save */
enum { HOST_STYLE_FULL, HOST_STYLE_HEAD, HOST_STYLE_CLOTHES, HOST_STYLE_HAIR /* drawn by the author, in place of that of the head */, HOST_STYLE_KINDS };
#define HOST_STYLE_COLOURS 10          /* of every head */
#define HOST_STYLE_WIG 100             /* HostLook.colour of a hair of the author: this + its number - HOST_STYLE_FIRST */
#define HOST_STYLE_FIRST 60            /* the number of the first style of the author */
#define HOST_STYLE_OWN 0x7001          /* the number of a model drawn by the author (host_looks.h) */
#define HOST_STYLE_DRAWN 0x100         /* host_style_model of something drawn by the author: this + its number */
#define HOST_STYLE_SPRITE 0x7000       /* the number of a model made of a head and clothes, for charmap_lookup2 */

typedef struct HostLook {
    int made;                          /* 1: of pieces */
    int full, head, clothes;           /* numbers of styles */
    int colour;                        /* of the hair: below HOST_STYLE_COLOURS a palette of the game, then the tints of HOST_TINT_HAIR, from HOST_STYLE_WIG on a hair of the author */
    int skin, dye;                     /* tints of the skin and of the clothes, 0 as they are drawn */
} HostLook;

/* Colours that the pieces are painted in (include/host_style_field.h). The save keeps their places in the list: new ones go to the end. */
enum { HOST_TINT_HAIR, HOST_TINT_SKIN, HOST_TINT_CLOTHES, HOST_TINT_PARTS };
/* The name of the i-th one and its colour as 0xRRGGBB (which may be 0); 0 past the end. */
const char *host_tint(int part, int i, unsigned int *rgb);
int host_tint_count(int part);

/* The cell of a style in the save (src/BOOT/save.c): 1 what it needs was done, 2 it is his: bought or a present; the upper byte of the first seven is what he wears, those of the next 21 are the looks he keeps. It lies where the game keeps nothing. */
unsigned short *host_style_cell(int number);

int host_style_count(int kind);
int host_style_at(int kind, int i);    /* its number, in the order of the file; -1 past the end */
unsigned short *host_style_name(int number);
unsigned short *host_style_hint(int number);     /* what it needs, in words; 0 when nothing is said */
int host_style_open(int number);       /* he can wear it */
int host_look_wig(const HostLook *look);          /* the number of his hair when the author drew it, else 0 */
/* Full: a character of the game, 1 the player himself, or HOST_STYLE_DRAWN + its number. Head: 0 to 9. Clothes: 0 red, 1 yellow, 2 blue, 3 those of the girls. */
int host_style_model(int number);

/* ---- the shop (include/host_style_shop.h) */
int host_style_sold(int number);       /* it has a price, and it is sold today */
int host_style_price(int number);      /* today */
int host_style_usual_price(int number);
int host_style_on_sale(int number);    /* today it costs less than else, or it is there only for some days */
int host_style_ready(int number);      /* sold, not his yet, and what it needs is done */
void host_style_give(int number);      /* it is his, whatever it needs */
enum { HOST_STYLE_SAY_ENTER, HOST_STYLE_SAY_BOUGHT, HOST_STYLE_SAY_POOR, HOST_STYLE_SAY_SALE, HOST_STYLE_SAYS };
unsigned short *host_style_say(int which);       /* what the girl of the shop says */

void host_styles_check(void);          /* unlocks those whose conditions hold now; they stay unlocked */
void host_look_get(HostLook *out);     /* only what there is and may be worn, else what he had at the beginning */
void host_look_set(const HostLook *look);
#define HOST_LOOKS 3                   /* looks that he can keep, in the upper bytes of the next cells */
int host_look_kept(int i, HostLook *out);          /* 0: nothing is kept there */
void host_look_keep(int i, const HostLook *look);
int host_style_worn(int number);
void host_look_with(HostLook *out, int number);  /* what he wears, with this one on, which he may not have */
/* The pieces of HOST_STYLE_SPRITE, as charmap_lookup2 gives those of a student. */
void host_style_pieces(int *head, int *body, int *colour);
void host_look_pieces(const HostLook *look, int *head, int *body, int *colour);

/* His portrait, 51 x 84 as those of the students: made by the map (include/host_style_field.h) each time he changes. 0 for the picture of the game. */
void *host_style_portrait(void);
/* The same of him with the style number on; the shop shows it. Made from the sheets of the map (f_player.c); 0 when they are not there. */
int host_style_consider(int number);
void *host_style_considered(void);
void host_style_fade(int which);       /* the picture of host_style_canvas in grey: something he cannot wear yet */
/* The 64 x 128 pixels of the portrait (0) or of the other one (1), RGBA; host_style_drawn says that they are there. */
unsigned int *host_style_canvas(int which);
void host_style_drawn(int which, int there);
#endif
