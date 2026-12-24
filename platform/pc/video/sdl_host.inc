/* Included by window.c so both backends use the same presentation and scripted input. */
#include "sdl_window.h"
#include "dispatch.h"
#include <SDL3/SDL_opengl.h>
#include "../../../include/host_pointer.h"
#ifndef HOST_NO_POINTER_IMAGE
#include "../cursor.h"
#endif

static HostWindow view;
static SDL_GLContext context;
static int state, mapped, scale = 2;
#define win_w view.width
#define win_h view.height

int host_gfx_init(void)
{
    const char *size = getenv("TAGFORCE_SCALE");
    const char *hidden = getenv("TAGFORCE_HEADLESS");
    if (state)
        return state > 0;
    if (!SDL_IsMainThread())
        return 0;
    state = -1;
    if (size && atoi(size) > 0 && atoi(size) <= 32)
        scale = atoi(size);
    mapped = !hidden || strcmp(hidden, "1");
    if (!host_window_open(&view, scale, !mapped, true)) {
        fprintf(stderr, "window: SDL video unavailable: %s\n", SDL_GetError());
        return 0;
    }
    context = SDL_GL_CreateContext(view.window);
    if (!context) {
        fprintf(stderr, "window: SDL GL context unavailable: %s\n", SDL_GetError());
        host_window_close(&view);
        return 0;
    }
    SDL_GL_SetSwapInterval(0);
    state = 1;
    return 1;
}

/* The main thread keeps its context across scheduler yields. */
void host_gfx_bind(void) {}
void host_gfx_release(void) {}

/* The system draws the pointer from the image of cursor.h, or its own arrow. While the pad is in use there is none. Main thread. */
static void follow_pointer(void)
{
#ifndef HOST_NO_POINTER_IMAGE
    static SDL_Cursor *cursors[HOST_CURSOR_STATES];
    static int tried, shown = HOST_HINT_NORMAL - 2;
    const char *off = getenv("TAGFORCE_MOUSE");
    HostCursor image;
    int i, hint;

    if (off && !strcmp(off, "0"))
        return;                        /* no mouse: the arrow of the system stays */
    if (!tried) {
        tried = 1;
        if (host_cursor_chosen(&image)) {
            for (i = 0; i < HOST_CURSOR_STATES; i++) {
                SDL_Surface *s = SDL_CreateSurfaceFrom(image.size, image.size, SDL_PIXELFORMAT_RGBA32, image.image[i], image.size * 4);

                cursors[i] = s ? SDL_CreateColorCursor(s, image.hot_x, image.hot_y) : NULL;
                SDL_DestroySurface(s);
            }
            if (!cursors[0])
                fprintf(stderr, "POINTER_IMAGE: %s. The system arrow is used.\n", SDL_GetError());
        }
        host_cursor_free(&image);
    }
    hint = host_pointer_shown();
    if (hint == shown)
        return;
    shown = hint;
    if (hint < 0) {
        SDL_HideCursor();
        return;
    }
    if (cursors[0])
        SDL_SetCursor(hint < HOST_CURSOR_STATES && cursors[hint] ? cursors[hint] : cursors[0]);
    SDL_ShowCursor();
#endif
}

static void poll_window(void *unused)
{
    (void)unused;
    if (state <= 0 || !SDL_IsMainThread())
        return;
    host_window_poll(&view);
    follow_pointer();
    if (view.closed)
        _Exit(0);
}

void host_pump(void)
{
    host_video_call(poll_window, NULL);
}

int host_text_start(const char *init, int limit)
{
    if (state <= 0 || !mapped || !init || limit < 0)
        return 0;
    view.limit = limit < 63 ? limit : 63;
    snprintf(view.name, sizeof view.name, "%.*s", view.limit, init);
    view.buttons = 0;
    view.result = 0;
    view.editing = true;
    return 1;
}

int host_text_poll(char *out, int capacity)
{
    host_pump();
    if (view.editing)
        return 0;
    if (out && capacity > 0)
        snprintf(out, capacity, "%s", view.name);
    return view.result;
}

#define buttons view.buttons
#define text view.name
#define text_on view.editing
