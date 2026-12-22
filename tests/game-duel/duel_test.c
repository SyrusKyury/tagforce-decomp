/* The player's own cards in the game's duel engine: see build.py. duel_test CARDS_FILE ; the cards are made by cards.js. */
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "duel.h"
#include "card_db.h"
#include "host_cards.h"

/* ---- the system */
static int sys(int n, int a, int b, int c)
{
    int r;

    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "b"(a), "c"(b), "d"(c) : "memory");
    return r;
}
int open(const char *path, int flags, ...) { return sys(5, (int)path, flags, 0); }
int read(int fd, void *p, unsigned long n) { return sys(3, fd, (int)p, n); }
int close(int fd) { return sys(6, fd, 0, 0); }
void *memcpy(void *d, const void *s, unsigned long n) { unsigned long i; for (i = 0; i < n; i++) ((char *)d)[i] = ((const char *)s)[i]; return d; }
void *memset(void *d, int c, unsigned long n) { unsigned long i; for (i = 0; i < n; i++) ((char *)d)[i] = c; return d; }
int memcmp(const void *a, const void *b, unsigned long n)
{
    const unsigned char *x = a, *y = b;

    for (; n; n--, x++, y++)
        if (*x != *y) return *x - *y;
    return 0;
}
int memcmp2(const void *a, const void *b, unsigned long n) { return memcmp(a, b, n); }
static void say(const char *s) { int n = 0; while (s[n]) n++; sys(4, 1, (int)s, n); }
static void number(int v) { char b[12]; int i = 11; unsigned u = v < 0 ? -v : v; b[i] = 0; do b[--i] = '0' + u % 10; while (u /= 10); if (v < 0) b[--i] = '-'; say(b + i); }
static void stop(void) { sys(1, 1, 0, 0); }
void unexpected(const char *name) { say("FAIL the engine called "); say(name); say("\n"); stop(); }
static unsigned char heap[5 << 20];
void *__libc_malloc(unsigned long n) { return n <= sizeof heap ? heap : 0; }
void __libc_free(void *p) { (void)p; }
int fprintf(void *f, const char *s, ...) { (void)f; (void)s; return 0; }
static char *cards_path;
char *getenv(const char *name) { (void)name; return cards_path; }

/* ---- what the rest of the game gives the engine */
static unsigned char save[1 << 17];
SysSave *sysstate_get(void) { return (SysSave *)save; }
int sysvar_get_a8c(void) { return 0; }
int sysvar_get_a98(void) { return 0; }
int req_flag_get(int i) { (void)i; return 0; }                    /* no animation keeps the engine waiting */
unsigned short *dlg_text(int i);
static unsigned short words[256];
unsigned short *wcscpy(unsigned short *d, const unsigned short *s) { (void)s; d[0] = 0; return d; }
unsigned short *wcscat(unsigned short *d, const unsigned short *s) { (void)s; return d; }
unsigned short *table_get_entry(void *t, int i) { (void)t; (void)i; return words; }
unsigned short *sysmsg_get(int i) { (void)i; return words; }

/* ---- the engine */
extern int duel_player_type[2], duel_w_08919624, duel_w_08919630;
extern int (*duel_w_08919660)(DuelAct *a, unsigned int p, int z);
extern DuelAct *duel_w_089147DC;
void duel_08835F34(unsigned int p, int z, int i, int k);                  /* the cursor chose a card */
void duel_host_cb_set(void (*cb)(void));
void duel_host_args_get(int *out);
int duel_req_088D557C(void);
int duel_ai_atk_update(void);
int duel_088535C0(void);
void duel_08825DE0(unsigned int p, int uid, int z, int keep, int f);      /* Normal Summon from the hand */
void duel_field_stats(unsigned int p, int z, DuelStats *st);
int duel_0884E340(int id);
int duel_0886AE08(unsigned int p, int z, int id);
int duel_0884F30C(unsigned int code, int uid, int arg);
void duel_effects_tick(void);
int duel_slot_has_effect(unsigned int p, int z, int id);
int duel_ev_run(void);                                                    /* questions about the hand */
extern unsigned int duel_w_08919670;                                      /* and who answers */
#define duel_ev_player duel_w_08919670
unsigned int duel_0884C824(void);
void duel_0884C7C0(int i);
int duel_088420F4(void);                                                  /* the Standby Phase */
extern int (*duel_ai_checks_08907CE4[40])(unsigned int), (*duel_ai_checks_08907D84[32])(unsigned int), (*duel_ai_checks_08907E04[5])(unsigned int);
void duel_08826000(unsigned int p, int z);                                /* Flip Summon */
void duel_088C936C(unsigned int p, int z, int flip, int id, int opp);     /* an effect turns a card face-up */
void duel_088CAB04(unsigned int p, int i, int opp);                       /* discards hand card i */
void duel_088C625C(unsigned int p, int n, int opp);                       /* the top n cards of the deck to the Graveyard */
void duel_088C626C(unsigned int p, unsigned int uid, int opp);            /* one card of the deck to the Graveyard */
void duel_088C6BC8(unsigned int p, int z, int i, DuelCard *c, int opp);   /* a card is destroyed in a pile */
int duel_can_attack(unsigned int p, int z, int arg);
int duel_088D1F1C(DuelAct *a, int i);                                     /* an effect destroys one of the two cards of a battle */
int duel_direct_attack_kind(unsigned int p, int z, int arg);
void duel_mark_attacked(unsigned int p, int z);
int duel_088D1438(unsigned int p, int z, unsigned int opp, unsigned short id); /* destroyed by the effect of card id */
int duel_0883F174(unsigned int p);                                        /* one step of a battle */
extern int (*duel_ev_funcs[16])(unsigned int);
extern int duel_w_0891960C, duel_w_08919610, duel_atk_w28;
extern int duel_zone_order[5];                                            /* where a Special Summon puts the monster first */
int duel_088385C8(unsigned int p), duel_08838980(unsigned int p), duel_08838A84(unsigned int p), duel_08839360(unsigned int p), duel_0883A2BC(unsigned int p),
    duel_0883AEF8(unsigned int p), duel_0883B4A8(unsigned int p), duel_0883BB00(unsigned int p), duel_0883D798(unsigned int p);
