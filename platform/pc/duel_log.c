/* The log of a duel in words, for the page to save (platform/web/ui/features/26-duel-log.js): every move, both hands at the start of each turn, and what the
   computer thought of its moves. It watches the duel from outside (include/host_observer.h) and changes nothing in it. The text has the cards of both sides. */
#include <string.h>
#include "duel.h"
#include "card_db.h"
#include "host_cards.h"
#include "host_observer.h"
#include "../lab/lab.h"

static const char *wrong;
static void write_event(int kind, int a, int b, int c, int d);
#define lab_event write_event
#include "duel_watch.h"
#undef lab_event

extern unsigned int duel_view_player;                          /* the player at the machine */
extern int duel_w_08917DC4, duel_w_089195E4;                   /* the duel is over; 1 the player at the machine has won, 2 the other, 3 nobody */
unsigned short *card_get_name(int id);
int card_is_monster(int id);

/* ---- the text */
#define ROOM (1 << 19)
static char text[ROOM];
static volatile unsigned int size, number, over;               /* number: of the duels since the start of the game */

const char *host_duel_log(void) { return text; }
unsigned int host_duel_log_size(void) { return size; }
unsigned int host_duel_log_state(void) { return number * 2 + over; }

static unsigned int at;                                        /* size, with the line that is being written */
static void byte(int c)
{
    if (at < ROOM - 64) text[at++] = c;                        /* a duel longer than that is cut off; the last words fit */
}
static void put(const char *s) { while (*s) byte(*s++); }
static void put_n(int v)
{
    char b[12];
    int i = 11;
    unsigned int u = v < 0 ? 0u - v : (unsigned int)v;

    b[i] = 0;
    do b[--i] = '0' + u % 10; while (u /= 10);
    if (v < 0) b[--i] = '-';
    put(b + i);
}
static void line(void) { byte('\n'); size = at; }

static void put_card(int id)
{
    const unsigned short *s = id != 0 ? card_get_name(id) : 0;

    if (s == 0 || *s == 0) { put("card "); put_n(id); return; }
    for (; *s; s++) {
        unsigned int c = *s;

        if (c >= 0xD800 && c < 0xDC00 && s[1] >= 0xDC00 && s[1] < 0xE000) c = 0x10000 + ((c - 0xD800) << 10) + (*++s - 0xDC00);
        if (c < 32) c = ' ';
        if (c < 0x80) { byte(c); continue; }
        if (c < 0x800) byte(0xC0 | c >> 6);
        else {
            if (c < 0x10000) byte(0xE0 | c >> 12);
            else { byte(0xF0 | c >> 18); byte(0x80 | (c >> 12 & 63)); }
            byte(0x80 | (c >> 6 & 63));
        }
        byte(0x80 | (c & 63));
    }
}

static const char *who(int p) { return (unsigned int)(p & 1) == (duel_view_player & 1) ? "You" : "Opponent"; }
static const char *whose(int p) { return (unsigned int)(p & 1) == (duel_view_player & 1) ? "your" : "the opponent's"; }
static const char *place(int z)
{
    static const char *const names[] = { "hand", "Extra Deck", "Deck", "Graveyard", "banished cards" };

    return z < 11 ? "field" : names[z - 11];
}
static void put_points(int v) { if (v < 0) put("?"); else put_n(v); }
static void put_stats(int atk, int def) { put(" ("); put_points(atk); put("/"); put_points(def); put(")"); }

static void put_list(const char *title, const DuelCard *c, int n)
{
    int i, m, copies, told = 0;

    put(title); put(" ("); put_n(n); put("): ");
    for (i = 0; i < n; i++) {
        for (m = 0; m < i && c[m].id != c[i].id; m++) {}
        if (m < i) continue;                                   /* the copies of a card are told once */
        if (told++) put(", ");
        for (copies = 0, m = i; m < n; m++) copies += c[m].id == c[i].id;
        if (copies > 1) { put_n(copies); put("x "); }
        put_card(c[i].id);
    }
    if (n == 0) put("none");
    line();
}

