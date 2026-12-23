#ifndef HOST_SDL_WINDOW_H
#define HOST_SDL_WINDOW_H

#include <SDL3/SDL.h>

/* Owned by the main thread. Publish snapshots to the scheduler separately. */
typedef struct {
    SDL_Window *window;
    unsigned int buttons;
    int width, height;
    bool closed;
    bool pointer_in;   /* the mouse is over the window */
    float wheel_rest;  /* part of a wheel step not sent yet */
    /* The existing font overlay accepts printable ASCII only. */
    char name[64];
    int limit, result;
    bool editing;
} HostWindow;

bool host_window_open(HostWindow *view, int scale, bool hidden, bool graphics);
void host_window_poll(HostWindow *view);
void host_window_close(HostWindow *view);

#endif
