/* The windows of a lesson for the test, which game.c must not see: its header names functions of the field differently. */
#include "libtutorial.h"

MenuWidget *quit_box(void) { return &tut.quit; }
MenuWidget *lesson_box(void) { return &tutbox.box; }
int quitting(void) { return tut.quit_open; }
int windows_shown(void) { return tut.show_windows; }
int window_slot(void) { return tut.window; }
void lesson_clear(void) { memset(&tut, 0, sizeof(tut)); }
