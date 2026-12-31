/* The mouse on the screens of the wireless duel (src/libtitle/t_fd*.c), for the port only: what can be clicked there. The drawing code reports the places, the input code asks for them. */
#ifndef TITLE_MOUSE_H
#define TITLE_MOUSE_H
#include "host_pointer.h"

int title_mouse(int screen, int *hover);        /* t_tmenu.c */

#define TFD_SCREEN HOST_ZONE('t', 'f', 'd')
/* A place in the room, a seat, a thing to choose, a card: each with its number to add. START: the button below at the right. */
enum { TFD_PLACE, TFD_SEAT = 10, TFD_CHOICE = 20, TFD_CARD = 30, TFD_START = 40, TFD_GIVE, TFD_LEAVE, TFD_SURE };
#define TFD_START_ZONE() host_pointer_zone(TFD_SCREEN, TFD_START, 0x147, 0xF2, 0x97, 0x17)

#define TDL_SCREEN HOST_ZONE('t', 'd', 'l')     /* t_duel.c */
enum { TDL_SEAT, TDL_SIDE = 20, TDL_START = 30, TDL_RANDOM, TDL_RULES };   /* a seat and a side have a number to add */

#endif
