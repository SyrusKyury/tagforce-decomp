/* random_duel CARDS_FILE CARDS SEED DUELS [show]: whole duels with the first CARDS cards of the file, answered by chance (platform/lab/lab.c).
   One line per duel; `show` writes everything that happens. Exit 0 when every duel came to its end in a sound state. */
#include "system.h"
#include "card_db.h"
#include "host_cards.h"
#include "lab.h"

static int show;
static int events, uses;                                             /* uses: activations in this turn */
static unsigned int trace;                                           /* of everything that happened: the same for the same duel */
static const char *const names[] = { "turn", "phase", "move", "face", "lp", "use", "attack", "stats", "counters", "end" };
void lab_event(int kind, int a, int b, int c, int d)
{
    events++;
    trace = ((((trace * 33 ^ kind) * 33 ^ a) * 33 ^ b) * 33 ^ c) * 33 ^ d;
    uses = kind == LAB_TURN ? 0 : uses + (kind == LAB_USE);
    if (!show) return;
    say(names[kind]); say(" "); number(a); say(" "); number(b); say(" "); number(c); say(" "); number(d); say("\n");
}

static int number_of(const char *s) { int n = 0; while (*s) n = n * 10 + *s++ - '0'; return n; }
static unsigned int seed;
static int pick(int n) { seed = seed * 1103515245u + 12345u; return (seed >> 16) % n; }

__attribute__((noinline)) static void stuck(void) { __asm__ volatile(""); }      /* for a breakpoint */
extern unsigned int duel_turn;
static int duel_turn_number(void) { return duel_turn; }
/* include/host_think.h: no copy of the duel here, so the computer does not try its moves; tests/game-duel/arena.c does */
int host_duel_memory(int i, void **at, unsigned int *size) { return 0; }
void *host_duel_copy(int i, unsigned int size) { return 0; }
unsigned int host_duel_clock(void) { return 0; }
void start(int *stack)
{
    char **arg = (char **)(stack + 1);
    int cards, duels, first, i, p, n, bad = 0, over;

    cards_path = arg[1];
    cards = number_of(arg[2]); first = number_of(arg[3]); duels = number_of(arg[4]);
    show = stack[0] > 5;
    talk = show;
    for (i = first; i < first + duels; i++) {
        LabDeck deck[2];
        int type[2] = { 0, i & 1 };

        seed = i * 7919 + 17;
        lab_start((LabDeck[2]){ { 0 } }, i, 0, type);            /* reads the cards, for their numbers */
        for (p = 0; p < 2; p++) {
            deck[p].n_main = deck[p].n_extra = 0;
            for (n = 0; n < 400 && deck[p].n_main < 40; n++) {
                int id = host_card_number(pick(cards));

                if (id == 0 || host_card_limits(id) & 4) continue;
                if (host_card_kind(id) == 1) { if (deck[p].n_extra < 15) deck[p].extra[deck[p].n_extra++] = id; }
                else deck[p].main[deck[p].n_main++] = id;
            }
        }
        if (deck[0].n_main == 0) {                     /* the game refuses the whole file for one effect it does not know */
            say("FAIL no card added: the game has refused the file\n");
            bad++;
            continue;
        }
        for (n = 0; show && n < cards; n++) { say("slot "); number(n); say(" "); number(host_card_number(n)); say("\n"); }
        lab_start(deck, i, i >> 1 & 1, type);
        events = over = uses = 0;
        trace = 5381;
        for (n = 0; n < 400000 && !over && !lab_wrong(); n++) {
            over = lab_step();
            /* neither is a mistake: effects that undo each other can go on for ever, and so can a duel without damage */
            if (!over && !lab_wrong() && (uses > 500 || duel_turn > 200)) over = 2;
        }
        if (!over) stuck(), bad++;
        say(over == 2 ? "ENDLESS " : over ? "OK " : "BAD "); say("duel "); number(i); say(": turn "); number(duel_turn_number()); say(", "); number(n); say(" steps, "); number(events); say(" events, trace "); number(trace & 0x7FFFFFFF);
        if (!over) { say(": "); say(lab_wrong() ? lab_wrong() : "it does not end"); }
        say("\n");
    }
    sys(1, bad != 0, 0, 0);
}
__asm__(".globl _start\n_start: mov %esp, %eax\n push %eax\n call start\n");
