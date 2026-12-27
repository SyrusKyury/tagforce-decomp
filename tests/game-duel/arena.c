/* arena CARDS_FILE CARDS SEED DUELS VOTES [THINK] [show] [90 BATTLE] [91 FUSION]: whole duels between two computer players with the same deck of the first CARDS cards of the file, 3 of each up
   to 40. VOTES: 1 the first player weighs the effects of the player's cards (include/host_computer.h), 2 the second, 3 both, 0 nobody. BATTLE: who plans his attacks (include/host_battle.h). FUSION:
   who plans his Fusion Summons (include/host_plan.h). Exit 0 when every duel
   came to its end in a sound state. The game's lists of cards for the computer are not here (see build.py): it Summons, attacks and changes positions by the
   game's own code. */
#include "system.h"
#include "card_db.h"
#include "host_cards.h"
#include "lab.h"
#include "host_observer.h"
#include <string.h>

extern char __bss_start[], engine_end[];
int host_duel_memory(int i, void **at, unsigned int *size)     /* the engine's data at its own place, and what the C files have */
{
    char *own = (char *)((unsigned int)__bss_start & ~0xFFFu);

    *at = i == 0 ? (void *)0x08913000 : own;
    *size = i == 0 ? 0x8000 : (unsigned int)engine_end - (unsigned int)own;
    return i < 2;
}
unsigned int host_duel_clock(void) { return 0; }
void *host_duel_copy(int i, unsigned int size)
{
    static struct { char none[0x1000]; } *room[2];

    if (room[i] == 0) { int a[6] = { 0, size, 3, 0x22, -1, 0 }; room[i] = (void *)sys(90, (int)a, 0, 0); }
    return room[i];
}

static int tried, show, uses[2], used[2];
static const char *const names[] = { "turn", "phase", "move", "face", "lp", "use", "attack", "stats", "counters", "end" };
static int result;
extern unsigned int duel_turn;
void lab_event(int kind, int a, int b, int c, int d)
{
    if (host_thinking) return;
    if (kind == LAB_END) result = a;
    if (kind == LAB_USE) uses[b & 1]++;
    if (!show) return;
    say(names[kind]); say(" "); number(a); say(" "); number(b); say(" "); number(c); say(" "); number(d); say("\n");
}
static int number_of(const char *s) { int n = 0; while (*s) n = n * 10 + *s++ - '0'; return n; }
static void shuffle(unsigned short *a, int n, unsigned int seed)
{
    while (n > 1) {
        int k = (seed = seed * 1103515245u + 12345u, (seed >> 16) % n--), t = a[k];

        a[k] = a[n]; a[n] = t;
    }
}

void start(int *stack)
{
    char **arg = (char **)(stack + 1);
    int thinks, cards, duels, first, votes, i, k, n, over, bad = 0, wins[4] = { 0 };

    cards_path = arg[1];
    cards = number_of(arg[2]); first = number_of(arg[3]); duels = number_of(arg[4]); votes = number_of(arg[5]);
    thinks = stack[0] > 6 ? number_of(arg[6]) : 0;                 /* 4 more: it tries and does nothing of it */
    host_think_dry = thinks >> 2;
    thinks &= 3;
    { extern int ht_w[11], host_battle_thinks, host_computer_plans_fusion; for (i = 8; i + 1 < stack[0]; i += 2) *(number_of(arg[i]) == 91 ? &host_computer_plans_fusion : number_of(arg[i]) == 90 ? &host_battle_thinks : number_of(arg[i]) == 94 ? (int *)&host_computer_tries : number_of(arg[i]) == 92 ? &host_computer_answers_well : number_of(arg[i]) == 93 ? &host_think_guesses : &ht_w[number_of(arg[i])]) = number_of(arg[i + 1]); }
    host_computer_tries = 1;
    show = talk = stack[0] > 7 && arg[7][0] == 'x';
    for (i = first; i < first + duels; i++) {
        LabDeck deck[2] = { { 0 } };
        int type[2] = { 1, 1 };

        lab_start((LabDeck[2]){ { 0 } }, i, 0, type);            /* reads the cards, for their numbers */
        for (n = 0; n < cards * 3; n++) {
            int id = host_card_number(n % cards);

            if (id == 0 || host_card_limits(id) & 4) continue;
            if (host_card_kind(id) == 1) { if (deck[0].n_extra < 15) deck[0].extra[deck[0].n_extra++] = id; }
            else if (deck[0].n_main < 40) deck[0].main[deck[0].n_main++] = id;
        }
        if (deck[0].n_main == 0) { say("FAIL no card added: the game has refused the file\n"); bad++; break; }
        deck[1] = deck[0];
        for (k = 0; k < 2; k++) shuffle(deck[k].main, deck[k].n_main, i * 31 + k);
        for (n = 0; show && n < cards; n++) { say("slot "); number(n); say(" "); number(host_card_number(n)); say("\n"); }
        host_computer_votes = votes; host_computer_thinks = thinks;
        lab_start(deck, i, i & 1, type);
        host_computer_votes = votes;
        host_computer_thinks = thinks;
        over = result = uses[0] = uses[1] = 0;
        for (n = 0; n < 400000 && !over && !lab_wrong(); n++) {
            over = lab_step();
            if (!over && !lab_wrong() && duel_turn > 200) { over = 2; result = 3; }
        }
        if (!over) { say("BAD duel "); number(i); say(": "); say(lab_wrong() ? lab_wrong() : "it does not end"); say("\n"); bad++; continue; }
        wins[result & 3]++; tried += host_think_tries; host_think_tries = 0; used[0] += uses[0]; used[1] += uses[1];
        if (show) { say("duel "); number(i); say(" turn "); number(duel_turn); say(" result "); number(result); say("\n"); }
    }
    say("first "); number(wins[1]); say(" second "); number(wins[2]); say(" nobody "); number(wins[3]); say(" uses "); number(used[0]); say(" "); number(used[1]); say(" trials "); number(tried); say("\n");
    sys(1, bad != 0, 0, 0);
}
__asm__(".globl _start\n_start: mov %esp, %eax\n push %eax\n call start\n");
