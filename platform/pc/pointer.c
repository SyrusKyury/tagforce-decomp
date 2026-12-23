/* The mouse as the game sees it: contract in include/host_pointer.h, design in docs/features/F335/FEATURE.md.

   Two threads meet here without a lock, because the browser's main thread must not wait:
     - position and wheel are single words, the newest wins, so moving the mouse never fills anything;
     - buttons go through a ring, since each press and release counts. Each entry carries the position it happened at.
   When the ring is full the host asks for a resync: the game lets go of every button instead of keeping one stuck.
   This file knows nothing about the game's screens. */
#include <stdio.h>
#include "host_pointer.h"

enum {
    SCREEN_W = 480,
    SCREEN_H = 272,
    RING = 64,                /* button events between two frames; a power of two */
    WHEEL_MAX = 8,
    TWICE_MS = 400,
    TWICE_PIXELS = 4
};

/* a position in one word: x in bits 0-15, y in bits 16-30, bit 31 = inside the picture */
#define POS_INSIDE 0x80000000u
#define POS_X(p) ((int)((p) & 0xFFFFu))
#define POS_Y(p) ((int)((p) >> 16 & 0x7FFFu))

enum { EVENT_UP, EVENT_DOWN, EVENT_LEAVE };

typedef struct Event {
    unsigned int pos;
    unsigned char kind;
    unsigned char button;
} Event;

/* ---- written by the host thread, read by the game thread ---- */
static Event ring[RING];
static unsigned int ring_head;    /* written by the host */
static unsigned int ring_tail;    /* written by the game */
static unsigned int position;
static int wheel_steps;
static int resync;
static int enabled = 1;
static int shown = HOST_HINT_HIDDEN; /* the other way: written by the game */

/* ---- game thread only ---- */
static HostPointer now;
static unsigned int last_pos;
static int hint;
static int owned, owned_next;
static int cancel_sent, cancel_waits;
static int overflow_told;
static struct {
    int button;                   /* 0: the next press cannot be the second of a pair */
    int x, y;
    unsigned int ms;
} last_press;

int host_pointer_map(int px, int py, int win_w, int win_h, int *x, int *y)
{
    int w, h, left, top;

    if (win_w <= 0 || win_h <= 0)
        return 0;
    /* the same integers as host_present in window.c and web_host.c */
    w = win_w * SCREEN_H <= win_h * SCREEN_W ? win_w : win_h * SCREEN_W / SCREEN_H;
    h = w * SCREEN_H / SCREEN_W;
    left = (win_w - w) / 2;
    top = (win_h - h) / 2;
    if (w <= 0 || h <= 0 || px < left || px >= left + w || py < top || py >= top + h)
        return 0;
    /* the middle of the window pixel */
    *x = (2 * (px - left) + 1) * SCREEN_W / (2 * w);
    *y = (2 * (py - top) + 1) * SCREEN_H / (2 * h);
    return 1;
}

/* ---- host thread ---- */

static void post(int kind, int button)
{
    unsigned int head = __atomic_load_n(&ring_head, __ATOMIC_RELAXED);
    Event *e;

    if (head - __atomic_load_n(&ring_tail, __ATOMIC_ACQUIRE) >= RING) {
        __atomic_store_n(&resync, 1, __ATOMIC_RELEASE);
        return;
    }
    e = &ring[head % RING];
    e->pos = __atomic_load_n(&position, __ATOMIC_RELAXED);
    e->kind = (unsigned char)kind;
    e->button = (unsigned char)button;
    __atomic_store_n(&ring_head, head + 1, __ATOMIC_RELEASE);
}

void host_pointer_post_move(int px, int py, int win_w, int win_h)
{
    unsigned int pos = __atomic_load_n(&position, __ATOMIC_RELAXED) & ~POS_INSIDE;
    int x, y;

    if (host_pointer_map(px, py, win_w, win_h, &x, &y))
        pos = POS_INSIDE | (unsigned int)y << 16 | (unsigned int)x;
    __atomic_store_n(&position, pos, __ATOMIC_RELEASE);
}

void host_pointer_post_button(int button, int down)
{
    if (button == HOST_POINTER_LEFT || button == HOST_POINTER_RIGHT || button == HOST_POINTER_MIDDLE)
        post(down ? EVENT_DOWN : EVENT_UP, button);
}

void host_pointer_post_wheel(int steps)
{
    /* bounded here too, so that a long pause cannot overflow the sum */
    if (steps > WHEEL_MAX)
        steps = WHEEL_MAX;
    if (steps < -WHEEL_MAX)
        steps = -WHEEL_MAX;
    __atomic_fetch_add(&wheel_steps, steps, __ATOMIC_RELAXED);
}

void host_pointer_post_leave(void)
{
    __atomic_store_n(&position, __atomic_load_n(&position, __ATOMIC_RELAXED) & ~POS_INSIDE, __ATOMIC_RELEASE);
    post(EVENT_LEAVE, 0);
}

/* ---- any thread ---- */

void host_pointer_enable(int on)
{
    __atomic_store_n(&enabled, on != 0, __ATOMIC_RELEASE);
}

int host_pointer_shown(void)
{
    return __atomic_load_n(&shown, __ATOMIC_ACQUIRE);
}

/* ---- game thread ---- */

static int near_to(int a, int b)
{
    return a - b <= TWICE_PIXELS && b - a <= TWICE_PIXELS;
}

