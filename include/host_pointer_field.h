/* Click to walk in the rooms, for the port only (docs/features/F335/FEATURE.md, section 4.4). In f_player.c; game thread. */
#ifndef HOST_POINTER_FIELD_H
#define HOST_POINTER_FIELD_H

/* Once per frame while the player may act, before the buttons are read. A left click walks to the ground or to a person, a double click
   runs, the right button opens the action menu. Returns the buttons to add to the pad: Triangle when a walk to a person or an event has
   arrived, the accept button for the menu. It may turn the player. */
unsigned int fld_walk_mouse(void);
/* Ends the walk where the player stands. */
void fld_walk_cancel(void);

#endif
