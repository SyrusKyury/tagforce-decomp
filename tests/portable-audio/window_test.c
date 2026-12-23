#include "video/sdl_window.h"
#include <SDL3/SDL_main.h>
#undef NDEBUG
#include <assert.h>
#include "../../include/host_pointer.h"

/* The pointer service, replaced by a note of what the window posts. */
static struct {
    int moves, x, y, w, h;
    int buttons, button, down;
    int wheels, steps;
    int leaves;
} posted;

void host_pointer_post_move(int x, int y, int w, int h)
{
    posted.moves++;
    posted.x = x;
    posted.y = y;
    posted.w = w;
    posted.h = h;
}

void host_pointer_post_button(int button, int down)
{
    posted.buttons++;
    posted.button = button;
    posted.down = down;
}

void host_pointer_post_wheel(int steps)
{
    posted.wheels++;
    posted.steps += steps;
}

void host_pointer_post_leave(void)
{
    posted.leaves++;
}

static void send(HostWindow *view, SDL_Event *event)
{
    assert(SDL_PushEvent(event));
    host_window_poll(view);
}

/* Motion, buttons, wheel and leaving, at the window's own density. */
static void test_pointer(HostWindow *view, SDL_WindowID id)
{
    float density = SDL_GetWindowPixelDensity(view->window);
    SDL_Event event = {0};

    if (density <= 0.0f)
        density = 1.0f;
    SDL_memset(&posted, 0, sizeof posted);
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.windowID = id;
    event.motion.x = 100.75f;
    event.motion.y = 50.25f;
    send(view, &event);
    assert(posted.moves == 1 && posted.x == (int)(100.75f * density) && posted.y == (int)(50.25f * density));
    assert(posted.w == view->width && posted.h == view->height);
    event.motion.windowID = id + 1;
    send(view, &event);
    event.motion.windowID = id;
    event.motion.which = SDL_TOUCH_MOUSEID;
    send(view, &event);
    assert(posted.moves == 1);

    SDL_zero(event);
    event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    event.button.windowID = id;
    event.button.button = SDL_BUTTON_RIGHT;
    event.button.x = 7.0f;
    event.button.y = 9.0f;
    send(view, &event);
    /* the position first: the click happens there */
    assert(posted.moves == 2 && posted.x == (int)(7.0f * density));
    assert(posted.buttons == 1 && posted.button == HOST_POINTER_RIGHT && posted.down == 1);
    event.type = SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.button = SDL_BUTTON_LEFT;
    send(view, &event);
    assert(posted.button == HOST_POINTER_LEFT && posted.down == 0);
    event.button.button = SDL_BUTTON_MIDDLE;
    send(view, &event);
    assert(posted.button == HOST_POINTER_MIDDLE);
    event.button.button = SDL_BUTTON_X1;
    send(view, &event);
    assert(posted.button == 0);

    SDL_zero(event);
    event.type = SDL_EVENT_MOUSE_WHEEL;
    event.wheel.windowID = id;
    event.wheel.y = 0.5f;
    send(view, &event);
    assert(posted.wheels == 0);
    send(view, &event);
    assert(posted.wheels == 1 && posted.steps == 1);
    event.wheel.y = 0.75f;
    send(view, &event);
    event.wheel.y = -1.0f;
    send(view, &event);
    assert(posted.steps == 0);
    event.wheel.direction = SDL_MOUSEWHEEL_FLIPPED;
    event.wheel.y = -2.0f;
    send(view, &event);
    assert(posted.steps == 2);

    /* leaving counts once, and losing the focus always lets go of the buttons */
    SDL_zero(event);
    event.type = SDL_EVENT_WINDOW_MOUSE_LEAVE;
    event.window.windowID = id;
    send(view, &event);
    send(view, &event);
    assert(posted.leaves == 1);
    event.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    send(view, &event);
    assert(posted.leaves == 2);
    assert(!view->buttons);
}

int main(int argc, char **argv)
{
    HostWindow view = {0};
    SDL_Event event = {0};
    SDL_WindowID id;
    (void)argc;
    (void)argv;
    assert(!host_window_open(&view, 0, true, false));
    assert(host_window_open(&view, 2, true, false));
    assert(!host_window_open(&view, 2, true, false));
    assert(view.width == 960 && view.height == 544);
    id = SDL_GetWindowID(view.window);
    host_window_poll(&view);
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.windowID = id;
    event.key.key = SDLK_Z;
    assert(SDL_PushEvent(&event));
    event.key.key = SDLK_UP;
    assert(SDL_PushEvent(&event));
    host_window_poll(&view);
    assert(view.buttons == 0x4010);
    event.type = SDL_EVENT_KEY_UP;
    assert(SDL_PushEvent(&event));
    host_window_poll(&view);
    assert(view.buttons == 0x4000);
    event.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    event.window.windowID = id;
    assert(SDL_PushEvent(&event));
    host_window_poll(&view);
    assert(!view.buttons);
    event.type = SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED;
    event.window.data1 = 1440;
    event.window.data2 = 816;
    assert(SDL_PushEvent(&event));
    host_window_poll(&view);
    assert(view.width == 1440 && view.height == 816);
    test_pointer(&view, id);
    event.type = SDL_EVENT_QUIT;
    assert(SDL_PushEvent(&event));
    host_window_poll(&view);
    assert(view.closed);
    host_window_close(&view);
    host_window_close(&view);
    assert(!view.window);
    return 0;
}
