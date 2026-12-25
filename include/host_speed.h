/* Extreme: the speed of the duel's animations above the highest one of the game (docs/features/F482). Only for the port.
   The option in the save (cfg_get_bits_1_3_4) has two bits. Extreme takes the place and the number of the slowest speed, 0. */
#ifndef HOST_SPEED_H
#define HOST_SPEED_H

/* 1 to 3 the speeds of the game, 4 Extreme: a number that grows with the speed, for comparisons and formulas. */
static inline int host_speed_level(int value) { return value == 0 ? 4 : value; }

/* The place in the option screens, 0 to 3 from the slowest to the fastest, and back. */
static inline int host_speed_place(int value) { return (value + 3) & 3; }
static inline int host_speed_value(int place) { return (place + 1) & 3; }

#define HOST_SPEED_EXTREME 3                       /* its place */
#define HOST_SPEED_TEXT (-1)                       /* and the number of its name among the texts of the game */
static unsigned short host_speed_extreme[] = { 'E', 'x', 't', 'r', 'e', 'm', 'e', 0 };

#endif