void duel_088D1DF4(DuelCard *c, struct DuelActX x);                       /* a card of the battle leaves the field */

static int answer, asked, choice, offered, choice_hand, choice_list, listed;
static void host(void)
{
    int a[4];

    duel_host_args_get(a);
    if (a[0] == 0x31 && a[1] == 1) {                                /* a question with yes and no */
        asked++;
        duel_w_08919624 = answer;
    } else if (a[0] == 0x31) {                                      /* "answer with a card?": no */
        duel_w_08919624 = 0;
    } else if (a[0] == 0x32) {                                      /* a list of cards: the choice_list-th */
        listed = duel_0884C824();
        duel_0884C7C0(choice_list);
        duel_w_08919624 = 1;
    }
}

static int failed;
static const char *where;
static void check(const char *what, int got, int want)
{
    if (got == want) return;
    failed++;
    say("FAIL "); say(where); say(": "); say(what); say(" is "); number(got); say(", not "); number(want); say("\n");
}

/* The person's cursor on the field: `choice` (player * 16 + zone), when the game accepts it. offered: the zones it accepts. */
static void cursor(void)
{
    int at;

    if (duel_w_08919630 == 9 && duel_w_08919660((void *)(duel_ev_player & 1), 0xB, choice_hand)) duel_08835F34(duel_ev_player, 0xB, choice_hand, 0xB);
    if (duel_w_08919630 != 8) return;
    for (at = offered = 0; at < 32; at++)
        if ((at & 15) < 11 && duel_w_08919660(duel_w_089147DC, at >> 4, at & 15)) offered |= 1 << at;
    if (offered >> choice & 1) duel_08835F34(choice >> 4, choice & 15, 0, 0xB);
}

/* Runs until the engine has nothing left to do. */
static void settle(void)
{
    int n, idle = 0;

    for (n = 0; n < 20000 && idle < 3; n++) {
        cursor();
        idle = duel_req_088D557C() || duel_ev_run() || duel_ai_atk_update() || duel_088535C0() ? 0 : idle + 1;
    }
    check("the engine comes to rest", idle, 3);
}

#define OLD 4700                    /* a monster without rules of its own: the test's disc gives it a row */
static int next_uid[2];
static DuelCard give(int p, int id)
{
    DuelCard c = { 0 };
    int uid = p + 2 * ++next_uid[p];

    c.id = id;
    c.owner = p;
    c.uid_hi = uid >> 1;
    duel.list[uid] = c;
    return c;
}
static int uid_of(DuelCard c) { return CARD_UID(c); }
static int in_hand(int p, int id) { DuelCard c = give(p, id); duel.players[p].hand[duel.players[p].n_hand++] = c; return uid_of(c); }
static void in_grave(int p, int id) { duel.players[p].grave[duel.players[p].n_grave++] = give(p, id); }
static void in_deck(int p, int n) { while (n--) duel.players[p].zone_d[duel.players[p].n_d++] = give(p, OLD); }
static int on_field(int p, int z, int id)
{
    DuelSlot *s = &duel.players[p].field[z];

    s->card = give(p, id);
    s->faceup = 1;
    return uid_of(s->card);
}
static int monsters(int p) { int z, n = 0; for (z = 0; z < 5; z++) n += duel.players[p].field[z].card.id != 0; return n; }