static void press(const Event *e, unsigned int ms)
{
    int x = POS_X(e->pos), y = POS_Y(e->pos);

    /* a press on the black bars is not for the game */
    if ((now.held & e->button) || !(e->pos & POS_INSIDE))
        return;
    now.held |= e->button;
    now.pressed |= e->button;
    now.x = (short)x;
    now.y = (short)y;
    if (last_press.button == e->button && ms - last_press.ms <= TWICE_MS && near_to(x, last_press.x) && near_to(y, last_press.y)) {
        now.twice = 1;
        last_press.button = 0;    /* a third click starts again */
        return;
    }
    now.twice = 0;
    last_press.button = e->button;
    last_press.x = x;
    last_press.y = y;
    last_press.ms = ms;
}

static void drain(unsigned int ms)
{
    unsigned int head = __atomic_load_n(&ring_head, __ATOMIC_ACQUIRE), tail = ring_tail;

    for (; tail != head; tail++) {
        const Event *e = &ring[tail % RING];

        if (e->kind == EVENT_DOWN) {
            press(e, ms);
        } else if (e->kind == EVENT_UP) {
            now.released |= now.held & e->button;
            now.held &= ~e->button;
        } else {
            now.held = 0;         /* not a release: a drag must not drop its card */
        }
    }
    __atomic_store_n(&ring_tail, tail, __ATOMIC_RELEASE);
}

static void forget(void)
{
    static const HostPointer none;

    now = none;
    last_press.button = 0;
    cancel_sent = cancel_waits = 0;
}

/* The cancel button of a right click nobody owns. Two clicks in a row need a frame without the button between them, or the game
   would see one long press. */
static unsigned int right_click(unsigned int cancel)
{
    if ((now.pressed & HOST_POINTER_RIGHT) && !(owned & HOST_POINTER_RIGHT)) {
        now.pressed &= ~HOST_POINTER_RIGHT;
        cancel_waits = 1;
    }
    if (!cancel_waits || cancel_sent) {
        cancel_sent = 0;
        return 0;
    }
    cancel_waits = 0;
    cancel_sent = 1;
    return cancel;
}

unsigned int host_pointer_begin_frame(unsigned int pad_buttons, unsigned int cancel, unsigned int now_ms)
{
    int wheel = __atomic_exchange_n(&wheel_steps, 0, __ATOMIC_RELAXED);
    int on = __atomic_load_n(&enabled, __ATOMIC_ACQUIRE);
    unsigned int pos;

    __atomic_store_n(&shown, on && now.active ? hint : HOST_HINT_HIDDEN, __ATOMIC_RELEASE);
    hint = HOST_HINT_NORMAL;
    owned = owned_next;
    owned_next = 0;

    now.pressed = now.released = now.twice = 0;
    if (__atomic_exchange_n(&resync, 0, __ATOMIC_ACQ_REL)) {
        drain(now_ms);
        forget();
        wheel = 0;
        if (!overflow_told) {
            overflow_told = 1;
            fprintf(stderr, "pointer: POINTER_OVERFLOW: too many clicks for one frame, all buttons released\n");
        }
    } else {
        drain(now_ms);
    }
    pos = __atomic_load_n(&position, __ATOMIC_ACQUIRE);
    if (!on) {
        forget();
        last_pos = pos;
        return 0;
    }

    now.inside = (pos & POS_INSIDE) != 0;
    now.moved = now.inside && pos != last_pos;
    last_pos = pos;
    if (now.inside && !now.pressed) {
        now.x = (short)POS_X(pos);
        now.y = (short)POS_Y(pos);
    }
    if (now.pressed)
        now.inside = 1;           /* it was, when the button went down */
    if (wheel > WHEEL_MAX)
        wheel = WHEEL_MAX;
    if (wheel < -WHEEL_MAX)
        wheel = -WHEEL_MAX;
    now.wheel = now.inside ? (signed char)wheel : 0;

    if (now.moved || now.wheel)
        now.active = 1;
    if (pad_buttons)
        now.active = 0;
    if (now.pressed)
        now.active = 1;
    return right_click(cancel);
}

const HostPointer *host_pointer(void)
{
    return &now;
}

int host_pointer_take(int what)
{
    switch (what) {
    case HOST_POINTER_LEFT:
    case HOST_POINTER_RIGHT:
    case HOST_POINTER_MIDDLE:
        if (!(now.pressed & what))
            return 0;
        now.pressed &= ~what;
        return 1;
    case HOST_POINTER_LEFT_UP:
        if (!(now.released & HOST_POINTER_LEFT))
            return 0;
        now.released &= ~HOST_POINTER_LEFT;
        return 1;
    case HOST_POINTER_WHEEL:
        if (!now.wheel)
            return 0;
        now.wheel = 0;
        return 1;
    }
    return 0;
}

void host_pointer_own(int what)
{
    owned_next |= what;
}

int host_pointer_in(int x, int y, int w, int h)
{
    return now.active && now.inside && w > 0 && h > 0 && now.x >= x && now.x - x < w && now.y >= y && now.y - y < h;
}

int host_pointer_grid(int x, int y, int cell_w, int cell_h, int cols, int rows)
{
    if (cell_w <= 0 || cell_h <= 0 || cols <= 0 || rows <= 0 || !host_pointer_in(x, y, cell_w * cols, cell_h * rows))
        return -1;
    return (now.y - y) / cell_h * cols + (now.x - x) / cell_w;
}

int host_pointer_advance(void)
{
    return now.active && now.inside && host_pointer_take(HOST_POINTER_LEFT);
}

void host_pointer_hint(int state)
{
    if (state > hint && state <= HOST_HINT_DRAGGING)
        hint = state;
}
