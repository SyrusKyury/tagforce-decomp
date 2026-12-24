/* What the tests of the three card lists share. */
#ifndef SCREENS_H
#define SCREENS_H
#include "check.h"
#include "host_pointer.h"

#define ACCEPT 0x4000
#define CANCEL 0x2000

extern unsigned int pad[20];           /* game.c: down, trig, release, rep, stick x and y */
extern int sounds, last_sound, menus;

void frame(void);                      /* a new frame with nothing on the pad */
void point(int x, int y);
void click(void);
void hold(int down);
int at_zone(int screen, int id);       /* the pointer goes to the middle of a drawn place; 0 when it is not there */

void album_screen(void);
void limit_screen(void);
void recipe_screen(void);
#endif