static void begin(const char *name)
{
    where = name;
    settle();
    memset(&duel, 0, sizeof duel);
    memset(&duel_chain, 0, sizeof duel_chain);
    memset(&duel_special, 0, sizeof duel_special);
    next_uid[0] = next_uid[1] = asked = answer = choice = offered = choice_hand = choice_list = listed = 0;
    duel.players[0].lp = duel.players[1].lp = 8000;
    duel.turn = 3;
    duel.phase = 2;
    duel_player_type[0] = 0;                                        /* the person */
    duel_player_type[1] = 1;                                        /* the computer */
    in_deck(0, 10);
    in_deck(1, 10);
}
static void end(void) { static int before; settle(); if (failed == before) { say("PASS "); say(where); say("\n"); } before = failed; }
static void summon(int p, int z, int id) { duel_08825DE0(p, in_hand(p, id), z, 0, 1); settle(); }

/* The monster in zone z of p, one of the two cards of a battle, is destroyed by it: what the damage step does (duel_0883BB00). */
static int only_sent;                                              /* not destroyed: it goes to the Graveyard for another reason */
static void destroyed_in_battle(int p, int id, int z)
{
    struct DuelActX x = { 0 };
    DuelSlot *s = &duel_special.slot[0];                            /* the two cards of a battle are held here */

    memset(&duel_special, 0, sizeof duel_special);
    s->card = give(p, id);
    s->faceup = 1;
    duel_special.player[0] = p;
    duel_special.player[1] = 1 - p;
    duel_special.zone[0] = duel_special.zone[1] = z;
    duel_special.act[p].uid = uid_of(s->card);
    x.s_uid = uid_of(s->card);
    x.s_player = x.s_b18 = p;
    x.s_zone = z;
    x.s_b15 = !only_sent;                                           /* destroyed */
    x.s_b16 = 1;                                                    /* by the battle */
    x.s_b17 = 1;
    x.s_zone2 = 0xE;
    duel_088D1DF4(&s->card, x);
    settle();
    check("it is in the Graveyard", duel.players[p].grave[duel.players[p].n_grave - 1].id, id);
}

/* The person activates the effect of the monster in zone z. */
static void activate(int p, int z)
{
    DuelCard c = duel.players[p].field[z].card;

    check("it is activated", duel_0884F30C((unsigned)p << 31 | 3 << 21 | z << 16 | c.id, uid_of(c), 0), 1);
    settle();
}

static int new_target;                                             /* the attack goes on after its target has left */
/* The monster in zone z of p attacks zone tz (-1 the player): the game's steps from the declaration to the end of the battle. */
static void battle(int p, int z, int tz)
{
    static int (*const steps[])(unsigned int) = { duel_088385C8, duel_08838980, duel_08838A84, duel_08839360, duel_0883A2BC, duel_0883AEF8,
                                                 duel_0883B4A8, duel_0883BB00, duel_0883D798 };
    unsigned i;
    int n;

    for (i = 0; i < sizeof steps / sizeof steps[0]; i++) duel_ev_funcs[3 + i] = steps[i];
    memset(&duel_special, 0, sizeof duel_special);
    duel_special.player[0] = p;
    duel_special.player[1] = 1 - p;
    duel_special.unk8 = tz < 0;
    duel_special.zone[0] = z;
    duel_special.zone[1] = tz;
    duel_atk_w28 = new_target;
    duel.phase = 3;
    duel_w_0891960C = 3;
    duel_w_08919610 = 0;
    for (n = 0; n < 1000 && duel_w_0891960C >= 3 && duel_w_0891960C < 12; n++) {
        settle();
        duel_0883F174(p);
    }
    settle();
    check("the battle ends", duel_w_0891960C, 1);
}

static int nothing(unsigned int p) { (void)p; return 1; }
static void standby(int p)
{
    int i, n;

    for (i = 0; i < 40; i++) duel_ai_checks_08907CE4[i] = nothing;   /* the cards of the game */
    for (i = 0; i < 32; i++) duel_ai_checks_08907D84[i] = nothing;
    for (i = 0; i < 5; i++) duel_ai_checks_08907E04[i] = nothing;
    duel.turn_player = p;
    duel.phase = 1;
    duel.unk37a4 = 0;
    for (n = 0; n < 1000 && duel_088420F4() == 0; n++) settle();
    check("the Standby Phase ends", n < 1000, 1);
    settle();
}

/* The number of the card in a slot of the file, from the engine's side. */
static int card(int slot)
{
    int id;

    for (id = 4007; id < 6958; id++)
        if (host_card_slot(id) == slot) return id;
    say("FAIL no card in slot "); number(slot); say("\n");
    stop();
    return 0;
}

