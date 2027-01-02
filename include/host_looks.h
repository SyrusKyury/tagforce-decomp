/* Pictures of the author for the people of the map and of the talks (platform/pc/looks.c): walking figures and expressions. Only for the port. */
#ifndef HOST_LOOKS_H
#define HOST_LOOKS_H
enum { HOST_LOOK_MAP /* of a character, on the map */, HOST_LOOK_FACE /* of a character: his big figure with an expression */, HOST_LOOK_STYLE /* something the player wears, on the map: number of a style */, HOST_LOOK_PORTRAIT /* of a character, large only */, HOST_LOOK_FIGURE /* his big figure, large only */, HOST_LOOK_KINDS };
#define HOST_LOOK_CELL_W 51
#define HOST_LOOK_CELL_H 84
#define HOST_LOOK_COLUMNS 7            /* he stands, and six steps */
#define HOST_LOOK_ROWS 4               /* he looks down left, up left, up right, down right */
#define HOST_LOOK_SIDE 512
/* A GIM of 512 x 512 with the cells one beside the other at its left top; 0: there is none. It stays where it is as long as it is asked for now and then. */
void *host_look_sheet(int kind, int number);
/* 1: it has only the first cell of each row, and is moved while he walks as the heads of the game are. */
int host_look_still(int kind, int number);
#define HOST_LOOK_PAGE 30              /* as an expression: the figure of his page in the list of duelists */
/* A GIM of 256 x 256, as host_character_figure; 0: the character has no picture for this expression (1 to 19, or HOST_LOOK_PAGE). */
void *host_look_face(int id, int face);
/* The large picture of one of these, a PNG, and how many times as large as that of the game it is: its bytes go to `to` unless that is 0. -> how many there are, 0 for none. */
int host_look_large(int kind, int number, int face, int *times, void *to);
#endif
