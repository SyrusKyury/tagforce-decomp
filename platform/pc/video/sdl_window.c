#include "sdl_window.h"
#include "../../../include/host_pointer.h"
#include <string.h>

static unsigned int button_mask(SDL_Keycode key)
{
    switch (key) {
    case SDLK_BACKSPACE: return 0x0001;
    case SDLK_RETURN: return 0x0008;
    case SDLK_UP: return 0x0010;
    case SDLK_RIGHT: return 0x0020;
    case SDLK_DOWN: return 0x0040;
    case SDLK_LEFT: return 0x0080;
    case SDLK_Q: return 0x0100;
    case SDLK_W: return 0x0200;
    case SDLK_S: return 0x1000;
    case SDLK_X: return 0x2000;
    case SDLK_Z: return 0x4000;
    case SDLK_A: return 0x8000;
    default: return 0;
    }
}

/* SDL gives window coordinates; the picture is laid out in pixels, which are smaller on a dense display. */
static void pointer_at(HostWindow *view, float x, float y)
{
    float density = SDL_GetWindowPixelDensity(view->window);

    if (density <= 0.0f)
        density = 1.0f;
    view->pointer_in = true;
    host_pointer_post_move((int)SDL_floorf(x * density), (int)SDL_floorf(y * density), view->width, view->height);
}

static int pointer_button(Uint8 button)
{
    switch (button) {
    case SDL_BUTTON_LEFT: return HOST_POINTER_LEFT;
    case SDL_BUTTON_RIGHT: return HOST_POINTER_RIGHT;
    case SDL_BUTTON_MIDDLE: return HOST_POINTER_MIDDLE;
    default: return 0;
    }
}

/* Whole steps of the wheel; a touchpad sends parts of one, which add up. */
static void pointer_wheel(HostWindow *view, const SDL_MouseWheelEvent *wheel)
{
    float y = wheel->direction == SDL_MOUSEWHEEL_FLIPPED ? -wheel->y : wheel->y;
    int steps;

    if ((y > 0.0f) != (view->wheel_rest > 0.0f))
        view->wheel_rest = 0.0f;  /* the other way starts at once */
    view->wheel_rest += y;
    steps = (int)view->wheel_rest;
    view->wheel_rest -= (float)steps;
    if (steps)
        host_pointer_post_wheel(steps);
}

/* The mouse events of the window. Touch and pen come as mouse events too and are left out. */
static bool pointer_event(HostWindow *view, const SDL_Event *event, SDL_WindowID id)
{
    switch (event->type) {
    case SDL_EVENT_MOUSE_MOTION:
        if (event->motion.windowID == id && event->motion.which != SDL_TOUCH_MOUSEID)
            pointer_at(view, event->motion.x, event->motion.y);
        return true;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (event->button.windowID == id && event->button.which != SDL_TOUCH_MOUSEID) {
            pointer_at(view, event->button.x, event->button.y);
            host_pointer_post_button(pointer_button(event->button.button), event->type == SDL_EVENT_MOUSE_BUTTON_DOWN);
        }
        return true;
    case SDL_EVENT_MOUSE_WHEEL:
        if (event->wheel.windowID == id && event->wheel.which != SDL_TOUCH_MOUSEID)
            pointer_wheel(view, &event->wheel);
        return true;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        if (event->window.windowID == id && view->pointer_in) {
            view->pointer_in = false;
            host_pointer_post_leave();
        }
        return true;
    default:
        return false;
    }
}

bool host_window_open(HostWindow *view, int scale, bool hidden, bool graphics)
{
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (!view || view->window || scale < 1 || scale > 32 || !SDL_IsMainThread())
        return false;
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
        return false;
    if (hidden)
        flags |= SDL_WINDOW_HIDDEN;
    if (graphics) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        flags |= SDL_WINDOW_OPENGL;
    }
    *view = (HostWindow){0};
    view->window = SDL_CreateWindow("Tag Force", 480 * scale, 272 * scale, flags);
    if (!view->window) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return false;
    }
    if (!SDL_GetWindowSizeInPixels(view->window, &view->width, &view->height)) {
        host_window_close(view);
        return false;
    }
    return true;
}

/* This loop owns the process event queue. Losing focus must release held keys. */
void host_window_poll(HostWindow *view)
{
    SDL_Event event;
    SDL_WindowID id;
    if (!view || !view->window || view->closed || !SDL_IsMainThread())
        return;
    id = SDL_GetWindowID(view->window);
    if (view->editing && !SDL_TextInputActive(view->window) && !SDL_StartTextInput(view->window)) {
        view->editing = false;
        view->result = -1;
    }
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT ||
            (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == id)) {
            view->closed = true;
            view->buttons = 0;
            break;
        }
        if (pointer_event(view, &event, id))
            continue;
        if (event.type == SDL_EVENT_TEXT_INPUT && event.text.windowID == id && view->editing) {
            const unsigned char *p = (const unsigned char *)event.text.text;
            size_t length = strlen(view->name);
            while (p && *p && length < sizeof view->name - 1 && (int)length < view->limit) {
                if (*p >= 32 && *p < 127)
                    view->name[length++] = (char)*p;
                ++p;
            }
            view->name[length] = 0;
        } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == id && view->editing) {
            SDL_Keycode key = event.key.key;
            size_t length = strlen(view->name);
            if (key == SDLK_BACKSPACE && length)
                view->name[length - 1] = 0;
            if (key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_ESCAPE) {
                view->result = key == SDLK_ESCAPE ? -1 : 1;
                view->editing = false;
                SDL_StopTextInput(view->window);
            }
        } else if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) {
            if (event.key.windowID != id || event.key.repeat)
                continue;
            if (event.type == SDL_EVENT_KEY_DOWN)
                view->buttons |= button_mask(event.key.key);
            else
                view->buttons &= ~button_mask(event.key.key);
        } else if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST && event.window.windowID == id) {
            view->buttons = 0;
            view->pointer_in = false;
            host_pointer_post_leave();
        } else if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED && event.window.windowID == id) {
            view->width = event.window.data1;
            view->height = event.window.data2;
        }
    }
}

void host_window_close(HostWindow *view)
{
    if (!view || !view->window || !SDL_IsMainThread())
        return;
    SDL_DestroyWindow(view->window);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    view->window = NULL;
    view->closed = true;
    view->buttons = 0;
}
