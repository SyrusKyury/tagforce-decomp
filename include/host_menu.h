/* Two more rows in the menu that opens while walking around, the PDA: Save and Next day (docs/features/F489). Only for the port. */
#ifndef HOST_MENU_H
#define HOST_MENU_H

/* The rows. Those of the game are 0 to 4 and its last one, which was 5. */
enum { HOST_ROW_SAVE = 5, HOST_ROW_NEXT_DAY, HOST_ROW_LAST, HOST_ROWS };
#define HOST_ROW_HEIGHT 24             /* 32 for the six rows of the game: eight fill the same place */
#define HOST_ROWS_UNFOLD (HOST_ROWS * 2)       /* pictures until all are there */

#define HOST_PDA_SAVE 13               /* a state of FieldPda: the walk ends to save */
/* Results of fcal_update, after those of the game, and the reason to end the walk that is new for the story. */
enum { HOST_MENU_SAVE = 6, HOST_MENU_NEXT_DAY = 7 };
#define HOST_WALK_SAVE 23
#define HOST_WALK_BED 11               /* the game's own: the next morning in the player's room */

/* States of the story, after those of the game (story_update). */
enum { HOST_STORY_SAVE = 0x35, HOST_STORY_SAVING };

void fcal_free(void);
int host_next_day_allowed(void);       /* f_pdaparts.c */
void fpda_ask(unsigned short *text);   /* f_pdamenu.c: a yes or no question over the menu */
void *host_draw_row(void *list, int x, int y, int row, unsigned int icon, unsigned int alpha, unsigned short *text, int sel, int blink);      /* f_pdapage.c */

#endif
