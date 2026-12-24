/* What the tests of the small screens share. */
#ifndef SCREENS_H
#define SCREENS_H
#include "check.h"
#include "host_pointer.h"

#define ACCEPT 0x4000
#define CANCEL 0x2000

extern unsigned int pad[20];           /* game.c: down, trig, release, rep, stick x and y */
extern int sounds, last_sound, started_module, waited;
extern void (*every_frame)(void);

void frame(void);                      /* a new frame with nothing on the pad */
void point(int x, int y);
void click(void);
void hold(int down);
void at_zone(int screen, int id);      /* the pointer goes to the middle of a drawn place */
void run_labo(void);

void password_screens(void);
void machine_screens(void);
void lab_screens(void);
void record_screen(void);
void duelist_screen(void);
void lesson_screen(void);
#endif
