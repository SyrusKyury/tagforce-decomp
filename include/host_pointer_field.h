/* Click to walk in the rooms, for the port only (docs/features/F335/FEATURE.md, section 4.4). In f_player.c; game thread. */
#ifndef HOST_POINTER_FIELD_H
#define HOST_POINTER_FIELD_H

/* Once per frame while the player may act, before the buttons are read. A left click walks to the ground, or to a person and opens the
   action menu there; a double click runs; on the PDA of the HUD it opens the PDA. The right button walks to a person and talks, and
   opens the action menu everywhere else. Returns the buttons to add to the pad, and may turn the player. */
unsigned int fld_walk_mouse(void);
/* Ends the walk where the player stands. */
void fld_walk_cancel(void);
/* Beside the pointer, what its buttons would do there. While the player may act. */
void fld_tip_draw(void);
/* The PDA of the HUD, for host_pointer_zone. */
#define FIELD_ZONE_PDA HOST_ZONE('p', 'd', 'a')

#endif
