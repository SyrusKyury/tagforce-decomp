/* turn_test CARDS_FILE [show]: one turn of the computer player in positions that were played badly, with its trials (include/host_think.h). The cards: turn_cards.js. */
#include "system.h"
#include "card_db.h"
#include "host_cards.h"
#include "duel.h"
#include "lab.h"
#include "host_observer.h"
#include <string.h>

extern char __bss_start[], engine_end[];
extern unsigned int duel_turn;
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
    static struct { char none[0x1000]; } *room[2];

    if (room[i] == 0) { int a[6] = { 0, size, 3, 0x22, -1, 0 }; room[i] = (void *)sys(90, (int)a, 0, 0); }
    return room[i];
}

/* turn_cards.js */
enum { T_WEAK, T_WALL, T_ZERO, T_FOE, T_LILY, T_FUSE, T_SEARCH, T_SWAMP, T_ROID, T_HERO_A, T_HERO_B, T_HERO_C, T_FUSED_AB, T_FUSED_CD, T_FUSED_ROID, T_HERO_D, T_GOOD, T_DRAW, T_GROWS, T_GIFT, T_JAR, T_MASS, T_BOOM, T_BACK };
#define N_CARDS 24
static int show, bad, first_used, summons, order[64], n_order;
static const char *const names[] = { "turn", "phase", "move", "face", "lp", "use", "attack", "stats", "counters", "end" };
static int slot_of(int id) { int k; for (k = 0; k < N_CARDS; k++) if (host_card_number(k) == id) return k; return -1; }
void lab_event(int kind, int a, int b, int c, int d)
{
    if (host_thinking) return;
    if (kind == LAB_USE && n_order < 64) order[n_order++] = slot_of(a);
    if (!show) return;
    say("    "); say(names[kind]); say(" "); number(a); say(" "); number(b); say(" "); number(c); say(" "); number(d); say("\n");
}

static void weighed(int what, int a, int b, int c, int d)       /* shown with the moves: what the computer thought of them */
{
    if (what != HOST_WATCH_CHOICE || host_thinking) return;
    say(a & HOST_WATCH_CHOSEN ? "    > " : "      "); number(b); say(" card "); number(c ? slot_of(c) : -1); say(": "); number(d); say("\n");
}

static DuelCard take(int p, int k)                             /* a card k of p from the deck, or the extra deck */
{
    DuelPlayer *d = &duel.players[p];
    DuelCard c = { 0 };
    int i, id = host_card_number(k);

    for (i = 0; i < (int)d->n_d; i++)
        if (d->zone_d[i].id == id) {
            c = d->zone_d[i];
            for (d->n_d--; i < (int)d->n_d; i++) d->zone_d[i] = d->zone_d[i + 1];
            return c;
        }
    say("FAIL not in the deck: "); number(k); say("\n");
    bad++;
    return c;
}
static void put(int p, int z, int k, int pos, int faceup)
{
    DuelSlot *s = &duel.players[p].field[z];

    memset(s, 0, sizeof *s);
    s->card = take(p, k);
    s->pos = pos;
    s->faceup = faceup;
}
static void hold(int k) { duel.players[0].hand[duel.players[0].n_hand++] = take(0, k); }