enum { DAMAGE, DAMAGE_PER_GRAVE, DRAW_ANY_SUMMON, LP_BATTLE, DRAW_OPTIONAL, DESTROY_ALL, MANUAL_DAMAGE, ALWAYS, PLAIN, TWO, DESTROY_ONE, BANISH_ONE, BOUNCE, BOOST,
       ATTACKS, TO_GRAVE, STANDBY, FLIPPED, COST_LIFE, COST_DISCARD, COST_TRIBUTE, COST_OPTIONAL, COST_BOOST, DESTROY_ST, REVIVE, SEARCH,
       ALL, PIERCING, DIRECT, BATTLE_PROOF, EFFECT_PROOF, UNTARGETABLE, CANNOT_ATTACK, BORROWED, LEVEL_8 };

/* A stand-in for an effect of the game, in the last place of its table of effects by hand. */
#define DONOR 4078
typedef struct { unsigned int id; int (*resolve)(DuelAct *, int); void *rest[4]; } Desc;
extern Desc duel_desc_3[0xD5];
void duel_088C5424(unsigned int p, int n);
static int gains(DuelAct *a, int b) { (void)b; if (a->id == DONOR) duel_088C5424(a->player, 600); return 0; }

#define LP(p) duel.players[p].lp
#define FIELD(p, z) duel.players[p].field[z].card.id

