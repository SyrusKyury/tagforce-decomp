/* The mouse, for the port only (docs/features/F335/FEATURE.md, sections 4.3 and 6.1).

   A host thread posts what the mouse does. Once per pad read the game thread turns it into a snapshot that stays the same until
   the next pad read. Screens look at the snapshot and take the clicks they use, so one click has one effect.

   Game sources include this file inside #ifndef __MWERKS__. It needs no other header. */
#ifndef HOST_POINTER_H
#define HOST_POINTER_H

#define HOST_POINTER_LEFT 0x01
#define HOST_POINTER_RIGHT 0x02
#define HOST_POINTER_MIDDLE 0x04
#define HOST_POINTER_BUTTONS 0x07
#define HOST_POINTER_WHEEL 0x08    /* host_pointer_take only */
#define HOST_POINTER_LEFT_UP 0x10  /* host_pointer_take only: the left button went up */

/* What is under the pointer. A higher value wins when several are reported in one frame. */
#define HOST_HINT_HIDDEN (-1) /* host_pointer_shown only: the pad is in use or the mouse is off */
#define HOST_HINT_NORMAL 0
#define HOST_HINT_BUSY 1
#define HOST_HINT_CLICKABLE 2
#define HOST_HINT_REFUSED 3
#define HOST_HINT_DRAGGING 4

typedef struct HostPointer {
    short x, y;             /* game pixels, 0..479 and 0..271; where the press was, in a frame with a press */
    unsigned char inside;   /* the pointer is over the game picture */
    unsigned char active;   /* the mouse was used after the last pad button */
    unsigned char moved;    /* the position changed since the last frame */
    unsigned char held;     /* HOST_POINTER_* buttons now down */
    unsigned char pressed;  /* went down since the last frame */
    unsigned char released; /* went up since the last frame; not set when the window lost the pointer */
    unsigned char twice;    /* the press is the second of a double click */
    signed char wheel;      /* whole steps, positive = up, -8..8 */
} HostPointer;

/* ---- host side: one thread only ---- */

/* Window pixel to game pixel, with the rectangle of host_present. 1 inside the picture; otherwise 0 and *x, *y are not written.
   Pure, any thread. */
int host_pointer_map(int px, int py, int win_w, int win_h, int *x, int *y);
void host_pointer_post_move(int px, int py, int win_w, int win_h);
/* button: one HOST_POINTER_* button, others are ignored. It happens at the last posted position. */
void host_pointer_post_button(int button, int down);
void host_pointer_post_wheel(int steps);
/* The window lost the pointer or the focus: every button is up, without a release to act on. */
void host_pointer_post_leave(void);

/* ---- any thread ---- */

/* Off: the snapshot stays empty and the game sees only the pad. On at the start. */
void host_pointer_enable(int on);
/* HOST_HINT_* of the last complete frame. */
int host_pointer_shown(void);

/* ---- game thread ---- */

/* Starts a frame. pad_buttons: PSP buttons held on the keyboard or pad. cancel: the region's cancel button. now_ms: any steady
   clock, it may wrap. Returns the PSP buttons to add to the pad: cancel for one frame after a right click that no screen owns. */
unsigned int host_pointer_begin_frame(unsigned int pad_buttons, unsigned int cancel, unsigned int now_ms);
/* Instead of a frame, while a movie plays: `accept` when the left button is down or was clicked, otherwise 0. Nothing is left
   for the screen that comes after the movie. */
unsigned int host_pointer_movie_frame(unsigned int accept, unsigned int now_ms);
/* Plays a mouse from text instead of the real one, for tests: "poll:x,y:buttons[:polls][:wheel],..." in game pixels, with
   HOST_POINTER_* buttons as a number. Polls count the frames above from 0. An entry with a mistake is left out. Call it before
   the first frame; the text must stay valid. Null or empty: the real mouse. */
void host_pointer_script(const char *text);
/* Never null. Valid until the next frame starts: do not keep it. */
const HostPointer *host_pointer(void);
/* 1 if `what` (exactly one flag) happened in this frame and nobody took it yet. HOST_POINTER_WHEEL clears wheel: read it before. */
int host_pointer_take(int what);
/* Keeps the right button (or others) for the calling screen until the end of the next frame: call it in every frame. */
void host_pointer_own(int what);
/* 1 when the active pointer is in the rectangle; x + w and y + h are outside. */
int host_pointer_in(int x, int y, int w, int h);
/* Cell under the pointer, by rows, or -1. */
int host_pointer_grid(int x, int y, int cell_w, int cell_h, int cols, int rows);
/* While drawing: the thing `id` (0 or more) of `screen` is in this rectangle. It counts from the next frame on, for as long as the screen
   is drawn. What is drawn later is on top. `screen` is any number that no other screen uses: HOST_ZONE('b', 'a', 'g'). At most 256. */
#define HOST_ZONE(a, b, c) ((a) << 16 | (b) << 8 | (c))
void host_pointer_zone(int screen, int id, int x, int y, int w, int h);
/* The `id` under the pointer in the last drawn frame, or -1; also -1 when a thing of another screen is on top. */
int host_pointer_zone_at(int screen);
/* Where a thing was drawn. 0 when it was not, and nothing is written. */
int host_pointer_zone_place(int screen, int id, int *x, int *y, int *w, int *h);
/* For text that waits for the player: takes a left press anywhere in the picture. */
int host_pointer_advance(void);
/* Reports HOST_HINT_* for what is under the pointer. Call it in every frame. */
void host_pointer_hint(int state);

#endif
