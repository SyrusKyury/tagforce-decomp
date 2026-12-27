/* log_test CARDS_FILE CARDS SEED [bare]: one duel of two computer players through the game's own frame (duel_0884D874), watched by platform/pc/duel_log.c. Writes
   the log and then a line with what the duel really was. bare: nobody watches; the last line must be the same. */
#include "system.h"
#include "duel.h"
#include "card_db.h"
#include "host_cards.h"
#include "host_observer.h"
#include "lab.h"
#include <string.h>

extern char __bss_start[], engine_end[];
int host_duel_memory(int i, void **at, unsigned int *size)     /* as in arena.c */
{
    char *own = (char *)((unsigned int)__bss_start & ~0xFFFu);

    *at = i == 0 ? (void *)0x08913000 : own;
    *size = i == 0 ? 0x8000 : (unsigned int)engine_end - (unsigned int)own;
    return i < 2;
}
unsigned int host_duel_clock(void) { return 0; }
void *host_duel_copy(int i, unsigned int size)
{
    static void *room[2];

    if (room[i] == 0) { int a[6] = { 0, size, 3, 0x22, -1, 0 }; room[i] = (void *)sys(90, (int)a, 0, 0); }
    return room[i];
}
void lab_event(int kind, int a, int b, int c, int d) { (void)kind; (void)a; (void)b; (void)c; (void)d; }

const char *host_duel_log(void);
unsigned int host_duel_log_size(void), host_duel_log_state(void);
void host_duel_log_start(void);
int duel_0884D874(void), duel_0884D72C(void);
extern int (*duel_end_steps2[])(void), duel_w_089195E4, duel_w_089195F8;
extern unsigned int duel_view_player;
static int number_of(const char *s) { int n = 0; while (*s) n = n * 10 + *s++ - '0'; return n; }

void start(int *stack)
{
    char **arg = (char **)(stack + 1);
    int type[2] = { 1, 1 }, cards, seed, n, k, at;
    LabDeck deck[2] = { { 0 } };

    cards_path = arg[1];
    cards = number_of(arg[2]); seed = number_of(arg[3]);
    lab_start((LabDeck[2]){ { 0 } }, seed, 0, type);
    for (n = 0; n < cards * 3; n++) {
        int id = host_card_number(n % cards);

        if (id == 0 || host_card_limits(id) & 4) continue;
        if (host_card_kind(id) == 1) { if (deck[0].n_extra < 15) deck[0].extra[deck[0].n_extra++] = id; }
        else if (deck[0].n_main < 40) deck[0].main[deck[0].n_main++] = id;
    }
    deck[1] = deck[0];
    host_computer_votes = 3; host_computer_thinks = 2; host_computer_tries = 1;
    if (stack[0] < 5) host_duel_log_start();
    lab_start(deck, seed, seed & 1, type);
    host_computer_votes = 3; host_computer_thinks = 2;         /* the opponent weighs his moves */
    duel_view_player = 0;
    duel_end_steps2[0] = duel_0884D72C;
    duel_end_steps2[1] = 0;
    duel_w_089195F8 = 0;
    for (n = 0; n < 400000 && !duel_0884D874(); n++) {}
    for (at = 0; at < (int)host_duel_log_size(); at += k) k = sys(4, 1, (int)host_duel_log() + at, host_duel_log_size() - at);
    say("really: state "); number(host_duel_log_state()); say(" turn "); number(duel.turn + 1); say(" lp "); number(duel.players[0].lp); say(" "); number(duel.players[1].lp); say(" result "); number(duel_w_089195E4);
    say(" steps "); number(n); say("\n");
    sys(1, n >= 400000, 0, 0);
}
__asm__(".globl _start\n_start: mov %esp, %eax\n push %eax\n call start\n");