static void more(void)
{
    DuelStats st;
    DuelAct act = { 0 };
    int id, i;

    for (i = 0; i < 5; i++) duel_zone_order[i] = i;

    begin("a whole battle: a monster is destroyed and its effect follows");
    on_field(0, 1, OLD); on_field(1, 3, card(LP_BATTLE));           /* 1200 against 1000 */
    battle(0, 1, 3);
    check("the monster is gone", FIELD(1, 3), 0);
    check("LP after 200 damage and 1000 recovered", LP(1), 8800);
    check("the attacker stays", FIELD(0, 1), OLD);
    end();

    begin("when it attacks");
    on_field(0, 1, card(ATTACKS));
    battle(0, 1, -1);
    check("own LP", LP(0), 8100);
    check("the opponent's LP", LP(1), 7000);
    on_field(1, 0, card(ATTACKS));
    duel.players[0].field[1].flags = 0;                             /* it has not attacked in this turn */
    battle(0, 1, 0);
    check("only the attacker's", LP(1), 7000);
    check("again", LP(0), 8200);
    on_field(0, 2, card(ATTACKS));
    new_target = 1;
    battle(0, 2, -1);
    new_target = 0;
    check("not again when only the target changes", LP(0), 8200);
    end();

    begin("sent to the Graveyard from the field, the hand and the deck");
    id = card(TO_GRAVE);
    on_field(0, 1, id); on_field(1, 1, OLD);
    battle(1, 1, 1);
    check("by battle", LP(0), 8000 - 200 + 100);
    on_field(0, 2, id);
    duel_088D1438(0, 2, 1, OLD);
    settle();
    check("by an effect", LP(0), 8000);
    in_hand(0, id);
    duel_088CAB04(0, 0, 0);
    settle();
    check("discarded", LP(0), 8100);
    duel.players[0].zone_d[0].id = id;
    duel_088C625C(0, 1, 0);
    settle();
    check("from the deck", LP(0), 8200);
    duel.players[0].zone_d[3].id = id;
    duel.list[CARD_UID(duel.players[0].zone_d[3])].id = id;
    duel_088C626C(0, CARD_UID(duel.players[0].zone_d[3]), 0);
    settle();
    check("chosen from the deck", LP(0), 8300);
    in_hand(0, id);
    duel_088C6BC8(0, 0xB, 0, &duel.players[0].hand[0], 0);
    settle();
    check("destroyed in the hand", LP(0), 8400);
    only_sent = 1;
    destroyed_in_battle(0, id, 1);
    check("sent by another way in a battle", LP(0), 8500);
    destroyed_in_battle(0, card(LP_BATTLE), 1);
    only_sent = 0;
    check("that is not destroyed by battle", LP(0), 8500);
    check("the other player", LP(1), 8000);
    end();

    begin("in the own Standby Phase");
    on_field(0, 1, card(STANDBY)); on_field(0, 4, card(STANDBY)); on_field(1, 1, card(STANDBY));
    duel.players[0].field[4].faceup = 0;
    standby(0);
    check("own LP", LP(0), 8100);
    check("the opponent's LP", LP(1), 8000);
    standby(1);
    check("the opponent's LP in his turn", LP(1), 8100);
    end();

    begin("flipped by a Flip Summon, an effect and an attack: once each");
    id = card(FLIPPED);
    for (i = 0; i < 3; i++) {
        on_field(0, i, id);
        duel.players[0].field[i].faceup = 0;
        duel.players[0].field[i].pos = 1;
    }
    duel_08826000(0, 0);
    settle();
    check("Flip Summon", LP(0), 8100);
    duel_088C936C(0, 1, 1, 0, 0);
    settle();
    check("effect", LP(0), 8200);
    on_field(1, 0, OLD);
    battle(1, 0, 2);
    check("attacked", LP(0), 8300);
    summon(0, 3, id);
    check("not when Normal Summoned", LP(0), 8300);
    end();

    begin("life points as cost");
    on_field(0, 1, card(COST_LIFE));
    activate(0, 1);
    check("own LP", LP(0), 7300);
    check("the opponent's LP", LP(1), 7000);
    duel_effects_tick();
    LP(0) = 700;
    check("not when it would take the last ones", duel_0886AE08(0, 1, card(COST_LIFE)), 0);
    LP(0) = 701;
    check("with one more", duel_0886AE08(0, 1, card(COST_LIFE)) != 0, 1);
    end();

    begin("discarded cards as cost");
    id = card(COST_DISCARD);
    on_field(0, 1, id);
    in_hand(0, OLD);
    check("one card is not enough", duel_0886AE08(0, 1, id), 0);
    in_hand(0, card(PLAIN)); in_hand(0, card(PLAIN));
    choice_hand = 1;
    activate(0, 1);
    check("the hand: 3 - 2 + 1", duel.players[0].n_hand, 2);
    check("the card that was kept", duel.players[0].hand[0].id, OLD);
    check("Graveyard", duel.players[0].n_grave, 2);
    end();

    begin("the card itself as cost");
    id = card(COST_TRIBUTE);
    on_field(0, 1, id);
    check("nothing to destroy, not offered", duel_0886AE08(0, 1, id), 0);
    on_field(1, 2, OLD);
    choice = 16 + 2;
    activate(0, 1);
    check("own zone", FIELD(0, 1), 0);
    check("their zone", FIELD(1, 2), 0);
    check("its other effect follows", LP(0), 8100);
    check("nothing is written on the free zone", duel.players[0].field[1].effects, 0);
    end();

    begin("the card that pays cannot be the one that gets stronger");
    on_field(0, 1, card(COST_BOOST));
    check("alone, not offered", duel_0886AE08(0, 1, card(COST_BOOST)), 0);
    on_field(0, 2, OLD);
    choice = 2;
    activate(0, 1);
    check("what can be chosen", offered, 1 << 2);
    duel_field_stats(0, 2, &st);
    check("ATK", st.atk, 1700);
    end();

    begin("an effect that is refused costs nothing");
    in_hand(0, OLD); in_hand(1, OLD);
    summon(0, 1, card(COST_OPTIONAL));
    check("questions", asked, 1);
    check("the hand", duel.players[0].n_hand, 1);
    check("LP", LP(0), 8000);
    answer = 1;
    summon(0, 2, card(COST_OPTIONAL));
    check("the hand after yes", duel.players[0].n_hand, 0);
    check("LP after yes", LP(0), 9000);
    summon(0, 3, card(COST_OPTIONAL));
    check("no question without a card to discard", asked, 2);
    summon(1, 1, card(COST_OPTIONAL));
    check("the computer pays too", duel.players[1].n_hand, 0);
    check("the computer's LP", LP(1), 9000);
    end();

    begin("a Spell or Trap is destroyed");
    on_field(1, 1, OLD); on_field(1, 6, OLD); on_field(0, 6, OLD);
    choice = 16 + 6;
    summon(0, 2, card(DESTROY_ST));
    check("what can be chosen", offered, 1 << 22);
    check("it is gone", FIELD(1, 6), 0);
    check("the rest stays", FIELD(1, 1) == OLD && FIELD(0, 6) == OLD, 1);
    end();

    begin("a monster comes back from the Graveyard");
    in_grave(0, OLD); in_grave(0, card(DAMAGE)); in_grave(1, OLD);
    choice_list = 1;
    summon(0, 2, card(REVIVE));
    check("what can be chosen", listed, 2);
    check("own monsters", monsters(0), 2);
    check("it is the chosen one", FIELD(0, 0), card(DAMAGE));
    check("Graveyard", duel.players[0].n_grave, 1);
    check("a Special Summon is not a Normal Summon", LP(1), 8000);
    end();

    begin("not into a full field, but in the place of the card that pays");
    id = card(REVIVE);
    in_grave(0, OLD);
    for (i = 0; i < 4; i++) on_field(0, i, card(PLAIN));
    summon(0, 4, id);
    check("Graveyard", duel.players[0].n_grave, 1);
    activate(0, 4);
    check("the zone", FIELD(0, 4), OLD);
    check("Graveyard afterwards", duel.players[0].grave[0].id, id);
    end();

    begin("the computer brings a monster back");
    in_grave(1, OLD);
    summon(1, 2, card(REVIVE));
    check("its monsters", monsters(1), 2);
    end();

    begin("a monster from the deck to the hand");
    duel.players[0].zone_d[7].id = card(PLAIN);
    duel.players[0].zone_d[8].id = card(LEVEL_8);
    choice_list = 7;
    summon(0, 2, card(SEARCH));
    check("what can be chosen, up to level 4", listed, 9);
    check("the hand", duel.players[0].n_hand, 1);
    check("the chosen one", duel.players[0].hand[0].id, card(PLAIN));
    check("deck", duel.players[0].n_d, 9);
    end();

    begin("ATK and DEF for all monsters of its player");
    on_field(0, 0, card(ALL)); on_field(0, 1, OLD); on_field(1, 1, OLD);
    in_hand(0, OLD); in_hand(0, OLD);
    duel_field_stats(0, 1, &st);
    check("ATK", st.atk, 1200 + 300);
    check("DEF", st.def, 800 + 100);
    duel_field_stats(0, 0, &st);
    check("its own ATK", st.atk, 1000 + 300);
    duel_field_stats(1, 1, &st);
    check("the opponent's ATK", st.atk, 1200);
    duel.players[0].field[0].faceup = 0;
    duel_field_stats(0, 1, &st);
    check("ATK when it is face-down", st.atk, 1200);
    end();

    begin("piercing damage and two attacks");
    id = card(PIERCING);
    on_field(0, 0, id); on_field(0, 1, OLD);
    for (i = 0; i < 2; i++) { on_field(1, i, OLD); duel.players[1].field[i].pos = 1; }
    battle(0, 0, 0);
    check("1500 against 800 DEF", LP(1), 8000 - 700);
    battle(0, 1, 1);
    check("another monster does not pierce", LP(1), 8000 - 700);
    check("it may attack again", duel_can_attack(0, 0, 0), 1);
    check("the other may not", duel_can_attack(0, 1, 0), 0);
    battle(0, 0, -1);
    check("the second attack", LP(1), 8000 - 700 - 1500);
    check("no third one", duel_can_attack(0, 0, 0), 0);
    end();

    begin("direct attacks");
    on_field(0, 0, card(DIRECT)); on_field(0, 1, OLD); on_field(1, 0, OLD);
    check("it can", duel_direct_attack_kind(0, 0, 1), 1);
    check("another cannot", duel_direct_attack_kind(0, 1, 1), 0);
    battle(0, 0, -1);
    check("the opponent's LP", LP(1), 7000);
    end();

    begin("not destroyed by battle");
    on_field(0, 0, card(BATTLE_PROOF)); on_field(1, 0, OLD);
    battle(1, 0, 0);
    check("it stays", FIELD(0, 0), card(BATTLE_PROOF));
    check("LP", LP(0), 7800);
    duel.players[1].field[0].flags = 0;
    battle(0, 0, 0);
    check("also when it attacks", FIELD(0, 0), card(BATTLE_PROOF));
    duel_088D1438(0, 0, 1, OLD);
    settle();
    check("effects destroy it", FIELD(0, 0), 0);
    end();

    begin("not destroyed by effects");
    on_field(0, 0, card(EFFECT_PROOF)); on_field(0, 1, OLD); on_field(1, 0, OLD);
    summon(1, 2, card(DESTROY_ALL));
    check("it stays", FIELD(0, 0), card(EFFECT_PROOF));
    check("the other does not", FIELD(0, 1), 0);
    memset(&duel_special, 0, sizeof duel_special);
    duel_special.player[1] = 1;
    duel_special.slot[0] = duel.players[0].field[0];
    act.id = OLD;
    act.player = 1;
    check("also in the damage step", duel_088D1F1C(&act, 0), 0);
    battle(1, 0, 0);
    check("a battle destroys it", FIELD(0, 0), 0);
    on_field(0, 0, card(EFFECT_PROOF));
    duel_088D1438(0, 0, 0, 0);
    settle();
    check("and so does a rule", FIELD(0, 0), 0);
    end();

    begin("not chosen by effects of the opponent");
    on_field(0, 0, card(UNTARGETABLE)); on_field(0, 1, OLD);
    choice = 1;
    duel_player_type[1] = 0;
    summon(1, 2, card(DESTROY_ONE));
    check("what can be chosen", offered, 1 << 1);
    choice = 0;
    summon(0, 2, card(BOOST));
    check("by its player", offered & 1, 1);
    check("the rule holds", host_slot_rule(0, 0, HOST_ACTION_UNTARGETABLE), 1);
    duel.players[0].field[0].flags |= 1 << 5;                       /* its effect is negated */
    check("not when it is negated", host_slot_rule(0, 0, HOST_ACTION_UNTARGETABLE), 0);
    end();

    begin("cannot attack");
    on_field(0, 0, card(CANNOT_ATTACK)); on_field(0, 1, OLD);
    check("it", duel_can_attack(0, 0, 0), 0);
    check("another", duel_can_attack(0, 1, 0), 1);
    end();
}