static void put_side(int p)                                    /* what a player has, as the turn begins */
{
    const DuelPlayer *q = &duel.players[p];
    int z, n = 0;

    put("  "); put(who(p)); put(": "); put_n(q->lp); put(" LP, "); put_n(q->n_d); put(" cards in the Deck, "); put_n(q->n_grave); put(" in the Graveyard"); line();
    put_list("    Hand", q->hand, q->n_hand);
    put("    Field: ");
    for (z = 0; z < 11; z++) {
        const DuelSlot *s = &q->field[z];

        if (s->card.id == 0) continue;
        if (n++) put(", ");
        put_card(s->card.id);
        if (z < 5 && s->faceup) { DuelStats st; duel_field_stats(p, z, &st); put_stats(st.atk, st.def); }
        put(!s->faceup ? " [face-down]" : z >= 5 ? "" : s->pos ? " [defense]" : " [attack]");
    }
    if (n == 0) put("nothing");
    line();
}

/* ---- the events */
static int phase = -1, choosing;
static void begin(void)                                        /* an event: under the phase it belongs to */
{
    static const char *const names[] = { "Draw Phase", "Standby Phase", "Main Phase 1", "Battle Phase", "Main Phase 2", "End Phase" };

    if (phase >= 0) { put(" "); put(names[phase]); line(); phase = -1; }
    choosing = 0;
    put("  ");
}

static void moved(int id, int from, int to, int look)
{
    int p = to >> 4, z = to & 15, q = from >> 4, y = from & 15;

    if (to >= LAB_NOWHERE) { put_card(id); put(" is gone"); return; }
    if (z < 11) {
        if (from < LAB_NOWHERE && y < 11) { if (p != q) { put(who(p)); put(p == (int)duel_view_player ? " take control of " : " takes control of "); put_card(id); } else { put_card(id); put(" moves to another zone"); } return; }
        put(who(p)); put(": ");
        put(z < 5 ? (look & 1 ? "Summons " : "Sets ") : look & 1 ? "plays " : "Sets ");
        put_card(id);
        if (from < LAB_NOWHERE && (y != 11 || p != q)) { put(" from "); put(whose(q)); put(" "); put(place(y)); }
        if (z < 5 && look & 1) { DuelStats st; duel_field_stats(p, z, &st); put_stats(st.atk, st.def); }
        if (z < 5) put(look & 2 ? (look & 1 ? " in Defense Position" : " face-down") : " in Attack Position");
        return;
    }
    if (from < LAB_NOWHERE && y == 13 && z == 11 && p == q) { put(who(p)); put(": draws "); put_card(id); return; }
    put_card(id);
    if (from < LAB_NOWHERE) { put(" goes from "); put(whose(q)); put(" "); put(place(y)); }
    put(" to "); put(whose(p)); put(" "); put(place(z));
}

static void write_event(int kind, int a, int b, int c, int d)
{
    static const char *const reasons[] = { "", "no Life Points are left", "the other one gave up", "Exodia is complete", "Destiny Board is complete", "", "an effect of a card", "Final Countdown is over", "the other one has no card to draw", "more Life Points at the end" };

    if (kind == LAB_PHASE) { phase = b; return; }
    if (kind == LAB_TURN) {
        phase = -1;
        line(); put("=== Turn "); put_n(b + 1); put(": "); put(who(a)); put(" ==="); line();
        put_side(duel_view_player & 1); put_side(1 - (duel_view_player & 1));
        return;
    }
    if (kind != LAB_END) begin();
    switch (kind) {
    case LAB_MOVE: moved(a, b, c, d); break;
    case LAB_FACE: put_card(a); put(" is now "); put(!(d & 1) ? "face-down" : (b & 15) >= 5 ? "face-up" : d & 2 ? "face-up in Defense Position" : "in Attack Position"); break;
    case LAB_LP: put(who(a)); put(": "); put_n(b); put(" -> "); put_n(c); put(" LP"); break;
    case LAB_USE: put(who(b)); put(": activates "); put_card(a); if ((c & 15) == 11 && card_is_monster(a)) put(" from the hand"); if ((c & 15) == 14) put(" in the Graveyard"); break;
    case LAB_STATS: put_card(a); put(" has now"); put_stats(c, d); break;
    case LAB_COUNTERS: put_card(a); put(" has "); put_n(c); put(c == 1 ? " counter" : " counters"); break;
    case LAB_END:
        put("\n=== "); put(a == 3 ? "Nobody wins" : a == 1 ? "You win" : "The opponent wins");
        if (b > 0 && b < 10 && reasons[b][0]) { put(": "); put(reasons[b]); }
        put(" ===");
        break;
    }
    line();
}

