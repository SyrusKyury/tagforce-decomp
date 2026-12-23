/* What the game's duel engine and Lua take from the rest of the game and from a C library, for the programs that have neither: the i386 tests
   (tests/game-duel/system.h) and the module of the card editor's page (lab_web.c). They give `say`, and the file of the cards. */
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "game.h"

static void say(const char *s);
void *memcpy(void *d, const void *s, unsigned long n) { unsigned long i; for (i = 0; i < n; i++) ((char *)d)[i] = ((const char *)s)[i]; return d; }
void *memset(void *d, int c, unsigned long n) { unsigned long i; for (i = 0; i < n; i++) ((char *)d)[i] = c; return d; }
int strcmp(const char *a, const char *b)
{
    while (*a != 0 && *a == *b)
        a++, b++;
    return (unsigned char)*a - (unsigned char)*b;
}
int memcmp(const void *a, const void *b, unsigned long n)
{
    const unsigned char *x = a, *y = b;

    for (; n; n--, x++, y++)
        if (*x != *y) return *x - *y;
    return 0;
}
int memcmp2(const void *a, const void *b, unsigned long n) { return memcmp(a, b, n); }
/* blocks one after the other, each with its size and whether it is free; Lua gives back what it no longer needs */
static struct Block { unsigned size, used; } heap[(24 << 20) / 8];
void *__libc_malloc(unsigned long n)
{
    struct Block *b = heap, *end = heap + sizeof heap / sizeof *heap, *next;
    unsigned want = (n + 15) / 8;                                   /* in blocks of 8 bytes, this one too */

    if (b->size == 0) b->size = end - heap;
    for (; b < end; b += b->size) {
        while (!b->used && (next = b + b->size) < end && !next->used) b->size += next->size;
        if (b->used || b->size < want) continue;
        if (b->size > want) { next = b + want; next->size = b->size - want; next->used = 0; b->size = want; }
        b->used = 1;
        return b + 1;
    }
    return 0;
}
void __libc_free(void *p) { if (p) ((struct Block *)p - 1)->used = 0; }
static int talk;                                                  /* the console of the game: shown when this is not 0 */
int vsnprintf(char *out, unsigned long room, const char *f, __builtin_va_list ap);      /* libc32/libc.c */
int fprintf(void *f, const char *s, ...)
{
    char line[600];
    __builtin_va_list ap;

    (void)f;
    __builtin_va_start(ap, s);
    if (talk && vsnprintf(line, sizeof line, s, ap) >= 0) say(line);
    __builtin_va_end(ap);
    return 0;
}

/* ---- what the rest of the game gives the engine */
static unsigned char save[1 << 17];
SysSave *sysstate_get(void) { return (SysSave *)save; }
GameState *game_state_get(void) { static unsigned char state[1 << 16]; return (GameState *)state; }
void *game_state2_get(void) { static unsigned char state[0x400]; return state; }
int sysvar_get_a8c(void) { return 0; }
int sysvar_get_a98(void) { return 0; }
int req_flag_get(int i) { (void)i; return 0; }                    /* no animation keeps the engine waiting */
unsigned short *dlg_text(int i);
static unsigned short words[256];
unsigned short *wcscpy(unsigned short *d, const unsigned short *s) { (void)s; d[0] = 0; return d; }
unsigned short *wcscat(unsigned short *d, const unsigned short *s) { (void)s; return d; }
unsigned short *table_get_entry(void *t, int i) { (void)t; (void)i; return words; }
unsigned short *sysmsg_get(int i) { (void)i; return words; }