static void tests(void)
{
    DuelStats st;
    int id;

    begin("damage when Normal Summoned");
    summon(0, 2, card(DAMAGE));
    check("the monster is on the field", duel.players[0].field[2].card.id, card(DAMAGE));
    check("the opponent's LP", duel.players[1].lp, 7500);
    check("own LP", duel.players[0].lp, 8000);
    end();

    begin("the computer's copy hits the person");
    summon(1, 0, card(DAMAGE));
    check("the person's LP", duel.players[0].lp, 7500);
    end();

    begin("a monster without effects does nothing");
    summon(0, 2, card(PLAIN));
    summon(1, 2, OLD);
    check("LP", duel.players[1].lp + duel.players[0].lp, 16000);
    check("monsters", monsters(0) + monsters(1), 2);
    end();

    begin("damage for each monster in the own Graveyard");
    in_grave(0, OLD); in_grave(0, OLD); in_grave(0, OLD); in_grave(1, OLD);
    summon(0, 2, card(DAMAGE_PER_GRAVE));
    check("the opponent's LP", duel.players[1].lp, 8000 - 3 * 200);
    end();

    begin("nothing is activated when the amount is zero");
    summon(0, 2, card(DAMAGE_PER_GRAVE));
    check("the opponent's LP", duel.players[1].lp, 8000);
    end();

    begin("two cards are drawn");
    summon(0, 1, card(DRAW_ANY_SUMMON));
    check("hand", duel.players[0].n_hand, 2);
    check("deck", duel.players[0].n_d, 8);
    end();

    begin("life points when destroyed by battle, for the owner");
    destroyed_in_battle(1, card(LP_BATTLE), 3);
    check("LP", duel.players[1].lp, 9000);
    check("the other's LP", duel.players[0].lp, 8000);
    end();

    begin("the player may refuse");
    destroyed_in_battle(0, card(DRAW_OPTIONAL), 3);
    check("questions", asked, 1);
    check("hand", duel.players[0].n_hand, 0);
    end();

    begin("the player may accept");
    answer = 1;
    destroyed_in_battle(0, card(DRAW_OPTIONAL), 3);
    check("questions", asked, 1);
    check("hand", duel.players[0].n_hand, 1);
    end();

    begin("every monster of the opponent is destroyed");
    on_field(0, 0, OLD); on_field(1, 0, OLD); on_field(1, 1, OLD); on_field(1, 4, OLD);
    summon(0, 2, card(DESTROY_ALL));
    check("their monsters", monsters(1), 0);
    check("their Graveyard", duel.players[1].n_grave, 3);
    check("own monsters", monsters(0), 2);
    end();

    begin("a manual effect works once per turn");
    id = card(MANUAL_DAMAGE);
    on_field(0, 2, id);
    check("the game offers it", duel_0884E340(id) != 0 && duel_0886AE08(0, 2, id) != 0, 1);
    check("a card without one is not offered", duel_0884E340(card(DAMAGE)), 0);
    activate(0, 2);
    check("the opponent's LP", duel.players[1].lp, 7700);
    check("not twice", duel_0886AE08(0, 2, id), 0);
    duel_effects_tick();                                            /* the end of the turn */
    check("again in the next turn", duel_0886AE08(0, 2, id) != 0, 1);
    end();

    begin("not in the opponent's turn");
    on_field(0, 2, id);
    duel.turn_player = 1;
    check("the game offers it", duel_0886AE08(0, 2, id), 0);
    end();

    begin("continuous ATK and DEF");
    on_field(0, 2, card(ALWAYS));
    in_hand(0, OLD); in_hand(0, OLD);
    duel_field_stats(0, 2, &st);
    check("ATK", st.atk, 1000 + 300);
    check("DEF", st.def, 1000 + 2 * 100);
    duel.players[0].field[2].flags |= 1 << 5;                       /* its effect is negated */
    duel_field_stats(0, 2, &st);
    check("ATK when negated", st.atk, 1000);
    end();

    begin("two effects of one card do not mix");
    summon(0, 2, card(TWO));
    check("the opponent's LP", duel.players[1].lp, 7900);
    check("own LP", duel.players[0].lp, 8000);
    destroyed_in_battle(0, card(TWO), 1);
    check("own LP after the battle", duel.players[0].lp, 8700);
    check("the opponent's LP after the battle", duel.players[1].lp, 7900);
    end();

    begin("the player chooses which monster is destroyed");
    on_field(0, 0, OLD); on_field(1, 0, OLD); on_field(1, 3, OLD);
    duel.players[1].field[3].faceup = 0;
    choice = 16 + 3;
    summon(0, 2, card(DESTROY_ONE));
    check("what can be chosen", offered, 1 << 16 | 1 << 19);
    check("the chosen one", duel.players[1].field[3].card.id, 0);
    check("the other", duel.players[1].field[0].card.id, OLD);
    check("their Graveyard", duel.players[1].n_grave, 1);
    end();

    begin("the computer chooses too");
    on_field(0, 1, OLD);
    summon(1, 2, card(DESTROY_ONE));
    check("the person's monsters", monsters(0), 0);
    check("the computer's monsters", monsters(1), 1);
    end();

    begin("nothing to choose, nothing happens");
    on_field(0, 0, OLD);
    summon(0, 2, card(DESTROY_ONE));
    check("own monsters", monsters(0), 2);
    check("choices", offered, 0);
    end();

    begin("an optional choice from the Graveyard: banished");
    on_field(1, 4, OLD);
    answer = 1;
    choice = 16 + 4;
    destroyed_in_battle(0, card(BANISH_ONE), 1);
    check("questions", asked, 1);
    check("their monsters", monsters(1), 0);
    check("their Graveyard", duel.players[1].n_grave, 0);
    check("their banished cards", duel.players[1].n_f, 1);
    end();

    begin("the same, refused");
    on_field(1, 4, OLD);
    choice = 16 + 4;
    destroyed_in_battle(0, card(BANISH_ONE), 1);
    check("questions", asked, 1);
    check("choices", offered, 0);
    check("their monsters", monsters(1), 1);
    end();

    begin("returned to the hand of its owner, once per turn");
    id = card(BOUNCE);
    on_field(0, 2, id); on_field(1, 1, OLD); on_field(1, 2, OLD);
    choice = 16 + 1;
    activate(0, 2);
    check("their monsters", monsters(1), 1);
    check("their hand", duel.players[1].n_hand, 1);
    check("not twice", duel_0886AE08(0, 2, id), 0);
    end();

    begin("ATK and DEF until the end of the turn");
    id = card(BOOST);
    on_field(0, 0, OLD); on_field(1, 0, OLD);
    summon(0, 2, id);                                               /* +400 DEF for the monster in zone 0 */
    check("what can be chosen", offered, 1 << 0 | 1 << 2);
    choice = 2;
    activate(0, 2);                                                 /* +500 ATK for itself */
    check("not twice", duel_0886AE08(0, 2, id), 0);
    duel_field_stats(0, 0, &st);
    check("the first's ATK", st.atk, 1200);
    check("the first's DEF", st.def, 800 + 400);
    duel_field_stats(0, 2, &st);
    check("its own ATK", st.atk, 1000 + 500);
    check("its own DEF", st.def, 1000);
    duel_effects_tick();
    duel_field_stats(0, 2, &st);
    check("its ATK in the next turn", st.atk, 1000);
    duel_field_stats(0, 0, &st);
    check("the first's DEF in the next turn", st.def, 800);
    end();

    begin("a boost does not use up the effect of the monster that gets it");
    on_field(0, 0, id); on_field(0, 2, id);
    choice = 0;
    activate(0, 2);
    check("the other can still activate", duel_0886AE08(0, 0, id) != 0, 1);
    activate(0, 0);
    duel_field_stats(0, 0, &st);
    check("two boosts add up", st.atk, 1000 + 2 * 500);
    end();

    begin("a card borrows the effect of a card of the game");
    duel_desc_3[0xD4].id = DONOR;
    duel_desc_3[0xD4].resolve = gains;
    id = card(BORROWED);
    summon(0, 2, id);
    check("nothing by itself", duel.players[0].lp, 8000);
    check("the game offers it", duel_0884E340(id) != 0 && duel_0886AE08(0, 2, id) != 0, 1);
    activate(0, 2);
    check("own LP", duel.players[0].lp, 8600);
    check("it is still the player's card", duel.players[0].field[2].card.id, id);
    check("the others have none", duel_0884E340(card(PLAIN)), 0);
    end();
    more();
}

