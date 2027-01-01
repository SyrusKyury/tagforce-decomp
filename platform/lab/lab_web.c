/* The duels of lab.c as a wasm module without a C library, for the page: lab.js calls the functions marked EXPORT. */
#include "host.h"
#include "card_db.h"
#include "host_cards.h"
#include "lab.h"

#define EXPORT(name) __attribute__((export_name(#name))) name
#define IMPORT(name) __attribute__((import_module("lab"), import_name(#name)))
IMPORT(say) void lab_say(const char *s, int n);
IMPORT(stop) void lab_stop(const char *s, int n);

static int length(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void say(const char *s) { lab_say(s, length(s)); }
void unexpected(const char *name) { lab_stop(name, length(name)); __builtin_trap(); }

/* include/host_think.h: no copy of the duel here, so the computer does not try its moves; tests/game-duel/arena.c does */
int host_duel_memory(int i, void **at, unsigned int *size) { return 0; }
void *host_duel_copy(int i, unsigned int size) { return 0; }
unsigned int host_duel_clock(void) { return 0; }
/* the file of the cards, put here by the page */
static unsigned char *file;
static int file_size, file_at;
char *getenv(const char *name) { (void)name; return "cards"; }
int open(const char *path, int flags, ...) { (void)path; (void)flags; file_at = 0; return file != 0 ? 3 : -1; }
int read(int fd, void *to, unsigned long n)
{
    (void)fd;
    if (n > (unsigned long)(file_size - file_at)) n = file_size - file_at;
    memcpy(to, file + file_at, n);
    file_at += n;
    return n;
}
long lseek(int fd, long to, int from) { (void)fd; return file_at = from == 2 ? file_size : to; }
int close(int fd) { (void)fd; return 0; }

/* ---- what happens, five numbers each */
#define EVENTS 4096
static int events[EVENTS][5], n_events;
void lab_event(int kind, int a, int b, int c, int d)
{
    int *e = events[n_events < EVENTS ? n_events++ : EVENTS - 1];

    e[0] = kind; e[1] = a; e[2] = b; e[3] = c; e[4] = d;
}

static LabDeck decks[2];
static const int nobody_plays[2];

void *EXPORT(lab_file)(int size) { file = __libc_malloc(size); file_size = size; talk = 1; return file; }
/* Reads the cards; before this none has a number. */
void EXPORT(lab_cards)(void) { memset(decks, 0, sizeof decks); lab_start(decks, 1, 0, nobody_plays); }
int EXPORT(lab_number)(int slot) { return host_card_duel_number(slot); }
LabDeck *EXPORT(lab_deck)(int p) { return &decks[p]; }
void EXPORT(lab_begin)(unsigned int seed, int first, int type0, int type1) { n_events = 0; talk = 0; lab_start(decks, seed, first, (int[2]){ type0, type1 }); talk = 1; }
int *EXPORT(lab_events)(void) { return events[0]; }
/* Up to n steps. How many events there are now; the page takes them all before the next call. */
static int over;
int EXPORT(lab_run)(int n)
{
    n_events = 0;
    for (over = 0; n > 0 && !over && !lab_wrong() && n_events < EVENTS / 2; n--) over = lab_step();
    return n_events;
}
int EXPORT(lab_over)(void) { return over; }
const char *EXPORT(lab_problem)(void) { return lab_wrong(); }
void EXPORT(lab_call)(void (*f)(void *, void *), void *a, void *b) { f(a, b); }