static void begin(const char *name, unsigned int seed)         /* the computer's Main Phase in turn 3, with nothing on either side */
{
    LabDeck deck[2] = { { 0 } };
    int type[2] = { 1, 1 }, i, p, k, n, thinks = host_computer_thinks;

    say(name); say("\n");
    lab_start((LabDeck[2]){ { 0 } }, 1, 0, type);
    for (p = 0; p < 2; p++) {
        for (k = 0; k < N_CARDS; k++) {
            int id = host_card_number(k);

            if (host_card_kind(id) == 1) deck[p].extra[deck[p].n_extra++] = id;
            else for (i = 0; i < (k < T_GIFT ? 3 : 2); i++) deck[p].main[deck[p].n_main++] = id;
        }
    }
    host_computer_thinks = 0;
    { int was = show; show = 0; lab_start(deck, seed, 0, type);
    for (n = 0; n < 100000 && !(duel_turn == 2 && duel.phase == 2 && duel.turn_player == 0); n++) lab_step(); show = was; }
    host_computer_thinks = thinks;
    if (duel_turn != 2) { say("FAIL no Main Phase\n"); bad++; }
    for (p = 0; p < 2; p++) {
        DuelPlayer *d = &duel.players[p];

        for (i = 0; i < 11; i++) if (d->field[i].card.id != 0) { d->zone_d[d->n_d++] = d->field[i].card; memset(&d->field[i], 0, sizeof d->field[i]); }
        for (i = 0; i < (int)d->n_hand; i++) d->zone_d[d->n_d++] = d->hand[i];
        for (i = 0; i < (int)d->n_grave; i++) d->zone_d[d->n_d++] = d->grave[i];
        d->n_hand = d->n_grave = 0;
        d->lp = 8000;
        d->flags &= ~(1 << 17);
    }
    for (i = (int)duel.players[1].n_d - 1, n = 0; n < 4; n++, i--) duel.players[1].hand[duel.players[1].n_hand++] = duel.players[1].zone_d[--duel.players[1].n_d];
    n_order = 0;
}
static void turn(void) { int n; for (n = 0; n < 400000 && duel_turn == 2 && !lab_wrong(); n++) if (lab_step()) break; if (lab_wrong()) { say("FAIL "); say(lab_wrong()); say("\n"); bad++; } }
static void his_turn(void) { int n; for (n = 0; n < 400000 && duel_turn <= 3 && !lab_wrong(); n++) if (lab_step()) break; if (lab_wrong()) { say("FAIL "); say(lab_wrong()); say("\n"); bad++; } }
static void bury(int k) { duel.players[0].grave[duel.players[0].n_grave++] = take(0, k); }
static int is_set(int k) { int z; for (z = 0; z < 11; z++) if (duel.players[0].field[z].card.id == host_card_number(k)) return !duel.players[0].field[z].faceup; return 0; }
static int there(int p, int k) { int z; for (z = 0; z < 5; z++) if (duel.players[p].field[z].card.id == host_card_number(k)) return z + 1; return 0; }
static int attacks_with(int k) { int z = there(0, k); return z && duel.players[0].field[z - 1].faceup && duel.players[0].field[z - 1].pos == 0; }
static int in_hand(int k) { int i, n = 0; for (i = 0; i < (int)duel.players[0].n_hand; i++) n += duel.players[0].hand[i].id == host_card_number(k); return n; }
static int in_grave(int k) { int i, n = 0; for (i = 0; i < (int)duel.players[0].n_grave; i++) n += duel.players[0].grave[i].id == host_card_number(k); return n; }
static void check(const char *what, int got, int want)
{
    say(got == want ? "  PASS " : "  FAIL "); say(what);
    if (got != want) { int z, i; bad++; say(": "); number(got); say("\n      field"); for (z = 0; z < 5; z++) if (duel.players[0].field[z].card.id) { say(" "); number(slot_of(duel.players[0].field[z].card.id)); say(duel.players[0].field[z].pos ? "d" : "a"); say(duel.players[0].field[z].faceup ? "" : "?"); }
        say("  hand"); for (i = 0; i < (int)duel.players[0].n_hand; i++) { say(" "); number(slot_of(duel.players[0].hand[i].id)); }
        say("  used"); for (i = 0; i < n_order; i++) { say(" "); number(order[i]); } }
    say("\n");
}

#include "turn_scenes.h"

void start(int *stack)
{
    char **arg = (char **)(stack + 1);

    cards_path = arg[1];
    show = stack[0] > 2;
    host_computer_tries = 1;
    if (show) host_observer = weighed;
    scenes();
    say(bad ? "failed\n" : "passed\n");
    sys(1, bad != 0, 0, 0);
}
__asm__(".globl _start\n_start: mov %esp, %eax\n push %eax\n call start\n");