/* ---- a disc with one card */
static CardProp prop[2480];
static CardIndex index_[2481];
static unsigned int password[2480], dialogs[0x1000];
static unsigned short sort[2480], genre[2480 * 3], int_id[2958], top[2], blank[2];

static void disc(void)
{
    int i;

    for (i = 0; i < 2958; i++) int_id[i] = 0;
    int_id[OLD - 4000] = 2479;                                      /* the last row, so that the tables have their size */
    prop[2479].unk0 = OLD; prop[2479].atk = 120; prop[2479].def = 80; prop[2479].in_game = 1;
    prop[2479].kind = 1; prop[2479].level = 4; prop[2479].type = 1;
    card_db_ptr->prop = prop; card_db_ptr->index = index_; card_db_ptr->password = password; card_db_ptr->sort = sort;
    card_db_ptr->genre = genre; card_db_ptr->int_id = int_id; card_db_ptr->top = top;
    card_db_ptr->name = card_db_ptr->desc = card_db_ptr->dlg_text = (unsigned char *)blank;
    card_db_ptr->dlg_index = dialogs;
    host_cards_install(card_db_ptr);
}

void start(int *stack)
{
    cards_path = (char *)stack[2];
    duel_host_cb_set(host);
    disc();
    tests();
    sys(1, failed != 0, 0, 0);
}
__asm__(".globl _start\n_start: mov %esp, %eax\n push %eax\n call start\n");
