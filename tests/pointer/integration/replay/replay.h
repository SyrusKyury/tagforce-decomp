/* The same pad on two versions of a screen (../pads_test.py): each file here takes the screen of a suite, plays random buttons on it, and
   prints numbers for what the player would notice. The mouse is off, or on and resting, and must not change any of them. */
#ifndef REPLAY_H
#define REPLAY_H

#include "check.h"
#include "host_pointer.h"

#define suite suite_of_the_screen      /* the tests of the file that is included next do not run */

static unsigned int replay_seed;
static unsigned int replay_hash;
static int replay_changes;             /* frames in which something happened: a screen that does nothing proves nothing */
#define REPLAY_LIVES (REPLAY_MOUSE == 2 ? 50 : 300)

static int replay_any(int n) { return (int)((replay_seed = replay_seed * 1103515245 + 12345) >> 16 & 0x7FFF) % n; }

/* REPLAY_MOUSE 2: a mouse that does anything, anywhere */
static void replay_mouse(void)
{
    int button = 1 << replay_any(3);

    switch (replay_any(8)) {
    case 0:
    case 1:
    case 2:
        host_pointer_post_move(replay_any(480), replay_any(272), 480, 272);
        break;
    case 3:
        host_pointer_post_button(button, 1);
        host_pointer_post_button(button, 0);
        break;
    case 4:
        host_pointer_post_button(button, replay_any(2));
        break;
    case 5:
        host_pointer_post_wheel(replay_any(9) - 4);
        break;
    case 6:
        if (replay_any(20) == 0)
            host_pointer_post_leave();
        break;
    }
}

static void replay_say(const char *text, int n)
{
    int r;

    __asm__ volatile("int $0x80" : "=a"(r) : "a"(4), "b"(1), "c"(text), "d"(n) : "memory");
    (void)r;
}

/* one line: a name, and a number as eight hexadecimal digits */
static void replay_line(const char *name, unsigned int v)
{
    char line[10];
    int i, n = 0;

    while (name[n])
        n++;
    replay_say(name, n);
    line[0] = ' ';
    for (i = 0; i < 8; i++)
        line[i + 1] = "0123456789abcdef"[v >> (28 - 4 * i) & 15];
    line[9] = '\n';
    replay_say(line, 10);
}

/* what is looked at, one number after the other; no addresses, because they are different in two programs */
static unsigned int replay_look;
#ifndef REPLAY_EVERY
#define REPLAY_EVERY 50                /* frames in one line; 1 to find the first difference */
#endif
static void look(int v) { replay_look = (replay_look ^ (unsigned int)v) * 16777619u; }

static void look_at(const void *data, int bytes)
{
    const unsigned char *p = data;

    while (bytes-- > 0)
        look(*p++);
}

/* Plays `frames` frames from one seed. `buttons` are those the screen knows; one in three frames presses one, L and R are also held.
   `frame` gets what is down and what went down, `see` calls look(). */
static void replay_screen(const char *name, int seed, int frames, unsigned int buttons, void (*frame)(unsigned int down, unsigned int trig), void (*see)(void))
{
    unsigned int last = 0, held = 0, trig;
    int i;

    host_pointer_enable(REPLAY_MOUSE != 0);
    replay_seed = (unsigned int)seed;
    replay_hash = 2166136261u;
    for (i = 0; i < frames; i++) {
        trig = 0;
        if (REPLAY_MOUSE == 2)
            replay_mouse();
        if (replay_any(REPLAY_MOUSE == 2 ? 60 : 3) == 0) {
            do
                trig = 1u << replay_any(16);
            while (!(trig & buttons));
        }
        if (replay_any(40) == 0)
            held = replay_any(2) ? 0 : (replay_any(2) ? 0x100 : 0x200) & buttons;
        frame(held | trig, trig);
        replay_look = 2166136261u;
        see();
        replay_changes += replay_look != last;
        last = replay_look;
        replay_hash = (replay_hash ^ replay_look) * 16777619u;
        if (i % REPLAY_EVERY == REPLAY_EVERY - 1)
            replay_line(name, replay_hash);
    }
}

#endif
