/* The deck lessons with the mouse, for the port only (docs/features/F335/FEATURE.md, section 4.6). A lesson says which buttons the player
   may use (dt.btn_mask2) and counts what he does. So the mouse asks here before it does what a button does: a thing whose button the
   lesson blocks stays blocked, and what the mouse does counts as the buttons it stands for. Include it inside #ifndef __MWERKS__, after
   libdeck_tutorial.h. The functions are in dt_input.c. */
#ifndef DT_MOUSE_H
#define DT_MOUSE_H

#include "host_pointer_deck.h"

/* The lesson waits for the player, and he uses the mouse. */
int dt_mouse_turn(void);
/* The lesson lets the player use all of these buttons. */
int dt_mouse_may(unsigned int buttons);
/* The d-pad could bring a cursor (dx, dy) places away. dt_mouse_go also counts the steps; dt_mouse_can only asks. */
int dt_mouse_can(int dx, int dy);
int dt_mouse_go(int dx, int dy);
/* The button is pressed in this frame, or refused with a sound when the lesson blocks it. */
void dt_mouse_press(unsigned int button);
/* dt_mouse_press was used in this frame: a window that reads the pad itself has to read dt.pad. */
int dt_mouse_pressed(void);
/* The pad for such a window. */
PadState *dt_mouse_pad(void);
/* The pointer rests on a place (dx, dy) away from the cursor of a window, 0 and 0 for the cursor's own. 1 when the cursor has to go there.
   The click is taken, and is the accept button; a click on a place that the lesson does not let the player reach is refused. */
int dt_mouse_place(int dx, int dy);
/* The list of a window, and its OK, YES and NO. A click beside the window is the cancel button. */
void dt_mouse_rows(MenuWidget *m);
void dt_mouse_buttons(MenuWidget *m);
void dt_mouse_beside(MenuWidget *m);
int menu_mouse(MenuWidget *m);         /* src/BOOT/menu_widget.c */
/* A click that ends a wait for the accept or cancel button. */
int dt_mouse_goes_on(void);

/* The list whose tab is under the pointer, or -1, and its pane. */
int dt_mouse_tab(int *side);
/* The pictures of the buttons the player may use, dt_main.c: the button under the pointer, or 0. */
unsigned int dt_mouse_picture(void);

#endif
