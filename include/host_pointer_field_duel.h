/* The mouse on the field of a duel, for the port only (docs/features/F335/FEATURE.md, section 4.5). In dd_scene_mode.c; game thread. */
#ifndef HOST_POINTER_FIELD_DUEL_H
#define HOST_POINTER_FIELD_DUEL_H

#include "libduel_draw.h"

/* The card or zone under the pointer in the last drawn frame, as dd_cursor_get gives a location. 0 when there is none, the field is not
   drawn, or the input is off. Hand cards win over the field. */
int dd_mouse_location(DdLoc *out);
/* Puts the cursor there when the mouse moved, with the cursor's sound, and shows the state of the pointer. Call it once per frame while the
   d-pad could move the cursor. */
void dd_mouse_hover(void);
/* 1 when the player had the field since the last call. A lesson locks the duel by not updating it, while its panels still run. */
int dd_mouse_field_ran(void);

#endif
