/* The mouse through the pad reads of platform/pc/kernel.c itself. kernel_test.py builds it with kernel.c and pointer.c and runs
   it once for each environment; the first argument says what to expect. */
#include <stdio.h>
#include <string.h>
#include "host_pointer.h"

int sceCtrlPeekBufferPositive(void *pad, int count);
int sceCtrlReadBufferPositive(void *pad, int count);
extern unsigned int host_pad_polls;

/* what kernel.c takes from the rest of the port */
int crt0_thread_prio = 20;
unsigned int frame_no;
static unsigned int keys;
static int failures;
static const char *mode;

void host_gfx_release(void) {}
void host_audio_finish_capture(void) {}
unsigned int host_buttons(void) { return keys; }
unsigned short region_pick_value(int flag) { return flag ? 0x2000 : 0x4000; }

static void expect(const char *what, unsigned int got, unsigned int want)
{
    if (got == want)
        return;
    failures++;
    fprintf(stderr, "%s: %s: got %#x, want %#x\n", mode, what, got, want);
}

static unsigned int peek(void)
{
    unsigned int pad[4];

    sceCtrlPeekBufferPositive(pad, 1);
    expect("stick", pad[2], 0x8080);
    return pad[1];
}

static unsigned int blocking(void)
{
    unsigned int pad[4];

    sceCtrlReadBufferPositive(pad, 1);
    return pad[1];
}

static void real_mouse(void)
{
    const HostPointer *p = host_pointer();

    expect("idle", peek(), 0);
    host_pointer_post_move(20, 30, 480, 272);
    keys = 0x40;
    expect("key", peek(), 0x40);
    expect("the key keeps the mouse away", p->active, 0);
    keys = 0;
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    expect("left is not a button", peek(), 0);
    expect("left", p->pressed, HOST_POINTER_LEFT);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    host_pointer_post_button(HOST_POINTER_RIGHT, 1);
    keys = 0x10;
    expect("right is cancel, next to the keys", peek(), 0x2010);
    keys = 0;
    expect("for one frame", peek(), 0);
    host_pointer_post_button(HOST_POINTER_RIGHT, 0);
    peek();
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    expect("a movie sees accept", blocking(), 0x4000);
    expect("no frame of the game in a blocking read", p->pressed, 0);
    host_pointer_post_button(HOST_POINTER_LEFT, 0);
    expect("and its end", blocking(), 0);
    expect("nothing left", peek(), 0);
    expect("nothing left to take", (unsigned int)host_pointer_take(HOST_POINTER_LEFT), 0);
}

/* Arrow keys that overlap: the direction pad of a PSP has no opposite sides at once. */
static void arrows(void)
{
    static const unsigned int step[][2] = {
        { 0x20, 0x20 }, { 0xA0, 0x80 }, { 0xA0, 0x80 }, { 0x80, 0x80 }, { 0xA0, 0x20 }, { 0x80, 0x80 }, { 0, 0 },
        { 0x40, 0x40 }, { 0x50, 0x10 }, { 0x40, 0x40 }, { 0x50, 0x10 }, { 0x70, 0x30 }, { 0x60, 0x60 }, { 0, 0 },
        { 0xA0, 0 }, { 0xB0, 0x10 }, { 0x90, 0x90 }, { 0xF0, 0x60 }, { 0x4000, 0x4000 }, { 0x30, 0x30 }, { 0x40F0, 0x40C0 }, { 0, 0 }
    };
    unsigned int i;

    for (i = 0; i < sizeof(step) / sizeof(step[0]); i++) {
        keys = step[i][0];
        expect("arrows", peek(), step[i][1]);
    }
}

static void script(void)
{
    unsigned int i;

    for (i = 0; i < 5; i++) {
        expect("poll number", host_pad_polls, i);
        expect("script", peek(), i == 3 ? 0x2000 : 0);
        expect("script position", (unsigned int)host_pointer()->x, i < 2 ? 0 : i == 2 ? 7 : 9);
    }
}

static void off(void)
{
    host_pointer_post_move(20, 30, 480, 272);
    host_pointer_post_button(HOST_POINTER_RIGHT, 1);
    host_pointer_post_button(HOST_POINTER_LEFT, 1);
    keys = 0x8;
    expect("off", peek(), 0x8);
    expect("off, in a movie", blocking(), 0x8);
    expect("off, snapshot", host_pointer()->held, 0);
}

/* kernel.c starts itself before main */
int main(int argc, char **argv)
{
    mode = argc > 1 ? argv[1] : "mouse";
    if (!strcmp(mode, "script"))
        script();
    else if (!strcmp(mode, "off"))
        off();
    else
        real_mouse(), arrows();
    return failures != 0;
}