static void attack(int p, int z, int tp, int tz)
{
    begin();
    put(who(p)); put(": "); put_card(duel.players[p & 1].field[z].card.id); put(" attacks ");
    if (tz >= 0 && tz < 5 && duel.players[tp & 1].field[tz].card.id != 0) { put_card(duel.players[tp & 1].field[tz].card.id); if (!duel.players[tp & 1].field[tz].faceup) put(" [face-down]"); }
    else put("directly");
    line();
}

/* One line for each move the computer has weighed, the points are those of include/host_think.h. */
static void choice(int p, int move, int id, int points)
{
    int kind = move & 7, arg = move >> 3;

    if (!choosing) { begin(); put(who(p)); put(" (computer) weighs its moves:"); line(); choosing = 1; }
    put(p & HOST_WATCH_CHOSEN ? "    > " : "      ");
    if (kind == 1) { put(arg ? "Set " : "Summon "); put_card(id); }
    else if (kind == 2) { put("use "); put_card(id); }
    else put(kind == 3 ? "keep the Fusion Spells for later" : "nothing of these");
    put(": ");
    if (points <= -1000000) put(points <= -3000000 ? "no time to try" : points <= -2000000 ? "cannot be done" : points <= -1500000 ? "does not end" : "loses the duel");
    else if (points >= 900000) put("wins the duel");
    else put_n(points);
    line();
}

static int fresh;
static void start(void)
{
    number++;
    over = 0;
    size = at = 0;
    phase = -1;
    choosing = 0;
    fresh = 1;
}

static void watch(int what, int a, int b, int c, int d)
{
    int busy;

    if (what == HOST_WATCH_START) { start(); return; }
    if (host_thinking || number == 0) return;
    if (what == HOST_WATCH_ATTACK) { attack(a, b, c, d); return; }
    if (what == HOST_WATCH_CHOICE) { choice(a, b, c, d); return; }
    if (a == 0) {
        if (!fresh) return;
        fresh = 0;
        wrong = 0;
        for_long = 0;
        put("Yu-Gi-Oh! GX Tag Force, duel "); put_n(number); put(host_computer_tries ? ", the computer that tries its moves" : ", the game's own computer"); line();
        for (a = 0; a < 2; a++) {
            const DuelPlayer *q = &duel.players[a ^ (duel_view_player & 1)];

            put_list(a ? "Opponent, Deck" : "You, Deck", q->zone_d, q->n_d);
            put_list("  Extra Deck", q->zone_c, q->n_18);
        }
        look();
        was = is;
        was.turn = -1;
        return;
    }
    busy = a == 2;
    if (over) return;
    if (busy || duel_chain.len != was.chain || duel_w_08917DC4 != 0) { report(); wrong = 0; }     /* only commands change the field */
    if (duel_w_08917DC4 != 0) {
        write_event(LAB_END, duel_w_089195E4 == 1 ? 1 : duel_w_089195E4 == 2 ? 2 : 3, duel.players[(duel_view_player ^ (duel_w_089195E4 == 2)) & 1].unk20[3], 0, 0);
        over = 1;
    }
}

__attribute__((constructor)) static void set(void) { host_observer = watch; }
void host_duel_log_start(void) { set(); }                      /* for a program without constructors: tests/game-duel/log_test.c */
