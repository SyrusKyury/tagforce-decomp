/* The speed of the animations in the three option screens of the game: opened with a number in the save, moved to the right end and back to the left, and
   accepted after each step. One line for each step: the name that is written, then the number that is in the save. The texts of the game are written
   as their number. The screens are used from outside, as places in their memory: their headers do not go together. */
#include "ehsys.h"
#undef memset
#undef memcpy
#include "tiny.h"

static int option, language;
unsigned int cfg_get_bits_1_3_4(void) { return option; }
void cfg_set_bits_1_3_4(int v) { option = v & 3; }
int cfg_get_language(void) { return language; }
unsigned int cfg_get_flag(int i) { return 0; }
int cfg_is_mode1(void) { return 0; }
unsigned int cfg_get_byte0_bits4_5(void) { return 0; }
int cfg_get_byte3(int i) { return 0; }
unsigned int region_pick_value(int i) { return i ? 0x2000 : 0x4000; }
int host_pointer_zone_at(int s) { return -1; }
int host_pointer_take(int b) { return 0; }
int title_mouse(int s, int *at) { *at = -1; return 0; }
static PadState pad;
PadState *pad_get(void) { return &pad; }
static char memory[4096];
void *heap_alloc(void *h, int n) { return memory; }

static unsigned short texts[64][2], *last;
unsigned short *table_get_entry(void *t, unsigned int i) { texts[i][0] = 0x1000 + i; return texts[i]; }
int font_measure_text(unsigned short *t) { return 640; }
int font_measure_wtext(int w, unsigned short *t) { return 13; }
int font_draw_wtext(int x, int y, int w, unsigned short *t) { last = t; return 0; }

void opt_init(void *heap, void *pack, int full), tcfg_create(void *heap, void *pack, int mode), fpda_options_load(void), fpda_options_update(void);
int opt_update(void), tcfg_update(void);
void *opt_row(void *, void *, int, int, unsigned char, int, int, int, int), *tcfg_row(void *, void *, int, int, unsigned char, int, int, int, int), *pda_draw_options(void *, int, int);
extern char *field_pda;

static void begin(int screen)
{
    memset(memory, 0, sizeof memory);
    if (screen == 0) opt_init(0, 0, 1);
    if (screen == 1) tcfg_create(0, 0, 1);
    if (screen < 2) ((int *)memory)[1] = 5;                               /* the row of the animations */
    else {
        field_pda = memory;
        *(unsigned short *)(memory + 0xC) = 5;
        *(void **)(memory + 0xAC) = scratch;
        fpda_options_load();
    }
}
static void press(int screen, unsigned int button)
{
    pad.b.rep = pad.b.trig = button;
    if (screen == 0) opt_update();
    if (screen == 1) tcfg_update();
    if (screen == 2) fpda_options_update();
}
static void show(int screen)
{
    last = 0;
    if (screen == 0) opt_row(scratch, memory, 3, 1, 0, 0, 0, 0, 0);
    if (screen == 1) tcfg_row(scratch, memory, 3, 1, 0, 0, 0, 0, 0);
    if (screen == 2) pda_draw_options(scratch, 0, 0);
    if (last && last[0] >= 0x1000) number(last[0] - 0x1000);
    else while (last && *last) { char c[2] = { *last++, 0 }; say(c); }
}

void start(int *stack)
{
    int screen, from, step;

    for (language = 0; language < 2; language++)
        for (screen = 0; screen < 3; screen++)
            for (from = 0; from < 4; from++) {
                option = from;
                begin(screen);
                show(screen);
                press(screen, 0x4000);                                    /* accepted without a change */
                say(":"); number(option);
                begin(screen);
                for (step = 0; step < 10; step++) {
                    press(screen, step < 5 ? 0x80 : 0x20);                /* to the left end, then to the right one */
                    if (step < 4) continue;
                    say(" "); show(screen); say(":");
                    press(screen, 0x4000);
                    number(option);
                }
                say("\n");
            }
    sys(1, 0, 0, 0);
}
