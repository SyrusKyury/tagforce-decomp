/* Two more rows in the menu that opens on the map with the accept button (talk, bag, PDA...): Save and Next day (docs/features/F489). Only for
   the port. */
#ifndef HOST_MENU_H
#define HOST_MENU_H

/* The rows by number, as the menu counts them: those of the game are 0 to 5. */
enum { HOST_TAB_SAVE = 6, HOST_TAB_NEXT_DAY };
#define HOST_TABS 8
#define HOST_TAB_ASKS 7                /* a state of FieldScTab, after those of the game: the question of the next day */

/* The reasons to end the walk: the first is new for the story, the other is the bed of the game, the next morning in the player's room. */
#define HOST_WALK_SAVE 23
#define HOST_WALK_BED 11

/* States of the story, after those of the game (story_update). */
enum { HOST_STORY_SAVE = 0x35, HOST_STORY_SAVING };

int host_next_day_allowed(void);       /* f_hud.c */

#endif
