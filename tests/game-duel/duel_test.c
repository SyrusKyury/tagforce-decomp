/* The player's own cards in the game's duel engine: see build.py. duel_test CARDS_FILE ; the cards are made by cards.js. */
#include "duel.h"
#include "card_db.h"
#include "host_cards.h"

#include "system.h"
#define SUBSTITUTE 0x1872
#include "synthetic_disc.h"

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
int duel_088C9878(unsigned int p, int z, int turn, int flips, int id, int opponent);   /* the battle position changes; turn: and the card is turned over */
void duel_field_stats(unsigned int p, int z, DuelStats *st);
int duel_0884E340(int id);
int duel_0886AE08(unsigned int p, int z, int id);
int duel_0886AF00(unsigned int p, int z, int id);
int duel_0884F30C(unsigned int code, int uid, int arg);
int field_get_card(unsigned int p, int z);
void duel_effects_tick(void);
unsigned int duel_act_target(DuelAct *a, int i);
int duel_slot_has_effect(unsigned int p, int z, int id);
int duel_ev_run(void);                                                    /* questions about the hand */
extern unsigned int duel_w_08919670;                                      /* and who answers */
#define duel_ev_player duel_w_08919670
unsigned int duel_0884C824(void);
void duel_0884C7C0(int i);
int duel_088420F4(void);                                                  /* the End Phase */
extern int (*duel_ai_checks_08907CE4[40])(unsigned int), (*duel_ai_checks_08907D84[32])(unsigned int), (*duel_ai_checks_08907E04[5])(unsigned int);
void duel_08826000(unsigned int p, int z);                                /* Flip Summon */
void duel_088C936C(unsigned int p, int z, int flip, int id, int opp);     /* an effect turns a card face-up */
void duel_088CAB04(unsigned int p, int i, int opp);                       /* discards hand card i */
void duel_088C625C(unsigned int p, int n, int opp);                       /* the top n cards of the deck to the Graveyard */
void duel_088C626C(unsigned int p, unsigned int uid, int opp);            /* one card of the deck to the Graveyard */
void duel_088C6BC8(unsigned int p, int z, int i, DuelCard *c, int opp);   /* a card is destroyed in a pile */
int duel_can_attack(unsigned int p, int z, int arg);
int duel_monster_can_act(unsigned int p, int z);                          /* changes its battle position */
int duel_slot_ef098(unsigned int p, int z);                               /* its control can change */
unsigned short duel_slot_e1854(unsigned int p, int z);                    /* the monster a card is equipped to */
int duel_count_tributes(unsigned int p, int id, int flag);
int duel_can_tribute(unsigned int p, unsigned int q, int z);              /* for a Tribute Summon */
int duel_tributable(unsigned int p, unsigned int q, int z);               /* for anything */
int duel_slot_efacc(unsigned int p, int z);                               /* can be banished */
int duel_slot_immune(unsigned int p, int z, int opp), duel_slot_ref_immune(unsigned int p, int z, int opp);      /* to Spells, to Traps */
int duel_088D1F1C(DuelAct *a, int i);                                     /* an effect destroys one of the two cards of a battle */
int duel_direct_attack_kind(unsigned int p, int z, int arg);
void duel_mark_attacked(unsigned int p, int z);
int duel_088D1438(unsigned int p, int z, unsigned int opp, unsigned short id); /* destroyed by the effect of card id */
int duel_0883F174(unsigned int p);                                        /* one step of a battle */
extern int (*duel_ev_funcs[16])(unsigned int);
extern int duel_w_0891960C, duel_w_08919610, duel_atk_w28;
extern int duel_zone_order[5], duel_zone_order_st[5];                                            /* where a Special Summon puts the monster first */
int duel_088385C8(unsigned int p), duel_08838980(unsigned int p), duel_08838A84(unsigned int p), duel_08839360(unsigned int p), duel_0883A2BC(unsigned int p),
    duel_0883AEF8(unsigned int p), duel_0883B4A8(unsigned int p), duel_0883BB00(unsigned int p), duel_0883D798(unsigned int p);
void duel_088D1DF4(DuelCard *c, struct DuelActX x);                       /* a card of the battle leaves the field */

void duel_0884F398(unsigned int code, int uid);                          /* activates a Spell or Trap */
int duel_088C7548(unsigned int p, int i, int faceup);                     /* hand card i to the Spell and Trap zones */
int duel_0883628C(unsigned int p, int a, int uid);                        /* starts a Summon of its own */
void duel_088367A8(unsigned int p, int z, int id, int uid);               /* and does it */
void duel_08836370(unsigned int p, int a, int z);                         /* what can be done from a pile */
unsigned int duel_08834A84(int id, unsigned int p, int i);                /* and with a card of the hand */
int duel_08835740(int a, unsigned int p, int z, unsigned int i);          /* a card that can answer */
int duel_08835620(unsigned int p, int z, unsigned int i);                 /* the same outside of a chain */
int duel_08828740(unsigned int p, int uid);
int duel_grave_card_usable(unsigned int p, unsigned int q, int i);
int duel_zone_f_card_usable(unsigned int p, unsigned int q, int i);
int duel_act_can_target(DuelAct *a, unsigned int p, int z);
int duel_card_dfac8(unsigned int p, int id, int a);
extern unsigned int duel_view_player, duel_turn_player;

static int stop_at, by_cursor;                                   /* no to question number stop_at; how many cards the cursor chose */
static int answer, asked, choice, offered, choice_hand, choice_list, listed;
static int pressing;                                              /* 1: the game has a card that can answer, 2: one that waits for this */
static int declares, declare_next, declared_kinds;                              /* what the person declares, when it is asked; the kinds of question, a bit each */
unsigned int duel_0884C718(void);
void duel_0884CB8C(int i, int v);
static int together;                                              /* how many times several cards were chosen in one list */
static int respond, responded;                                    /* the zone of the card the person answers with, -1 none */
#include "host_choices.h"
int *duel_list2_get(void);
static int menu_says[4];                                          /* the answer to each menu, + 1; the rest is as usual */
static int menus, menu_n, menu_on, menu_takes = -1;              /* how many menus were opened; the last one: its choices, those that can be used */
static void host(void)
{
    int a[4];

    duel_host_args_get(a);
    if (a[0] == 0x31 && a[1] == 2 && a[3] != 0 && respond >= 0) {
        duel_w_08919624 = 1;
        pressing = a[3];
    } else if (a[0] == 0x31 && a[1] == 3 && (duel_list2_get()[4] & 0x1F00) == HOST_MENU_TEXT) {
        const int *list = duel_list2_get();                          /* one menu with the choices of a card: "yes" takes the first that can be used, "no" goes to the next */
        int i, usable = 0;

        menus++;
        menu_n = list[3];
        menu_on = 0;
        for (i = 0; i < list[3]; i++) usable += list[4 + i] >> 14 & 1, menu_on |= (list[4 + i] >> 14 & 1) << i;
        for (i = 0; i < list[3]; i++) {
            if (!(list[4 + i] >> 14 & 1)) continue;
            duel_w_08919624 = i;
            if (--usable == 0 || (asked++, stop_at != 0 ? asked != stop_at : answer)) break;
        }
        if (menu_takes >= 0) duel_w_08919624 = menu_takes;
        if (menus <= 4 && menu_says[menus - 1] > 0) duel_w_08919624 = menu_says[menus - 1] - 1;
    } else if (a[0] == 0x31 && (a[1] == 3 || a[1] == 5 || a[1] == 6 || a[1] == 10) && declares >= 0) {
        declared_kinds |= 1 << a[1];
        duel_w_08919624 = declares;
        if (declare_next) { declares = declare_next; declare_next = 0; }
    } else if (a[0] == 0x32 && a[2] == 0x4B) {                      /* a name */
        duel_w_08919624 = declares;
    } else if (a[0] == 0x31 && a[1] == 1) {                                /* a question with yes and no */
        asked++;
        duel_w_08919624 = stop_at != 0 ? asked != stop_at : answer;
    } else if (a[0] == 0x31) {                                      /* "answer with a card?": no */
        duel_w_08919624 = 0;
    } else if (a[0] == 0x32 && a[2] > 6 && a[2] < 0x4A) {           /* several at once: exactly, or up to; the ones from the choice_list-th on */
        int most = duel_0884C718(), up_to = a[2] > 0x27, k, i;

        listed = duel_0884C824();
        together++;
        for (k = 0, i = choice_list; k < most && k < listed; k++, i++) {
            if (up_to && k > 0 && !(asked++, stop_at != 0 ? asked != stop_at : answer)) break;
            duel_0884CB8C(i % listed, k + 1);
        }
        duel_w_08919624 = 1;
    } else if (a[0] == 0x32) {                                      /* a list of cards: the choice_list-th */
        listed = duel_0884C824();
        duel_0884C7C0(choice_list < listed ? choice_list : 0);
        duel_w_08919624 = 1;
    }
}

#define LP(p) duel.players[p].lp
#define FIELD(p, z) duel.players[p].field[z].card.id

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
    if ((duel_w_08919630 == 4 || duel_w_08919630 == 5) && respond >= 0) {
        at = respond;
        respond = -1;
        if (at == 0xB && !((duel_w_08919630 == 5 ? duel_08835740((int)&duel_chain.acts[duel_chain.len - 1], 0, at, 0) : duel_08835620(0, at, 0)) & 8)) return;
        responded++;
        duel_08835F34(0, at, 0, 3);
    }
    if (duel_w_08919630 == 7 || duel_w_08919630 == 9) {                                     /* one card after the other: materials, Tributes */
        int (*fits)(unsigned int, int, int) = (int (*)(unsigned int, int, int))duel_w_08919660, left = choice_list, round;

        for (round = 0; round < 2; round++, left = 0) {                                 /* the choice_list-th, else the first */
            for (at = 0; at < 11; at++)
                if (fits(0, at, 0) && left-- == 0) { by_cursor++; duel_08835F34(0, at, 0, 0xB); return; }
            for (at = 0; at < (int)duel.players[0].n_hand; at++)
                if (fits(0, 0xB, at) && left-- == 0) { by_cursor++; duel_08835F34(0, 0xB, at, 0xB); return; }
            for (at = 0; at < 11; at++)
                if (fits(1, at, 0) && left-- == 0) { by_cursor++; duel_08835F34(1, at, 0, 0xB); return; }
        }
    }
    if (duel_w_08919630 != 8) return;
    for (at = offered = 0; at < 32; at++)
        if ((at & 15) < 11 && duel_w_08919660(duel_w_089147DC, at >> 4, at & 15)) offered |= 1 << at;
    if (offered >> choice & 1) duel_08835F34(choice >> 4, choice & 15, 0, 0xB);
    else if (choice == -1) for (at = 0; at < 32; at++) if (offered >> at & 1) { duel_08835F34(at >> 4, at & 15, 0, 0xB); return; }
}

static int aimed;                                                  /* zone of the first target of the chain, + 1 */
static int no_grave;                                               /* the Graveyards are emptied as soon as there is a target */
static int vanish = -1;                                            /* the monster in this zone is taken away as soon as it is a target */
/* Runs until the engine has nothing left to do. */
static void settle(void)
{
    int n, idle = 0;

    for (n = 0; n < 20000 && idle < 3; n++) {
        cursor();
        if (duel_chain.len > 0 && duel_chain.acts[0].n_targets > 0) {
            aimed = (duel_act_target(&duel_chain.acts[0], 0) >> 8 & 0xFF) + 1;
            if (no_grave) duel.players[0].n_grave = duel.players[1].n_grave = no_grave = 0;
        }
        if (vanish >= 0 && duel_chain.len > 0 && duel_chain.acts[0].n_targets > 0) {
            memset(&duel.players[0].field[vanish], 0, sizeof duel.players[0].field[vanish]);
            vanish = -1;
        }
        idle = duel_req_088D557C() || duel_ev_run() || duel_ai_atk_update() || duel_088535C0() ? 0 : idle + 1;
    }
    check("the engine comes to rest", idle, 3);
}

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
static void in_exile(int p, int id) { duel.players[p].zone_f[duel.players[p].n_f++] = give(p, id); }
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
    host_duel_starts();
    memset(&duel, 0, sizeof duel);
    memset(&duel_chain, 0, sizeof duel_chain);
    memset(&duel_special, 0, sizeof duel_special);
    host_acts(0, 0);
    menu_takes = -1;
    memset(menu_says, 0, sizeof menu_says);
    aimed = no_grave = 0;
    next_uid[0] = next_uid[1] = menus = menu_n = menu_on = asked = answer = choice = offered = choice_hand = choice_list = listed = responded = stop_at = by_cursor = 0;
    respond = -1;
    duel.players[0].lp = duel.players[1].lp = 8000;
    duel.turn = 3;
    duel.phase = 2;
    duel_player_type[0] = 0;                                        /* the person */
    duel_player_type[1] = 1;                                        /* the computer */
    in_deck(0, 10);
    in_deck(1, 10);
    duel.players[0].unk4 = duel.players[1].unk4 = duel.players[0].unk8 = duel.players[1].unk8 = 100;  /* numbers for Tokens, after the decks */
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

    check("it is activated", duel_0884F30C((unsigned)p << 31 | 3 << 21 | z << 16 | field_get_card(p, z), uid_of(c), 0), 1);
    settle();
}

static int battle_end = 1;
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
    duel_special.uid = uid_of(duel.players[p].field[z].card);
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
    check("the battle ends", duel_w_0891960C, battle_end);
    battle_end = 1;
}

/* A Spell from the hand, or a Set card, is activated. */
static int play(int p, int id)
{
    int uid = in_hand(p, id), z = duel_088C7548(p, duel.players[p].n_hand - 1, 1);

    settle();
    duel_0884F398((unsigned)p << 31 | z << 16 | id, uid);
    settle();
    return z;
}
static void own_way(int p, int uid)
{
    check("it is offered", duel_08828740(p, uid) & 4, 4);
    duel_0883628C(p, duel.list[uid].id, uid);
    settle();
}
/* How many cards of the pile the person can use now. */
static int from_pile(int z)
{
    int before = duel_0884C824();

    duel_08836370(0, 0, z);
    return duel_0884C824() - before;
}
static int in_extra(int p, int id) { DuelCard c = give(p, id); duel.players[p].zone_c[duel.players[p].n_18++] = c; return uid_of(c); }
static int where_is(int p, int id) { int z; for (z = 0; z <= 10; z++) if (FIELD(p, z) == id) return z; return -1; }

static int nothing(unsigned int p) { (void)p; return 1; }
int duel_rand(int n);
void duel_effects_end_turn(void);
static void end_phase(int p)
{
    int i, n;

    for (i = 0; i < 40; i++) duel_ai_checks_08907CE4[i] = nothing;   /* the cards of the game */
    for (i = 0; i < 32; i++) duel_ai_checks_08907D84[i] = nothing;
    for (i = 0; i < 5; i++) duel_ai_checks_08907E04[i] = nothing;
    duel.turn_player = p;
    duel.phase = 5;
    duel.unk37a4 = 0;
    for (n = 0; n < 1000 && duel_088420F4() == 0; n++) settle();
    check("the End Phase ends", n < 1000, 1);
    settle();
}

int duel_088451E8(void);                                                  /* the Standby Phase */
extern int (*duel_ai_checks_08907E38[67])(unsigned int), (*duel_ai_checks_08907F44[4])(unsigned int);
extern unsigned int duel_w_08919600, duel_w_08919604, duel_w_08919608;
static void standby(int p)
{
    int i, n;

    for (i = 0; i < 67; i++) duel_ai_checks_08907E38[i] = nothing;    /* the cards of the game */
    for (i = 0; i < 4; i++) duel_ai_checks_08907F44[i] = nothing;
    duel.turn_player = p;
    duel.phase = 1;
    duel_w_08919600 = 1;
    duel_w_08919604 = duel_w_08919608 = 0;
    for (n = 0; n < 100 && duel_w_08919600 == 1; n++) {
        duel_088451E8();
        settle();
    }
    check("the Standby Phase goes on", duel_w_08919600, 2);
}

enum { DAMAGE, DAMAGE_PER_GRAVE, DRAW_ANY_SUMMON, LP_BATTLE, DRAW_OPTIONAL, DESTROY_ALL, MANUAL_DAMAGE, ALWAYS, PLAIN, TWO, DESTROY_ONE, BANISH_ONE, BOUNCE, BOOST,
       ATTACKS, TO_GRAVE, STANDBY, FLIPPED, COST_LIFE, COST_DISCARD, COST_TRIBUTE, COST_OPTIONAL, COST_BOOST, DESTROY_ST, REVIVE, SEARCH,
       ALL, PIERCING, DIRECT, BATTLE_PROOF, EFFECT_PROOF, UNTARGETABLE, CANNOT_ATTACK, BORROWED, LEVEL_8,
       WAY_GRAVE, WAY_FIELD, WAY_DECK, FUSION, FUSION_NAMED, RITUAL, RITUAL_SPELL, FUSION_SPELL, SPELL, QUICK, CONTINUOUS, FIELD_SPELL, EQUIP,
       TRAP_ATTACK, TRAP_SUMMON, COUNTER, TRAP_FREE, SPELL_HAND, RITUAL_4, SKY, WAY_SKY, FUSION_SKY, FUSION_OLD, WAY_THEIRS, WAY_ALONE, QUICK_DESTROY, SEARCH_SKY, REVIVE_SKY, ALL_SKY, MONARCHS,
       NO_POSITION, NO_TRIBUTE_SUMMON, NO_TRIBUTE, NO_BANISH, NO_SPELLS, NO_TRAPS, NO_CONTROL, NO_DAMAGE,
       THREE, IF_TWO, DESTROY_STRONG, DESTROY_PAIR, MILL, BANISH_GRAVE, RECYCLE, DISCARD_RANDOM, RECOVER, CALL_TWO, TURN_ALL, TURN_DOWN, TURN_UP, TAKE, WEAKEN,
       AURA, AURA_RULE, PAY_GRAVE, PAY_FIELD, PAY_TRIBUTE, DISCARDED, MILLED, DESTROY_ATTACKERS, BANISH_COUNT,
       DESTROYED_ANY, DESTROYED_EFF, AT_END, KEEP_ATK, COIN, DIE, GUARD, TO_ZERO, DOUBLE, HALVE,
       STOP_ATTACK, STOP_BATTLE, STOP_SUMMON, STOP_KEEP, SILENCE, CHANGE, TOKENS, CHARGE, SPEND, FORBID, UNHURT, LOOK, SORT, TOP_TWO, TO_TOP, LEAVES, BATTLER,
       WATCHER, LIBRARY, TARGETED, DRAWN, ONE_OF, IF_DID, TWICE, WEAR, EXCHANGE, KEEP_IT, GIFT, FROM_EXTRA, THEY_CHOOSE, PHASES, LONER, HAND_DRAW, HAND_SUMMON, HAND_QUICK, GRAVE_BACK, GRAVE_SPELL, PILES, FLUFFY, MAKE_TWO, MAKE_FOR_THEM, MAKE_LOST, UPKEEP_DISCARD, UPKEEP_LIFE, MAKE_SHEEP, MAKE_ABSENT, UPKEEP_OR,
       ONCE_BATTLE, ONCE_EFFECT, ONCE_ANY, COUNTER_SAVES, UNSEEN, TAUNT, READY,
       NO_TARGET, DRAIN, GRAVE_LEVELS, TWICE_BASE, LEVEL_AURA, HALF_ALL, DOUBLE_LIFE, LAST_ATK, HIDDEN,
       IF_WEAK, IF_WIND, INSTEAD_HAND, INSTEAD_BATTLE, PLAYER_RULES, REFLECT, LOSE, STOP_THEM, ATTACKS_ALL, DEFENDER, NO_MONSTERS, NO_OPPONENT, BY_NAME, BY_DUEL,
       ONLY_FIRST, ONLY_CHOICE, ONLY_ALWAYS, CROWD, UNION, SPIRIT, TOON, TOON_WAY, SHIELD, NO_WEAK, SKIP_PHASES, MORNING,
       NOMI, MERGED, MERGED_THREE, ANYHOW, PROPERLY, SALVAGE, DECK_FUSION, FUSION_BACK, FUSION_AWAY,
       REVENGE, WHY_SENT, AS_MATERIAL, SPIKES, HOW_COMES, SEES_FUSION, ONLY_WEAK, FLAME, MOURNER, CLEANER, WARDEN, LISTENER, BLINK, FLEETING, CURSED, VOID, PAYS_DECK, PAYS_FIELD, DRAW_AND_DISCARD, SETTER, MOVER, STACKER, UP_TO, TWO_TARGETS, THROWS, HERE_OR_THERE, NO_AIM, LV_LOW, LV_HIGH, LV_DOWN, HAS_ATTACKED, THIS_TURN, BEHIND, PAY_EITHER, PAY_BOTH, PER_DISCARD, FLING, SWEEP, PER_DIE, PAY_DECKS,
       GORZ, LURKER, THORNS, AGAIN, SWAP, NO_SPECIAL, MUFFLER, SHADE, SAME_TYPE, FINDER, SOUGHT, KIN, HUNTER, TWINS,
       CALLED, CALLER, OTHER_CALLER, HEAVY, MADE_OF, GOES_BACK, BOUNCER, SHUFFLER, TURNED, TURNER, TAKER, NEGATER, SEES_ALL, KILLER, TO_HAND };

/* The number of the card in a slot of the file, from the engine's side. */
static int second;                                                 /* the second file of cards.js: 120 cards do not hold them all */
static int card(int slot)
{
    int id;

    if (slot >= LV_LOW) slot = slot - LV_LOW + 48;                  /* the fifth file */
    else if (slot >= IF_WEAK) slot = slot - IF_WEAK + 48;                /* the fourth file */
    else if (slot >= STOP_ATTACK) slot = slot - STOP_ATTACK + 48;
    else if (second && slot == AURA) slot = 46;
    else if (second && slot == DISCARDED) slot = 47;

    for (id = 4007; id < 6958; id++)
        if (host_card_slot(id) == slot) return id;
    say("FAIL no card in slot "); number(slot); say("\n");
    stop();
    return 0;
}


/* A stand-in for an effect of the game, in the last place of its table of effects by hand. */
#define DONOR 4078
typedef struct { unsigned int id; int (*resolve)(DuelAct *, int); void *rest[4]; } Desc;
extern Desc duel_desc_3[0xD5];
void duel_088C5424(unsigned int p, int n);
static int gains(DuelAct *a, int b) { (void)b; if (a->id == DONOR) duel_088C5424(a->player, 600); return 0; }


static void summons(void)
{
    int id, uid, i;

    begin("its own way: from the hand, by banishing two monsters of the Graveyard");
    id = card(WAY_GRAVE);
    uid = in_hand(0, id);
    in_grave(0, OLD);
    check("one material is missing", duel_08828740(0, uid), 0);
    in_grave(0, OLD);
    check("two for the same material", duel_08828740(0, uid), 0);
    in_grave(0, card(PLAIN));
    check("no Normal Summon: the hand offers only its way", duel_08834A84(id, 0, 0), 4);
    duel.phase = 3;
    check("not in the Battle Phase", duel_08828740(0, uid), 0);
    duel.phase = 2;
    duel.turn_player = 1;
    check("not in the opponent's turn", duel_08828740(0, uid), 0);
    duel.turn_player = 0;
    choice_list = 2;
    own_way(0, uid);
    check("then only the other material", listed, 2);
    check("it is on the field", where_is(0, id) >= 0, 1);
    check("the Graveyard", duel.players[0].n_grave, 1);
    check("banished", duel.players[0].n_f, 2);
    check("the hand", duel.players[0].n_hand, 0);
    duel_088D1438(0, where_is(0, id), 1, OLD);
    settle();
    check("properly Summoned once: it can come back", duel_grave_card_usable(0, 0, duel.players[0].n_grave - 1) != 0, 1);
    in_grave(0, id);
    check("one that never was cannot", duel_grave_card_usable(0, 0, duel.players[0].n_grave - 1), 0);
    check("nor from the hand or the deck", duel_card_dfac8(0, id, 0), 0);
    check("a card with only no Normal Summon can", duel_card_dfac8(0, card(WAY_FIELD), 0) != 0, 1);
    end();

    begin("its own way: two monsters of a full field");
    id = card(WAY_FIELD);
    uid = in_hand(0, id);
    for (i = 0; i < 5; i++) on_field(0, i, i == 2 ? card(TO_GRAVE) : OLD);
    choice_list = 1;
    own_way(0, uid);
    check("monsters", monsters(0), 4);
    check("Graveyard", duel.players[0].n_grave, 2);
    check("it is there", where_is(0, id) >= 0, 1);
    end();

    begin("a full field: one material has to come from it");
    id = card(WAY_DECK);                                            /* a beast and any monster, from anywhere */
    uid = in_hand(0, id);
    for (i = 0; i < 5; i++) on_field(0, i, OLD);
    in_hand(0, card(PLAIN));
    in_grave(0, card(PLAIN));
    choice_list = 5;
    own_way(0, uid);
    check("the beast from the list, then only the field with the cursor", listed * 10 + by_cursor, 71);
    check("nothing is left in the hand", duel.players[0].n_hand, 0);
    check("monsters", monsters(0), 5);
    check("the deck", duel.players[0].n_d, 12);
    check("the Graveyard", duel.players[0].n_grave, 1);
    end();

    begin("the computer Summons in its own way");
    id = card(WAY_GRAVE);
    duel.turn_player = 1;
    uid = in_hand(1, id);
    in_grave(1, OLD); in_grave(1, card(PLAIN));
    own_way(1, uid);
    check("it is on the field", where_is(1, id) >= 0, 1);
    check("banished", duel.players[1].n_f, 2);
    end();

    begin("Fusion Summon with a Fusion Spell of the player");
    id = card(FUSION);
    in_extra(0, id);
    in_hand(0, OLD); in_hand(0, OLD);
    play(0, card(FUSION_SPELL));
    check("without a beast it does not happen", duel.players[0].n_18, 1);
    in_hand(0, card(PLAIN));
    play(0, card(FUSION_SPELL));
    check("it is on the field", where_is(0, id) >= 0, 1);
    check("the hand", duel.players[0].n_hand, 1);
    check("the extra deck", duel.players[0].n_18, 0);
    check("both materials and the Spell", duel.players[0].n_grave >= 3, 1);
    duel_088D1438(0, where_is(0, id), 1, OLD);
    settle();
    check("it can come back", duel_grave_card_usable(0, 0, duel.players[0].n_grave - 1) != 0, 1);
    end();

    begin("Fusion Summon with a named material, from the field and the hand");
    id = card(FUSION_NAMED);
    in_extra(0, id);
    on_field(0, 1, OLD);
    in_hand(0, card(ALWAYS));
    play(0, card(FUSION_SPELL));
    check("another beast is not the named one", where_is(0, id), -1);
    in_hand(0, card(PLAIN));
    play(0, card(FUSION_SPELL));
    check("it is on the field", where_is(0, id) >= 0, 1);
    check("the other card stays", duel.players[0].n_hand, 1);
    end();

    begin("the computer Fusion Summons");
    duel.turn_player = 1;
    id = card(FUSION);
    in_extra(1, id);
    in_hand(1, OLD); in_hand(1, card(PLAIN));
    play(1, card(FUSION_SPELL));
    check("it is on the field", where_is(1, id) >= 0, 1);
    end();

    begin("its own way without materials: only the opponent has monsters");
    id = card(WAY_THEIRS);
    uid = in_hand(0, id);
    check("nobody has one", duel_08828740(0, uid), 0);
    on_field(1, 0, OLD);
    on_field(0, 3, OLD);
    check("both have one", duel_08828740(0, uid), 0);
    duel.players[0].field[3].card.id = 0;
    own_way(0, uid);
    check("it is on the field", where_is(0, id) >= 0, 1);
    check("no list", listed, 0);
    check("nothing is given up", duel.players[0].n_grave + duel.players[0].n_f, 0);
    end();

    begin("a condition and a material");
    id = card(WAY_ALONE);
    uid = in_hand(0, id);
    check("without the material", duel_08828740(0, uid), 0);
    in_hand(0, OLD);
    own_way(0, uid);
    check("it is on the field", where_is(0, id) >= 0, 1);
    check("banished", duel.players[0].n_f, 1);
    check("not with a monster on the field", duel_08828740(0, in_hand(0, id)), 0);
    end();

    begin("materials of an archetype, for its own way and for a Fusion Summon");
    id = card(WAY_SKY);
    uid = in_hand(0, id);
    in_grave(0, card(SKY)); in_grave(0, OLD); in_grave(0, card(PLAIN));
    check("one of the archetype is not enough", duel_08828740(0, uid), 0);
    in_grave(0, card(SKY));
    own_way(0, uid);
    check("it is on the field", where_is(0, id) >= 0, 1);
    check("the others stay in the Graveyard", duel.players[0].n_grave, 2);
    id = card(FUSION_SKY);
    in_extra(0, id);
    in_hand(0, OLD); in_hand(0, card(PLAIN));
    on_field(0, where_is(0, card(WAY_SKY)), OLD);
    play(0, card(FUSION_SPELL));
    check("no Fusion without the archetype", where_is(0, id), -1);
    in_hand(0, card(SKY));
    play(0, card(FUSION_SPELL));
    check("with it", where_is(0, id) >= 0, 1);
    end();

    begin("a Fusion of two cards of the game");
    id = card(FUSION_OLD);
    in_extra(0, id);
    in_hand(0, OLD); in_hand(0, card(PLAIN));
    play(0, card(FUSION_SPELL));
    check("another monster does not fit", where_is(0, id), -1);
    in_hand(0, OLD);
    play(0, card(FUSION_SPELL));
    check("it is on the field", where_is(0, id) >= 0, 1);
    check("the other card stays", duel.players[0].hand[0].id, card(PLAIN));
    end();

    begin("contact fusion: from the extra deck, the materials go back to the deck");
    id = card(FUSION);
    uid = in_extra(0, id);
    on_field(0, 0, OLD);
    in_hand(0, card(PLAIN));
    check("only the field counts", duel_08828740(0, uid), 0);
    check("the pile offers nothing", from_pile(0xC), 0);
    on_field(0, 3, card(PLAIN));
    check("the pile offers it", from_pile(0xC), 1);
    check("in the own Main Phase", duel_08828740(0, uid) & 4, 4);
    duel_088367A8(0, 0xC, id, uid);
    settle();
    check("monsters", monsters(0), 1);
    check("it has been properly Summoned", duel.players[0].field[where_is(0, id)].card.b14, 1);
    check("it is there", where_is(0, id) >= 0, 1);
    check("the deck", duel.players[0].n_d, 12);
    check("the hand", duel.players[0].n_hand, 1);
    check("a Fusion Monster without that way", duel_08828740(0, in_extra(0, card(FUSION_NAMED))), 0);
    end();

    begin("Ritual Summon");
    id = card(RITUAL);                                              /* level 7 */
    uid = in_hand(0, id);
    check("no other way", duel_08834A84(id, 0, 0), 0);
    in_hand(0, OLD);
    play(0, card(RITUAL_SPELL));
    check("4 levels are not enough", where_is(0, id), -1);
    on_field(0, 1, OLD);
    play(0, card(RITUAL_SPELL));
    check("it is on the field", where_is(0, id) >= 0, 1);
    check("monsters", monsters(0), 1);
    check("the hand", duel.players[0].n_hand, 0);
    check("it has been properly Summoned", duel.players[0].field[where_is(0, id)].card.b14, 1);
    duel_088D1438(0, where_is(0, id), 1, OLD);
    settle();
    in_hand(0, id); in_hand(0, card(RITUAL_4)); in_hand(0, OLD); in_hand(0, OLD);
    choice_hand = 0;
    play(0, card(RITUAL_SPELL));
    check("of two Ritual Monsters the chosen one comes", where_is(0, id) >= 0, 1);
    end();
}

static void spells(void)
{
    DuelStats st;
    int id, z;

    begin("a Normal Spell with a cost");
    id = card(SPELL);
    in_hand(0, id);
    check("it cannot pay with itself", duel_08834A84(id, 0, 0) & 8, 0);
    in_hand(0, OLD);
    check("with another card", duel_08834A84(id, 0, 0) & 8, 8);
    duel.players[0].n_hand = 0;
    in_hand(0, OLD);
    z = play(0, id);
    check("damage", LP(1), 7500);
    check("the zone is free again", FIELD(0, z), 0);
    check("both in the Graveyard", duel.players[0].n_grave, 2);
    end();

    begin("a Spell that counts the hand does not count itself");
    id = card(SPELL_HAND);
    in_hand(0, id);
    check("alone", duel_08834A84(id, 0, 0) & 8, 0);
    in_hand(0, OLD);
    check("with another card", duel_08834A84(id, 0, 0) & 8, 8);
    duel.players[0].n_hand = 0;
    in_hand(0, OLD); in_hand(0, OLD);
    play(0, id);
    check("damage", LP(1), 7800);
    end();

    begin("a Quick-Play Spell");
    id = card(QUICK);
    in_hand(0, id);
    duel.phase = 3;
    check("in the Battle Phase too", duel_08834A84(id, 0, 0) & 8, 8);
    in_hand(0, card(SPELL_HAND));
    check("not a Normal Spell", duel_08834A84(card(SPELL_HAND), 0, 1) & 8, 0);
    duel.phase = 2;
    duel.players[0].n_hand = 0;
    play(0, id);
    check("the hand", duel.players[0].n_hand, 1);
    end();

    begin("a Continuous and a Field Spell for all own monsters");
    on_field(0, 1, OLD); on_field(1, 1, OLD);
    z = play(0, card(CONTINUOUS));
    check("it stays", FIELD(0, z), card(CONTINUOUS));
    z = play(0, card(FIELD_SPELL));
    check("the field zone", z, 10);
    check("it stays too", FIELD(0, 10), card(FIELD_SPELL));
    duel_field_stats(0, 1, &st);
    check("ATK", st.atk, 1500);
    check("DEF", st.def, 1000);
    duel_field_stats(1, 1, &st);
    check("not theirs", st.atk, 1200);
    duel_088D1438(0, where_is(0, card(CONTINUOUS)), 1, OLD);
    settle();
    duel_field_stats(0, 1, &st);
    check("ATK without it", st.atk, 1200);
    end();

    begin("an Equip Spell");
    in_hand(0, card(EQUIP));
    check("without a monster", duel_08834A84(card(EQUIP), 0, 0) & 8, 0);
    duel.players[0].n_hand = 0;
    on_field(0, 1, OLD); on_field(0, 2, OLD); on_field(1, 1, OLD);
    choice = 2;
    z = play(0, card(EQUIP));
    check("what can be chosen", offered, 1 << 1 | 1 << 2 | 1 << 17);
    check("it stays", FIELD(0, z), card(EQUIP));
    duel_field_stats(0, 2, &st);
    check("ATK", st.atk, 1700);
    duel_field_stats(0, 1, &st);
    check("the other monster", st.atk, 1200);
    check("its rule", host_slot_rule(0, 2, HOST_RULE_NOT_DESTROYED_BY_BATTLE), 1);
    check("not for the other", host_slot_rule(0, 1, HOST_RULE_NOT_DESTROYED_BY_BATTLE), 0);
    duel_088D1438(0, 2, 1, OLD);
    settle();
    check("it goes with its monster", FIELD(0, z), 0);
    end();

    begin("a Trap: the attacker is destroyed");
    id = card(TRAP_ATTACK);
    on_field(0, 6, id);
    duel.players[0].field[6].faceup = 0;
    on_field(1, 2, OLD);
    check("not by itself", duel_0886AF00(0, 6, id), 0);
    duel.turn_player = 1;
    respond = 6;
    battle(1, 2, -1);
    check("answered", responded, 1);
    check("it is a moment the card waits for", pressing, 2);
    check("the attacker", FIELD(1, 2), 0);
    check("no damage", LP(0), 8000);
    check("the Trap is used", FIELD(0, 6), 0);
    end();

    begin("not against the own attack");
    on_field(0, 6, id);
    duel.players[0].field[6].faceup = 0;
    on_field(0, 2, OLD);
    respond = 6;
    battle(0, 2, -1);
    check("the attacker", FIELD(0, 2), OLD);
    check("damage", LP(1), 6800);
    check("the Trap", FIELD(0, 6), id);
    end();

    begin("a Trap: the Summoned monster is destroyed");
    id = card(TRAP_SUMMON);
    on_field(0, 6, id);
    duel.players[0].field[6].faceup = 0;
    on_field(1, 1, OLD);
    duel.turn_player = 1;
    respond = 6;
    summon(0, 4, OLD);
    check("not at the own Summon", responded, 0);
    summon(1, 3, OLD);
    check("answered", responded, 1);
    check("it is a moment the card waits for", pressing, 2);
    check("it", FIELD(1, 3), 0);
    check("the other", FIELD(1, 1), OLD);
    end();

    begin("a Counter Trap negates a Spell");
    id = card(COUNTER);
    on_field(0, 6, id);
    duel.players[0].field[6].faceup = 0;
    in_hand(0, OLD); in_hand(1, OLD);
    respond = 6;
    play(0, card(SPELL));
    check("not at the own Spell", responded, 0);
    check("which does its damage", LP(1), 7500);
    duel.turn_player = 1;
    z = play(1, card(SPELL));
    check("answered", responded, 1);
    check("it is a moment the card waits for", pressing, 2);
    check("no damage", LP(0), 8000);
    check("the Spell is gone", FIELD(1, z), 0);
    check("the cost is paid", duel.players[1].n_grave, 2);
    end();

    begin("it negates a Continuous Spell, and the effect of a monster, which stays");
    on_field(0, 6, id); on_field(0, 7, id);
    duel.players[0].field[6].faceup = duel.players[0].field[7].faceup = 0;
    duel.turn_player = 1;
    respond = 6;
    z = play(1, card(CONTINUOUS));
    check("the Spell is gone", FIELD(1, z), 0);
    on_field(1, 2, card(MANUAL_DAMAGE));
    respond = 7;
    activate(1, 2);
    check("answered", responded, 2);
    check("no damage", LP(0), 8000);
    check("the monster", FIELD(1, 2), card(MANUAL_DAMAGE));
    end();

    begin("a Trap activated freely");
    id = card(TRAP_FREE);
    on_field(0, 6, id);
    duel.players[0].field[6].faceup = 0;
    check("nothing to destroy", duel_0886AF00(0, 6, id), 0);
    on_field(1, 2, OLD);
    check("it can be activated", duel_0886AF00(0, 6, id) != 0, 1);
    choice = 16 + 2;
    duel.players[0].field[6].faceup = 1;
    duel_0884F398(6 << 16 | id, uid_of(duel.players[0].field[6].card));
    settle();
    check("the monster", FIELD(1, 2), 0);
    check("the Trap", FIELD(0, 6), 0);
    end();
}

static void quick(void)
{
    DuelStats st;
    int id = card(QUICK_DESTROY), sky = card(SKY);

    begin("an effect for both players' turns, when the opponent attacks");
    on_field(0, 1, id);
    on_field(1, 2, OLD); on_field(1, 3, OLD);
    check("in the own turn", duel_0886AE08(0, 1, id) != 0, 1);
    duel.turn_player = 1;
    check("the opponent cannot start with it", duel_0886AE08(0, 1, card(MANUAL_DAMAGE)), 0);
    respond = 1;
    choice = 16 + 2;
    battle(1, 2, 1);
    check("answered", responded, 1);
    check("the game always asks", pressing, 2);
    check("the attacker", FIELD(1, 2), 0);
    check("no damage", LP(0), 8000);
    check("it stays", FIELD(0, 1), id);
    respond = 1;
    choice = 16 + 3;
    battle(1, 3, 1);
    check("once per turn", FIELD(1, 3), OLD);
    end();

    begin("an ordinary effect by hand cannot answer an attack");
    on_field(0, 1, card(MANUAL_DAMAGE));
    on_field(1, 2, OLD);
    duel.turn_player = 1;
    respond = 1;
    battle(1, 2, 1);
    check("no damage to the opponent", LP(1), 8000);
    check("damage", LP(0), 7800);
    end();

    begin("in a chain on a Spell, and at a Summon, of the opponent");
    on_field(0, 1, id);
    on_field(1, 2, OLD);
    in_hand(1, OLD);
    duel.turn_player = 1;
    respond = 1;
    choice = 16 + 2;
    play(1, card(SPELL));
    check("answered", responded, 1);
    check("the monster", FIELD(1, 2), 0);
    check("the Spell still does its damage", LP(0), 7500);
    duel_effects_tick();
    respond = 1;
    choice = 16 + 4;
    summon(1, 4, OLD);
    check("answered again in another turn", responded, 2);
    check("the Summoned monster", FIELD(1, 4), 0);
    end();

    begin("the cards of an archetype: from the deck");
    duel.players[0].zone_d[2] = give(0, card(PLAIN));
    duel.players[0].zone_d[6] = give(0, sky);
    summon(0, 1, card(SEARCH_SKY));
    check("one can be chosen", listed, 1);
    check("the hand", duel.players[0].hand[0].id, sky);
    end();

    begin("from the Graveyard");
    in_grave(0, OLD);
    summon(0, 1, card(REVIVE_SKY));
    check("nothing without one", monsters(0), 1);
    in_grave(0, sky);
    summon(0, 2, card(REVIVE_SKY));
    check("one can be chosen", listed, 1);
    check("it is back", where_is(0, sky) >= 0, 1);
    end();

    begin("and on the field");
    on_field(0, 1, card(ALL_SKY)); on_field(0, 2, sky); on_field(0, 3, OLD);
    duel_field_stats(0, 2, &st);
    check("ATK of the archetype", st.atk, 1300);
    duel_field_stats(0, 3, &st);
    check("ATK of another", st.atk, 1200);
    choice = 2;
    activate(0, 1);
    check("what can be chosen", offered, 1 << 2);
    end();

    begin("an archetype of the game's own cards");
    duel.players[0].zone_d[6] = give(0, sky);                       /* the other nine are OLD */
    summon(0, 1, card(MONARCHS));
    check("the card of the game can be chosen, by its name", listed, 9);
    check("the hand", duel.players[0].hand[0].id, OLD);
    on_field(0, 2, OLD); on_field(0, 3, sky);
    duel_field_stats(0, 2, &st);
    check("its ATK", st.atk, 1500);
    check("and the game takes the player's card for one of its family", card_is_in_group_1a6f(card(MONARCHS)), 1);
    check("only that one", card_is_in_group_1a6f(sky), 0);
    end();
}

int duel_088C3F80(void);
extern int duel_w_0891961C;
static int zone_of(int p, int uid) { int z; for (z = 0; z < 11; z++) if (duel.players[p].field[z].card.id != 0 && CARD_UID(duel.players[p].field[z].card) == uid) return z; return -1; }
static int defense_of(int p, int z) { DuelStats st; duel_field_stats(p, z, &st); return st.def; }
static int attack_of(int p, int z) { DuelStats st; duel_field_stats(p, z, &st); return st.atk; }
/* a monster in attack position in zone 0 of the person with the card of the program */
static int ready(int what) { int id = card(what); on_field(0, 0, id); return id; }
static void programs(void)
{
    int id, a, b, n;

    begin("three actions one after the other");
    summon(0, 2, card(THREE));
    check("their LP", LP(1), 7700);
    check("a card drawn", duel.players[0].n_hand, 1);
    check("own LP", LP(0), 8200);
    end();

    begin("a condition on the cards of a side");
    id = ready(IF_TWO);
    on_field(1, 0, OLD);
    check("one monster is not enough", duel_0886AE08(0, 0, id), 0);
    on_field(1, 1, OLD);
    activate(0, 0);
    check("own LP", LP(0), 7500);
    check("their LP", LP(1), 7500);
    end();

    begin("every monster with 1100 ATK or more, of both players");
    ready(DESTROY_STRONG);
    on_field(0, 1, OLD); on_field(1, 0, OLD); on_field(1, 1, card(PLAIN));
    activate(0, 0);
    check("own field", monsters(0), 1);
    check("their field", monsters(1), 1);
    check("the weaker one stays", FIELD(1, 1) != 0, 1);
    end();

    begin("two cards chosen one after the other");
    ready(DESTROY_PAIR);
    choice = -1;
    on_field(1, 0, OLD); on_field(1, 1, OLD); on_field(1, 2, OLD);
    activate(0, 0);
    check("one of three is left", monsters(1), 1);
    check("Graveyard", duel.players[1].n_grave, 2);
    end();

    begin("cards from the top of the deck");
    ready(MILL);
    activate(0, 0);
    check("their deck", duel.players[1].n_d, 7);
    check("their Graveyard", duel.players[1].n_grave, 3);
    end();

    begin("two cards of the Graveyard banished");
    id = ready(BANISH_GRAVE);
    check("nothing to banish", duel_0886AE08(0, 0, id), 0);
    in_grave(1, OLD); in_grave(1, OLD); in_grave(1, OLD);
    activate(0, 0);
    check("their Graveyard", duel.players[1].n_grave, 1);
    check("banished", duel.players[1].n_f, 2);
    end();

    begin("the monsters of the Graveyard back into the deck");
    ready(RECYCLE);
    in_grave(0, OLD); in_grave(0, OLD); in_grave(0, card(SPELL));
    activate(0, 0);
    check("the Spell stays", duel.players[0].n_grave, 1);
    check("deck", duel.players[0].n_d, 12);
    end();

    begin("a card of the opponent's hand, at random");
    ready(DISCARD_RANDOM);
    in_hand(1, OLD); in_hand(1, OLD);
    activate(0, 0);
    check("their hand", duel.players[1].n_hand, 1);
    check("their Graveyard", duel.players[1].n_grave, 1);
    end();

    begin("a monster from the Graveyard to the hand");
    ready(RECOVER);
    in_grave(0, OLD);
    activate(0, 0);
    check("Graveyard", duel.players[0].n_grave, 0);
    check("hand", duel.players[0].n_hand, 1);
    end();

    begin("two monsters Special Summoned from the deck");
    ready(CALL_TWO);
    activate(0, 0);
    check("monsters", monsters(0), 3);
    check("deck", duel.players[0].n_d, 8);
    end();

    begin("the battle position of their monsters changes");
    ready(TURN_ALL);
    on_field(1, 0, OLD); on_field(1, 1, OLD); duel.players[1].field[1].pos = 1;
    activate(0, 0);
    check("attack to defense", duel.players[1].field[0].pos != 0, 1);
    check("defense to attack", duel.players[1].field[1].pos != 0, 0);
    check("both face-up", duel.players[1].field[0].faceup && duel.players[1].field[1].faceup, 1);
    end();

    begin("a monster turned face-down");
    ready(TURN_DOWN);
    on_field(1, 0, OLD);
    choice = 16;
    activate(0, 0);
    check("face-down", duel.players[1].field[0].faceup, 0);
    check("in Defense Position", duel.players[1].field[0].pos != 0, 1);
    end();

    begin("face-down monsters turned face-up");
    id = ready(TURN_UP);
    on_field(1, 0, OLD);
    check("none is face-down", duel_0886AE08(0, 0, id), 0);
    duel.players[1].field[0].faceup = 0; duel.players[1].field[0].pos = 1;
    activate(0, 0);
    check("face-up", duel.players[1].field[0].faceup != 0, 1);
    check("still in Defense Position", duel.players[1].field[0].pos != 0, 1);
    end();

    begin("control of a monster until the end of the turn");
    ready(TAKE);
    a = on_field(1, 0, OLD);
    choice = 16;
    activate(0, 0);
    check("it left their field", monsters(1), 0);
    check("it is on the person's", zone_of(0, a) >= 0, 1);
    duel_effects_tick();
    duel_w_0891961C = 1;                                           /* the checks the game makes between two actions */
    for (n = 0; n < 10 && duel_088C3F80(); n++) settle();
    settle();
    check("it goes back", zone_of(1, a) >= 0, 1);
    end();

    begin("their monsters lose ATK until the end of the turn");
    ready(WEAKEN);
    on_field(1, 0, OLD);
    n = attack_of(1, 0);
    activate(0, 0);
    check("ATK", attack_of(1, 0), n - 300);
    duel_effects_tick();
    check("next turn", attack_of(1, 0), n);
    end();

    begin("as long as it is face-up: theirs weaker, itself stronger for both Graveyards");
    on_field(1, 0, OLD);
    n = attack_of(1, 0);
    ready(AURA);
    in_grave(0, OLD); in_grave(1, OLD); in_grave(1, card(SPELL));
    check("theirs", attack_of(1, 0), n - 300);
    check("itself", attack_of(0, 0), 1000 + 2 * 100);
    duel.players[0].field[0].faceup = 0;
    check("face-down it does nothing", attack_of(1, 0), n);
    end();

    begin("a rule for the monsters a filter names");
    ready(AURA_RULE);
    on_field(0, 1, OLD); on_field(0, 2, card(PLAIN)); on_field(1, 0, OLD);
    {
        DuelAct t = { 0 };

        t.id = OLD; t.player = 1;
        check("not chosen", duel_act_can_target(&t, 0, 1), 0);
        check("the weaker one is", duel_act_can_target(&t, 0, 2), 1);
        check("not the opponent's", duel_act_can_target(&t, 1, 0), 1);
    }
    end();

    begin("cards of the Graveyard banished as cost");
    id = ready(PAY_GRAVE);
    in_grave(0, OLD);
    check("one is not enough", duel_0886AE08(0, 0, id), 0);
    in_grave(0, OLD);
    activate(0, 0);
    check("Graveyard", duel.players[0].n_grave, 0);
    check("banished", duel.players[0].n_f, 2);
    check("drawn", duel.players[0].n_hand, 1);
    end();

    begin("a card of the field as cost");
    id = ready(PAY_FIELD);
    check("nothing else to send", duel_0886AE08(0, 0, id), 0);
    on_field(0, 1, OLD);
    activate(0, 0);
    check("monsters", monsters(0), 1);
    check("Graveyard", duel.players[0].n_grave, 1);
    check("drawn", duel.players[0].n_hand, 1);
    end();

    begin("a Tribute a filter names");
    id = ready(PAY_TRIBUTE);
    on_field(0, 1, card(PLAIN));
    check("too weak", duel_0886AE08(0, 0, id), 0);
    b = on_field(0, 2, OLD);
    activate(0, 0);
    check("the strong one is gone", zone_of(0, b), -1);
    check("the other stays", FIELD(0, 1) != 0, 1);
    check("drawn", duel.players[0].n_hand, 2);
    end();

    begin("when it is discarded");
    in_hand(0, card(DISCARDED));
    duel_088CAB04(0, 0, 0);
    settle();
    check("own LP", LP(0), 8400);
    end();

    begin("when it goes from the deck to the Graveyard");
    duel.players[0].zone_d[duel.players[0].n_d - 1] = give(0, card(MILLED));
    duel_088C626C(0, CARD_UID(duel.players[0].zone_d[duel.players[0].n_d - 1]), 0);
    settle();
    check("own LP", LP(0), 8600);
    end();

    begin("only the monsters in Attack Position");
    ready(DESTROY_ATTACKERS);
    on_field(1, 0, OLD); on_field(1, 1, OLD); duel.players[1].field[1].pos = 1;
    activate(0, 0);
    check("the defender stays", FIELD(1, 1) != 0, 1);
    check("monsters", monsters(1), 1);
    end();

    begin("an action counts what the one before has done");
    ready(BANISH_COUNT);
    on_field(1, 0, OLD); on_field(1, 1, OLD);
    activate(0, 0);
    check("banished", duel.players[1].n_f, 2);
    check("their LP", LP(1), 7800);
    end();

    begin("when it is destroyed, by battle or by an effect");
    a = card(DESTROYED_ANY);
    on_field(0, 1, a); on_field(1, 1, OLD);
    battle(1, 1, 1);
    check("by battle", LP(0), 8000 - 200 + 300);
    on_field(0, 2, a);
    duel_088D1438(0, 2, 1, OLD);
    settle();
    check("by an effect", LP(0), 8400);
    end();

    begin("when it is destroyed by a card effect only");
    a = card(DESTROYED_EFF);
    on_field(0, 1, a); on_field(1, 1, OLD);
    battle(1, 1, 1);
    check("not by battle", LP(0), 7800);
    on_field(0, 2, a);
    duel_088D1438(0, 2, 1, OLD);
    settle();
    check("by an effect", LP(0), 8500);
    end();

    begin("in the End Phase, and only there");
    on_field(0, 1, card(AT_END));
    standby(0);
    check("not in the Standby Phase", LP(0), 8000);
    end_phase(0);
    check("own LP", LP(0), 8100);
    end();

    begin("ATK that stays while the monster does");
    ready(KEEP_ATK);
    n = attack_of(0, 0);
    activate(0, 0);
    check("ATK", attack_of(0, 0), n + 500);
    duel_effects_tick(); duel_effects_tick();
    check("some turns later", attack_of(0, 0), n + 500);
    end();

    begin("rules until the end of the turn");
    ready(GUARD);
    check("not before", host_slot_rule(0, 0, HOST_RULE_PIERCING), 0);
    activate(0, 0);
    check("piercing", host_slot_rule(0, 0, HOST_RULE_PIERCING), 1);
    check("battle proof", host_slot_rule(0, 0, HOST_RULE_NOT_DESTROYED_BY_BATTLE), 1);
    check("no other", host_slot_rule(0, 0, HOST_RULE_TWO_ATTACKS), 0);
    duel_effects_end_turn();                                        /* after a battle and at each phase */
    check("in the next phase", host_slot_rule(0, 0, HOST_RULE_PIERCING), 1);
    duel_effects_tick();
    check("next turn", host_slot_rule(0, 0, HOST_RULE_PIERCING), 0);
    end();

    begin("ATK that becomes a value, is doubled, is halved");
    ready(TO_ZERO);
    on_field(1, 0, OLD);
    n = attack_of(1, 0);
    activate(0, 0);
    check("zero", attack_of(1, 0), 0);
    duel_effects_tick();
    check("back", attack_of(1, 0), n);
    end();
    begin("doubled");
    ready(DOUBLE);
    n = attack_of(0, 0);
    activate(0, 0);
    check("twice", attack_of(0, 0), 2 * n);
    end();
    begin("halved");
    ready(HALVE);
    on_field(1, 0, OLD);
    n = attack_of(1, 0);
    activate(0, 0);
    check("half", attack_of(1, 0), n - n / 2);
    end();

    for (b = 0; b < 2; b++) {
        int won = 0, lost = 0;

        for (n = 0; n < 24 && !(won && lost); n++) {
            begin(b == 0 ? "a coin decides" : "a die decides");
            ready(b == 0 ? COIN : DIE);
            for (a = 0; a < n; a++) duel_rand(1000);
            activate(0, 0);
            won += LP(1) == 7000;
            lost += LP(1) == 8000;
            check("all or nothing", LP(1) == 7000 || LP(1) == 8000, 1);
            end();
        }
        begin(b == 0 ? "both faces of the coin" : "both outcomes of the die");
        check("it happens", won > 0, 1);
        check("and it does not", lost > 0, 1);
        end();
    }
}

int duel_can_special_summon(unsigned int p);                      /* a Normal Summon, by what it asks */
int duel_phase_ok2(unsigned int p);                                /* a Special Summon */
int duel_can_attack(unsigned int p, int z, int arg);
int duel_field_level(unsigned int p, int z);
int duel_slot_e68a0(unsigned int p, int z);
int duel_0886BCDC(void);                                           /* the game looks again at what is negated */
int duel_hand_locked(unsigned int p);
int duel_field_attr_is(unsigned int p, int z, int attribute);
unsigned int duel_field_type(unsigned int p, int z);
int host_field_attribute(unsigned int p, int z);
int duel_088D1858(DuelAct *a, unsigned int p, int z);              /* back to the hand */
int duel_088D1684(DuelAct *a, unsigned int p, int z, int flags);   /* banished */
void duel_088CB400(unsigned int p, DuelCard *c, int a);            /* from the Graveyard */
void duel_slot_effect_add(unsigned int p, int z, int kind, unsigned short src, unsigned short arg);
int duel_088C5510(unsigned int p, int n, int f);                   /* draw */

/* What happens between two actions: the checks of the game until nothing changes. */
static void calm(void)
{
    int n;

    duel_w_0891961C = 1;
    for (n = 0; n < 20 && (duel_0886BCDC() || duel_088C3F80()); n++) {
        settle();
        duel_w_0891961C = 1;
    }
    settle();
}
static int set_trap(int z, int id) { on_field(0, z, id); duel.players[0].field[z].faceup = 0; respond = z; return id; }

unsigned int duel_08834A84(int id, unsigned int p, int i);         /* what the menu of hand card i offers; 8: its effect */
void duel_08835F34(unsigned int p, int z, int i, int k);           /* the card the menu is about */
void duel_08834614(int a);                                         /* "activate" on a monster of the hand */
void duel_088367A8(unsigned int p, int z, int id, int uid);        /* a card chosen in the list of a pile */

static int in_menu(int i) { return duel_08834A84(duel.players[0].hand[i].id, 0, i) >> 3 & 1; }
static void from_hand(int i) { duel_08835F34(0, 0xB, i, 0); duel_08834614(0); settle(); }
static void from_grave(int id) { int i = duel.players[0].n_grave; while (duel.players[0].grave[--i].id != id) {} duel_088367A8(0, 0xE, id, CARD_UID(duel.players[0].grave[i])); settle(); }
static void piles(void)
{
    int a;

    begin("P23 from the hand, discarding itself");
    in_hand(0, card(HAND_DRAW));
    check("it is in the menu", in_menu(0), 1);
    from_hand(0);
    check("hand", duel.players[0].n_hand, 2);
    check("Graveyard", duel.players[0].n_grave, 1);
    check("a card without one", in_menu(0), 0);
    end();

    begin("P23 not in the other player's turn, and not from the field");
    in_hand(0, card(HAND_DRAW));
    on_field(0, 1, card(HAND_DRAW));
    check("field", duel_0886AE08(0, 1, card(HAND_DRAW)), 0);
    duel.turn_player = 1;
    check("turn", duel_08835740(0, 0, 0xB, 0) & 8, 0);
    end();

    begin("P23 it Summons itself, and has another effect on the field");
    a = in_hand(0, card(HAND_SUMMON));
    from_hand(0);
    check("LP", LP(0), 7500);
    check("it is on the field", zone_of(0, a) >= 0, 1);
    check("hand", duel.players[0].n_hand, 0);
    activate(0, zone_of(0, a));
    check("the other effect", LP(0), 7600);
    end();

    begin("P23 an answer from the hand to an attack");
    in_hand(0, card(HAND_QUICK));
    on_field(1, 2, OLD);
    duel.turn_player = 1;
    respond = 0xB;
    choice = 16 + 2;
    battle(1, 2, -1);
    check("answered", responded, 1);
    check("the game always asks", pressing, 2);
    check("the attacker", FIELD(1, 2), 0);
    check("no damage", LP(0), 8000);
    check("it is discarded", duel.players[0].n_grave, 1);
    end();

    begin("P23 once per turn when it stays");
    in_hand(0, card(PILES));
    from_hand(0);
    check("LP", LP(0), 8300);
    check("hand", duel.players[0].n_hand, 1);
    check("not again", in_menu(0), 0);
    duel_effects_tick();
    check("next turn", in_menu(0), 1);
    end();

    begin("P24 from the Graveyard to the hand");
    in_hand(0, OLD);
    in_grave(0, card(GRAVE_BACK));
    check("the list of the Graveyard", from_pile(0xE), 1);
    from_grave(card(GRAVE_BACK));
    check("hand", duel.players[0].hand[0].id, card(GRAVE_BACK));
    check("the discarded card", duel.players[0].grave[0].id, OLD);
    check("one card in the hand", duel.players[0].n_hand, 1);
    end();

    begin("P24 a Spell in the Graveyard banishes itself");
    in_grave(0, card(GRAVE_SPELL));
    from_grave(card(GRAVE_SPELL));
    check("LP", LP(0), 9000);
    check("Graveyard", duel.players[0].n_grave, 0);
    check("banished", duel.players[0].n_f, 1);
    end();

    begin("P24 once per turn, for each card, and only in the own turn");
    in_grave(0, card(PILES)); in_grave(0, card(PILES));
    check("both", from_pile(0xE), 2);
    from_grave(card(PILES));
    check("damage", LP(1), 7800);
    check("the other one", from_pile(0xE), 1);
    duel_088367A8(0, 0xE, card(PILES), CARD_UID(duel.players[0].grave[1])); settle();
    check("the computer can name the wrong copy", LP(1), 7600);
    check("no more", from_pile(0xE), 0);
    duel_effects_tick();
    duel.turn_player = 1;
    check("the opponent's turn", from_pile(0xE), 0);
    end();
}

int card_is_attribute9(int id);                                    /* a Token */
int inv_get_count(unsigned short id);
static void tokens(void)
{
    DuelStats st;
    int z, id = card(FLUFFY), here = 0;

    begin("P07 a Token of the player");
    check("the game takes it for a Token", card_is_attribute9(id), 1);
    check("the player does not own it", inv_get_count(id), 0);
    check("but the other cards", inv_get_count(card(MAKE_TWO)), 3);
    ready(MAKE_TWO);
    activate(0, 0);
    for (z = 1; z < 5; z++) {
        if (FIELD(0, z) != id) continue;
        here++;
        duel_field_stats(0, z, &st);
        check("ATK", st.atk, 1000);
        check("DEF, with its own effect", st.def, card_get_def(id) + 40);
        check("level", duel_field_level(0, z), 7);
        check("Defense Position", duel.players[0].field[z].pos != 0, 1);
        check("its archetype", host_in_archetype(id, 1), host_in_archetype(card(PLAIN), 1));
        check("its rule", duel_tributable(0, 0, z), 0);
    }
    check("two of them", here, 2);
    check("its effect when it is Summoned, twice", LP(0), 8300);
    end();

    begin("P07 a Token that leaves the field is gone");
    ready(MAKE_TWO);
    activate(0, 0);
    z = where_is(0, id);
    check("there", z > 0, 1);
    duel_088D1438(0, z, 1, OLD);
    settle();
    check("one left", monsters(0), 2);
    check("Graveyard", duel.players[0].n_grave, 0);
    end();

    begin("P07 so is the game's own");
    ready(TOKENS);
    activate(0, 0);
    duel_088D1438(0, where_is(0, 0x14F9), 1, OLD);
    settle();
    check("one left", monsters(0), 2);
    check("Graveyard", duel.players[0].n_grave, 0);
    end();

    begin("P07 a Token for the opponent, found by its name");
    ready(MAKE_FOR_THEM);
    on_field(1, 3, OLD);
    activate(0, 0);
    check("only the Token is destroyed", monsters(1), 1);
    check("the other monster", FIELD(1, 3), OLD);
    check("Graveyard", duel.players[1].n_grave, 0);
    check("it was there: its effect is theirs", LP(1), 8150);
    end();

    begin("P26 only a cost: discard 1 card in the End Phase");
    ready(UPKEEP_DISCARD);
    in_hand(0, OLD); in_hand(0, OLD);
    end_phase(1);
    check("not in the opponent's", duel.players[0].n_hand, 2);
    end_phase(0);
    check("hand", duel.players[0].n_hand, 1);
    check("Graveyard", duel.players[0].n_grave, 1);
    end_phase(0);
    end_phase(0);
    check("with an empty hand nothing happens", duel.players[0].n_hand, 0);
    check("it stays on the field", FIELD(0, 0), card(UPKEEP_DISCARD));
    end();

    begin("P26 only a cost: life points in every Standby Phase");
    ready(UPKEEP_LIFE);
    standby(0);
    check("LP", LP(0), 7300);
    standby(1);
    check("LP in the other turn", LP(0), 6600);
    end();

    begin("P07 the Tokens of the game: one of each picture, with the game's numbers");
    ready(MAKE_SHEEP);
    activate(0, 0);
    for (z = here = 0; z < 5; z++) {
        here |= FIELD(0, z) == 0x14F9 ? 1 : FIELD(0, z) == 0x154F ? 2 : FIELD(0, z) == 0x1550 ? 4 : FIELD(0, z) == 0x1551 ? 8 : 0;
        if (z > 0) { duel_field_stats(0, z, &st); check("ATK", st.atk, FIELD(0, z) == 0x14F9 ? 0 : 50); check("DEF", st.def, FIELD(0, z) == 0x14F9 ? 0 : 60); check("level", duel_field_level(0, z), 1); }
    }
    check("all four", here, 15);
    end();

    begin("P07 a Token of the game that this disc does not have");
    z = ready(MAKE_ABSENT);
    check("the effect cannot start", duel_0886AE08(0, 0, z), 0);
    end();

    begin("discard 1 card, or this card is destroyed");
    ready(UPKEEP_OR);
    in_hand(0, OLD); in_hand(0, OLD);
    answer = 1;
    end_phase(0);
    check("asked", asked, 1);
    check("hand", duel.players[0].n_hand, 1);
    check("it stays", FIELD(0, 0), card(UPKEEP_OR));
    answer = 0;
    end_phase(0);
    check("the other choice: hand", duel.players[0].n_hand, 1);
    check("destroyed", FIELD(0, 0), 0);
    end();

    begin("the same with an empty hand");
    ready(UPKEEP_OR);
    end_phase(0);
    check("not asked", asked, 0);
    check("destroyed", FIELD(0, 0), 0);
    end();

    begin("P07 a Token that is not installed");
    z = ready(MAKE_LOST);
    check("the effect cannot start", duel_0886AE08(0, 0, z), 0);
    end();
}

/* P28: rules that are used up. A monster of 1200 attacks one of 1000. */
static void their_attack(int tz) { duel.turn_player = 1; on_field(1, 0, OLD); battle(1, 0, tz); duel.players[1].field[0].flags = 0; }
int duel_can_attack_target(unsigned int p, int z, unsigned int q, int i, int arg);
int duel_has_attack_target(unsigned int p);
int duel_slot_e68a0(unsigned int p, int z);
void duel_088CC284(unsigned int p, int z, int n);
void duel_088C87A8(unsigned int p, int z, unsigned short id, unsigned short kind, unsigned short arg);
static void saved(void)
{
    int id;

    begin("P28 once per turn not destroyed by battle");
    ready(ONCE_BATTLE);
    their_attack(0);
    check("it stays", FIELD(0, 0), card(ONCE_BATTLE));
    check("the damage is taken", LP(0), 7800);
    duel_effects_end_turn();
    their_attack(0);
    check("not the second time", FIELD(0, 0), 0);
    end();

    begin("P28 again in the next turn, and only by battle");
    ready(ONCE_BATTLE);
    their_attack(0);
    duel_effects_tick();
    their_attack(0);
    check("it stays", FIELD(0, 0), card(ONCE_BATTLE));
    duel_effects_tick();
    duel_088D1438(0, 0, 1, OLD);
    settle();
    check("an effect destroys it", FIELD(0, 0), 0);
    end();

    begin("P28 the attacker is saved too");
    ready(ONCE_BATTLE);
    on_field(1, 0, OLD);
    battle(0, 0, 0);
    check("it stays", FIELD(0, 0), card(ONCE_BATTLE));
    check("LP", LP(0), 7800);
    end();

    begin("P28 once per turn not destroyed by effects");
    ready(ONCE_EFFECT);
    duel_088D1438(0, 0, 1, OLD);
    settle();
    check("it stays", FIELD(0, 0), card(ONCE_EFFECT));
    duel_088D1438(0, 0, 1, OLD);
    settle();
    check("not the second time", FIELD(0, 0), 0);
    ready(ONCE_EFFECT);
    their_attack(0);
    check("a battle destroys it", FIELD(0, 0), 0);
    end();

    begin("P28 once per turn, whatever destroys it");
    ready(ONCE_ANY);
    duel_088D1438(0, 0, 1, OLD);
    settle();
    check("the effect does not", FIELD(0, 0), card(ONCE_ANY));
    their_attack(0);
    check("then the battle does", FIELD(0, 0), 0);
    end();

    begin("P28 a counter instead");
    ready(COUNTER_SAVES);
    activate(0, 0);
    duel_088D1438(0, 0, 1, OLD);
    settle();
    check("it stays", FIELD(0, 0), card(COUNTER_SAVES));
    check("no counter is left", duel_slot_e68a0(0, 0), 0);
    duel_088CC284(0, 0, 2);
    settle();
    their_attack(0);
    check("in a battle too", FIELD(0, 0), card(COUNTER_SAVES));
    check("one is left", duel_slot_e68a0(0, 0), 1);
    duel_088CC284(0, 0, -1);
    settle();
    their_attack(0);
    check("without counters", FIELD(0, 0), 0);
    end();

    begin("P28 what can be attacked");
    ready(UNSEEN);
    on_field(1, 0, OLD);
    check("not this one", duel_can_attack_target(1, 0, 0, 0, 1), 0);
    check("so there is nothing to attack", duel_has_attack_target(0), 0);
    on_field(0, 1, OLD);
    check("the other", duel_can_attack_target(1, 0, 0, 1, 1), 1);
    on_field(0, 2, card(TAUNT));
    check("now only that one", duel_can_attack_target(1, 0, 0, 1, 1), 0);
    check("the one that wants it", duel_can_attack_target(1, 0, 0, 2, 1), 1);
    end();

    begin("P28 rules given by an effect, also those after the 15th");
    id = ready(READY);
    activate(0, 0);
    check("one", host_slot_rule(0, 0, HOST_RULE_DIRECT_ATTACK), 1);
    check("the other", host_slot_rule(0, 0, HOST_RULE_NOT_DESTROYED_ONCE), 1);
    check("no other", host_slot_rule(0, 0, HOST_RULE_NOT_DESTROYED_BY_EFFECTS_ONCE) + host_slot_rule(0, 0, HOST_RULE_CANNOT_ATTACK) + host_slot_rule(0, 0, HOST_RULE_NOT_ATTACKED), 0);
    their_attack(0);
    check("it stays", FIELD(0, 0), id);
    end();
}

/* P29 to P31: cards chosen without a target or for the next actions, and what an amount can be taken from. OLD has 1200 ATK. */
static void amounts(void)
{
    DuelStats st;
    int id;

    begin("P29 an effect that does not target, and half the ATK of what it destroyed");
    id = ready(NO_TARGET);
    on_field(1, 1, card(HIDDEN));
    check("there is something", duel_0886AE08(0, 0, id), 1);
    choice_list = 0;
    activate(0, 0);
    check("it is destroyed all the same", FIELD(1, 1), 0);
    check("damage", LP(1), 8000 - card_get_atk(card(HIDDEN)) / 2);
    end();

    begin("P30 a target only chosen: its ATK goes to this card");
    ready(DRAIN);
    on_field(1, 1, OLD);
    choice = 16 + 1;
    activate(0, 0);
    duel_field_stats(0, 0, &st);
    check("this card", st.atk, card_get_atk(card(DRAIN)) + 1200);
    duel_field_stats(1, 1, &st);
    check("the other", st.atk, 0);
    check("where it was", FIELD(1, 1), OLD);
    end();

    begin("P29 the chosen cards of the Graveyard, and their Levels when they are gone");
    ready(GRAVE_LEVELS);
    in_grave(1, OLD);
    in_grave(1, OLD);
    activate(0, 0);
    check("banished", duel.players[1].n_grave, 0);
    check("LP", LP(0), 8000 + 2 * 200 * card_get_level(OLD));
    end();

    begin("P30 twice the original ATK, and a tenth of its own ATK");
    id = ready(TWICE_BASE);
    activate(0, 0);
    duel_field_stats(0, 0, &st);
    check("ATK", st.atk, 2 * card_get_atk(id));
    check("DEF", st.def, card_get_def(id) - 2 * card_get_atk(id) / 10);
    end();

    begin("P30 as long as it is face-up: Levels and life points");
    id = ready(LEVEL_AURA);
    on_field(0, 1, OLD);
    duel_field_stats(0, 1, &st);
    check("the other one", st.atk, 1200 + 100 * card_get_level(OLD));
    duel_field_stats(0, 0, &st);
    check("itself", st.atk, card_get_atk(id) + 100 * card_get_level(id));
    check("DEF", st.def, card_get_def(id) + 800);
    duel.players[1].lp = 5000;
    duel_field_stats(0, 0, &st);
    check("DEF follows", st.def, card_get_def(id) + 500);
    end();

    begin("P31 half of them to pay, then both are halved");
    ready(HALF_ALL);
    duel.players[1].lp = 3001;
    activate(0, 0);
    check("yours", LP(0), 2000);
    check("rounded up", LP(1), 1501);
    end();

    begin("P31 doubled, and a quarter of that for the other");
    ready(DOUBLE_LIFE);
    activate(0, 0);
    check("yours", LP(0), 16000);
    check("the opponent's", LP(1), 4000);
    end();

    begin("P30 the ATK this card had");
    ready(LAST_ATK);
    duel_088C87A8(0, 0, card(LAST_ATK), 2, 700);
    settle();
    activate(0, 0);
    check("it is gone", FIELD(0, 0), 0);
    check("damage", LP(1), 8000 - card_get_atk(card(LAST_ATK)) - 700);
    end();
}

/* P32 to P38. */
int host_damage(unsigned int p, int n, int battle, int *back);
int duel_double_tribute(unsigned int p, int id, unsigned int q, int z);
int duel_can_attack(unsigned int p, int z, int arg);
int duel_attack_forbidden(unsigned int p, int z);
int duel_088369D8(unsigned int p);
int duel_08842038(unsigned int p);
int duel_can_direct_attack(unsigned int p, int z);
int duel_act_can_affect(DuelAct *a, unsigned int p, int z, int arg);
int duel_direct_attack_kind(unsigned int p, int z, int arg);
void duel_088D1AC8(unsigned int p, int z);
int duel_088C4730(unsigned int p, int n, int f, int id);
void duel_0882619C(unsigned int p, DuelCard *c, int faceup, int kind, unsigned int why);
void duel_088C625C(unsigned int p, int n, int opp);
void duel_088CABF4(unsigned int p, int i, int x);

static void conditions(void)
{
    int id, back, n;

    begin("P32 the chosen card is what the condition says");
    ready(IF_WEAK);
    on_field(1, 1, OLD);
    choice = 16 + 1;
    activate(0, 0);
    check("destroyed", FIELD(1, 1), 0);
    check("in the Graveyard", duel.players[1].n_grave, 1);
    check("the action after it still knows what it was", LP(0), 8700);
    end();

    begin("P32 it is not");
    ready(IF_WEAK);
    on_field(1, 1, OLD);
    duel_088C87A8(1, 1, card(IF_WEAK), 2, 900);
    settle();
    choice = 16 + 1;
    activate(0, 0);
    check("back in the hand", duel.players[1].n_hand, 1);
    check("nothing else", LP(0), 8000);
    end();

    begin("P32 an effect only if this card is something");
    summon(0, 2, card(IF_WIND));
    check("LP", LP(0), 8000 + 100 * (card_get_kind(card(IF_WIND)) == 6));
    end();

    begin("P33 instead of being destroyed: a card of the hand");
    ready(INSTEAD_HAND);
    in_hand(0, OLD);
    duel_088D1438(0, 0, 1, OLD);
    settle();
    check("it stays", FIELD(0, 0), card(INSTEAD_HAND));
    check("the hand pays", duel.players[0].n_hand, 0);
    in_hand(0, OLD);
    duel_088D1438(0, 0, 1, OLD);
    settle();
    check("once per turn", FIELD(0, 0), 0);
    end();

    begin("P33 without a card to pay");
    ready(INSTEAD_HAND);
    duel_088D1438(0, 0, 1, OLD);
    settle();
    check("it is destroyed", FIELD(0, 0), 0);
    end();

    begin("P33 only in battle");
    ready(INSTEAD_BATTLE);
    their_attack(0);
    check("it stays", FIELD(0, 0), card(INSTEAD_BATTLE));
    check("LP", LP(0), 8000 - 200 + 100);
    duel_effects_tick();
    duel_088D1438(0, 0, 1, OLD);
    settle();
    check("not by an effect", FIELD(0, 0), 0);
    end();

    begin("P34 damage halved, and doubled for the other");
    ready(PLAYER_RULES);
    check("an effect", host_damage(0, 501, 0, &back), 251);
    check("theirs", host_damage(1, 500, 0, &back), 1000);
    check("theirs in battle", host_damage(1, 500, 1, &back), 500);
    their_attack(0);
    check("a battle", LP(0), 7900);
    end();

    begin("P34 damage goes back");
    id = ready(REFLECT);
    activate(0, 0);
    their_attack(0);
    check("yours", LP(0), 8000);
    check("theirs", LP(1), 7800);
    end();

    begin("P35 Normal Summons");
    ready(REFLECT);
    activate(0, 0);
    duel.players[0].flags |= 1 << 17;
    check("again", host_more_summons(0), 1);
    settle();
    check("it can", duel.players[0].flags >> 17 & 1, 0);
    duel.players[0].flags |= 1 << 17;
    check("and again", host_more_summons(0), 1);
    settle();
    duel.players[0].flags |= 1 << 17;
    check("not a third time", host_more_summons(0), 0);
    ready(PLAYER_RULES);
    check("one of a card that is there", host_more_summons(0), 1);
    settle();
    duel.players[0].flags |= 1 << 17;
    check("only one", host_more_summons(0), 0);
    duel_effects_tick();
    check("in the next turn", host_more_summons(0), 1);
    settle();
    end();

    begin("P35 the hand and the Draw Phase");
    check("as always", host_draws(0) * 100 + host_hand_limit(0, 6), 106);
    ready(PLAYER_RULES);
    check("with the card", host_draws(0) * 100 + host_hand_limit(0, 6), 209);
    check("not for the other", host_draws(1) * 100 + host_hand_limit(1, 6), 106);
    end();

    begin("P36 a player wins");
    ready(LOSE);
    activate(0, 0);
    check("the opponent", duel.players[1].unk20[2] != 0, 1);
    end();

    begin("P36 no effects of monsters, and no next turn");
    ready(STOP_THEM);
    on_field(1, 0, id = card(STOP_THEM));
    duel.turn_player = 1;
    check("before", duel_0886AE08(1, 0, id), 1);
    duel.turn_player = 0;
    activate(0, 0);
    duel.turn_player = 1;
    check("they cannot", duel_0886AE08(1, 0, id), 0);
    check("the turn", duel_slot_has_effect(1, 11, 0x1356) != 0, 1);
    duel_effects_tick();
    check("still at the start of theirs", duel_slot_has_effect(1, 11, 0x1356) != 0, 1);
    duel_effects_tick();
    check("not after it", duel_slot_has_effect(1, 11, 0x1356), 0);
    end();

    begin("P37 two Tributes, and an attack on each monster");
    ready(ATTACKS_ALL);
    check("two", duel_double_tribute(0, OLD, 0, 0), 1);
    on_field(1, 0, OLD);
    on_field(1, 1, OLD);
    duel.phase = 3;
    host_attacks(0, 0, CARD_UID(duel.players[1].field[0].card));
    settle();
    duel.players[0].field[0].flags |= 1 << 22;
    check("again", duel_attack_forbidden(0, 0), 0);
    check("not the same", duel_can_attack_target(0, 0, 1, 0, 1), 0);
    check("the other", duel_can_attack_target(0, 0, 1, 1, 1), 1);
    host_attacks(0, 0, CARD_UID(duel.players[1].field[1].card));
    settle();
    check("then no more", duel_attack_forbidden(0, 0), 1);
    end();

    begin("P37 in Defense Position, and it has to");
    ready(DEFENDER);
    duel.players[0].field[0].pos = 1;
    on_field(1, 0, OLD);
    duel.phase = 3;
    duel.turn = 3;
    check("it can", duel_can_attack(0, 0, 1), 1);
    check("the phase does not end", duel_088369D8(0), 0);
    duel.players[0].field[0].flags |= 1 << 22;
    check("after the attack it does", duel_088369D8(0), 1);
    end();

    begin("P38 unaffected by monsters, by the opponent");
    {
        DuelAct a = { 0 };

        ready(NO_MONSTERS);
        on_field(0, 1, card(NO_OPPONENT));
        on_field(1, 0, OLD);
        a.id = OLD;
        a.b3_4 = 3;
        a.player = 1;
        a.uid = CARD_UID(duel.players[1].field[0].card);
        check("a monster of the opponent", duel_act_can_affect(&a, 0, 0, 1), 0);
        check("the other one too", duel_act_can_affect(&a, 0, 1, 1), 0);
        a.player = 0;
        check("an own monster", duel_act_can_affect(&a, 0, 0, 1), 0);
        check("is no opponent", duel_act_can_affect(&a, 0, 1, 1), 1);
    }
    end();

    begin("P38 once per turn for all copies");
    id = ready(BY_NAME);
    on_field(0, 1, id);
    activate(0, 0);
    check("LP", LP(0), 8100);
    check("not the other copy", duel_0886AE08(0, 1, id), 0);
    duel_effects_tick();
    check("in the next turn", duel_0886AE08(0, 1, id), 1);
    end();

    begin("P38 once per duel");
    id = ready(BY_DUEL);
    on_field(0, 1, id);
    activate(0, 0);
    duel_effects_tick();
    duel_effects_tick();
    check("never again", duel_0886AE08(0, 0, id) + duel_0886AE08(0, 1, id), 0);
    end();

    begin("P32 the first action too can be left out");
    ready(ONLY_FIRST);
    activate(0, 0);
    check("LP", LP(0), 9000);
    end();

    begin("P32 what does not hold is not offered");
    ready(ONLY_CHOICE);
    activate(0, 0);
    check("LP", LP(0), 9000);
    end();

    begin("P39 as long as it is face-up, only if");
    ready(ONLY_ALWAYS);
    check("ATK", attack_of(0, 0), 1300);
    check("not the other", defense_of(0, 0), card_get_def(card(ONLY_ALWAYS)));
    ready(CROWD);
    on_field(1, 0, OLD);
    check("one monster", attack_of(0, 0), 1000);
    on_field(1, 1, OLD);
    check("two monsters", attack_of(0, 0), 1700);
    end();

    begin("P40 a Union");
    id = ready(UNION);
    on_field(0, 1, OLD);
    choice = 1;
    activate(0, 0);
    back = where_is(0, id);
    check("it is an equipment", back >= 5, 1);
    check("the monster has more ATK", attack_of(0, 1), card_get_atk(OLD) + 300);
    check("not the DEF of another level", defense_of(0, 1), card_get_def(OLD));
    check("once per turn", duel_0886AE08(0, back, id), 0);
    duel_effects_tick();
    check("in the next turn", duel_0886AE08(0, back, id), 1);
    activate(0, back);
    back = where_is(0, id);
    check("it is a monster again", back >= 0 && back <= 4, 1);
    check("the other has lost it", attack_of(0, 1), card_get_atk(OLD));
    end();

    begin("P40 a Union is destroyed instead");
    id = ready(UNION);
    on_field(0, 1, OLD);
    choice = 1;
    activate(0, 0);
    duel_effects_tick();
    on_field(1, 1, OLD);
    duel_088C87A8(1, 1, card(UNION), 2, 900);
    settle();
    duel.turn_player = 1;
    battle(1, 1, 1);
    check("the monster stays", FIELD(0, 1), OLD);
    check("the Union does not", where_is(0, id), -1);
    check("it is in the Graveyard", duel.players[0].n_grave, 1);
    end();

    begin("P41 a Spirit goes home");
    duel.turn_player = 0;
    summon(0, 2, id = card(SPIRIT));
    check("its effect", LP(0), 8100);
    check("it is there", FIELD(0, 2), id);
    duel.players[0].n_hand = 0;
    end_phase(0);
    check("not any more", FIELD(0, 2), 0);
    check("in the hand", duel.players[0].n_hand, 1);
    end();

    begin("P42 a Toon");
    id = ready(TOON);
    duel.phase = 3;
    check("no direct attack", duel_direct_attack_kind(0, 0, 1), 0);
    on_field(0, 6, 0x12BE);
    check("with Toon World", duel_direct_attack_kind(0, 0, 1), 1);
    check("it can attack", duel_can_attack(0, 0, 1), 1);
    duel.players[0].field[0].flags |= 1 << 17;
    check("not in the turn it is Summoned", duel_can_attack(0, 0, 1), 0);
    end();

    begin("P42 a Toon needs Toon World");
    back = in_hand(0, card(TOON_WAY));
    check("without", duel_08828740(0, back) & 4, 0);
    on_field(0, 6, 0x12BE);
    own_way(0, back);
    check("it is there", where_is(0, card(TOON_WAY)) >= 0, 1);
    end();

    begin("P43 another monster is saved");
    ready(SHIELD);
    on_field(0, 1, OLD);
    in_hand(0, OLD);
    duel_088D1438(0, 1, 1, OLD);
    settle();
    check("it stays", FIELD(0, 1), OLD);
    check("the hand pays", duel.players[0].n_hand, 0);
    duel_effects_tick();
    duel_088D1438(0, 1, 1, OLD);
    settle();
    check("without a card to pay", FIELD(0, 1), 0);
    in_hand(0, OLD);
    duel_088D1438(0, 0, 1, OLD);
    settle();
    check("not itself", FIELD(0, 0), 0);
    end();

    begin("P43 only the own ones");
    ready(SHIELD);
    on_field(1, 1, OLD);
    in_hand(0, OLD);
    duel_088D1438(1, 1, 1, OLD);
    settle();
    check("it is destroyed", FIELD(1, 1), 0);
    end();

    begin("P44 unaffected by some cards");
    {
        DuelAct a = { 0 };

        ready(NO_WEAK);
        on_field(1, 0, OLD);
        on_field(1, 1, id = card(BY_NAME));
        a.b3_4 = 3;
        a.player = 1;
        a.id = OLD;
        a.uid = CARD_UID(duel.players[1].field[0].card);
        check("one with more ATK", duel_act_can_affect(&a, 0, 0, 1), 1);
        a.id = id;
        a.zone = 1;
        a.uid = CARD_UID(duel.players[1].field[1].card);
        check("one with less", duel_act_can_affect(&a, 0, 0, 1), 0);
        on_field(0, 1, id);
        a.player = 0;
        a.uid = CARD_UID(duel.players[0].field[1].card);
        check("an own card", duel_act_can_affect(&a, 0, 0, 1), 1);
    }
    end();

    begin("P45 a Standby Phase is skipped");
    ready(SKIP_PHASES);
    on_field(1, 0, card(MORNING));
    standby(1);
    check("before", LP(1), 8100);
    duel.turn_player = 0;
    duel.phase = 2;
    activate(0, 0);
    duel_effects_tick();
    duel.turn_player = 1;
    duel.phase = 1;
    duel_w_08919600 = duel_w_08919604 = duel_w_08919608 = 0;
    for (id = 0; id < 100 && duel_088451E8() == 0; id++) settle();
    check("it ends", id < 100, 1);
    check("nothing happens in it", LP(1), 8100);
    end();

    begin("P46 a Summon that ignores the conditions");
    ready(PROPERLY);
    in_hand(0, card(NOMI));
    in_extra(0, card(MERGED));
    check("without that it cannot", duel_0886AE08(0, 0, card(PROPERLY)), 0);
    id = ready(ANYHOW);
    activate(0, 0);
    back = where_is(0, card(NOMI)) >= 0 ? NOMI : MERGED;
    check("one of them is there", where_is(0, card(back)) >= 1, 1);
    id = where_is(0, card(back));
    check("not properly", duel.players[0].field[id].card.b14, 0);
    duel_088D1438(0, id, 1, OLD);
    settle();
    check("it was destroyed", duel.players[0].n_grave, 1);
    duel.players[0].n_hand = duel.players[0].n_18 = 0;
    ready(PROPERLY);
    check("so it cannot come back", duel_0886AE08(0, 0, card(PROPERLY)), 0);
    duel_effects_tick();
    ready(ANYHOW);
    check("but with that it can", duel_0886AE08(0, 0, card(ANYHOW)), 1);
    end();

    begin("P47 cards used as Fusion Material");
    ready(SALVAGE);
    in_grave(0, OLD);
    check("none", duel_0886AE08(0, 0, card(SALVAGE)), 0);
    on_field(0, 1, OLD);
    on_field(0, 2, OLD);
    own_way(0, in_extra(0, card(MERGED)));
    check("contact fusion", where_is(0, card(MERGED)) >= 0, 1);
    check("three in the Graveyard", duel.players[0].n_grave, 3 - 2 * (FIELD(0, 0) != card(SALVAGE)) + (FIELD(0, 0) != card(SALVAGE)) * 2);
    if (FIELD(0, 0) != card(SALVAGE)) ready(SALVAGE);
    activate(0, 0);
    check("two come back", duel.players[0].n_hand, 2);
    end();

    begin("P48 a Fusion Summon with cards of the Deck and the Graveyard");
    in_grave(0, OLD);
    in_extra(0, card(MERGED_THREE));
    in_extra(0, card(MERGED));
    play(0, card(DECK_FUSION));
    back = where_is(0, card(MERGED));
    check("only the one it is for", where_is(0, card(MERGED_THREE)), -1);
    check("it is there", back >= 0, 1);
    check("with the bonus", back >= 0 ? attack_of(0, back) : 0, card_get_atk(card(MERGED)) + 500);
    check("its Level counts", LP(0), 8600);
    check("two materials", duel.players[0].n_d + (int)duel.players[0].n_grave + (int)duel.players[0].n_f, 12);
    check("properly", back >= 0 ? (int)duel.players[0].field[back].card.b14 : 0, 1);
    duel.players[0].n_hand = 0;
    in_extra(0, card(MERGED));
    ready(SALVAGE);
    n = duel_0886AE08(0, 0, card(SALVAGE));
    check("those that went to the Graveyard have the mark", n, duel.players[0].n_d < 10);
    end();

    begin("P48 a Fusion Summon by a monster, back into the Deck");
    ready(FUSION_BACK);
    in_hand(0, OLD);
    in_hand(0, OLD);
    in_extra(0, card(MERGED));
    check("no Dragon", duel_0886AE08(0, 0, card(FUSION_BACK)), 0);
    in_extra(0, card(MERGED_THREE));
    check("one", duel_0886AE08(0, 0, card(FUSION_BACK)), 1);
    activate(0, 0);
    check("it is there", where_is(0, card(MERGED_THREE)) >= 0, 1);
    check("the Deck", duel.players[0].n_d, 13);
    check("the hand", duel.players[0].n_hand, 0);
    end();

    begin("P48 a Fusion Summon that banishes, with a full field");
    ready(FUSION_AWAY);
    for (id = 1; id < 5; id++) on_field(0, id, OLD);
    in_hand(0, OLD);
    in_extra(0, card(MERGED));
    activate(0, 0);
    check("it is there", where_is(0, card(MERGED)) >= 0, 1);
    check("banished", duel.players[0].n_f, 2);
    check("the Graveyard", duel.players[0].n_grave, 0);
    end();

    begin("P49 destroyed by an effect of the opponent");
    {
        DuelAct a = { 0 };

        ready(REVENGE);
        on_field(0, 1, card(REVENGE));
        on_field(1, 0, OLD);
        a.id = OLD;
        a.b3_4 = 3;
        a.player = 0;
        a.uid = CARD_UID(duel.players[1].field[0].card);
        host_acts(&a, 0);
        duel_088D1438(0, 1, 0, OLD);
        settle();
        check("by an own effect: nothing", FIELD(1, 0), OLD);
        a.player = 1;
        host_acts(&a, 0);
        duel_088D1438(0, 0, 1, OLD);
        settle();
        check("by theirs: it goes too", FIELD(1, 0), 0);
        host_acts(0, 0);
    }
    end();

    begin("P49 as a cost, and Tributed");
    ready(PAYS_FIELD);
    in_hand(0, card(WHY_SENT));
    duel_088CABF4(0, 0, 0);
    settle();
    check("discarded for nothing", LP(0), 8000);
    in_hand(0, card(WHY_SENT));
    {
        DuelAct a = { 0 };

        a.id = card(PAYS_FIELD);
        a.uid = CARD_UID(duel.players[0].field[0].card);
        host_acts(&a, 1);
        duel_088CABF4(0, 0, 0);
        settle();
        check("as a cost", LP(0), 8100);
        host_acts(0, 0);
    }
    on_field(0, 1, card(WHY_SENT));
    duel_088D1AC8(0, 1);
    settle();
    check("Tributed", LP(0), 9100);
    end();

    begin("P49 used as Fusion Material");
    ready(FUSION_BACK);
    duel.players[0].field[0].card.id = OLD;
    on_field(0, 1, card(AS_MATERIAL));
    own_way(0, in_extra(0, card(MERGED)));
    check("LP", LP(0), 8100);
    on_field(0, 4, card(AS_MATERIAL));
    duel_088D1438(0, 4, 1, OLD);
    settle();
    check("not when it is destroyed", LP(0), 8100);
    end();

    begin("P49 the monster that destroyed it");
    ready(SPIKES);
    their_attack(0);
    check("both are gone", monsters(0) + monsters(1), 0);
    check("their Graveyard", duel.players[1].n_grave, 1);
    end();

    begin("P49 how it was Summoned");
    summon(0, 0, id = card(HOW_COMES));
    check("from the hand", LP(0), 8000);
    in_grave(0, id);
    duel_0882619C(0, &duel.players[0].grave[0], 1, 0, 0);
    settle();
    check("from the Graveyard", LP(0), 8100);
    end();

    begin("P49 another monster by a Fusion Summon");
    ready(SEES_FUSION);
    summon(0, 1, OLD);
    check("not this one", LP(0), 8000);
    in_grave(0, OLD);
    in_extra(0, card(MERGED));
    play(0, card(DECK_FUSION));
    check("this one", LP(0), 8000 + 600 + 100);
    end();

    begin("P50 only the effects of some cards are negated");
    set_trap(6, card(ONLY_WEAK));
    on_field(1, 0, id = card(BY_NAME));
    duel.turn_player = 1;
    respond = 6;
    activate(1, 0);
    check("answered", responded, 1);
    check("negated", LP(1), 8000);
    end();

    begin("P50 the monster it destroys in battle");
    ready(FLAME);
    duel_088C87A8(0, 0, card(FLAME), 2, 900);
    on_field(1, 0, OLD);
    settle();
    battle(0, 0, 0);
    check("damage of the battle and half its ATK", LP(1), 8000 - 700 - 600);
    check("banished", duel.players[1].n_f, 1);
    end();

    begin("P51 another card is destroyed");
    ready(MOURNER);
    on_field(1, 0, OLD);
    on_field(0, 1, OLD);
    duel_088D1438(1, 0, 1, OLD);
    settle();
    check("theirs", LP(0), 8100);
    duel_088D1AC8(0, 1);
    settle();
    check("not a Tribute", LP(0), 8100);
    end();

    begin("P51 another card is sent to the Graveyard");
    ready(CLEANER);
    in_hand(0, OLD);
    duel_088CABF4(0, 0, 0);
    settle();
    check("from the hand", duel.players[0].n_f, 1);
    duel_088C625C(0, 1, 0);
    settle();
    check("from the Deck", duel.players[0].n_f, 2);
    on_field(0, 1, OLD);
    duel_088D1438(0, 1, 1, OLD);
    settle();
    check("not from the field", duel.players[0].n_f, 2);
    end();

    begin("P51 another monster attacks");
    ready(WARDEN);
    on_field(0, 1, OLD);
    duel.turn_player = 1;
    on_field(1, 0, OLD);
    battle(1, 0, 1);
    check("no damage", LP(0), 8000);
    check("the attacker is gone", FIELD(1, 0), 0);
    check("the target is not", FIELD(0, 1), OLD);
    end();

    begin("P51 what happens to a player");
    ready(LISTENER);
    duel_088C5510(1, 1, 1);
    settle();
    check("they draw", LP(1), 7900);
    duel_088C5510(0, 1, 1);
    settle();
    check("not you", LP(1), 7900);
    n = duel.players[0].n_hand;
    host_acts(0, 0);
    duel_088C5424(0, 500);
    settle();
    check("you gain, not for its own points", LP(0), 8600);
    host_acts(0, 0);
    duel_088C4730(0, 300, 1, OLD);
    settle();
    check("damage", LP(0), 8300);
    check("a card for it", duel.players[0].n_hand, n + 1);
    end();

    begin("P52 it comes back in the End Phase");
    ready(BLINK);
    on_field(1, 1, OLD);
    choice = 16 + 1;
    activate(0, 0);
    check("banished", duel.players[1].n_f, 1);
    end_phase(0);
    check("back", monsters(1), 1);
    check("not there any more", duel.players[1].n_f, 0);
    end();

    begin("P52 only until the End Phase, and cards in the next Standby Phase");
    summon(0, 0, card(FLEETING));
    n = duel.players[0].n_hand;
    end_phase(0);
    check("it is gone", FIELD(0, 0), 0);
    check("not yet", duel.players[0].n_hand, n);
    duel.turn++;
    standby(1);
    check("not in theirs", duel.players[0].n_hand, n);
    duel.turn++;
    standby(0);
    check("two cards", duel.players[0].n_hand, n + 2);
    end();

    begin("P53 banished when it leaves the field");
    ready(CURSED);
    duel_088D1438(0, 0, 1, OLD);
    settle();
    check("by an effect", duel.players[0].n_f, 1);
    ready(CURSED);
    their_attack(0);
    check("in battle", duel.players[0].n_f, 2);
    check("never in the Graveyard", duel.players[0].n_grave, 0);
    end();

    begin("P53 the cards of the opponent are banished instead");
    ready(VOID);
    on_field(1, 0, OLD);
    on_field(0, 1, OLD);
    duel_088D1438(1, 0, 1, OLD);
    duel_088D1438(0, 1, 1, OLD);
    settle();
    check("theirs", duel.players[1].n_f, 1);
    check("not yours", duel.players[0].n_grave, 1);
    end();

    begin("P54 other costs");
    ready(PAYS_DECK);
    check("no card to pay with", duel_0886AE08(0, 0, card(PAYS_DECK)), 0);
    in_hand(0, OLD);
    n = duel.players[0].n_d;
    activate(0, 0);
    check("LP", LP(0), 8100);
    check("the Deck", duel.players[0].n_d, n + 1);
    ready(PAYS_FIELD);
    on_field(0, 1, OLD);
    activate(0, 0);
    check("LP again", LP(0), 8200);
    check("the hand", duel.players[0].n_hand, 1);
    end();

    begin("P55 cards are discarded when it resolves");
    in_hand(0, OLD);
    in_hand(1, OLD);
    in_hand(1, OLD);
    play(0, card(DRAW_AND_DISCARD));
    check("two more, one less", duel.players[0].n_hand, 2);
    check("the opponent too", duel.players[1].n_hand, 1);
    check("in the Graveyard", duel.players[1].n_grave, 1);
    end();

    begin("P55 a Trap is Set from the Graveyard, a Continuous Spell is placed");
    in_grave(0, id = card(ONLY_WEAK));
    in_hand(0, card(CONTINUOUS));
    play(0, card(SETTER));
    back = where_is(0, id);
    check("it is there", back >= 5, 1);
    check("the Continuous Spell", where_is(0, card(CONTINUOUS)) >= 5 && duel.players[0].field[where_is(0, card(CONTINUOUS))].faceup == 1, 1);
    check("face-down", back >= 5 ? duel.players[0].field[back].faceup : 9, 0);
    check("Set in this turn", back >= 5 ? (int)(duel.players[0].field[back].flags >> 20 & 1) : 9, 1);
    check("the Graveyard has the Spell", duel.players[0].n_grave, 1);
    end();

    begin("P55 to another zone, and from banished to the Graveyard");
    ready(MOVER);
    on_field(1, 0, OLD);
    duel.players[1].zone_f[duel.players[1].n_f++] = give(1, OLD);
    activate(0, 0);
    check("theirs", FIELD(1, 0) == 0 && monsters(1) == 1, 1);
    check("this one", FIELD(0, 0) == 0 && monsters(0) == 1, 1);
    check("the banished one", duel.players[1].n_f * 10 + duel.players[1].n_grave, 1);
    end();

    begin("P55 a card of the Deck goes to its top");
    duel.players[0].zone_d[3] = give(0, id = card(ONLY_WEAK));
    play(0, card(STACKER));
    check("and is drawn", duel.players[0].hand[0].id, id);
    end();

    for (n = 1; n <= 4; n++) {                                      /* "another one?": no after n, or as many as there can be */
        begin("P56 up to three targets on the field");
        ready(UP_TO);
        for (back = 0; back < 4; back++) on_field(1, back, OLD);
        duel.players[1].field[1].faceup = 0;
        choice = -1;
        stop_at = n;
        activate(0, 0);
        check("destroyed", 4 - monsters(1), n > 3 ? 3 : n);
        check("asked", asked, n > 2 ? 2 : n);
        check("no list", listed, 0);
        check("then", LP(0), 8100);
        end();
    }

    begin("P56 all there are, without another question");
    ready(UP_TO);
    on_field(1, 0, OLD);
    choice = -1;
    activate(0, 0);
    check("destroyed", monsters(1), 0);
    check("asked", asked, 0);
    end();

    begin("P56 exactly two");
    ready(TWO_TARGETS);
    on_field(1, 0, OLD);
    choice = -1;
    check("not with one", duel_0884F30C(3 << 21 | card(TWO_TARGETS), uid_of(duel.players[0].field[0].card), 0), 0);
    on_field(1, 3, OLD);
    on_field(1, 4, OLD);
    activate(0, 0);
    check("two of three", monsters(1), 1);
    check("no question", asked, 0);
    end();

    for (n = 1; n <= 3; n++) {
        begin("P56 discarding up to three, chosen together");
        together = 0;
        for (back = 0; back < 4; back++) in_hand(0, OLD);
        stop_at = n;
        play(0, card(THROWS));
        check("discarded", 4 - (int)duel.players[0].n_hand, n);
        check("in one list", together == 1 && by_cursor == 0, 1);
        end();
    }

    for (n = 0; n < 2; n++) {
        begin("P56 the field or the Graveyard: a face-down card is never in the list");
        on_field(1, 2, OLD);
        duel.players[1].field[2].faceup = 0;
        in_grave(1, OLD);
        answer = n;
        play(0, card(HERE_OR_THERE));
        check("asked where", asked, 1);
        check("the field", monsters(1), !n);
        check("the Graveyard", duel.players[1].n_grave, n);
        check("cards in the list", listed, !n);
        end();
    }

    begin("P56 without targeting, still on the field");
    ready(NO_AIM);
    for (back = 0; back < 3; back++) on_field(1, back, OLD);
    duel.players[1].field[1].faceup = 0;
    answer = 1;
    activate(0, 0);
    check("sent", monsters(1), 1);
    check("with the cursor", by_cursor, 2);
    check("no list", listed, 0);
    end();

    begin("P56 the computer: as many as it can, on one side");
    summon(1, 0, card(UP_TO));
    settle();
    on_field(0, 1, OLD);
    on_field(0, 2, OLD);
    duel.turn_player = 1;
    activate(1, 0);
    check("destroyed", monsters(0), 0);
    check("asked", asked, 0);
    end();

}

/* What the fifth file has: cards that name each other or are compared, what has happened, more than one cost, waiting in the hand, battles, more that holds. */
int duel_0886BCDC(void);
int card_id_remap_1a6c(int id, int *out);
static void history(void)
{
    int id, back, n;

    begin("P57 a level up: this card goes, the next one comes from the Deck");
    ready(LV_LOW);
    duel.players[0].zone_d[4] = give(0, id = card(LV_HIGH));
    activate(0, 0);
    check("the next one", FIELD(0, 0), id);
    check("Graveyard", duel.players[0].n_grave, 1);
    check("properly Summoned", duel.players[0].field[0].card.b14, 1);
    end();

    begin("P57 without the next one it cannot");
    ready(LV_LOW);
    check("no", duel_0884F30C(3 << 21 | card(LV_LOW), uid_of(duel.players[0].field[0].card), 0), 0);
    end();

    for (n = 0; n < 2; n++) {
        begin("P57 a level up in the End Phase, only after a victory");
        ready(LV_LOW);
        duel.players[0].zone_d[4] = give(0, id = card(LV_HIGH));
        on_field(1, 0, card(PLAIN));
        duel_088C87A8(0, 0, card(AGAIN), 2, 900);
        settle();
        if (n) battle(0, 0, 0);
        end_phase(0);
        check("on the field", FIELD(0, 0), n ? id : card(LV_LOW));
        end();
    }

    begin("P57 a level down");
    ready(LV_HIGH);
    on_field(0, 1, OLD);
    in_grave(0, id = card(LV_LOW));
    choice = 0;
    play(0, card(LV_DOWN));
    check("the one before", FIELD(0, 0), id);
    end();

    begin("P57 the game's own Level Up! asks for the cards a monster names");
    {
        int names[2] = { 0, 0 };

        check("one", card_id_remap_1a6c(card(LV_LOW), names), 1);
        check("the next one", names[0], card(LV_HIGH));
        check("of the game: Armed Dragon LV5", card_id_remap_1a6c(0x17DA, names) == 1 && names[0] == 0x17DB, 1);
    }
    end();

    begin("P58 only after this card has attacked");
    id = ready(HAS_ATTACKED);
    n = uid_of(duel.players[0].field[0].card);
    check("not yet", duel_0884F30C(3 << 21 | id, n, 0), 0);
    battle(0, 0, -1);
    duel.phase = 4;
    activate(0, 0);
    check("LP", LP(0), 8100);
    duel_effects_end_turn();
    duel.turn++;
    check("not in the next turn", duel_0884F30C(3 << 21 | id, n, 0), 0);
    end();

    begin("P58 what a player has suffered");
    id = ready(THIS_TURN);
    n = uid_of(duel.players[0].field[0].card);
    check("not yet", duel_0884F30C(3 << 21 | id, n, 0), 0);
    their_attack(0);
    check("not enough, or it is gone", LP(0) <= 7800 || FIELD(0, 0) == 0, 1);
    on_field(0, 1, id);
    duel.turn_player = 0;
    duel.phase = 2;
    activate(0, 1);
    end();

    begin("P58 or what has come in the duel");
    id = ready(THIS_TURN);
    n = uid_of(duel.players[0].field[0].card);
    in_grave(1, card(PLAIN));
    in_grave(1, card(PLAIN));
    duel_0882619C(1, &duel.players[1].grave[0], 1, 0, 0);
    settle();
    check("once is not enough", duel_0884F30C(3 << 21 | id, n, 0), 0);
    duel_0882619C(1, &duel.players[1].grave[0], 1, 0, 0);
    settle();
    duel.turn++; duel_effects_tick(); settle();
    activate(0, 0);
    check("LP", LP(0), 8100);
    end();

    begin("P58 fewer monsters, in the own Battle Phase");
    id = ready(BEHIND);
    n = uid_of(duel.players[0].field[0].card);
    on_field(1, 0, OLD);
    duel.phase = 4;
    check("as many", duel_0884F30C(3 << 21 | id, n, 0), 0);
    on_field(1, 1, OLD);
    duel.phase = 2;
    check("the wrong phase", duel_0884F30C(3 << 21 | id, n, 0), 0);
    duel.phase = 4;
    activate(0, 0);
    check("LP", LP(0), 8100);
    end();

    for (n = 0; n < 2; n++) {
        begin("P59 two costs together, or another one");
        ready(PAY_EITHER);
        on_field(0, 1, OLD);
        in_hand(0, OLD);
        answer = n;
        activate(0, 0);
        check("asked once", asked, 1);
        check("LP", LP(0), n ? 7600 : 8100);
        check("hand", duel.players[0].n_hand, !n);
        check("monsters", monsters(0), n ? 2 : 1);
        end();
    }

    begin("P59 the only way to pay that is left");
    ready(PAY_EITHER);
    in_hand(0, OLD);
    activate(0, 0);
    check("no question", asked, 0);
    check("LP", LP(0), 7600);
    end();

    begin("P59 a card does not pay twice");
    id = ready(PAY_BOTH);
    n = uid_of(duel.players[0].field[0].card);
    in_hand(0, card(SWEEP));
    check("one is not enough", duel_0884F30C(3 << 21 | id, n, 0), 0);
    in_hand(0, OLD);
    choice_list = 0;                                                /* the Spell would be the first: it is kept for the second cost */
    activate(0, 0);
    check("hand", duel.players[0].n_hand, 0);
    check("LP", LP(0), 8100);
    end();

    for (n = 1; n <= 3; n++) {
        begin("P59 as many as the player wants, and damage for each");
        ready(PER_DISCARD);
        for (back = 0; back < 4; back++) in_hand(0, OLD);
        stop_at = n;
        activate(0, 0);
        check("hand", duel.players[0].n_hand, 4 - n);
        check("their LP", LP(1), 8000 - 300 * n);
        end();
    }

    begin("P59 the ATK of the card that paid");
    ready(FLING);
    on_field(0, 1, OLD);
    activate(0, 0);
    check("their LP", LP(1), 8000 - (int)card_get_atk(OLD));
    end();

    begin("P59 for each card the action before took");
    for (n = 0; n < 4; n++) on_field(1, n, OLD);
    play(0, card(SWEEP));
    check("their LP", LP(1), 8000 - 1200);
    end();

    begin("P59 the result of the die");
    ready(PER_DIE);
    activate(0, 0);
    check("LP", LP(0) >= 8100 && LP(0) <= 8600 && LP(0) % 100 == 0, 1);
    end();

    begin("P59 from the Deck, and the card itself last");
    ready(PAY_DECKS);
    activate(0, 0);
    check("Deck", duel.players[0].n_d, 7);
    check("Graveyard", duel.players[0].n_grave, 3);
    check("back in the hand", duel.players[0].n_hand, 1);
    check("LP", LP(0), 8100);
    end();

    begin("P60 it waits in the hand");
    in_hand(0, id = card(GORZ));
    their_attack(-1);
    check("it came", where_is(0, id) >= 0, 1);
    check("hand", duel.players[0].n_hand, 0);
    end();

    begin("P60 it waits in the Graveyard");
    in_grave(0, card(LURKER));
    summon(0, 0, card(PLAIN));
    check("not for its player", LP(0), 8000);
    summon(1, 0, card(PLAIN));
    check("LP", LP(0), 8100);
    end();

    begin("P61 it is attacked");
    ready(THORNS);
    their_attack(0);
    check("the other one is gone", monsters(1), 0);
    check("it stays", monsters(0), 1);
    end();

    begin("P61 it can attack once more");
    ready(AGAIN);
    duel_088C87A8(0, 0, card(AGAIN), 2, 900);
    on_field(1, 0, OLD);
    settle();
    duel.phase = 3;
    battle(0, 0, 0);
    check("their monster", monsters(1), 0);
    check("it can", duel_can_attack(0, 0, 1) != 0, 1);
    battle(0, 0, -1);
    check("not a third time", duel_can_attack(0, 0, 1), 0);
    end();

    begin("P61 ATK and DEF change places");
    ready(SWAP);
    {
        DuelStats before, after;

        duel_field_stats(0, 0, &before);
        activate(0, 0);
        duel_field_stats(0, 0, &after);
        check("ATK", after.atk, before.def);
        check("DEF", after.def, before.atk);
    }
    end();

    begin("P62 nobody can, as long as it is there");
    ready(NO_SPECIAL);
    check("Special Summon", host_forbidden(0, 3) && host_forbidden(1, 3), 1);
    check("attack", duel_can_attack(0, 0, 1), 0);
    duel.players[0].field[0].faceup = 0;
    check("face-down", host_forbidden(1, 3), 0);
    end();

    begin("P62 two that silence the others");
    ready(MUFFLER);
    on_field(1, 0, card(MUFFLER));
    on_field(1, 1, card(SHADE));
    for (n = 0; n < 4; n++) duel_0886BCDC();
    settle();
    check("and nothing changes any more", duel_0886BCDC(), 0);
    check("one stays", !(duel.players[0].field[0].flags >> 5 & 1) + !(duel.players[1].field[0].flags >> 5 & 1), 1);
    check("the others", duel.players[1].field[1].flags >> 5 & 1, 1);
    end();

    begin("P62 what they all are");
    ready(SHADE);
    on_field(1, 0, id = card(PLAIN));
    check("attribute", host_field_attribute(1, 0), 2);
    check("Level", duel_field_level(1, 0), (int)card_get_level(id) + 2);
    check("type", duel_field_type(0, 0), 2);
    check("not the type of the others", duel_field_type(1, 0), card_get_type(id));
    duel.players[0].field[0].faceup = 0;
    check("no more", duel_field_level(1, 0), card_get_level(id));
    end();

    for (n = 0; n < 2; n++) {
        begin("P63 the same type as the Tributed one, a lower Level");
        ready(SAME_TYPE);
        on_field(0, 1, card(PLAIN));
        duel.players[0].zone_d[1] = give(0, id = card(n ? LV_LOW : LV_HIGH));
        activate(0, 0);
        check("paid", duel.players[0].n_grave, 1);
        check("on the field", FIELD(0, 1), n ? id : 0);
        end();
    }

    for (n = 0; n < 4; n++) {
        static const int named[] = { LV_HIGH, SOUGHT, 0, LV_LOW };

        begin("P63 a Spell that looks for the cards it names: a monster, a Spell, one of the game, not another one");
        id = named[n] ? card(named[n]) : 5000;
        duel.players[0].zone_d[0] = give(0, id);
        play(0, card(FINDER));
        check("in the hand", duel.players[0].n_hand == 1 && duel.players[0].hand[0].id == id, n < 3);
        end();
    }

    begin("P63 the monsters of its attribute, as long as it is there");
    {
        DuelStats own, kin, other;

        ready(KIN);
        on_field(0, 1, card(PLAIN));
        on_field(0, 2, 5000);
        duel_field_stats(0, 0, &own);
        duel_field_stats(0, 1, &kin);
        duel_field_stats(0, 2, &other);
        check("itself", own.atk, card_get_atk(card(KIN)));
        check("one like it", kin.atk, card_get_atk(card(PLAIN)) + 500);
        check("another attribute", other.atk, card_get_atk(5000) + (card_get_kind(5000) == card_get_kind(card(KIN)) ? 500 : 0));
    }
    end();

    for (n = 0; n < 3; n++) {
        begin("P63 only a face-up monster with less ATK than its own");
        ready(HUNTER);
        on_field(1, 0, id = card(PLAIN));
        duel_088C87A8(n ? 0 : 1, 0, card(AGAIN), 2, 900);
        settle();
        if (n == 2) duel.players[1].field[0].faceup = 0;
        choice = 16;
        check("can", duel_0884F30C(3 << 21 | card(HUNTER), uid_of(duel.players[0].field[0].card), 0) != 0, n == 1);
        end();
    }

    begin("P63 another copy of the card sent before");
    ready(TWINS);
    in_hand(0, id = card(PLAIN));
    n = duel.players[0].n_d;
    duel.players[0].zone_d[1] = give(0, id);
    activate(0, 0);
    check("in the hand", duel.players[0].n_hand == 1 && duel.players[0].hand[0].id == id, 1);
    check("Deck", duel.players[0].n_d, n - 1);
    end();

    for (n = 0; n < 2; n++) {
        begin("P64 stronger as long as it is there, if one card has Summoned it");
        on_field(0, 4, card(SEES_ALL));
        in_hand(0, id = card(CALLED));
        play(0, card(n ? CALLER : OTHER_CALLER));
        back = where_is(0, id);
        check("ATK", attack_of(0, back), card_get_atk(id) + (n ? 500 : 0));
        check("another card sees it", LP(0), n ? 8100 : 8000);
        duel.players[0].lp = 8000;                  /* turn 5 is past the last one of this test: who has more would win */
        duel.turn += 2;
        check("two turns later", attack_of(0, back), card_get_atk(id) + (n ? 500 : 0));
        duel_088D1438(0, back, 0, 0);
        settle();
        play(0, card(n ? OTHER_CALLER : CALLER));
        check("Summoned again, by another", attack_of(0, where_is(0, id)), card_get_atk(id) + (n ? 0 : 500));
        end();
    }

    for (n = 0; n < 2; n++) {
        begin("P64 the monster Tributed for it");
        on_field(0, 0, card(PLAIN));
        on_field(0, 1, card(n ? CALLED : PLAIN));
        duel_summon.n = duel_summon.unk9 = 2;
        duel_summon.locs[0] = 0;
        duel_summon.locs[1] = 1 << 8;
        duel_08825DE0(0, in_hand(0, id = card(HEAVY)), 2, 1, 1);
        settle();
        check("it is there", FIELD(0, 2), id);
        check("at once", LP(0), n ? 8100 : 8000);
        check("and later", duel_0884F30C(3 << 21 | 2 << 16 | id, uid_of(duel.players[0].field[2].card), 0) != 0, n);
        end();

        begin("P64 what its own Summon took");
        in_hand(0, card(n ? CALLED : PLAIN));
        own_way(0, in_hand(0, id = card(MADE_OF)));
        check("it is there", where_is(0, id) >= 0, 1);
        check("LP", LP(0), n ? 8100 : 8000);
        end();
    }

    begin("P64 added and returned to the hand, not drawn");
    ready(BOUNCER);
    id = card(GOES_BACK);
    duel.players[0].zone_d[0] = give(0, id);
    duel_088C5510(0, 1, 1);
    settle();
    check("drawn", duel.players[0].n_hand == 1 && LP(0) == 8000, 1);
    duel.players[0].n_hand = 0;
    on_field(0, 1, id);
    on_field(1, 1, card(SEES_ALL));
    activate(0, 0);
    check("from the field", duel.players[0].n_hand, 1);
    check("LP", LP(0), 8100);
    check("another card sees which one did it", LP(1), 12000);
    end();

    begin("P64 added from the Deck");
    ready(BOUNCER);
    duel.players[0].n_d = 1;
    duel.players[0].zone_d[0] = give(0, id);
    activate(0, 0);
    check("LP", LP(0), 8100);
    end();

    begin("P64 returned to the Deck");
    ready(SHUFFLER);
    on_field(0, 1, id);
    choice = 1;
    activate(0, 0);
    check("it is there", duel.players[0].n_d, 11);
    check("LP", LP(0), 9000);
    end();

    begin("P64 where it goes");
    ready(BOUNCER);
    on_field(0, 1, card(TO_HAND));
    activate(0, 0);
    check("to the hand", LP(0), 8100);
    on_field(0, 1, card(TO_HAND));
    duel_088D1438(0, 1, 1, OLD);
    settle();
    check("not to the Graveyard", LP(0), 8100);
    end();

    begin("P64 its battle position: by an effect, not by its player");
    ready(TURNER);
    on_field(0, 1, card(TURNED));
    duel_088C9878(0, 1, 0, 0, 0, 0);
    settle();
    check("by its player", LP(0), 8000);
    choice = 1;
    activate(0, 0);
    check("by an effect", LP(0), 8100);
    end();

    begin("P64 the other player takes it");
    ready(TAKER);
    on_field(1, 0, id = card(TURNED));
    choice = 16;
    activate(0, 0);
    calm();
    check("it is here", where_is(0, id) >= 0, 1);
    check("LP", LP(0), 12000);
    end();

    begin("P64 its effect is negated");
    set_trap(6, card(NEGATER));
    on_field(1, 0, card(TURNED));
    duel.turn_player = 1;
    activate(1, 0);
    check("answered", responded, 1);
    check("LP", LP(1), 9000);
    end();

    begin("P64 battle damage by a certain monster, and a draw by an effect");
    ready(SEES_ALL);
    on_field(0, 1, card(PLAIN));
    on_field(0, 2, card(CALLED));
    duel_088C5510(0, 1, 1);
    settle();
    check("the normal draw", LP(0), 8000);
    battle(0, 1, -1);
    check("another monster", LP(0), 8000);
    battle(0, 2, -1);
    check("this one", LP(0), 9000);
    end();

    begin("P64 what this very card has destroyed");
    on_field(1, 0, OLD);
    on_field(1, 1, OLD);
    duel_088D1438(1, 1, 1, OLD);
    settle();
    on_field(0, 3, card(KILLER));
    check("another did it", duel_0884F30C(3 << 21 | 3 << 16 | card(KILLER), uid_of(duel.players[0].field[3].card), 0), 0);
    summon(0, 0, card(KILLER));
    check("destroyed", monsters(1), 0);
    activate(0, 0);
    check("LP", LP(0), 8100);
    end();
}

enum { SCRIPT_SUMMON, SCRIPT_COST, SCRIPT_TARGET, SCRIPT_AURA, SCRIPT_TRAP, SCRIPT_PICK, SCRIPT_WRONG, SCRIPT_ANY, SCRIPT_APPLY, SCRIPT_REPLACE, SCRIPT_REVIVE,
       SCRIPT_ENDLESS, SCRIPT_HAND, SCRIPT_GRAVE, SCRIPT_BROKEN };

/* P22: card scripts written by hand (platform/pc/card_script.c). */
static void scripts(void)
{
    DuelStats st;
    int id, a, n;

    begin("P22 a trigger that counts");
    in_hand(0, OLD);
    summon(0, 2, card(SCRIPT_SUMMON));
    check("two cards", duel.players[0].n_hand, 3);
    check("damage for the one that was there", LP(1), 7800);
    end();

    begin("P22 a condition, and two costs");
    id = ready(SCRIPT_COST);
    in_hand(0, OLD);
    check("the LP are the same", duel_0886AE08(0, 0, id), 0);
    duel.players[0].lp = 5000;
    check("fewer than the opponent's", duel_0886AE08(0, 0, id), 1);
    activate(0, 0);
    check("LP", LP(0), 5000 - 700 + 3000);
    check("discarded", duel.players[0].n_grave, 1);
    duel.players[0].lp = 700; in_hand(0, OLD); duel.players[0].field[0].effects = 0;
    check("too few LP", duel_0886AE08(0, 0, id), 0);
    end();

    begin("P22 a target, and its properties");
    id = ready(SCRIPT_TARGET);
    on_field(1, 1, OLD);
    choice = 16 + 1;
    activate(0, 0);
    check("damage", LP(1), 7400);
    check("it is destroyed", FIELD(1, 1), 0);
    end();

    begin("P22 a continuous effect with a function, a number and a rule");
    id = card(SCRIPT_AURA);
    on_field(0, 0, id);
    duel_field_stats(0, 0, &st);
    check("ATK", st.atk, 1000);
    n = st.def;
    in_grave(0, card(SCRIPT_BROKEN)); in_grave(0, OLD);
    duel_field_stats(0, 0, &st);
    check("one of the archetype", st.atk, 1300);
    check("DEF is the same", st.def, n);
    check("and 50 more than printed", n, card_get_def(id) + 50);
    check("the rule", host_slot_rule(0, 0, HOST_RULE_PIERCING), 1);
    end();

    begin("P22 a Trap for the attacker");
    set_trap(6, card(SCRIPT_TRAP));
    on_field(1, 2, OLD);
    duel.turn_player = 1;
    battle(1, 2, -1);
    check("answered", responded, 1);
    check("banished", duel.players[1].n_f, 1);
    check("no damage", LP(0), 8000);
    end();

    begin("P22 two cards of the deck, chosen when it resolves");
    ready(SCRIPT_PICK);
    activate(0, 0);
    check("hand", duel.players[0].n_hand, 2);
    check("deck", duel.players[0].n_d, 8);
    end();

    begin("P22 a script that fails does nothing at all");
    ready(SCRIPT_WRONG);
    activate(0, 0);
    check("not even what came before the mistake", duel.players[0].n_hand, 0);
    end();

    begin("P22 a script that never ends is stopped");
    in_hand(0, OLD);
    play(0, card(SCRIPT_ENDLESS));
    check("the cost is paid", LP(0), 7500);
    end();

    begin("P22 its own Summon and those of others");
    summon(0, 1, card(SCRIPT_ANY));
    check("its own", LP(0), 8100);
    summon(0, 2, OLD);
    check("another one", LP(0), 8200);
    duel.turn_player = 1;
    summon(1, 2, OLD);
    check("the opponent's", LP(0), 9200);
    end();

    begin("P22 a change until the end of the turn, and all monsters of a side");
    ready(SCRIPT_APPLY);
    on_field(1, 0, OLD); on_field(1, 3, OLD);
    activate(0, 0);
    check("ATK", attack_of(0, 0), 1800);
    check("their field", monsters(1), 0);
    duel_effects_tick();
    check("next turn", attack_of(0, 0), 1000);
    end();

    begin("P22 one card by name, back from the Graveyard");
    on_field(0, 1, card(SCRIPT_REVIVE));
    in_grave(0, OLD); in_grave(0, card(SCRIPT_AURA));
    a = CARD_UID(duel.players[0].grave[1]);
    duel_088D1438(0, 1, 1, OLD);
    settle();
    check("it is on the field", zone_of(0, a) >= 0, 1);
    end();

    begin("P22 an answer from the hand");
    in_hand(0, card(SCRIPT_HAND));
    on_field(1, 2, OLD);
    check("only for an attack", in_menu(0), 0);
    duel.turn_player = 1;
    respond = 0xB;
    battle(1, 2, -1);
    check("answered", responded, 1);
    check("the game always asks", pressing, 2);
    check("the attacker is in the hand", duel.players[1].n_hand, 1);
    check("discarded", duel.players[0].n_grave, 1);
    end();

    begin("P22 from the Graveyard");
    in_grave(0, card(SCRIPT_GRAVE));
    from_grave(card(SCRIPT_GRAVE));
    check("on the field", where_is(0, card(SCRIPT_GRAVE)) >= 0, 1);
    check("LP", LP(0), 7700);
    end();

    begin("P22 what the game cannot do leaves the card without an effect");
    check("a replacement", host_card_program_at(card(SCRIPT_REPLACE), 0) == 0, 1);
    check("a script with a mistake", host_card_program_at(card(SCRIPT_BROKEN), 0) == 0, 1);
    check("the others have one", host_card_program_at(card(SCRIPT_ANY), 0) != 0, 1);
    end();
}

/* The primitives of docs/custom-card-primitives.md. */
static void primitives(void)
{
    DuelStats st;
    int id, a, b, z, n;

    begin("P01 the attack is negated, and then a card is drawn");
    set_trap(6, card(STOP_ATTACK));
    on_field(1, 2, OLD);
    duel.turn_player = 1;
    battle(1, 2, -1);
    check("answered", responded, 1);
    check("no damage", LP(0), 8000);
    check("the attacker stays", FIELD(1, 2), OLD);
    check("a card", duel.players[0].n_hand, 1);
    end();

    begin("P02 the Battle Phase ends");
    set_trap(6, card(STOP_BATTLE));
    on_field(1, 2, OLD);
    duel.turn_player = 1;
    battle_end = 12;                                               /* the step after the Battle Phase */
    battle(1, 2, -1);
    check("answered", responded, 1);
    check("no damage", LP(0), 8000);
    end();

    begin("P03 a Summon is negated");
    set_trap(6, card(STOP_SUMMON));
    duel.turn_player = 1;
    summon(1, 3, OLD);
    check("answered", responded, 1);
    check("the monster", FIELD(1, 3), 0);
    check("their Graveyard", duel.players[1].n_grave, 1);
    end();

    begin("P03 a Summon of its own from the hand is negated too");
    set_trap(6, card(STOP_SUMMON));
    duel.turn_player = 1;
    own_way(1, in_hand(1, card(LONER)));
    check("answered", responded, 1);
    check("the monster", monsters(1), 0);
    check("their Graveyard", duel.players[1].n_grave, 1);
    end();

    begin("P04 an activation is negated without destroying");
    set_trap(6, card(STOP_KEEP));
    duel.turn_player = 1;
    z = play(1, card(CONTINUOUS));
    check("answered", responded, 1);
    check("the card stays", FIELD(1, z), card(CONTINUOUS));
    end();

    begin("P05 the effects of a monster are negated until the end of the turn");
    ready(SILENCE);
    on_field(1, 0, card(AURA));
    in_grave(1, OLD);
    check("before", attack_of(1, 0), 1100);
    activate(0, 0);
    calm();
    check("nothing any more", attack_of(1, 0), 1000);
    duel_effects_tick();
    calm();
    check("next turn", attack_of(1, 0), 1100);
    end();

    begin("P06 level, attribute and type");
    ready(CHANGE);
    activate(0, 0);
    duel_field_stats(0, 0, &st);
    check("level", duel_field_level(0, 0), 7);
    check("attribute", duel_field_attr_is(0, 0, 3), 1);
    n = duel_field_type(0, 0);
    duel_effects_tick();
    check("level next turn", duel_field_level(0, 0), 4);
    check("attribute next turn", duel_field_attr_is(0, 0, 3), 0);
    check("the type stays", duel_field_type(0, 0), n);
    check("and is not the printed one", n != (int)card_get_type(card(CHANGE)), 1);
    end();

    begin("P07 two Tokens");
    ready(TOKENS);
    activate(0, 0);
    check("monsters", monsters(0), 3);
    for (z = 1; z < 5; z++) {
        if (FIELD(0, z) == 0) continue;
        duel_field_stats(0, z, &st);
        check("ATK", st.atk, 700);
        check("DEF", st.def, 300);
        check("level", duel_field_level(0, z), 3);
        check("Defense Position", duel.players[0].field[z].pos != 0, 1);
        check("face-up", duel.players[0].field[z].faceup != 0, 1);
    }
    end();

    begin("P08 counters: put, counted for ATK");
    ready(CHARGE);
    activate(0, 0);
    check("counters", duel_slot_e68a0(0, 0), 2);
    check("ATK", attack_of(0, 0), 1200);
    end();

    begin("P08 counters: a condition and a cost, beside another effect by hand");
    id = ready(SPEND);
    activate(0, 0);
    check("the only one that can", duel_slot_e68a0(0, 0), 3);
    check("the first is used up, the second is not", duel_0886AE08(0, 0, id), 1);
    activate(0, 0);
    check("paid", duel_slot_e68a0(0, 0), 1);
    check("drawn", duel.players[0].n_hand, 1);
    check("both are used up", duel_0886AE08(0, 0, id), 0);
    end();

    begin("P10 what a player cannot do, until the end of the next turn");
    ready(FORBID);
    on_field(1, 1, OLD);
    check("Special Summon before", duel_phase_ok2(1), 1);
    activate(0, 0);
    for (n = 0; n < 2; n++) {
        check("Special Summon", duel_phase_ok2(1), 0);
        check("Normal Summon", duel_can_special_summon(1), 0);
        for (a = 0; a < HOST_FORBID_DRAW; a++) check("forbidden", host_forbidden(1, a), 1);
        check("not the other player", duel_phase_ok2(0), 1);
        duel_effects_tick();
    }
    check("then again", duel_phase_ok2(1), 1);
    check("the draw", duel.players[1].flags & 1, 1);
    end();

    begin("P10 no battle damage in this turn");
    ready(UNHURT);
    on_field(1, 1, OLD);
    activate(0, 0);
    duel.turn_player = 1;
    battle(1, 1, 0);
    check("LP", LP(0), 8000);
    check("the monster is destroyed", FIELD(0, 0), 0);
    end();

    begin("P11 a look at the hand and at the top of the deck");
    ready(LOOK);
    in_hand(1, OLD);
    activate(0, 0);
    check("two cards in the list", listed, 2);
    check("the deck", duel.players[1].n_d, 10);
    check("the hand is hidden again", duel_hand_locked(1), 0);
    end();

    begin("P12 the top cards in another order");
    ready(SORT);
    a = CARD_UID(duel.players[0].zone_d[0]); b = CARD_UID(duel.players[0].zone_d[1]); n = CARD_UID(duel.players[0].zone_d[2]);
    choice_list = 1;
    activate(0, 0);
    check("the second is first", CARD_UID(duel.players[0].zone_d[0]), b);
    check("the third is second", CARD_UID(duel.players[0].zone_d[1]), n);
    check("the first is third", CARD_UID(duel.players[0].zone_d[2]), a);
    end();

    begin("P12 only from the top cards");
    ready(TOP_TWO);
    a = CARD_UID(duel.players[0].zone_d[0]);
    activate(0, 0);
    check("two of ten", duel.players[0].n_hand, 2);
    check("the top one", CARD_UID(duel.players[0].hand[0]) == a || CARD_UID(duel.players[0].hand[1]) == a, 1);
    end();

    begin("P12 on top of the deck");
    ready(TO_TOP);
    in_grave(0, OLD);
    a = CARD_UID(duel.players[0].grave[0]);
    activate(0, 0);
    check("it is there", CARD_UID(duel.players[0].zone_d[0]), a);
    check("eleven cards", duel.players[0].n_d, 11);
    end();

    begin("P13 when it leaves the field, and when it is banished");
    id = card(LEAVES);
    {
        DuelAct t = { 0 };

        t.id = OLD; t.player = 1;
        on_field(0, 0, id); on_field(0, 1, id);
        duel_088D1858(&t, 0, 0);
        settle();
        check("back to the hand", LP(0), 8100);
        duel_088D1684(&t, 0, 1, 0);
        settle();
        check("banished: both, one after the other", LP(0), 9200);
        in_grave(0, id);
        duel_088CB400(0, &duel.players[0].grave[duel.players[0].n_grave - 1], 0);
        settle();
        check("banished from the Graveyard: only that", LP(0), 10200);
    }
    end();

    begin("P13 when it inflicts battle damage, and when it destroys a monster");
    id = card(BATTLER);
    on_field(0, 1, id);
    battle(0, 1, -1);
    check("a card", duel.players[0].n_hand, 1);
    check("not the other", LP(0), 8000);
    end();
    begin("P13 by battle");
    on_field(0, 1, id); on_field(1, 1, card(DISCARDED));
    duel.players[0].field[1].effects = 0;
    duel_slot_effect_add(0, 1, 3, card(PLAIN), 500);
    battle(0, 1, 1);
    check("the monster is gone", FIELD(1, 1), 0);
    check("recovered", LP(0), 8500);
    check("and a card for the damage", duel.players[0].n_hand, 1);
    end();

    begin("P13 when the opponent Summons");
    on_field(0, 1, card(WATCHER));
    summon(0, 2, OLD);
    check("not the own", FIELD(0, 2), OLD);
    duel.turn_player = 1;
    summon(1, 2, OLD);
    check("theirs", FIELD(1, 2), 0);
    end();

    begin("P13 P09 a Continuous Spell: a counter for every Spell, and an effect by hand");
    on_field(0, 5, card(LIBRARY));
    play(0, card(QUICK));
    check("one", duel_slot_e68a0(0, 5), 1);
    duel.turn_player = 1;
    play(1, card(QUICK));
    check("two", duel_slot_e68a0(0, 5), 2);
    duel.turn_player = 0;
    n = LP(1);
    activate(0, 5);
    check("damage for them", LP(1), n - 600);
    end();

    begin("P13 when an effect chooses it");
    on_field(0, 0, card(TARGETED));
    on_field(1, 0, card(KEEP_IT));
    duel.turn_player = 1;
    activate(1, 0);
    check("LP", LP(0) + LP(1), 16700);
    end();

    begin("P13 when it is drawn");
    duel.players[0].zone_d[0].id = card(DRAWN);
    duel.list[CARD_UID(duel.players[0].zone_d[0])].id = card(DRAWN);
    duel_088C5510(0, 1, 1);
    settle();
    check("LP", LP(0), 8900);
    check("it is in the hand", duel.players[0].n_hand, 1);
    end();

    begin("P14 one of three: yes to the first");
    ready(ONE_OF);
    answer = 1;
    activate(0, 0);
    check("asked", asked, 1);
    check("damage", LP(1), 7900);
    check("no more", LP(0), 8000);
    end();
    begin("P14 no to two of them");
    ready(ONE_OF);
    activate(0, 0);
    check("asked", asked, 2);
    check("drawn", duel.players[0].n_hand, 1);
    check("no damage", LP(1), 8000);
    end();

    begin("P15 if you do");
    ready(IF_DID);
    on_field(1, 0, OLD);
    activate(0, 0);
    check("drawn", duel.players[0].n_hand, 1);
    end();

    begin("P16 two effects for the same moment");
    summon(0, 2, card(TWICE));
    check("own LP", LP(0), 8100);
    check("their LP", LP(1), 7800);
    summon(0, 3, card(TWICE));
    check("again", LP(1), 7600);
    end();

    begin("P17 a monster as equipment");
    ready(WEAR);
    a = on_field(1, 0, OLD);
    choice = 16;
    activate(0, 0);
    check("it left their field", FIELD(1, 0), 0);
    for (z = 5; z < 10 && CARD_UID(duel.players[0].field[z].card) != a; z++) ;
    check("it is an equipment", z < 10, 1);
    check("ATK", attack_of(0, 0), 1600);
    calm();
    check("it stays", attack_of(0, 0), 1600);
    duel_088D1438(0, z, 1, OLD);
    settle();
    check("without it", attack_of(0, 0), 1000);
    end();

    begin("P18 two monsters change sides");
    ready(EXCHANGE);
    a = on_field(1, 0, OLD);
    b = CARD_UID(duel.players[0].field[0].card);
    choice = 16;
    activate(0, 0);
    calm();
    check("theirs here", zone_of(0, a) >= 0, 1);
    check("this one there", zone_of(1, b) >= 0, 1);
    duel_effects_tick();
    calm();
    check("for good", zone_of(0, a) >= 0 && zone_of(1, b) >= 0, 1);
    end();

    begin("P18 control for as long as it stays");
    ready(KEEP_IT);
    a = on_field(1, 0, OLD);
    choice = 16;
    activate(0, 0);
    calm();
    duel_effects_tick();
    calm();
    check("still here", zone_of(0, a) >= 0, 1);
    end();

    begin("P20 a Special Summon to the other field, in Defense");
    ready(GIFT);
    in_hand(0, OLD);
    activate(0, 0);
    check("their field", monsters(1), 1);
    for (z = 0; z < 5 && FIELD(1, z) == 0; z++) ;
    check("Defense Position", duel.players[1].field[z].pos != 0, 1);
    end();

    begin("P19 from the extra deck");
    ready(FROM_EXTRA);
    in_extra(0, OLD);
    activate(0, 0);
    check("extra deck", duel.players[0].n_18, 0);
    check("Graveyard", duel.players[0].n_grave, 1);
    end();

    begin("P21 the opponent chooses");
    ready(THEY_CHOOSE);
    on_field(1, 0, OLD); on_field(1, 1, OLD);
    activate(0, 0);
    check("one is left", monsters(1), 1);
    end();

    begin("P09 the phases of both players");
    on_field(0, 1, card(PHASES));
    standby(0);
    check("not in the own Standby Phase", LP(0), 8000);
    standby(1);
    check("in the opponent's", LP(0), 8100);
    end_phase(1);
    end_phase(0);
    check("both End Phases", LP(0), 8300);
    end();
}

static void more(void)
{
    DuelStats st;
    DuelAct act = { 0 };
    int id, i;

    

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
    host_computer_votes = 0;                       /* weighed, a card for 1000 life points is too much */
    summon(1, 1, card(COST_OPTIONAL));
    host_computer_votes = 3;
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
    check("the rule holds", host_slot_rule(0, 0, HOST_RULE_NOT_TARGETED), 1);
    duel.players[0].field[0].flags |= 1 << 5;                       /* its effect is negated */
    check("not when it is negated", host_slot_rule(0, 0, HOST_RULE_NOT_TARGETED), 0);
    end();

    begin("the battle position, the control");
    on_field(0, 0, card(NO_POSITION)); on_field(0, 1, OLD); on_field(0, 2, card(NO_CONTROL));
    check("its position stays", duel_monster_can_act(0, 0), 0);
    check("another's does not", duel_monster_can_act(0, 1), 1);
    duel.players[0].field[0].faceup = 0;
    check("face-down it has no rule", duel_monster_can_act(0, 0), 1);
    check("its control stays", duel_slot_ef098(0, 2), 0);
    check("another's may change", duel_slot_ef098(0, 1), 1);
    end();

    begin("Tributes");
    on_field(0, 0, card(NO_TRIBUTE_SUMMON)); on_field(0, 1, card(NO_TRIBUTE)); on_field(0, 2, OLD);
    check("one for a Tribute Summon", duel_count_tributes(0, card(LEVEL_8), 0), 1);
    check("not the first", duel_can_tribute(0, 0, 0), 0);
    check("which can pay a cost", duel_tributable(0, 0, 0), 1);
    check("the second cannot", duel_tributable(0, 0, 1), 0);
    end();

    begin("banishing, Spells and Traps");
    on_field(0, 0, card(NO_BANISH)); on_field(0, 1, card(NO_SPELLS)); on_field(0, 2, card(NO_TRAPS)); on_field(0, 3, OLD);
    for (i = 0; i < 4; i++) {
        check("banished", duel_slot_efacc(0, i), i != 0);
        check("reached by a Spell", duel_slot_immune(0, i, 1), i == 1);
        check("of its own side too", duel_slot_immune(0, i, 0), i == 1);
        check("reached by a Trap", duel_slot_ref_immune(0, i, 1), i == 2);
    }
    end();

    begin("no damage from its battles");
    on_field(0, 0, card(NO_DAMAGE)); on_field(1, 0, OLD);
    battle(1, 0, 0);
    check("LP", LP(0), 8000);
    check("it is destroyed", FIELD(0, 0), 0);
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
    programs();
    summons();
    spells();
    quick();
}

/* ---- F457: Fusion Monsters that can only be Fusion Summoned. A file of their own (cards.js FILE 6) */
enum { F_FREE, F_ONLY, F_OWN, F_SPELL, F_MONSTER, F_SUMMONS, F_IGNORES, F_REVIVES };
void duel_088B7840(unsigned int p, int b, int level);              /* what an effect of the game can take from the extra deck: Metamorphosis */
static int in_extra_for_the_game(void)
{
    int before = duel_0884C824();

    duel_088B7840(0, 0, 8);
    return duel_0884C824() - before;
}
/* What effects can do with the last card of the Graveyard and of the banished cards. */
static void can_return(int id, int want)
{
    check("the game's effects, from the Graveyard", duel_grave_card_usable(0, 0, duel.players[0].n_grave - 1) != 0, want);
    duel.players[0].n_hand = 0;
    on_field(0, 0, host_card_number(F_SUMMONS));
    check("own effects, from the Graveyard", duel_0886AE08(0, 0, host_card_number(F_SUMMONS)) != 0, want);
    duel.players[0].zone_f[duel.players[0].n_f++] = duel.players[0].grave[--duel.players[0].n_grave];
    check("the banished card", duel.players[0].zone_f[duel.players[0].n_f - 1].id, id);
    check("the game's effects, from the banished cards", duel_zone_f_card_usable(0, 0, duel.players[0].n_f - 1) != 0, want);
    if (!want) check("own effects, from the banished cards", duel_0886AE08(0, 0, host_card_number(F_SUMMONS)), 0);     /* they never take a Fusion Monster from there */
    on_field(0, 0, host_card_number(F_IGNORES));
    check("those that ignore the conditions", duel_0886AE08(0, 0, host_card_number(F_IGNORES)), 1);
}
static void destroyed(int id)
{
    int z = where_is(0, id);

    check("it is on the field", z >= 0, 1);
    if (z < 0) return;
    check("properly Summoned", duel.players[0].field[z].card.b14, 1);
    duel_088D1438(0, z, 1, OLD);
    settle();
    check("it is in the Graveyard", duel.players[0].grave[duel.players[0].n_grave - 1].id, id);
}

static void exclusive(void)
{
    int k, id, z;

    for (k = F_FREE; k <= F_OWN; k++) {
        id = host_card_number(k);
        begin(k == F_FREE ? "a Fusion Monster without the rule" : k == F_ONLY ? "with the rule" : "with the rule and a way of its own");
        in_extra(0, id);
        in_hand(0, OLD); in_hand(0, OLD);
        play(0, host_card_number(F_SPELL));
        check("the materials and the Spell", duel.players[0].n_grave, 3);
        destroyed(id);
        duel.players[0].grave[0] = duel.players[0].grave[duel.players[0].n_grave - 1];
        duel.players[0].n_grave = 1;
        can_return(id, k == F_FREE);
        end();

        begin("a Fusion Summon by an effect");
        in_extra(0, id);
        in_hand(0, OLD); in_hand(0, OLD);
        on_field(0, 0, host_card_number(F_MONSTER));
        activate(0, 0);
        destroyed(id);
        end();

        begin("before a Fusion Summon");
        in_grave(0, id);
        check("not from the Graveyard", duel_grave_card_usable(0, 0, 0), 0);
        duel.players[0].n_grave = 0;
        in_extra(0, id);
        check("an effect of the game for the extra deck", in_extra_for_the_game(), k == F_FREE);
        on_field(0, 0, host_card_number(F_SUMMONS));
        check("an own effect, from the extra deck", duel_0886AE08(0, 0, host_card_number(F_SUMMONS)), 0);
        check("nor from another place", duel_card_dfac8(0, id, 0), 0);
        on_field(0, 0, host_card_number(F_IGNORES));
        activate(0, 0);
        check("ignoring the conditions it comes", where_is(0, id) >= 1, 1);
        end();
    }

    begin("its own way, from the extra deck");
    id = host_card_number(F_OWN);
    k = in_extra(0, id);
    on_field(0, 0, OLD); on_field(0, 3, OLD);
    check("the pile offers it", from_pile(0xC), 1);
    duel_088367A8(0, 0xC, id, k);
    settle();
    destroyed(id);
    duel.players[0].grave[0] = duel.players[0].grave[duel.players[0].n_grave - 1];
    duel.players[0].n_grave = 1;
    can_return(id, 0);
    end();

    begin("the computer does not choose it");
    for (k = F_FREE; k <= F_ONLY; k++) {
        in_grave(1, host_card_number(k));
        duel.players[1].grave[duel.players[1].n_grave - 1].b14 = 1;
    }
    summon(1, 0, host_card_number(F_REVIVES));
    for (z = k = 0; z < 5; z++) k += FIELD(1, z) == host_card_number(F_FREE);
    check("the one without the rule comes back", k, 1);
    check("the other stays", duel.players[1].grave[0].id, host_card_number(F_ONLY));
    end();
}

/* ---- F504: several values in one filter or material. A file of their own (cards.js FILE 7) */
enum { S_SKY, S_SEA, S_TALL, S_NONE, S_COST, S_EACH, S_RACES, S_ATTRIBUTES, S_CARDS, S_LOST, S_IF, S_FUSION, S_POLY, S_WAY };
static int s_card(int k) { return host_card_number(k); }
/* The monster k destroys all it finds among the five cards of the opponent: a bit for each that is gone, SKY SEA TALL NONE and one of the game. */
static int gone(int k)
{
    int z, bits = 0;

    for (z = 0; z < 4; z++) on_field(1, z, s_card(S_SKY + z));
    on_field(1, 4, OLD);
    on_field(0, 0, s_card(k));
    activate(0, 0);
    for (z = 0; z < 5; z++) bits |= (FIELD(1, z) == 0) << z;
    return bits;
}
static void several(void)
{
    DuelStats st;
    int k;

    begin("a cost of three cards of two archetypes, mixed");
    in_grave(0, s_card(S_SKY)); in_grave(0, s_card(S_NONE)); in_grave(0, s_card(S_SEA)); in_grave(0, OLD); in_grave(0, s_card(S_TALL));
    k = duel.players[0].n_d;
    play(0, s_card(S_COST));
    check("life points", LP(0), 9000);
    check("the deck", duel.players[0].n_d, k + 3);
    check("the others stay", duel.players[0].grave[0].id == s_card(S_NONE) && duel.players[0].grave[1].id == OLD, 1);
    end();

    begin("two of them are not enough");
    in_grave(0, s_card(S_SKY)); in_grave(0, s_card(S_NONE)); in_grave(0, s_card(S_SEA)); in_grave(0, OLD);
    in_hand(0, s_card(S_COST));
    check("it cannot be activated", duel_08834A84(s_card(S_COST), 0, 0) & 8, 0);
    in_grave(0, s_card(S_TALL));
    check("with a third one it can", duel_08834A84(s_card(S_COST), 0, 0) & 8, 8);
    end();

    begin("points for each card of two archetypes");
    on_field(0, 0, s_card(S_EACH)); on_field(0, 1, s_card(S_SKY)); on_field(0, 2, s_card(S_SEA)); on_field(0, 3, s_card(S_NONE)); on_field(1, 0, s_card(S_SKY));
    duel_field_stats(0, 0, &st);
    check("ATK", st.atk, 2000);
    end();

    begin("types, together with a level");
    check("gone", gone(S_RACES) & 15, 1 << S_SKY | 1 << S_SEA);
    end();
    begin("attributes");
    check("gone", gone(S_ATTRIBUTES) & 15, 1 << S_SKY | 1 << S_TALL);
    end();
    begin("cards: one of the player, one of the game, one that is not there");
    check("gone", gone(S_CARDS), 1 << S_SKY | 16);
    end();
    begin("cards that are all not there");
    on_field(1, 0, s_card(S_SKY)); on_field(1, 1, OLD); on_field(0, 0, s_card(S_LOST));
    check("it cannot be activated", duel_0884F30C(3 << 21 | s_card(S_LOST), uid_of(duel.players[0].field[0].card), 0), 0);
    end();

    begin("a condition: attribute and archetype, each one of two");
    on_field(0, 0, s_card(S_IF)); on_field(0, 1, s_card(S_SKY)); on_field(0, 2, s_card(S_TALL));
    check("not yet", duel_0884F30C(3 << 21 | s_card(S_IF), uid_of(duel.players[0].field[0].card), 0), 0);
    on_field(0, 3, s_card(S_SEA));
    activate(0, 0);
    check("life points", LP(0), 8100);
    end();

    begin("a Fusion Summon with materials of several values");
    in_extra(0, s_card(S_FUSION));
    in_hand(0, s_card(S_NONE)); in_hand(0, s_card(S_SEA));
    in_hand(0, s_card(S_POLY));
    check("not with these", duel_08834A84(s_card(S_POLY), 0, 2) & 8, 0);
    duel.players[0].n_hand = 2;
    in_hand(0, s_card(S_TALL));
    in_hand(0, s_card(S_POLY));
    check("with these", duel_08834A84(s_card(S_POLY), 0, 3) & 8, 8);
    duel.players[0].n_hand = 3;
    play(0, s_card(S_POLY));
    check("it comes", where_is(0, s_card(S_FUSION)) >= 0, 1);
    check("the one that does not fit stays", duel.players[0].hand[0].id, s_card(S_NONE));
    end();

    begin("its own way with a material of several values");
    in_grave(0, s_card(S_TALL));
    k = in_hand(0, s_card(S_WAY));
    check("water does not fit", duel_08828740(0, k) & 4, 0);
    in_grave(0, s_card(S_SEA));
    own_way(0, k);
    check("it comes", where_is(0, s_card(S_WAY)) >= 0, 1);
    check("the other stays", duel.players[0].grave[0].id, s_card(S_TALL));
    end();
}

/* ---- F510: Equip Spells. A file of their own (cards.js FILE 8) */
enum { E_WARRIOR, E_BEAST, E_SWORD, E_BURIAL, E_STEAL, E_FIGHTS, E_PRICE, E_GOODBYE, E_PLAIN, E_BREAKER, E_PHOENIX, E_FRAGILE };
static void equips(void)
{
    int z, k;

    begin("equip only to a Warrior");
    on_field(0, 0, s_card(E_BEAST)); on_field(1, 1, OLD);
    in_hand(0, s_card(E_SWORD));
    check("without one", duel_08834A84(s_card(E_SWORD), 0, 0) & 8, 0);
    on_field(0, 2, s_card(E_WARRIOR));
    check("with one", duel_08834A84(s_card(E_SWORD), 0, 0) & 8, 8);
    on_field(1, 3, s_card(E_WARRIOR));
    duel.players[0].n_hand = 0;
    choice = 2;
    z = play(0, s_card(E_SWORD));
    check("these can have it", offered, 1 << 2 | 1 << (16 + 3));
    check("it stays", FIELD(0, z), s_card(E_SWORD));
    check("ATK", attack_of(0, 2), 1700);
    check("the others", attack_of(0, 0), 1000);
    end();

    begin("when it is sent to the Graveyard");
    on_field(0, 2, s_card(E_WARRIOR));
    choice = 2;
    z = play(0, s_card(E_SWORD));
    check("not yet", LP(1), 8000);
    duel_088D1438(0, z, 1, OLD);
    settle();
    check("gone", FIELD(0, z), 0);
    check("damage", LP(1), 7500);
    check("ATK", attack_of(0, 2), 1000);
    end();

    begin("it goes with its monster, and its effect happens too");
    on_field(0, 2, s_card(E_WARRIOR));
    choice = 2;
    z = play(0, s_card(E_SWORD));
    duel_088D1438(0, 2, 1, OLD);
    settle();
    check("the monster", FIELD(0, 2), 0);
    check("gone", FIELD(0, z), 0);
    check("damage", LP(1), 7500);
    end();

    begin("a monster comes back for it");
    in_hand(0, s_card(E_BURIAL));
    check("none is there", duel_08834A84(s_card(E_BURIAL), 0, 0) & 8, 0);
    duel.players[0].n_hand = 0;
    in_grave(0, s_card(E_WARRIOR));
    k = duel.players[0].n_d;
    z = play(0, s_card(E_BURIAL));
    check("the cost", LP(0), 7200);
    check("the monster", where_is(0, s_card(E_WARRIOR)) >= 0 && where_is(0, s_card(E_WARRIOR)) < 5, 1);
    check("it has the card", duel_slot_e1854(0, z), where_is(0, s_card(E_WARRIOR)) << 8);
    check("the card stays", FIELD(0, z), s_card(E_BURIAL));
    check("the next action", duel.players[0].n_d, k - 1);
    duel_088D1438(0, z, 1, OLD);
    settle();
    check("destroyed with it", monsters(0), 0);
    end();

    begin("not when the monster leaves first, nor when the card only goes away");
    in_grave(0, s_card(E_WARRIOR));
    z = play(0, s_card(E_BURIAL));
    on_field(0, 4, s_card(E_BEAST));
    duel_088D1438(0, where_is(0, s_card(E_WARRIOR)), 1, OLD);
    settle();
    check("the card goes", FIELD(0, z), 0);
    check("the other monster", FIELD(0, 4), s_card(E_BEAST));
    end();

    begin("control as long as the monster has it");
    on_field(0, 0, OLD); on_field(1, 3, s_card(E_BEAST));
    choice = 16 + 3;
    z = play(0, s_card(E_STEAL));
    check("only those of the opponent", offered, 1 << (16 + 3));
    check("it comes over", where_is(1, s_card(E_BEAST)), -1);
    k = where_is(0, s_card(E_BEAST));
    check("to a Monster Zone", k >= 0 && k < 5, 1);
    check("the card is on it", duel_slot_e1854(0, z), k << 8);
    standby(0);
    check("not in the own Standby Phase", LP(1), 8000);
    standby(1);
    check("in the one of the opponent", LP(1), 9000);
    check("still", where_is(0, s_card(E_BEAST)), k);
    duel_088D1438(0, z, 1, OLD);
    settle();
    check("it goes back", where_is(1, s_card(E_BEAST)) >= 0, 1);
    check("not here", where_is(0, s_card(E_BEAST)), -1);
    end();

    begin("its monster attacks and inflicts damage");
    on_field(0, 2, s_card(E_WARRIOR)); on_field(0, 3, s_card(E_WARRIOR));
    choice = 2;
    play(0, s_card(E_FIGHTS));
    battle(0, 2, -1);
    check("life points", LP(0), 8400);
    battle(0, 3, -1);
    check("not for another monster", LP(0), 8400);
    end();

    begin("its monster destroys one");
    on_field(0, 2, s_card(E_WARRIOR)); on_field(1, 1, s_card(E_BEAST)); on_field(1, 2, s_card(E_WARRIOR));
    choice = 2;
    play(0, s_card(E_PLAIN));
    play(0, s_card(E_FIGHTS));
    battle(0, 2, 1);
    check("life points", LP(0), 8000 + 300 + 1000 + (LP(1) < 8000 ? 100 : 0));
    check("that one is banished", duel.players[1].n_grave, 0);
    k = LP(0);
    duel.players[0].field[2].flags = 0;
    choice = 2;
    play(0, s_card(E_PLAIN));
    battle(0, 2, 2);
    check("not one that does not fit", LP(0) - k < 1000, 1);
    check("which stays in the Graveyard", duel.players[1].n_grave, 1);
    end();

    begin("a condition and a cost");
    on_field(0, 2, s_card(E_WARRIOR));
    in_hand(0, OLD); in_hand(0, s_card(E_PRICE));
    check("too many life points", duel_08834A84(s_card(E_PRICE), 0, 1) & 8, 0);
    LP(0) = 3000;
    check("now", duel_08834A84(s_card(E_PRICE), 0, 1) & 8, 8);
    duel.players[0].n_hand = 0;
    in_hand(0, s_card(E_PRICE));
    check("nothing to discard", duel_08834A84(s_card(E_PRICE), 0, 0) & 8, 0);
    duel.players[0].n_hand = 0;
    in_hand(0, OLD);
    k = duel.players[0].n_d;
    choice = 2;
    z = play(0, s_card(E_PRICE));
    check("discarded", duel.players[0].n_grave, 1);
    check("drawn", duel.players[0].n_d, k - 1);
    check("it is on the monster", duel_slot_e1854(0, z), 2 << 8);
    end_phase(0);
    check("the End Phase", attack_of(0, 2), 800);
    end_phase(0);
    check("again", attack_of(0, 2), 600);
    end();

    begin("by hand, once in a turn, on its monster");
    on_field(0, 2, s_card(E_WARRIOR)); on_field(0, 3, s_card(E_WARRIOR));
    in_hand(0, OLD);
    LP(0) = 3000;
    choice = 2;
    z = play(0, s_card(E_PRICE));
    k = duel.players[0].n_hand;
    activate(0, z);
    check("back to the hand", duel.players[0].n_hand, k + 1);
    check("that one", FIELD(0, 2), 0);
    check("not the other", FIELD(0, 3), s_card(E_WARRIOR));
    check("the card", FIELD(0, z), 0);
    end();

    begin("what its monster was, after it has left, and back to the Deck");
    on_field(0, 2, s_card(E_WARRIOR));
    choice = 2;
    z = play(0, s_card(E_GOODBYE));
    k = duel.players[0].n_d;
    duel_088D1438(0, z, 1, OLD);
    settle();
    check("a Warrior", LP(0), 9300);
    check("the Deck", duel.players[0].n_d, k + 1);
    check("on top", duel.players[0].zone_d[0].id == s_card(E_GOODBYE) || duel.players[0].zone_d[k].id == s_card(E_GOODBYE), 1);
    end();
    begin("another one");
    on_field(0, 2, s_card(E_BEAST));
    choice = 2;
    z = play(0, s_card(E_GOODBYE));
    duel_088D1438(0, z, 1, OLD);
    settle();
    check("not a Warrior", LP(0), 8300);
    end();

    begin("one made before goes on any monster");
    on_field(0, 0, s_card(E_BEAST)); on_field(1, 1, OLD);
    choice = 16 + 1;
    z = play(0, s_card(E_PLAIN));
    check("these can have it", offered, 1 | 1 << 17);
    check("it stays", FIELD(0, z), s_card(E_PLAIN));
    end();

    begin("the monster is gone when it resolves");
    on_field(0, 2, s_card(E_WARRIOR));
    k = duel.players[0].n_d;
    LP(0) = 3000;
    in_hand(0, OLD);
    choice = 2;
    vanish = 2;
    z = play(0, s_card(E_PRICE));
    vanish = -1;
    check("the card goes", FIELD(0, z), 0);
    check("without its next action", duel.players[0].n_d, k);
    end();

    begin("two Equip Spells destroyed together");
    on_field(0, 2, s_card(E_WARRIOR)); on_field(0, 3, s_card(E_BREAKER));
    choice = 2;
    play(0, s_card(E_SWORD)); play(0, s_card(E_SWORD));
    check("both", attack_of(0, 2), 2400);
    activate(0, 3);
    check("both of them", LP(1), 7000);
    end();

    begin("back from the Graveyard by hand");
    in_grave(0, s_card(E_PHOENIX));
    check("nothing to pay with", from_pile(0xE), 0);
    in_grave(0, s_card(E_WARRIOR)); in_grave(0, s_card(E_WARRIOR));
    check("now", from_pile(0xE), 1);
    from_grave(s_card(E_PHOENIX));
    check("the hand", duel.players[0].n_hand, 1);
    check("the Graveyard", duel.players[0].n_grave, 0);
    end();

    begin("it destroys itself, the monster stays");
    on_field(0, 2, s_card(E_WARRIOR));
    choice = 2;
    z = play(0, s_card(E_FRAGILE));
    battle(0, 2, -1);
    check("gone", FIELD(0, z), 0);
    check("the monster", FIELD(0, 2), s_card(E_WARRIOR));
    end();

    begin("a condition about its monster");
    on_field(0, 2, s_card(E_WARRIOR));
    choice = 2;
    play(0, s_card(E_FRAGILE));
    k = duel.players[0].field[2].pos;
    standby(0);
    check("a Warrior turns", duel.players[0].field[2].pos != k, 1);
    end();
    begin("another monster does not");
    on_field(0, 2, s_card(E_BEAST));
    choice = 2;
    play(0, s_card(E_FRAGILE));
    k = duel.players[0].field[2].pos;
    standby(0);
    check("a Beast stays", duel.players[0].field[2].pos, k);
    end();

    begin("the computer equips the right monster");
    duel.turn_player = 1;
    on_field(1, 0, s_card(E_BEAST)); on_field(1, 3, s_card(E_WARRIOR)); on_field(0, 0, OLD);
    z = play(1, s_card(E_SWORD));
    check("ATK", attack_of(1, 3), 1700);
    check("not the other", attack_of(1, 0), 1000);
    end();
    begin("the computer takes a monster and gets one back");
    duel.turn_player = 1;
    on_field(0, 0, OLD); in_grave(1, s_card(E_WARRIOR));
    play(1, s_card(E_STEAL));
    check("taken", where_is(1, OLD) >= 0, 1);
    play(1, s_card(E_BURIAL));
    check("back", where_is(1, s_card(E_WARRIOR)) >= 0, 1);
    end();
}

/* ---- F511: battles. A file of their own (cards.js FILE 9) */
enum { B_DARK, B_LIGHT, B_HEIR, B_EXILE, B_LANCER, B_TOWER, B_HUNTER, B_MIRROR, B_HALF, B_PAYS, B_PANTHER, B_TOLL, B_SILENT, B_STONE, B_DECOY, B_OPEN, B_GUARD, B_BLADE, B_WALL };
/* p 0's monster `mine` in zone 2 attacks the opponent's `theirs` in zone 1, -1 for a direct attack. */
static void fight(int mine, int theirs)
{
    on_field(0, 2, s_card(mine));
    duel.players[0].field[2].flags = 0;                             /* it has not attacked yet */
    if (theirs >= 0) on_field(1, 1, s_card(theirs));
    battle(0, 2, theirs >= 0 ? 1 : -1);
}
static void their_fight(int theirs, int mine)
{
    duel.turn_player = 1;
    on_field(1, 1, s_card(theirs));
    duel.players[1].field[1].flags = 0;
    if (mine >= 0) on_field(0, 2, s_card(mine));
    battle(1, 1, mine >= 0 ? 2 : -1);
}
static int banished(int p, int id) { int i, n = 0; for (i = 0; i < (int)duel.players[p].n_f; i++) n += duel.players[p].zone_f[i].id == id; return n; }
static void battles(void)
{
    begin("after a battle: both are banished, the one that was destroyed too");
    fight(B_EXILE, B_LIGHT);
    check("it", banished(0, s_card(B_EXILE)), 1);
    check("the other", banished(1, s_card(B_LIGHT)), 1);
    check("damage", LP(0), 7500);
    end();
    begin("the same when it is attacked, against a monster that loses");
    their_fight(B_DARK, B_EXILE);
    check("it", banished(0, s_card(B_EXILE)), 1);
    check("the other", banished(1, s_card(B_DARK)), 1);
    end();
    begin("not after a direct attack");
    fight(B_EXILE, -1);
    check("it stays", FIELD(0, 2), s_card(B_EXILE));
    end();

    begin("before the damage: a monster in Defense is destroyed");
    on_field(1, 1, s_card(B_LIGHT));
    duel.players[1].field[1].pos = 1;
    on_field(0, 2, s_card(B_LANCER));
    battle(0, 2, 1);
    check("gone", FIELD(1, 1), 0);
    check("no damage", LP(0) + LP(1), 16000);
    end();
    begin("a face-down one too");
    on_field(1, 1, s_card(B_LIGHT));
    duel.players[1].field[1].pos = 1;
    duel.players[1].field[1].faceup = 0;
    on_field(0, 2, s_card(B_LANCER));
    battle(0, 2, 1);
    check("gone", FIELD(1, 1), 0);
    end();
    begin("not one in Attack Position, and not when it is attacked");
    fight(B_LANCER, B_LIGHT);
    check("the battle goes on", LP(0), 7500);
    check("it loses", FIELD(0, 2), 0);
    end();

    begin("more ATK only while the damage is calculated, against a stronger monster");
    on_field(0, 10, s_card(B_TOWER));
    on_field(0, 2, s_card(B_EXILE)); on_field(1, 1, s_card(B_LIGHT));
    check("before", attack_of(0, 2), 1000);
    battle(0, 2, 1);
    check("damage", LP(1), 7500);
    end();
    begin("not against a weaker one, nor when it is attacked");
    on_field(0, 10, s_card(B_TOWER));
    fight(B_LANCER, B_DARK);
    check("both are destroyed", FIELD(0, 2) == 0 && FIELD(1, 1) == 0, 1);
    check("no damage", LP(1), 8000);
    their_fight(B_LIGHT, B_LANCER);
    check("damage", LP(0), 7500);
    end();

    begin("against some monsters");
    fight(B_HUNTER, B_DARK);
    check("damage", LP(1), 7500);
    check("after it", attack_of(0, 2), 1000);
    duel.players[0].field[2].flags = 0;
    battle(0, 2, -1);
    check("a direct attack", LP(1), 7500 - 1700);
    end();
    begin("not against others; their attack");
    on_field(0, 2, s_card(B_HUNTER));
    duel.players[0].field[2].pos = 1;
    duel.turn_player = 1;
    on_field(1, 1, s_card(B_LIGHT));
    battle(1, 1, 2);
    check("it had 1300 DEF, not 1500", FIELD(0, 2), 0);
    end();
    begin("more DEF when it is attacked, but not by a dark one");
    on_field(0, 2, s_card(B_HUNTER));
    duel.players[0].field[2].pos = 1;
    duel.turn_player = 1;
    on_field(1, 1, s_card(B_HEIR));
    battle(1, 1, 2);
    check("300 less for the attacker", LP(1), 7700);
    on_field(1, 1, s_card(B_DARK));
    duel.players[1].field[1].flags = 0;
    battle(1, 1, 2);
    check("nothing", LP(1), 7700);
    end();

    begin("the opponent takes the damage");
    fight(B_MIRROR, B_LIGHT);
    check("not the player", LP(0), 8000);
    check("the opponent", LP(1), 7500);
    end();
    begin("the damage is halved");
    fight(B_HALF, -1);
    check("direct", LP(1), 7000);
    fight(B_HALF, B_DARK);
    check("against a monster", LP(1), 6500);
    end();

    begin("an attack costs life points");
    fight(B_PAYS, -1);
    check("paid", LP(0), 7300);
    check("damage", LP(1), 7000);
    LP(0) = 700;
    duel.players[0].field[2].flags = 0;
    check("not with the last ones", duel_can_attack(0, 2, 1), 0);
    LP(0) = 800;
    check("with more", duel_can_attack(0, 2, 1) != 0, 1);
    end();
    begin("or a monster");
    on_field(0, 2, s_card(B_PANTHER));
    check("there is none", duel_can_attack(0, 2, 1), 0);
    on_field(0, 4, OLD);
    check("now", duel_can_attack(0, 2, 1) != 0, 1);
    battle(0, 2, -1);
    check("Tributed", FIELD(0, 4), 0);
    check("damage", LP(1), 7000);
    end();
    begin("for every monster, of both players");
    on_field(0, 6, s_card(B_TOLL));
    fight(B_PAYS, -1);
    check("both costs", LP(0), 8000 - 1200);
    memset(&duel.players[0].field[2], 0, sizeof duel.players[0].field[2]);
    their_fight(B_DARK, -1);
    check("the opponent", LP(1), 7000 - 500);
    end();

    begin("the effect of a monster it destroys is negated");
    fight(B_HALF, B_HEIR);
    check("otherwise it happens", LP(1), 8000 - 500 + 5000);
    end();
    begin("by this one");
    fight(B_SILENT, B_HEIR);
    check("destroyed", duel.players[1].n_grave, 1);
    check("nothing gained", LP(1), 7000);
    end();
    begin("not destroyed by strong monsters");
    fight(B_STONE, B_HALF);
    check("it stays", FIELD(0, 2), s_card(B_STONE));
    fight(B_STONE, B_LIGHT);
    check("a weak one destroys it", FIELD(0, 2), 0);
    end();

    begin("a Trap gives the attack another target");
    on_field(0, 1, s_card(B_STONE)); on_field(0, 3, s_card(B_HALF));
    set_trap(6, s_card(B_DECOY));
    choice = 3;
    duel.turn_player = 1;
    on_field(1, 1, s_card(B_LIGHT));
    battle(1, 1, 1);
    check("not the attacked one", offered >> 1 & 1, 0);
    check("nor one of the opponent", offered >> 16, 0);
    check("the first one stays", FIELD(0, 1), s_card(B_STONE));
    check("the attacker lost", FIELD(1, 1), 0);
    end();
    begin("a Trap makes the attack a direct one");
    on_field(0, 1, s_card(B_DARK));
    set_trap(6, s_card(B_OPEN));
    duel.turn_player = 1;
    on_field(1, 1, s_card(B_LIGHT));
    battle(1, 1, 1);
    check("the monster stays", FIELD(0, 1), s_card(B_DARK));
    check("damage", LP(0), 6500);
    end();
    begin("a monster takes the attack on itself");
    on_field(0, 1, s_card(B_DARK)); on_field(0, 3, s_card(B_GUARD));
    answer = 1;
    duel.turn_player = 1;
    on_field(1, 1, s_card(B_LIGHT));
    battle(1, 1, 1);
    check("the monster stays", FIELD(0, 1), s_card(B_DARK));
    check("this one does not", FIELD(0, 3), 0);
    end();

    begin("an Equip Spell and the battles of its monster");
    on_field(0, 2, s_card(B_DARK)); on_field(1, 1, s_card(B_DARK));
    choice = 2;
    play(0, s_card(B_BLADE));
    battle(0, 2, 1);
    check("300 more, twice the damage", LP(1), 7400);
    check("after it", LP(0), 8100);
    end();
    begin("the monster that attacked it goes back to the hand");
    their_fight(B_LIGHT, B_WALL);
    check("the hand", duel.players[1].n_hand, 1);
    check("it is gone", FIELD(1, 1), 0);
    end();
    begin("not one that it attacks");
    on_field(1, 1, s_card(B_LIGHT));
    duel.players[1].field[1].pos = 1;
    on_field(0, 2, s_card(B_WALL));
    battle(0, 2, 1);
    check("it stays", FIELD(1, 1), s_card(B_LIGHT));
    end();
}

void duel_088AFD5C(unsigned short kind, unsigned int ev);
/* ---- F512: answers. A file of their own (cards.js FILE a) */
enum { R_DARK, R_LIGHT, R_JUDGE, R_SHY, R_SHIELD, R_HERALD, R_AVENGE, R_BOOK, R_STOP, R_GREED, R_PIT, R_MINE, R_NOTRAPS, R_NOSPELLS, R_AIM, R_BURN, R_GRUDGE, R_SAP, R_FREE, R_DRAW, R_BLAST, R_CHEER, R_WIND,
       R_WAVE, R_HEAL, R_TOMB, R_LOST, R_EXILE, R_BOTH };
/* a Set card of p, from an earlier turn; the person answers with it */
static void set_by(int p, int z, int k) { on_field(p, z, s_card(k)); duel.players[p].field[z].faceup = 0; if (p == 0) respond = z; }
static int in_turn_of(int p) { duel.turn_player = p; return p; }
static void begin_answers(const char *name) { begin(name); choice = -1; }
static void answers(void)
{
    int z;

    begin_answers("a monster negates a Spell of the opponent, as often as it wants");
    on_field(0, 1, s_card(R_JUDGE));
    in_turn_of(1);
    respond = 1;
    z = play(1, s_card(R_BURN));
    check("answered", responded, 1);
    check("no damage", LP(0), 8000);
    check("the Spell is gone", FIELD(1, z), 0);
    respond = 1;
    play(1, s_card(R_BURN));
    check("again", responded, 2);
    check("no damage", LP(0), 8000);
    check("it stays", FIELD(0, 1), s_card(R_JUDGE));
    end();
    begin_answers("not a Trap, and not one of its player");
    on_field(0, 1, s_card(R_JUDGE));
    respond = 1;
    play(0, s_card(R_BURN));
    check("the own one", LP(1), 7500);
    in_turn_of(1);
    respond = 1;
    play(1, s_card(R_FREE));
    check("a Trap", LP(0), 7500);
    check("never answered", responded, 0);
    end();
    begin_answers("the computer negates too");
    on_field(1, 1, s_card(R_JUDGE));
    play(0, s_card(R_BURN));
    check("no damage", LP(1), 8000);
    end();
    begin_answers("the computer does not negate its own");
    on_field(1, 1, s_card(R_JUDGE));
    in_turn_of(1);
    play(1, s_card(R_BURN));
    check("damage", LP(0), 7500);
    end();

    begin_answers("a monster that has used its other effect by hand still answers");
    on_field(0, 1, s_card(R_BOTH));
    activate(0, 1);
    check("the other effect", LP(0), 8150);
    in_turn_of(1);
    respond = 1;
    play(1, s_card(R_BURN));
    check("answered", responded, 1);
    check("no damage", LP(0), 8150);
    end();

    begin_answers("only what targets this card");
    on_field(0, 1, s_card(R_SHY)); on_field(0, 2, s_card(R_DARK));
    in_turn_of(1);
    respond = 1;
    play(1, s_card(R_BURN));
    check("not what has no target", LP(0), 7500);
    check("not answered", responded, 0);
    memset(&duel.players[0].field[2], 0, sizeof duel.players[0].field[2]);
    respond = 1;
    play(1, s_card(R_AIM));
    check("answered", responded, 1);
    check("it stays", FIELD(0, 1), s_card(R_SHY));
    check("the cost", LP(0), 7000);
    end();
    begin_answers("the computer: not what targets another card");
    on_field(1, 1, s_card(R_SHY)); on_field(1, 2, s_card(R_LIGHT));
    choice = 16 + 2;
    play(0, s_card(R_AIM));
    check("the other one", FIELD(1, 2), 0);
    check("no cost", LP(1), 8000);
    choice = 16 + 1;
    play(0, s_card(R_AIM));
    check("this card", FIELD(1, 1), s_card(R_SHY));
    end();
    begin_answers("a Counter Trap: what targets a Dragon of yours");
    set_by(0, 6, R_SHIELD);
    on_field(0, 2, s_card(R_DARK));
    in_turn_of(1);
    play(1, s_card(R_AIM));
    check("answered", responded, 1);
    check("it stays", FIELD(0, 2), s_card(R_DARK));
    end();
    begin_answers("not one of another type");
    set_by(0, 6, R_SHIELD);
    on_field(0, 2, s_card(R_LIGHT));
    in_turn_of(1);
    play(1, s_card(R_AIM));
    check("not answered", responded, 0);
    check("destroyed", FIELD(0, 2), 0);
    end();
    begin_answers("from the hand, and it is discarded");
    in_hand(0, s_card(R_HERALD));
    in_turn_of(1);
    respond = 0xB;
    play(1, s_card(R_BURN));
    check("answered", responded, 1);
    check("no damage", LP(0), 8000);
    check("the Graveyard", duel.players[0].n_grave, 1);
    end();
    begin_answers("a Trap for the own activations");
    set_by(0, 6, R_CHEER);
    play(0, s_card(R_BURN));
    check("answered", LP(0), 8250);
    check("both happen", LP(1), 7500);
    end();

    begin_answers("a Trap when a monster is destroyed by battle: another one comes");
    duel.players[0].zone_d[3] = give(0, s_card(R_DARK));
    set_by(0, 6, R_AVENGE);
    in_turn_of(1);
    on_field(1, 1, s_card(R_LIGHT)); on_field(0, 2, s_card(R_DARK));
    battle(1, 1, 2);
    check("answered", responded, 1);
    check("it is there", monsters(0), 1);
    check("the Trap is gone", FIELD(0, 6), 0);
    end();
    begin_answers("not when an effect destroys it, nor a monster of the opponent");
    duel.players[0].zone_d[3] = give(0, s_card(R_DARK));
    set_by(0, 6, R_AVENGE);
    in_turn_of(1);
    on_field(0, 2, s_card(R_DARK));
    play(1, s_card(R_AIM));
    in_turn_of(0);
    on_field(1, 1, s_card(R_DARK)); on_field(0, 2, s_card(R_LIGHT));
    battle(0, 2, 1);
    check("not answered", responded, 0);
    check("it is still Set", FIELD(0, 6), s_card(R_AVENGE));
    end();
    begin_answers("the computer has one");
    set_by(1, 6, R_GRUDGE);
    on_field(1, 1, s_card(R_DARK));
    play(0, s_card(R_AIM));
    check("damage", LP(0), 7400);
    check("it is gone", FIELD(1, 6), 0);
    end();

    begin_answers("a Quick-Play Spell when its player takes damage");
    set_by(0, 6, R_BOOK);
    in_turn_of(1);
    play(1, s_card(R_BURN));
    check("damage by an effect", LP(0), 7900);
    set_by(0, 7, R_BOOK);
    on_field(1, 1, s_card(R_DARK));
    battle(1, 1, -1);
    check("and in battle", LP(0), 7300);
    end();
    begin_answers("the moment is put beside the one of the game");
    set_by(0, 6, R_BOOK);
    respond = -1;
    duel_088AFD5C(0x10, 0);
    host_window(HOST_MOMENT_PLAYER, 3);
    check("two of them", duel_chain.n_kinds, 2);
    check("the one of the game first", duel_chain.kinds[0], 0x10);
    end();
    begin_answers("not when the other one does");
    set_by(0, 6, R_BOOK);
    play(0, s_card(R_BURN));
    check("not answered", responded, 0);
    end();
    begin_answers("a Quick-Play Spell answers an attack");
    set_by(0, 6, R_STOP);
    in_turn_of(1);
    on_field(1, 1, s_card(R_DARK));
    battle(1, 1, -1);
    check("no damage", LP(0), 8000);
    end();

    begin_answers("when the opponent draws by an effect");
    set_by(0, 6, R_GREED);
    in_turn_of(1);
    play(1, s_card(R_DRAW));
    check("damage", LP(1), 7700);
    end();
    begin_answers("not the own draw");
    set_by(0, 6, R_GREED);
    play(0, s_card(R_DRAW));
    check("not answered", responded, 0);
    end();
    begin_answers("when a player gains life points");
    set_by(0, 6, R_SAP);
    in_turn_of(1);
    play(1, s_card(R_HEAL));
    check("damage", LP(1), 8000 + 100 - 200);
    end();
    begin_answers("when a monster returns to the hand");
    set_by(0, 6, R_WAVE);
    on_field(0, 1, s_card(R_DARK));
    in_turn_of(1);
    play(1, s_card(R_WIND));
    check("damage", LP(1), 7200);
    end();
    begin_answers("when a monster goes to the Graveyard, and when a card is banished");
    set_by(0, 6, R_TOMB);
    on_field(1, 1, s_card(R_DARK));
    play(0, s_card(R_AIM));
    check("a monster", LP(1), 8000 - 700);
    set_by(0, 7, R_LOST);
    on_field(1, 1, s_card(R_DARK));
    play(0, s_card(R_EXILE));
    check("a banished one", LP(1), 8000 - 700 - 900);
    end();

    begin_answers("a Trap for the Summons of both players");
    set_by(0, 6, R_PIT);
    summon(0, 1, s_card(R_DARK));
    check("the own monster", FIELD(0, 1), 0);
    set_by(0, 6, R_PIT);
    in_turn_of(1);
    summon(1, 1, s_card(R_DARK));
    check("the opponent's", FIELD(1, 1), 0);
    end();
    begin_answers("the computer does not use it on itself");
    set_by(1, 6, R_PIT);
    in_turn_of(1);
    summon(1, 1, s_card(R_DARK));
    check("it stays", FIELD(1, 1), s_card(R_DARK));
    in_turn_of(0);
    summon(0, 1, s_card(R_DARK));
    check("the person's does not", FIELD(0, 1), 0);
    end();

    begin_answers("a Set card that is destroyed");
    set_by(0, 6, R_MINE);
    respond = -1;
    in_turn_of(1);
    play(1, s_card(R_BLAST));
    check("gone", FIELD(0, 6), 0);
    check("damage", LP(1), 7000);
    end();
    begin_answers("not when it was face-up");
    on_field(0, 6, s_card(R_MINE));
    in_turn_of(1);
    play(1, s_card(R_BLAST));
    check("gone", FIELD(0, 6), 0);
    check("nothing", LP(1), 8000);
    end();

    begin_answers("no Traps, but Spells");
    on_field(0, 1, s_card(R_NOTRAPS));
    set_by(0, 6, R_FREE);
    check("the Trap", duel_0886AF00(0, 6, s_card(R_FREE)), 0);
    set_by(0, 7, R_BURN);
    check("a Set Spell", duel_0886AF00(0, 7, s_card(R_BURN)) != 0, 1);
    respond = -1;
    play(0, s_card(R_BURN));
    check("the Spell", LP(1), 7500);
    end();
    begin_answers("no Spells, but Traps");
    on_field(0, 1, s_card(R_NOSPELLS));
    set_by(0, 6, R_FREE);
    set_by(0, 7, R_BURN);
    check("the Trap", duel_0886AF00(0, 6, s_card(R_FREE)) != 0, 1);
    check("the Spell", duel_0886AF00(0, 7, s_card(R_BURN)), 0);
    end();
}

/* ---- F528: phases, durations and what a card needs to stay. A file of their own (cards.js FILE b) */
enum { P_DARK, P_LIGHT, P_SWITCH, P_NIGHT, P_GHOST, P_ASH, P_ARCHER, P_CASTLE, P_SOLE, P_LAND, P_LONG, P_CHAIN, P_RENT, P_SHOW, P_PEEK, P_NODARK, P_ONLYDARK, P_NOSEARCH, P_NOBANISH, P_SEARCH, P_BANISH, P_REVIVE,
       P_RITE, P_BUY, P_RIFT, P_ECHO, P_HUSH };
int host_forbidden(unsigned int p, int what);
int duel_0883E63C(unsigned int p);
int duel_0883F3A0(void);
int duel_slot_efacc(unsigned int p, int z);
int duel_grave_card_usable(unsigned int p, unsigned int q, int i);
unsigned int duel_08827DA4(unsigned int p, int uid, int mode, int tribute);     /* the Normal Summons a card of the hand can have */
int duel_088DFE24(int p, unsigned int q);
extern int duel_w_08919638, duel_w_08919640;
/* The Battle Phase of p ends: the first steps of the game for it, those for its own cards come later. */
static void battle_phase_ends(int p)
{
    int n;

    duel.turn_player = p;
    duel.phase = 3;
    duel_w_08919610 = 0;
    for (n = 0; n < 100 && duel_w_08919610 < 4; n++) {
        duel_0883E63C(p);
        settle();
    }
    check("it ends", duel_w_08919610 >= 4, 1);
}
static void draw_phase(int p)
{
    int n;

    duel.turn_player = p;
    duel.phase = 0;
    duel_w_08919600 = 0;
    for (n = 0; n < 200 && duel_w_08919600 < 7; n++) {
        duel_w_08919638 = 1;                       /* the person draws as soon as the game asks for it */
        duel_w_08919640 = 0xC;
        duel_0883F3A0();
        settle();
    }
    check("the Draw Phase goes on", duel_w_08919600 >= 7, 1);
}
extern int duel_w_089195D8;
/* n turns later; the limit of turns, after which the one with fewer points has lost, goes on with it */
static void later(int n) { duel.turn += n; duel_w_089195D8 = duel.turn; }
static void phases(void)
{
    int n;

    begin("at the end of a Battle Phase in which it attacked it changes places with a monster of the Deck");
    duel.players[0].zone_d[3] = give(0, s_card(P_LIGHT));
    on_field(0, 2, s_card(P_SWITCH));
    battle(0, 2, -1);
    check("not before", FIELD(0, 2), s_card(P_SWITCH));
    battle_phase_ends(0);
    check("one monster", monsters(0), 1);
    check("the other one", where_is(0, s_card(P_LIGHT)) >= 0, 1);
    check("the Deck has it", duel.players[0].n_d, 10);
    end();
    begin("not when it did not attack");
    duel.players[0].zone_d[3] = give(0, s_card(P_LIGHT));
    on_field(0, 2, s_card(P_SWITCH));
    battle_phase_ends(0);
    check("it stays", FIELD(0, 2), s_card(P_SWITCH));
    end();
    begin("the end of the opponent's Battle Phase, once in each turn");
    on_field(0, 2, s_card(P_NIGHT));
    battle_phase_ends(0);
    check("not the own one", LP(0), 8000);
    later(1);
    battle_phase_ends(1);
    check("300 points", LP(0), 8300);
    battle_phase_ends(1);
    check("not twice", LP(0), 8300);
    end();

    begin("in the Standby Phase from the Graveyard");
    in_grave(0, s_card(P_GHOST));
    battle_phase_ends(0);
    end_phase(0);
    check("not in another phase", monsters(0), 0);
    standby(1);
    check("not in the other turn", monsters(0), 0);
    later(1);
    standby(0);
    check("it is back", monsters(0), 1);
    check("the Graveyard", duel.players[0].n_grave, 0);
    later(1);
    standby(0);
    check("on the field nothing happens", monsters(0), 1);
    end();
    begin("in the Standby Phase while it is banished");
    in_exile(0, s_card(P_RIFT));
    in_grave(0, s_card(P_RIFT));
    end_phase(0);
    standby(1);
    check("not in another phase or turn", monsters(0), 0);
    later(1);
    standby(0);
    check("it is back", monsters(0), 1);
    check("no longer banished", duel.players[0].n_f, 0);
    check("the one in the Graveyard stays", duel.players[0].n_grave, 1);
    later(1);
    standby(0);
    check("on the field nothing happens", monsters(0), 1);
    end();
    begin("a banished Spell, for each copy, and one of the Graveyard is not banished");
    in_exile(0, s_card(P_ECHO)); in_exile(0, s_card(P_ECHO)); in_exile(0, s_card(P_GHOST));
    in_grave(0, s_card(P_ECHO));
    standby(0);
    check("two of them", LP(1), 7600);
    check("who waits in the Graveyard does not come back from here", monsters(0), 0);
    later(1);
    standby(1);
    check("the other turn too", LP(1), 7200);
    end();
    begin("from there it can take the Normal Summon of the opponent");
    in_exile(0, s_card(P_HUSH));
    standby(0);
    check("the opponent cannot", host_forbidden(1, HOST_FORBID_NORMAL_SUMMON) != 0, 1);
    check("its player can", host_forbidden(0, HOST_FORBID_NORMAL_SUMMON), 0);
    later(1);
    check("not in his turn either", host_forbidden(1, HOST_FORBID_NORMAL_SUMMON) != 0, 1);
    end();
    begin("in the End Phase from the Graveyard, for each copy, not on the field");
    in_grave(0, s_card(P_ASH)); in_grave(0, s_card(P_ASH));
    on_field(0, 6, s_card(P_ASH));
    standby(0);
    check("not in the Standby Phase", LP(1), 8000);
    end_phase(0);
    check("two of them", LP(1), 7600);
    later(1);
    end_phase(1);
    check("every turn", LP(1), 7200);
    end();

    begin("a card of the Graveyard instead of the draw");
    in_grave(0, s_card(P_LIGHT));
    on_field(0, 2, s_card(P_ARCHER));
    answer = 1;
    draw_phase(0);
    check("asked", asked != 0, 1);
    check("the hand", duel.players[0].n_hand, 1);
    check("that card", duel.players[0].hand[0].id, s_card(P_LIGHT));
    check("the Deck", duel.players[0].n_d, 10);
    end();
    begin("or the draw");
    in_grave(0, s_card(P_LIGHT));
    on_field(0, 2, s_card(P_ARCHER));
    answer = 0;
    draw_phase(0);
    check("the Deck", duel.players[0].n_d, 9);
    check("the Graveyard", duel.players[0].n_grave, 1);
    end();
    begin("only once, and in the next turn the game asks again");
    in_grave(0, s_card(P_LIGHT)); in_grave(0, s_card(P_LIGHT));
    on_field(0, 1, s_card(P_ARCHER)); on_field(0, 2, s_card(P_ARCHER));
    answer = 1;
    draw_phase(0);
    check("one card", duel.players[0].n_hand, 1);
    later(2);
    draw_phase(0);
    check("another one", duel.players[0].n_hand, 2);
    check("the Deck", duel.players[0].n_d, 10);
    end();

    begin("it needs a Field Spell");
    on_field(1, 10, s_card(P_LAND));
    on_field(0, 2, s_card(P_CASTLE));
    play(0, s_card(P_LONG));
    check("it stays", FIELD(0, 2), s_card(P_CASTLE));
    calm();
    check("still", FIELD(0, 2), s_card(P_CASTLE));
    memset(&duel.players[1].field[10], 0, sizeof duel.players[1].field[10]);
    calm();
    check("destroyed", FIELD(0, 2), 0);
    check("the Graveyard", duel.players[0].n_grave, 2);
    end();
    begin("a face-down one stays");
    on_field(0, 2, s_card(P_CASTLE));
    duel.players[0].field[2].faceup = 0;
    calm();
    check("it stays", FIELD(0, 2), s_card(P_CASTLE));
    end();
    begin("the only one on the field: the second one goes");
    summon(0, 1, s_card(P_SOLE));
    calm();
    check("alone", FIELD(0, 1), s_card(P_SOLE));
    summon(1, 3, s_card(P_SOLE));
    calm();
    check("the first one stays", FIELD(0, 1), s_card(P_SOLE));
    check("the second one", FIELD(1, 3), 0);
    end();

    begin("until the end of the next turn");
    on_field(0, 2, s_card(P_DARK));
    play(0, s_card(P_LONG));
    check("now", attack_of(0, 2), 1500);
    duel_effects_tick();
    check("the next turn", attack_of(0, 2), 1500);
    their_fight(P_LIGHT, P_DARK);
    check("the rule too", FIELD(0, 2), s_card(P_DARK));
    check("both had 1500", FIELD(1, 1), 0);
    duel_effects_tick();
    check("no more", attack_of(0, 2), 1000);
    their_fight(P_LIGHT, P_DARK);
    check("nor the rule", FIELD(0, 2), 0);
    end();
    begin("a rule for as long as the monster stays");
    on_field(1, 1, s_card(P_DARK));
    play(0, s_card(P_CHAIN));
    for (n = 0; n < 20; n++) duel_effects_tick();
    check("still", duel_can_attack(1, 1, 1), 0);
    on_field(1, 2, s_card(P_DARK));
    check("not a new one", duel_can_attack(1, 2, 1) != 0, 1);
    end();

    begin("pay to keep it");
    on_field(0, 2, s_card(P_RENT));
    answer = 1;
    standby(0);
    check("paid", LP(0), 7500);
    check("it stays", FIELD(0, 2), s_card(P_RENT));
    LP(0) = 500;
    later(2);
    standby(0);
    check("not with the last points", LP(0), 500);
    check("destroyed", FIELD(0, 2), 0);
    end();
    begin("the computer has one");
    on_field(1, 2, s_card(P_RENT));
    standby(1);
    check("one of the two", (LP(1) == 7500) + (FIELD(1, 2) == 0), 1);
    end();
    begin("pay, and if you do");
    LP(0) = 1000;
    play(0, s_card(P_BUY));
    check("not enough", LP(0), 1000);
    check("no card", duel.players[0].n_hand, 0);
    LP(0) = 1001;
    play(0, s_card(P_BUY));
    check("paid", LP(0), 1);
    check("a card", duel.players[0].n_hand, 1);
    end();

    begin("cards of the hand are shown to pay");
    in_hand(0, s_card(P_LIGHT)); in_hand(0, s_card(P_DARK));
    set_by(0, 6, P_SHOW);
    respond = -1;
    check("one is not enough", duel_0886AF00(0, 6, s_card(P_SHOW)), 0);
    in_hand(0, s_card(P_LIGHT));
    check("two are", duel_0886AF00(0, 6, s_card(P_SHOW)) != 0, 1);
    end();
    begin("they stay there");
    in_hand(0, s_card(P_LIGHT)); in_hand(0, s_card(P_LIGHT));
    choice_hand = 0;
    play(0, s_card(P_SHOW));
    check("damage", LP(1), 7900);
    check("the hand", duel.players[0].n_hand, 2);
    end();
    begin("a random card of the opponent is shown");
    in_hand(1, s_card(P_DARK));
    play(0, s_card(P_PEEK));
    check("a monster", LP(1), 7100);
    check("it stays", duel.players[1].n_hand, 1);
    end();
    begin("another one");
    in_hand(1, s_card(P_LONG));
    play(0, s_card(P_PEEK));
    check("nothing", LP(1), 8000);
    end();

    begin("no Special Summon of some monsters");
    on_field(1, 1, s_card(P_NODARK));
    in_grave(0, s_card(P_DARK)); in_grave(0, s_card(P_LIGHT));
    check("a dark one of the Graveyard", duel_grave_card_usable(0, 0, 0), 0);
    check("a light one of the Graveyard", duel_grave_card_usable(0, 0, 1) != 0, 1);
    check("a dark one", duel_card_dfac8(0, s_card(P_DARK), 0), 0);
    check("a light one", duel_card_dfac8(0, s_card(P_LIGHT), 0) != 0, 1);
    play(0, s_card(P_REVIVE));
    check("the light one comes", where_is(0, s_card(P_LIGHT)) >= 0, 1);
    n = in_hand(0, s_card(P_DARK));
    check("a Normal Summon", duel_08827DA4(0, n, 1, 0) != 0, 1);
    end();
    begin("only some monsters");
    on_field(1, 1, s_card(P_ONLYDARK));
    n = in_hand(0, s_card(P_LIGHT));
    check("not a light one", duel_08827DA4(0, n, 1, 0), 0);
    n = in_hand(0, s_card(P_DARK));
    check("a dark one", duel_08827DA4(0, n, 1, 0) != 0, 1);
    check("nor another Summon", duel_card_dfac8(0, s_card(P_LIGHT), 0), 0);
    check("a dark one", duel_card_dfac8(0, s_card(P_DARK), 0) != 0, 1);
    end();
    begin("no cards from the Deck to the hand but those that are drawn");
    duel.players[0].zone_d[3] = give(0, s_card(P_LIGHT));
    n = on_field(1, 1, s_card(P_NOSEARCH));
    set_by(0, 6, P_SEARCH);
    respond = -1;
    check("not offered", duel_0886AF00(0, 6, s_card(P_SEARCH)), 0);
    play(0, s_card(P_SEARCH));
    check("the hand", duel.players[0].n_hand, 0);
    duel_088C5510(0, 1, 0);
    settle();
    check("a draw", duel.players[0].n_hand, 1);
    memset(&duel.players[1].field[1], 0, sizeof duel.players[1].field[1]);
    play(0, s_card(P_SEARCH));
    check("without it", duel.players[0].n_hand, 2);
    end();
    begin("no card is banished by the opponent");
    on_field(1, 1, s_card(P_NOBANISH)); on_field(1, 2, s_card(P_DARK));
    in_grave(0, s_card(P_DARK));
    play(0, s_card(P_BANISH));
    check("it stays", FIELD(1, 2), s_card(P_DARK));
    check("not from the Graveyard", duel_088DFE24(0, 0), 0);
    set_by(0, 6, P_RITE);
    respond = -1;
    check("nor to pay", duel_0886AF00(0, 6, s_card(P_RITE)), 0);
    check("the other player can", duel_088DFE24(1, 0) != 0, 1);
    check("nor by the cards of the game, when nobody can", duel_slot_efacc(1, 2), 1);
    on_field(0, 1, s_card(P_NOBANISH));
    check("nobody", duel_slot_efacc(1, 2), 0);
    memset(&duel.players[0].field[1], 0, sizeof duel.players[0].field[1]);
    memset(&duel.players[1].field[1], 0, sizeof duel.players[1].field[1]);
    play(0, s_card(P_BANISH));
    check("without it", FIELD(1, 2), 0);
    end();
}

/* ---- F533: Normal Summons with other Tributes, and the cards used for a Summon. A file of their own (cards.js FILE c) */
enum { N_DARK, N_LIGHT, N_LION, N_FREE, N_GOD, N_BIRD, N_TOTEM, N_DRAGON, N_ONLY, N_FROG, N_SIGNAL, N_CRADLE, N_TANK, N_KNIGHT };
int duel_summon_run(void);
int host_more_summons(unsigned int p);
/* What the menu of a card in the hand offers: 1 a Normal Summon, 2 to Set it. */
static int offers(int p, int uid) { int r = duel_08827DA4(p, uid, 1, 0); return (r >> 4 & 1) | (r >> 6 & 1) << 1; }
/* The Summon of the game from the menu to the field; set: face-down. 1 when it was not called off. */
static int normal(int p, int uid, int set)
{
    int n;

    memset(&duel_summon, 0, sizeof duel_summon);
    duel_summon.player = p;
    duel_summon.uid = uid;
    duel_summon.id = duel.list[uid].id;
    duel_summon.kind = set;
    asked = 0;
    for (n = 0; n < 200 && !duel_summon_run(); n++) settle();
    settle();
    check("the Summon ends", n < 200, 1);
    return zone_of(p, uid) >= 0;
}
static void tributes(void)
{
    int n, m;

    begin("one Tribute instead of two, but of a type");
    n = in_hand(0, s_card(N_LION));
    on_field(0, 1, s_card(N_LIGHT));
    check("not with this one", offers(0, n), 0);
    on_field(0, 3, s_card(N_DARK));
    check("with this one", offers(0, n), 3);
    answer = 1;
    choice = 3;
    check("it is there", normal(0, n, 0), 1);
    check("the other one stays", FIELD(0, 1), s_card(N_LIGHT));
    check("one in the Graveyard", duel.players[0].n_grave, 1);
    check("that one", duel.players[0].grave[0].id, s_card(N_DARK));
    end();
    begin("or the usual two: the game asks which way");
    n = in_hand(0, s_card(N_LION));
    on_field(0, 1, s_card(N_LIGHT)); on_field(0, 3, s_card(N_DARK));
    stop_at = 1;                                   /* no to the first question */
    choice = -1;
    check("it is there", normal(0, n, 0), 1);
    check("asked", asked, 2);
    check("both are gone", duel.players[0].n_grave, 2);
    end();
    begin("no way at all: it is called off");
    n = in_hand(0, s_card(N_LION));
    on_field(0, 1, s_card(N_LIGHT)); on_field(0, 3, s_card(N_DARK));
    answer = 0;
    check("it is not there", normal(0, n, 0), 0);
    check("asked for both", asked, 2);
    check("nothing was Tributed", duel.players[0].n_grave, 0);
    end();

    begin("without Tributes, when there is no monster; and it knows");
    n = in_hand(0, s_card(N_FREE));
    check("offered", offers(0, n), 3);
    check("it is there", normal(0, n, 0), 1);
    check("no question", asked, 0);
    check("none was used", LP(0), 8100);
    end();
    begin("else with Tributes");
    n = in_hand(0, s_card(N_FREE));
    on_field(0, 1, s_card(N_LIGHT));
    check("one is not enough", offers(0, n), 0);
    on_field(0, 2, s_card(N_LIGHT));
    choice = -1;
    answer = 1;                                    /* the question of the game about its Tributes */
    check("it is there", normal(0, n, 0), 1);
    check("two were used", LP(0), 8000);
    end();
    begin("with three Tributes and no other way; it gets their ATK");
    n = in_hand(0, s_card(N_GOD));
    on_field(0, 0, s_card(N_LIGHT)); on_field(0, 1, s_card(N_DARK));
    check("two are not enough", offers(0, n), 0);
    on_field(0, 2, s_card(N_DARK));
    check("three are", offers(0, n), 3);
    choice = -1;
    check("it is there", normal(0, n, 0), 1);
    check("three in the Graveyard", duel.players[0].n_grave, 3);
    check("its ATK", attack_of(0, zone_of(0, n)), 3500);
    end();
    begin("the computer does it too");
    n = in_hand(1, s_card(N_LION));
    on_field(1, 1, s_card(N_LIGHT)); on_field(1, 3, s_card(N_DARK));
    duel.turn_player = 1;
    check("it is there", normal(1, n, 0), 1);
    check("the fewest", duel.players[1].n_grave, 1);
    check("the right one", duel.players[1].grave[0].id, s_card(N_DARK));
    end();
    begin("not to Set it");
    n = in_hand(0, s_card(N_KNIGHT));
    on_field(0, 1, s_card(N_LIGHT));
    check("only the Summon", offers(0, n), 1);
    on_field(0, 2, s_card(N_LIGHT));
    check("with two both", offers(0, n), 3);
    end();

    begin("another card makes it one Tribute less for dark monsters");
    n = in_hand(0, s_card(N_DRAGON)); m = in_hand(0, s_card(N_LION));
    on_field(0, 1, s_card(N_BIRD));
    check("a dark one", offers(0, n), 3);
    check("not another one", offers(0, m), 0);
    choice = -1;
    check("it is there", normal(0, n, 0), 1);
    check("one Tribute", duel.players[0].n_grave, 1);
    end();
    begin("it counts as two for a Dragon only");
    n = in_hand(0, s_card(N_DRAGON)); m = in_hand(0, s_card(N_TANK));
    on_field(0, 1, s_card(N_TOTEM));
    check("a Dragon", offers(0, n), 3);
    check("not another one", offers(0, m), 0);
    end();

    begin("Summoned only when there is a light monster");
    n = in_hand(0, s_card(N_ONLY));
    in_grave(0, s_card(N_ONLY));
    check("not now", offers(0, n), 0);
    check("nor by an effect", duel_card_dfac8(0, s_card(N_ONLY), 0), 0);
    check("nor from the Graveyard", duel_grave_card_usable(0, 0, 0), 0);
    on_field(0, 1, s_card(N_LIGHT));
    check("now", offers(0, n), 3);
    check("by an effect too", duel_card_dfac8(0, s_card(N_ONLY), 0) != 0, 1);
    end();

    begin("one Normal Summon more for dark monsters, once in a turn");
    on_field(0, 1, s_card(N_FROG));
    n = in_hand(0, s_card(N_LIGHT));
    duel.players[0].flags |= 1 << 17;
    check("not for this hand", host_more_summons(0), 0);
    m = in_hand(0, s_card(N_DARK)); in_hand(0, s_card(N_DARK));
    check("now", host_more_summons(0), 1);
    settle();
    check("not the light one", offers(0, n), 0);
    check("a dark one", offers(0, m), 3);
    check("it is there", normal(0, m, 0), 1);
    duel.players[0].flags |= 1 << 17;              /* the menu of the game sets it */
    check("no other one", host_more_summons(0), 0);
    end();
    begin("the same from a Spell, for this turn");
    n = in_hand(0, s_card(N_LIGHT)); m = in_hand(0, s_card(N_DARK));
    duel.players[0].flags |= 1 << 17;
    check("not yet", host_more_summons(0), 0);
    play(0, s_card(N_SIGNAL));
    check("now", host_more_summons(0), 1);
    settle();
    check("not a dark one", offers(0, m), 0);
    check("it is there", normal(0, n, 0), 1);
    duel.players[0].flags |= 1 << 17;
    in_hand(0, s_card(N_LIGHT));
    check("no other one", host_more_summons(0), 0);
    end();

    begin("the monster used for its Summon comes back");
    n = in_hand(0, s_card(N_CRADLE));
    m = in_hand(0, s_card(N_TANK));
    on_field(0, 1, s_card(N_LIGHT)); on_field(0, 2, s_card(N_LIGHT));
    choice = -1;
    answer = 1;
    check("another Summon first", normal(0, m, 0), 1);
    memset(&duel.players[0].field[zone_of(0, m)], 0, sizeof duel.players[0].field[0]);
    on_field(0, 1, s_card(N_DARK));
    check("it is there", normal(0, n, 0), 1);
    check("Tributed", duel.players[0].n_grave, 3);
    standby(0);
    check("back", where_is(0, s_card(N_DARK)) >= 0, 1);
    check("not the other ones", duel.players[0].n_grave, 2);
    end();
    begin("points for the cards used, by a filter");
    n = in_hand(0, s_card(N_TANK));
    on_field(0, 1, s_card(N_DARK)); on_field(0, 2, s_card(N_LIGHT));
    choice = -1;
    answer = 1;
    check("it is there", normal(0, n, 0), 1);
    check("its ATK", attack_of(0, zone_of(0, n)), 2000 + 100 + 1500);
    end();
}

/* ---- F540: numbers and filters. A file of their own (cards.js FILE d) */
enum { M_DARK, M_LIGHT, M_BIG, M_PIT, M_CRACK, M_CALL, M_VAMPIRE, M_WAVE, M_SHIRE, M_JUDGE, M_ODD, M_SABER, M_BRIONAC, M_NEOS, M_CURE, M_CALC, M_REFILL, M_COPY, M_SHEEP, M_REST, M_SWORD, M_SKY, M_PITFALL, M_STOP, M_WITNESS };
int card_get_atk_q(int id);
static int level_of(int p, int z) { return duel_field_level(p, z); }
static void numbers(void)
{
    int n;

    begin("only the one with the highest ATK can be chosen");
    on_field(1, 0, s_card(M_DARK)); on_field(1, 1, s_card(M_LIGHT)); on_field(1, 2, s_card(M_BIG));
    duel.players[1].field[2].faceup = 0;
    choice = 16 + 1;
    play(0, s_card(M_PIT));
    check("one zone", offered, 1 << 17);
    check("it is gone", FIELD(1, 1), 0);
    check("the face-down one stays", FIELD(1, 2), s_card(M_BIG));
    end();
    begin("of two that have as much the player chooses");
    on_field(1, 0, s_card(M_DARK)); on_field(1, 1, s_card(M_LIGHT)); on_field(1, 3, s_card(M_LIGHT));
    choice = 16 + 3;
    play(0, s_card(M_PIT));
    check("two zones", offered, 1 << 17 | 1 << 19);
    check("that one", FIELD(1, 3), 0);
    end();
    begin("all with the lowest ATK of the field");
    on_field(0, 0, s_card(M_DARK)); on_field(1, 1, s_card(M_DARK)); on_field(1, 3, s_card(M_LIGHT));
    play(0, s_card(M_CRACK));
    check("the own one", FIELD(0, 0), 0);
    check("the opponent's", FIELD(1, 1), 0);
    check("not the stronger one", FIELD(1, 3), s_card(M_LIGHT));
    end();

    begin("a monster that was destroyed by battle in this turn");
    in_grave(0, s_card(M_BIG));
    their_fight(M_LIGHT, M_DARK);
    duel.turn_player = 0;
    duel.phase = 2;
    play(0, s_card(M_CALL));
    check("it comes back", where_is(0, s_card(M_DARK)) >= 0, 1);
    check("not the other one", where_is(0, s_card(M_BIG)), -1);
    end();
    begin("not in the next turn, nor by an effect");
    their_fight(M_LIGHT, M_DARK);
    later(1);
    duel.turn_player = 0;
    duel.phase = 2;
    on_field(0, 1, s_card(M_DARK));
    set_by(0, 7, M_CALL);
    respond = -1;
    check("nothing to bring", duel_0886AF00(0, 7, s_card(M_CALL)), 0);
    play(0, s_card(M_CRACK));
    check("destroyed by an effect", FIELD(0, 1), 0);
    check("still nothing", duel_0886AF00(0, 7, s_card(M_CALL)), 0);
    end();
    begin("the monsters this card has destroyed");
    fight(M_VAMPIRE, M_LIGHT);
    in_grave(1, s_card(M_BIG));
    battle_phase_ends(0);
    check("it comes", where_is(0, s_card(M_LIGHT)) >= 0, 1);
    end();
    begin("not those of another one");
    fight(M_BIG, M_LIGHT);
    on_field(0, 4, s_card(M_VAMPIRE));
    battle_phase_ends(0);
    check("it stays there", where_is(0, s_card(M_LIGHT)), -1);
    end();
    begin("the Special Summoned ones");
    summon(1, 0, s_card(M_LIGHT));
    in_grave(1, s_card(M_DARK));
    duel_0882619C(1, &duel.players[1].grave[0], 1, 0, 0);
    settle();
    check("two monsters", monsters(1), 2);
    play(0, s_card(M_WAVE));
    check("one is left", monsters(1), 1);
    check("the Normal Summoned one", FIELD(1, 0), s_card(M_LIGHT));
    end();
    begin("those that have an Equip Card");
    on_field(0, 0, s_card(M_DARK)); on_field(1, 1, s_card(M_DARK));
    choice = 16 + 1;
    play(0, s_card(M_SWORD));
    play(0, s_card(M_REST));
    check("the one with the sword", FIELD(1, 1), 0);
    check("not the other one", FIELD(0, 0), s_card(M_DARK));
    end();

    begin("each name counts once");
    on_field(0, 2, s_card(M_SHIRE));
    in_grave(0, s_card(M_DARK)); in_grave(0, s_card(M_DARK));
    check("one name", attack_of(0, 2), 1300);
    set_by(0, 7, M_JUDGE);
    respond = -1;
    check("not two names", duel_0886AF00(0, 7, s_card(M_JUDGE)), 0);
    in_grave(0, s_card(M_LIGHT));
    check("two names", duel_0886AF00(0, 7, s_card(M_JUDGE)) != 0, 1);
    end();
    begin("two cards with different names");
    in_grave(0, s_card(M_DARK)); in_grave(0, s_card(M_DARK)); in_grave(0, s_card(M_LIGHT));
    play(0, s_card(M_ODD));
    check("two cards", duel.players[0].n_hand, 2);
    check("not the same", duel.players[0].hand[0].id != duel.players[0].hand[1].id, 1);
    end();
    begin("the same name twice is one card, and it needs two");
    in_grave(0, s_card(M_DARK)); in_grave(0, s_card(M_DARK));
    play(0, s_card(M_ODD));
    check("nothing happens", duel.players[0].n_hand, 0);
    end();

    begin("up to as many as the player has Dragons");
    on_field(0, 0, s_card(M_DARK)); on_field(0, 1, s_card(M_DARK)); on_field(0, 2, s_card(M_LIGHT));
    for (n = 0; n < 4; n++) on_field(1, n, s_card(M_LIGHT));
    answer = 1;
    choice = -1;
    play(0, s_card(M_SABER));
    check("two are gone", monsters(1), 2);
    end();
    begin("without one it cannot be activated");
    on_field(1, 1, s_card(M_LIGHT));
    set_by(0, 7, M_SABER);
    respond = -1;
    check("none", duel_0886AF00(0, 7, s_card(M_SABER)), 0);
    end();
    begin("as many as were discarded");
    on_field(0, 0, s_card(M_BRIONAC));
    for (n = 0; n < 3; n++) { in_hand(0, s_card(M_DARK)); on_field(1, n, s_card(M_LIGHT)); }
    stop_at = 2;                                   /* two cards, not a third one */
    choice = -1;
    choice_hand = 0;
    activate(0, 0);
    check("two were discarded", duel.players[0].n_grave, 2);
    check("two went back", monsters(1), 1);
    end();
    begin("one Token for each monster of the opponent");
    on_field(1, 0, s_card(M_DARK)); on_field(1, 2, s_card(M_DARK)); on_field(1, 3, s_card(M_DARK));
    play(0, s_card(M_SHEEP));
    check("three", monsters(0), 3);
    end();

    begin("the difference of the life points");
    on_field(0, 2, s_card(M_NEOS));
    check("none", attack_of(0, 2), 1000);
    LP(0) = 6500;
    check("behind", attack_of(0, 2), 2500);
    LP(1) = 6000;
    check("not when ahead", attack_of(0, 2), 1000);
    end();
    begin("half of the damage comes back");
    on_field(0, 4, s_card(M_CURE));
    their_fight(M_LIGHT, M_DARK);
    check("in battle", LP(0), 8000 - 500 + 250);
    end();
    begin("the Levels of the own monsters together");
    on_field(0, 2, s_card(M_CALC));
    check("its own", attack_of(0, 2), 1200);
    on_field(0, 3, s_card(M_BIG));
    check("with another one", attack_of(0, 2), 3300);
    end();
    begin("a card with ? : 1000 for each card of the hand");
    check("printed", card_get_atk_q(s_card(M_SKY)), 0xFFFF);
    on_field(0, 2, s_card(M_SKY));
    check("an empty hand", attack_of(0, 2), 0);
    in_hand(0, s_card(M_DARK)); in_hand(0, s_card(M_DARK));
    check("two cards", attack_of(0, 2), 2000);
    check("the DEF has no rule", defense_of(0, 2), 0);
    end();
    begin("nobody answers its Summon, nor negates it");
    on_field(1, 0, s_card(M_WITNESS)); on_field(0, 4, s_card(M_WITNESS));
    set_by(1, 6, M_PITFALL); set_by(1, 7, M_STOP);
    summon(0, 1, s_card(M_SKY));
    check("it stays", FIELD(0, 1), s_card(M_SKY));
    check("both Traps are still Set", FIELD(1, 6) == s_card(M_PITFALL) && FIELD(1, 7) == s_card(M_STOP), 1);
    check("no effect of a monster", LP(0) == 8000 && LP(1) == 8000, 1);
    on_field(0, 3, s_card(M_COPY));
    choice = 16;
    activate(0, 3);                                /* from then on effects start again */
    end();
    begin("the person cannot negate it");
    set_by(0, 6, M_STOP);
    in_turn_of(1);
    summon(1, 1, s_card(M_SKY));
    check("it stays", FIELD(1, 1), s_card(M_SKY));
    check("not even asked", responded, 0);
    respond = 6;
    summon(1, 2, s_card(M_DARK));
    check("another one is negated", FIELD(1, 2), 0);
    end();
    begin("that of another monster is answered");
    on_field(1, 0, s_card(M_WITNESS));
    set_by(1, 6, M_PITFALL);
    summon(0, 1, s_card(M_DARK));
    check("destroyed", FIELD(0, 1), 0);
    check("the monster too", LP(1), 8100);
    end();
    begin("until there are three cards in the hand");
    in_hand(0, s_card(M_DARK));
    play(0, s_card(M_REFILL));
    check("three", duel.players[0].n_hand, 3);
    set_by(0, 7, M_REFILL);
    respond = -1;
    check("not again", duel_0886AF00(0, 7, s_card(M_REFILL)), 0);
    end();
    begin("the Level of another monster");
    on_field(0, 2, s_card(M_COPY)); on_field(1, 1, s_card(M_BIG));
    choice = 16 + 1;
    activate(0, 2);
    check("seven", level_of(0, 2), 7);
    duel_effects_tick();
    check("for this turn", level_of(0, 2), 4);
    end();
}

/* ---- F546: answers, attacks and chains. A file of their own (cards.js FILE e) */
enum { V_DARK, V_LIGHT, V_HATE, V_FADER, V_SLIP, V_MAMMOTH, V_HONEST, V_WALL, V_BODY, V_JUDGE, V_BARRIER, V_FIRE, V_OPPRESS, V_CARDS, V_CURSE, V_CRACK, V_TYPHOON, V_SPARK, V_REBORN, V_FORCE, V_SELF, V_STRIKE, V_POT,
       V_IRIS, V_ARES, V_GEAR, V_MAP, V_TELE, V_BANNER };
/* The opponent plays a card; the person has one Set that answers. 1 when he did. */
static int answered(int k, int id)
{
    in_turn_of(1);
    set_by(0, 6, k);
    respond = 6;
    responded = 0;
    play(1, id);
    memset(&duel.players[0].field[6], 0, sizeof duel.players[0].field[6]);
    respond = -1;
    return responded;
}
int duel_act_e30c0(DuelAct *a);
int duel_act_e3920(DuelAct *a);
int duel_act_e403c(DuelAct *a);
int duel_act_e4168(DuelAct *a);
/* What a list of the game says about the activation of a card of the player. */
static int known(int k, int (*list)(DuelAct *))
{
    DuelAct a = { 0 };

    a.id = s_card(k);
    a.uid = on_field(0, 6, a.id);
    a.zone = 6;
    return list(&a);
}
static void fights(void)
{
    begin_answers("a Trap for attacks on a Dragon");
    set_by(0, 6, V_HATE);
    their_fight(V_LIGHT, V_DARK);
    check("the attacker", FIELD(1, 1), 0);
    check("the target stays", FIELD(0, 2), s_card(V_DARK));
    check("its ATK", LP(0), 9000);
    end();
    begin_answers("not for one on another monster, nor for a direct one");
    set_by(0, 6, V_HATE);
    their_fight(V_DARK, V_LIGHT);
    check("still Set", FIELD(0, 6), s_card(V_HATE));
    on_field(1, 1, s_card(V_DARK));
    memset(&duel.players[0].field[2], 0, sizeof duel.players[0].field[2]);
    battle(1, 1, -1);
    check("nor directly", FIELD(0, 6), s_card(V_HATE));
    check("damage", LP(0), 7000);
    end();
    begin_answers("a Trap for direct attacks");
    set_by(0, 6, V_FADER);
    their_fight(V_LIGHT, V_LIGHT);
    check("not on a monster", FIELD(0, 6), s_card(V_FADER));
    end();
    begin_answers("a direct attack ends the Battle Phase");
    set_by(0, 6, V_FADER);
    battle_end = 12;
    their_fight(V_LIGHT, -1);
    check("used", FIELD(0, 6), 0);
    check("no damage", LP(0), 8000);
    end();
    begin_answers("the monster that is attacked goes away");
    set_by(0, 6, V_SLIP);
    battle_end = 2;
    their_fight(V_LIGHT, V_DARK);
    check("in the hand", duel.players[0].n_hand, 1);
    check("the attacker stays", FIELD(1, 1), s_card(V_LIGHT));
    end();
    begin_answers("a monster takes the attack on a Dragon");
    on_field(0, 4, s_card(V_MAMMOTH));
    their_fight(V_LIGHT, V_DARK);
    check("the attacker lost", FIELD(1, 1), 0);
    check("the Dragon stays", FIELD(0, 2), s_card(V_DARK));
    end();
    begin_answers("not that on another one");
    on_field(0, 4, s_card(V_MAMMOTH));
    their_fight(V_LIGHT, V_LIGHT);
    check("both are gone", FIELD(1, 1) | FIELD(0, 2), 0);
    end();

    begin_answers("from the hand, when a LIGHT monster battles: the ATK of the other one");
    in_hand(0, s_card(V_HONEST));
    answer = 1;
    fight(V_LIGHT, V_GEAR);
    check("asked", asked != 0, 1);
    check("it won", FIELD(1, 1), 0);
    check("damage", LP(1), 8000 - 1500);
    check("it is in the Graveyard", duel.players[0].n_grave, 1);
    end();
    begin_answers("not when the other one battles");
    in_hand(0, s_card(V_HONEST));
    answer = 1;
    fight(V_DARK, V_LIGHT);
    check("it lost", FIELD(0, 2), 0);
    check("it is still there", duel.players[0].n_hand, 1);
    end();
    begin_answers("a Trap during damage calculation");
    set_by(0, 6, V_WALL);
    their_fight(V_LIGHT, V_DARK);
    check("used", FIELD(0, 6), 0);
    check("no damage", LP(0), 8000);
    check("destroyed", FIELD(0, 2), 0);
    end();
    begin_answers("also in a direct attack");
    set_by(0, 6, V_WALL);
    their_fight(V_LIGHT, -1);
    check("no damage", LP(0), 8000);
    check("used", FIELD(0, 6), 0);
    end();

    begin_answers("what destroys a monster is negated");
    on_field(0, 1, s_card(V_DARK));
    choice = -1;
    check("a card of the player", answered(V_BODY, s_card(V_CRACK)), 1);
    check("it stays", FIELD(0, 1), s_card(V_DARK));
    check("a card of the game", answered(V_BODY, 4343), 1);
    check("it stays again", FIELD(0, 1), s_card(V_DARK));
    check("not damage", answered(V_BODY, s_card(V_SPARK)), 0);
    check("not a Spell", answered(V_BODY, 4844), 0);
    end();
    begin_answers("what destroys a Spell or Trap");
    on_field(0, 1, s_card(V_DARK)); on_field(0, 8, s_card(V_WALL));
    check("a card of the player", answered(V_JUDGE, s_card(V_TYPHOON)), 1);
    check("not a monster", answered(V_JUDGE, s_card(V_CRACK)), 0);
    end();
    begin_answers("what inflicts damage to you, or to somebody");
    check("a card of the player", answered(V_BARRIER, s_card(V_SPARK)), 1);
    check("a card of the game", answered(V_BARRIER, 4349), 1);
    check("no damage", LP(0), 8000);
    check("not to itself", answered(V_BARRIER, s_card(V_SELF)), 0);
    check("that is damage too", answered(V_FIRE, s_card(V_SELF)), 1);
    check("not life points", answered(V_FIRE, s_card(V_POT)), 0);
    end();
    begin_answers("a Special Summon");
    in_grave(1, s_card(V_DARK));
    check("a card of the player", answered(V_OPPRESS, s_card(V_REBORN)), 1);
    check("a card of the game", answered(V_OPPRESS, 4842), 1);
    check("not drawing", answered(V_OPPRESS, 4844), 0);
    end();
    begin_answers("drawing, or discarding");
    in_hand(0, s_card(V_DARK));
    check("a card of the game", answered(V_CARDS, 4844), 1);
    check("a card of the player", answered(V_CARDS, s_card(V_FORCE)), 1);
    check("not a Special Summon", answered(V_CARDS, s_card(V_SPARK)), 0);
    end();
    begin_answers("cards of a Graveyard");
    in_grave(1, s_card(V_DARK));
    check("a card of the player", answered(V_CURSE, s_card(V_REBORN)), 1);
    check("not another one", answered(V_CURSE, s_card(V_SPARK)), 0);
    end();
    begin("the lists of the game know what a card of the player does");       /* its own answers are on the disc: only what they ask is here */
    check("destroys a monster", known(V_CRACK, duel_act_e30c0), 1);
    check("not a Spell", known(V_CRACK, duel_act_e3920), 0);
    check("a Spell or Trap", known(V_TYPHOON, duel_act_e3920), 4);
    check("not a monster", known(V_TYPHOON, duel_act_e30c0), 0);
    check("damage to the opponent", known(V_SPARK, duel_act_e4168), 2);
    check("damage to itself", known(V_SELF, duel_act_e4168), 1);
    check("the opponent discards", known(V_FORCE, duel_act_e403c), 2);
    check("nothing of this", known(V_POT, duel_act_e30c0) | known(V_POT, duel_act_e4168), 0);
    end();

    begin_answers("the number in the chain");
    set_by(0, 7, V_STRIKE);
    respond = -1;
    check("not alone", duel_0886AF00(0, 7, s_card(V_STRIKE)), 0);
    in_turn_of(1);
    respond = 7;
    play(1, s_card(V_POT));
    check("twice", LP(1), 8000 - 800 + 100);
    end();
    begin_answers("after a chain of three");
    on_field(0, 1, s_card(V_IRIS)); on_field(0, 2, s_card(V_ARES));
    set_by(0, 7, V_STRIKE);
    in_turn_of(1);
    respond = 7;
    play(1, s_card(V_POT));
    check("two are enough for one of them", LP(1), 8000 - 800 + 100 - 100);
    memset(&duel_chain, 0, sizeof duel_chain);
    host_chain_over(1);                            /* the game says how many links there were */
    settle();
    check("one is no chain", LP(1), 7200);
    host_chain_over(3);
    settle();
    check("three are enough for both", LP(1), 7200 - 100 - 1000);
    end();
    begin_answers("two that wait for a chain do not go on for ever");
    on_field(0, 1, s_card(V_ARES)); on_field(0, 2, s_card(V_ARES));
    set_by(0, 7, V_STRIKE);
    in_turn_of(1);
    respond = 7;
    play(1, s_card(V_POT));
    check("once each", LP(1), 8000 - 800 + 100 - 200);
    end();

    begin_answers("while it attacks the opponent activates nothing");
    set_by(1, 6, V_HATE);
    set_by(1, 7, V_WALL);
    fight(V_GEAR, V_DARK);
    check("both still Set", FIELD(1, 6) == s_card(V_HATE) && FIELD(1, 7) == s_card(V_WALL), 1);
    check("the attack goes on", LP(1), 7200);
    end();
    begin_answers("when it is attacked he can");
    set_by(1, 7, V_SLIP);
    battle_end = 2;
    their_fight(V_DARK, V_GEAR);
    check("it goes back", duel.players[0].n_hand, 1);
    check("and the Trap was used", FIELD(1, 7), 0);
    end();
    begin_answers("stronger while a LIGHT monster of the opponent battles");
    on_field(0, 4, s_card(V_BANNER));
    check("not before", attack_of(0, 4), 1000);
    fight(V_DARK, V_LIGHT);
    check("both have 1500", FIELD(1, 1) | FIELD(0, 2), 0);
    their_fight(V_LIGHT, V_DARK);
    check("not after the battle", attack_of(0, 4), 1000);
    end();
    begin_answers("the battle position of another monster");
    on_field(0, 1, s_card(V_MAP)); on_field(1, 1, s_card(V_DARK));
    duel_088C9878(1, 1, 0, 0, 0, 0);
    settle();
    check("both", LP(0) == 7900 && LP(1) == 7900, 1);
    duel_088C9878(0, 1, 0, 0, 0, 0);
    settle();
    check("not its own", LP(0), 7900);
    end();
    begin_answers("the monster that destroyed a Dragon");
    set_by(0, 6, V_TELE);
    their_fight(V_LIGHT, V_DARK);
    check("destroyed", FIELD(1, 1), 0);
    check("used", FIELD(0, 6), 0);
    end();
}

/* ---- F549: Summons of its own with any cost. A file of their own (cards.js FILE f) */
enum { O_DARK, O_LIGHT, O_BANNER, O_POT, O_SPELL, O_TWIN, O_BACK, O_GOLEM, O_EITHER, O_BOTH, O_CHAOS, O_LIMIT, O_FUSION, O_DRAW, O_USED };
static int come(int k) { int uid = in_hand(0, s_card(k)); own_way(0, uid); return uid; }
static int in_hand_of(int k) { duel.players[0].n_hand = 0; in_hand(0, s_card(k)); return s_card(k); }
static int can_come(int k) { int uid = in_hand(0, s_card(k)), n = duel_08828740(0, uid) & 4; duel.players[0].n_hand--; return n != 0; }
static void ways(void)
{
    int uid, z;

    begin("by banishing a face-up Spell of the field");
    check("not without one", can_come(O_SPELL), 0);
    on_field(0, 6, s_card(O_BANNER));
    duel.players[0].field[6].faceup = 0;
    check("nor with a Set one", can_come(O_SPELL), 0);
    duel.players[0].field[6].faceup = 1;
    come(O_SPELL);
    check("it is there", where_is(0, s_card(O_SPELL)) >= 0, 1);
    check("the Spell is banished", banished(0, s_card(O_BANNER)), 1);
    check("not from the field", FIELD(0, 6), 0);
    end();
    begin("by discarding a DARK monster");
    in_hand(0, s_card(O_LIGHT));
    check("not another one", can_come(O_TWIN), 0);
    in_hand(0, s_card(O_DARK));
    come(O_TWIN);
    check("it is there", where_is(0, s_card(O_TWIN)) >= 0, 1);
    check("in the Graveyard", duel.players[0].grave[0].id, s_card(O_DARK));
    check("the other one stays", duel.players[0].n_hand == 1 && duel.players[0].hand[0].id == s_card(O_LIGHT), 1);
    end();
    begin("it does not discard itself");
    uid = in_hand(0, s_card(O_TWIN));
    check("alone it cannot", duel_08828740(0, uid), 0);
    in_hand(0, s_card(O_TWIN));
    check("with another one it can", duel_08828740(0, uid) & 4, 4);
    end();
    begin("by returning two cards of the field, a full one too");
    for (z = 0; z < 5; z++) on_field(0, z, s_card(O_LIGHT));
    on_field(0, 6, s_card(O_BANNER));
    choice_list = 4;                               /* the last one that may: the first has to be a monster, the second is the Spell */
    come(O_BACK);
    check("it is there", where_is(0, s_card(O_BACK)) >= 0, 1);
    check("two cards in the hand", duel.players[0].n_hand, 2);
    check("one was a monster", monsters(0), 5);
    check("and one the Spell", FIELD(0, 6), 0);
    end();
    begin("to the field of the opponent, with two of his monsters");
    on_field(1, 0, s_card(O_DARK));
    check("not with one", can_come(O_GOLEM), 0);
    for (z = 1; z < 5; z++) on_field(1, z, s_card(O_LIGHT));
    come(O_GOLEM);
    check("on his field", where_is(1, s_card(O_GOLEM)) >= 0, 1);
    check("not on the own one", monsters(0), 0);
    check("two are gone", monsters(1), 4);
    check("to his Graveyard", duel.players[1].n_grave, 2);
    check("no Normal Summon in this turn", duel_08834A84(in_hand_of(O_DARK), 0, 0) & 0x50, 0);
    end();
    begin("one way or the other");
    in_grave(0, s_card(O_DARK)); in_grave(0, s_card(O_DARK));
    answer = 0;                                    /* not the first way */
    come(O_EITHER);
    check("no life points", LP(0), 8000);
    check("two banished", duel.players[0].n_f, 2);
    in_grave(0, s_card(O_DARK)); in_grave(0, s_card(O_DARK));
    LP(0) = 500;
    check("the second one is enough", can_come(O_EITHER), 1);
    end();
    begin("the way that is possible");
    answer = 0;
    come(O_EITHER);
    check("life points", LP(0), 7000);
    check("it is there", where_is(0, s_card(O_EITHER)) >= 0, 1);
    end();
    begin("two costs together");
    on_field(0, 1, s_card(O_LIGHT));
    check("one is missing", can_come(O_BOTH), 0);
    in_hand(0, s_card(O_POT));
    come(O_BOTH);
    check("both", duel.players[0].n_grave, 2);
    check("it is there", where_is(0, s_card(O_BOTH)) >= 0, 1);
    end();
    begin("with a full field one of them has to come from there");
    for (z = 0; z < 4; z++) on_field(0, z, s_card(O_LIGHT));
    on_field(0, 4, s_card(O_DARK));
    in_hand(0, s_card(O_DARK)); in_hand(0, s_card(O_DARK));
    choice_list = 1;                               /* one of the hand first, if it may */
    come(O_CHAOS);
    check("the one of the field", FIELD(0, 4) != s_card(O_DARK), 1);
    check("it is there", where_is(0, s_card(O_CHAOS)) >= 0, 1);
    check("the other one of the hand", duel.players[0].n_hand, 1);
    end();
    begin("not when nothing makes room");
    for (z = 0; z < 5; z++) on_field(0, z, s_card(O_LIGHT));
    in_hand(0, s_card(O_DARK)); in_hand(0, s_card(O_DARK));
    check("no", can_come(O_CHAOS), 0);
    end();
    begin("a condition, and once in a turn");
    on_field(1, 0, s_card(O_LIGHT));
    check("not with one monster there", can_come(O_LIMIT), 0);
    on_field(1, 1, s_card(O_LIGHT));
    come(O_LIMIT);
    check("the cost", LP(0), 7500);
    check("not a second one", can_come(O_LIMIT), 0);
    end();
    begin("a Fusion Monster from the extra deck");
    on_field(0, 2, s_card(O_LIGHT));
    uid = in_extra(0, s_card(O_FUSION));
    own_way(0, uid);
    check("it is there", where_is(0, s_card(O_FUSION)) >= 0, 1);
    check("the monster is gone", duel.players[0].n_grave, 1);
    end();
    begin("a cost with the cards of both players, for an effect");
    on_field(0, 1, s_card(O_DRAW)); on_field(1, 3, s_card(O_DARK)); in_grave(0, s_card(O_DARK));
    choice = -1;
    activate(0, 1);
    check("drawn", duel.players[0].n_hand, 1);
    check("the opponent's", FIELD(1, 3), 0);
    check("back in the Decks", duel.players[0].n_d == 10 && duel.players[1].n_d == 11, 1);
    end();
    begin("the cards that paid were used for the Summon");
    in_grave(0, s_card(O_DARK)); in_grave(0, s_card(O_LIGHT)); in_grave(0, s_card(O_POT));
    answer = 1;
    come(O_USED);
    check("three", LP(0), 8300);
    end();
    begin("the computer can do it too");
    in_turn_of(1);
    on_field(0, 0, s_card(O_DARK)); on_field(0, 1, s_card(O_LIGHT));
    uid = in_hand(1, s_card(O_GOLEM));
    check("it can", duel_08828740(1, uid) & 4, 4);
    duel_0883628C(1, s_card(O_GOLEM), uid);
    settle();
    check("on the field of the person", where_is(0, s_card(O_GOLEM)) >= 0, 1);
    end();
}

/* ---- cards that are linked, and Trap Monsters. A file of their own (cards.js FILE g) */
enum { L_DARK, L_LIGHT, L_HAUNTED, L_CIRCLE, L_CHARMER, L_APOPHIS, L_SLIME, L_KINKA, L_MAGIC, L_MAP, L_TYPHOON, L_HUNTER };
/* The Set card in zone z of p is activated, in the turn of its player. */
static void flip(int p, int z, int k)
{
    set_by(p, z, k);
    respond = -1;
    check("it can be activated", duel_0886AF00(p, z, s_card(k)) != 0, 1);
    duel.players[p].field[z].faceup = 1;
    duel_0884F398((unsigned)p << 31 | z << 16 | s_card(k), CARD_UID(duel.players[p].field[z].card));
    settle();
}
static void typhoon(int at) { choice = at; play(0, s_card(L_TYPHOON)); }
static void links(void)
{
    begin("a monster comes back, and goes with the Trap");
    in_grave(0, s_card(L_LIGHT));
    flip(0, 6, L_HAUNTED);
    check("it is there", where_is(0, s_card(L_LIGHT)) >= 0, 1);
    check("the Trap stays", FIELD(0, 6), s_card(L_HAUNTED));
    typhoon(6);
    check("both are gone", FIELD(0, 6) == 0 && where_is(0, s_card(L_LIGHT)) < 0, 1);
    check("destroyed", duel.players[0].n_grave, 3);
    end();
    begin("and the Trap goes with the monster");
    in_grave(0, s_card(L_LIGHT));
    flip(0, 6, L_HAUNTED);
    duel_088D1438(0, where_is(0, s_card(L_LIGHT)), 0, 0);
    settle();
    check("the Trap is gone", FIELD(0, 6), 0);
    end();
    begin("another monster is nothing to it");
    in_grave(0, s_card(L_LIGHT));
    on_field(0, 4, s_card(L_DARK));
    flip(0, 6, L_HAUNTED);
    duel_088D1438(0, 4, 0, 0);
    settle();
    check("it stays", FIELD(0, 6), s_card(L_HAUNTED));
    on_field(0, 7, s_card(L_HAUNTED));             /* one that never had a monster */
    on_field(1, 2, s_card(L_DARK));
    duel_088D1438(1, 2, 0, 0);                     /* the game looks around */
    settle();
    check("without one it is not gone", FIELD(0, 7), s_card(L_HAUNTED));
    end();
    begin("a monster that cannot attack and is weaker, as long as the Trap is there");
    on_field(1, 1, s_card(L_LIGHT)); on_field(1, 3, s_card(L_LIGHT));
    choice = 16 + 1;
    flip(0, 6, L_CIRCLE);
    check("weaker", attack_of(1, 1), 800);
    check("the rule", host_slot_rule(1, 1, HOST_RULE_CANNOT_ATTACK), 1);
    check("not the other one", attack_of(1, 3) == 1500 && !host_slot_rule(1, 3, HOST_RULE_CANNOT_ATTACK), 1);
    typhoon(6);
    check("over", attack_of(1, 1) == 1500 && !host_slot_rule(1, 1, HOST_RULE_CANNOT_ATTACK), 1);
    check("the monster stays", FIELD(1, 1), s_card(L_LIGHT));
    end();
    begin("a monster is taken while the Charmer is there");
    on_field(0, 2, s_card(L_CHARMER)); on_field(1, 1, s_card(L_LIGHT));
    choice = 16 + 1;
    activate(0, 2);
    check("taken", where_is(0, s_card(L_LIGHT)) >= 0, 1);
    duel_088D1438(0, 2, 0, 0);
    settle();
    duel_effects_tick();
    settle();
    check("it goes back", where_is(1, s_card(L_LIGHT)) >= 0, 1);
    end();
    begin("more than one, and how many they are");
    in_grave(0, s_card(L_LIGHT)); in_grave(0, s_card(L_DARK)); in_grave(0, s_card(L_LIGHT));
    answer = 1;
    summon(0, 1, s_card(L_KINKA));
    check("three monsters", monsters(0), 3);
    check("two are linked", attack_of(0, 1), 1200);
    duel_088D1438(0, where_is(0, s_card(L_DARK)), 0, 0);
    settle();
    check("one is left", attack_of(0, 1), 1100);
    duel_0882619C(0, &duel.players[0].grave[duel.players[0].n_grave - 1], 1, 0, 0);
    settle();
    check("the same card is not linked again", attack_of(0, 1), 1100);
    duel_088D1438(0, 1, 0, 0);
    settle();
    check("the linked one is banished", monsters(0) == 1 && duel.players[0].n_f == 1, 1);
    end();

    begin("a Trap becomes a monster");
    flip(0, 6, L_APOPHIS);
    check("in the Monster Zone", FIELD(0, 6) == 0 && where_is(0, s_card(L_APOPHIS)) <= 4 && where_is(0, s_card(L_APOPHIS)) >= 0, 1);
    check("ATK", attack_of(0, where_is(0, s_card(L_APOPHIS))), 1600);
    check("DEF", defense_of(0, where_is(0, s_card(L_APOPHIS))), 1800);
    check("Level", level_of(0, where_is(0, s_card(L_APOPHIS))), 4);
    choice = where_is(0, s_card(L_APOPHIS));
    play(0, s_card(L_HUNTER));
    check("a card that asks for such a monster finds it", where_is(0, s_card(L_APOPHIS)), -1);
    end();
    begin("one that comes when he attacks, in Defense Position");
    set_by(0, 6, L_SLIME);
    battle_end = 2;
    their_fight(L_LIGHT, -1);
    check("it is there", where_is(0, s_card(L_SLIME)) >= 0 && where_is(0, s_card(L_SLIME)) <= 4, 1);
    check("DEF", defense_of(0, where_is(0, s_card(L_SLIME))), 3000);
    check("in Defense Position", duel.players[0].field[where_is(0, s_card(L_SLIME))].pos != 0, 1);
    check("no damage", LP(0), 8000);
    end();
    begin("a Continuous Spell with something at its activation and when it leaves");
    flip(0, 6, L_MAP);
    check("activated", LP(0), 8200);
    check("it stays", FIELD(0, 6), s_card(L_MAP));
    typhoon(6);
    check("it left", LP(1), 7600);
    end();
    begin("a Spell that is discarded");
    in_hand(0, s_card(L_MAGIC));
    duel_088CAB04(0, 0, 0);
    settle();
    check("the points", LP(0), 8300);
    end();
}

/* ---- what a player declares, and cards that are shown. A file of their own (cards.js FILE h) */
enum { S_DARK, S_LIGHT, S_SPELL, S_TRAP, S_SURGERY, S_VIRUS, S_CRUSH, S_SEER, S_GATE, S_PAINFUL, S_QUIZ, S_EYE, S_REASON, S_NINJA, S_CHANGE, S_TWO, S_CURSE };
int duel_hand_revealed(unsigned int p);
static void on_deck(int p, int k) { duel.players[p].zone_d[duel.players[p].n_d++] = give(p, s_card(k)); }      /* under those that are there */
static int deck_is(int p, int i, int k) { return i < duel.players[p].n_d && duel.players[p].zone_d[i].id == s_card(k); }
static void begin_shows(const char *name, int says) { begin(name); declares = says; declared_kinds = 0; duel.players[0].n_d = duel.players[1].n_d = 0; }
static void shows(void)
{
    int i;

    begin_shows("a Type is declared, and all monsters become it", 7);
    on_field(1, 1, s_card(S_LIGHT));
    flip(0, 6, S_SURGERY);
    check("the question", declared_kinds, 1 << 5);
    check("the monster", duel_field_type(1, 1), 7);
    on_field(0, 2, s_card(S_DARK));
    check("one that comes later", duel_field_type(0, 2), 7);
    flip(1, 7, S_SURGERY);                         /* the computer does not have the same one in mind */
    check("the Trap stays", FIELD(0, 6), s_card(S_SURGERY));
    duel_088D1438(0, 6, 0, 0); duel_088D1438(1, 7, 0, 0);
    settle();
    check("over", duel_field_type(1, 1), 3);
    end();
    begin_shows("the computer declares what the person has most of", -1);
    on_field(0, 2, s_card(S_DARK)); on_field(1, 1, s_card(S_LIGHT));
    in_turn_of(1);
    flip(1, 7, S_SURGERY);
    check("no question", declared_kinds, 0);
    check("the monster", duel_field_type(1, 1), 1);
    end();
    begin_shows("the computer declares without a monster of the person", -1);
    for (i = 0; i < 512; i++) { duel.list[i].id = 0; }
    for (i = 0; i < 3; i++) { on_field(1, i, s_card(S_DARK)); in_hand(0, s_card(S_LIGHT)); }
    in_turn_of(1);
    flip(1, 7, S_SURGERY);
    check("the monsters", duel_field_type(1, 1), 3);
    end();
    begin_shows("a Type and an attribute: a monster has to have both", 1);
    on_field(1, 1, s_card(S_LIGHT)); on_field(1, 2, s_card(S_DARK)); on_field(1, 3, s_card(S_SEER));
    on_field(0, 7, s_card(S_CURSE));               /* one that has declared nothing */
    check("nothing yet", attack_of(1, 2) == 1000 && attack_of(1, 1) == 1500, 1);
    declare_next = 1 << 2;
    flip(0, 6, S_CURSE);
    check("it has both", attack_of(1, 2), 500);
    declares = 3; declare_next = 1 << 2;           /* the Type of one, the attribute of the other */
    flip(0, 8, S_CURSE);
    check("one is not enough", attack_of(1, 1) == 1500 && attack_of(1, 2) == 500, 1);
    end();
    begin_shows("an attribute is declared, its monsters are destroyed", 1 << 2);
    on_field(0, 0, s_card(S_VIRUS)); on_field(1, 1, s_card(S_LIGHT)); on_field(1, 2, s_card(S_DARK)); on_field(1, 3, s_card(S_DARK));
    activate(0, 0);
    check("the question", declared_kinds, 1 << 6);
    check("the others stay", FIELD(1, 1) == s_card(S_LIGHT) && FIELD(0, 0) == s_card(S_VIRUS), 1);
    check("these are gone", FIELD(1, 2) == 0 && FIELD(1, 3) == 0, 1);
    declares = 1 << 1;                             /* the next turn another one, not both */
    on_field(1, 2, s_card(S_DARK));
    duel.turn++; duel_effects_tick(); settle();
    activate(0, 0);
    check("the other one", FIELD(1, 1) == 0 && FIELD(1, 2) == s_card(S_DARK), 1);
    end();
    begin_shows("two attributes are declared", 1 << 2 | 1 << 1);
    on_field(0, 0, s_card(S_TWO)); on_field(1, 1, s_card(S_LIGHT)); on_field(1, 2, s_card(S_DARK));
    declare_next = 1 << 2; declares = 1 << 1;
    activate(0, 0);
    check("both are gone", FIELD(1, 1) == 0 && FIELD(1, 2) == 0 && FIELD(0, 0) == s_card(S_TWO), 1);
    end();
    begin_shows("a name is declared, and discarded from a hand", 0);
    declares = s_card(S_LIGHT);
    in_hand(1, s_card(S_LIGHT)); in_hand(1, s_card(S_DARK)); in_hand(1, s_card(S_LIGHT));
    play(0, s_card(S_CRUSH));
    check("one is left", duel.players[1].n_hand, 1);
    check("the other one", duel.players[1].hand[0].id, s_card(S_DARK));
    end();
    begin_shows("three cards of the Deck are shown: one to the hand, the others to the bottom", 0);
    on_deck(0, S_SPELL); on_deck(0, S_LIGHT); on_deck(0, S_TRAP); on_deck(0, S_DARK); on_deck(0, S_DARK);
    on_field(0, 0, s_card(S_SEER));
    choice_list = 1;
    activate(0, 0);
    choice_list = 0;
    check("in the hand", duel.players[0].n_hand == 1 && duel.players[0].hand[0].id == s_card(S_LIGHT), 1);
    check("the next cards are on top", deck_is(0, 0, S_DARK) && deck_is(0, 1, S_DARK) && duel.players[0].n_d == 4, 1);
    end();
    begin_shows("cards of the Deck until there is a monster", 0);
    on_deck(0, S_SPELL); on_deck(0, S_TRAP); on_deck(0, S_LIGHT); on_deck(0, S_DARK); on_deck(0, S_SPELL);
    play(0, s_card(S_GATE));
    check("it is there", where_is(0, s_card(S_LIGHT)) >= 0 && monsters(0) == 1, 1);
    check("the others are in the Graveyard", duel.players[0].n_grave, 3);
    check("the rest is as it was", duel.players[0].n_d == 2 && deck_is(0, 0, S_DARK) && deck_is(0, 1, S_SPELL), 1);
    end();
    begin_shows("three cards of the Deck, the opponent chooses one", 0);
    for (i = 0; i < 3; i++) { on_deck(0, S_SPELL); on_deck(0, S_DARK); }
    play(0, s_card(S_PAINFUL));
    check("one in the hand", duel.players[0].n_hand, 1);
    check("two and the Spell in the Graveyard", duel.players[0].n_grave, 3);
    check("the rest is in the Deck", duel.players[0].n_d, 3);
    duel.players[0].n_d = 0;
    for (i = 0; i < 12; i++) { on_deck(0, S_SPELL); }
    for (i = 0; i < 12; i++) { on_deck(0, S_DARK); }
    play(0, s_card(S_PAINFUL));
    for (i = 0; i < 9 && deck_is(0, i, S_SPELL); i++) {}
    check("and is shuffled", i < 9, 1);
    end();
    for (i = 0; i < 2; i++) {
        begin_shows(i ? "the opponent has said what the card is" : "the opponent has not said what the card is", i);
        in_turn_of(1);
        in_hand(1, s_card(S_SPELL));               /* the person answers 0, a monster, or 1, a Spell */
        play(1, s_card(S_QUIZ));
        check("the question", declared_kinds, 1 << 3);
        check("points", LP(1), i ? 7000 : 9000);
        end();
    }
    begin_shows("a hand stays revealed", 0);
    check("nobody sees it", duel_hand_revealed(1), 0);
    on_field(0, 6, s_card(S_EYE));
    check("the opponent's", duel_hand_revealed(1), 1);
    check("not the own", duel_hand_revealed(0), 0);
    duel.players[0].field[6].faceup = 0;
    check("not while it is Set", duel_hand_revealed(1), 0);
    end();
    for (i = 0; i < 2; i++) {
        begin_shows(i ? "the Level is the declared one" : "the Level is another one", i ? 4 : 5);
        in_turn_of(1);
        on_deck(1, S_SPELL); on_deck(1, S_LIGHT); on_deck(1, S_DARK);
        play(1, s_card(S_REASON));
        check("the question", declared_kinds, 1 << 10);
        check("on the field", monsters(1), !i);
        check("in the Graveyard", duel.players[1].n_grave, 1 + i);
        check("the Spell stays in the Deck", deck_is(1, 0, S_SPELL), 1);
        end();
    }
    for (i = 0; i < 2; i++) {
        begin_shows(i ? "a Set card is shown, a Trap is destroyed" : "a Set card is shown, a Spell stays", 0);
        on_field(0, 0, s_card(S_NINJA));
        set_by(1, 7, i ? S_TRAP : S_SPELL);
        choice = 16 + 7;
        activate(0, 0);
        check("the card", FIELD(1, 7) != 0, !i);
        check("it is still Set", i || duel.players[1].field[7].faceup == 0, 1);
        end();
    }
    begin_shows("a card takes the declared attribute", 1 << 3);
    on_field(0, 0, s_card(S_CHANGE)); on_field(0, 1, s_card(S_CHANGE));
    activate(0, 0);
    check("it has it", host_field_attribute(0, 0), 3);
    check("the other one does not", host_field_attribute(0, 1), 6);
    end();
}

/* ---- several cards chosen in one list, and actions that are only possible together. A file of their own (cards.js FILE i) */
enum { Q_DARK, Q_LIGHT, Q_BACK3, Q_COST3, Q_BOTH, Q_TWO, Q_MAYBE, Q_BRINGS, Q_UP_TO, Q_COME3, Q_FIELD, Q_DISCARD2, Q_THROWN, Q_DARK2 };
/* Spell k can be activated, by the person. */
static int can_use(int k)
{
    int n;

    on_field(0, 7, s_card(k));
    duel.players[0].field[7].faceup = 0;
    n = duel_0886AF00(0, 7, s_card(k)) != 0;
    duel.players[0].field[7].card.id = 0;
    return n;
}
static void begin_sequence(const char *name) { begin_shows(name, 0); together = asked = 0; stop_at = 0; answer = 1; }
static void sequences(void)
{
    int i;

    begin_sequence("three cards go back to the Deck, chosen together");
    for (i = 0; i < 4; i++) { in_grave(0, s_card(i & 1)); }
    play(0, s_card(Q_BACK3));
    check("one list", together, 1);
    check("the Deck", duel.players[0].n_d, 3);
    check("one is left, and the Spell", duel.players[0].n_grave, 2);
    end();
    begin_sequence("not with two");
    in_grave(0, s_card(Q_DARK)); in_grave(0, s_card(Q_DARK));
    check("it cannot be used", can_use(Q_BACK3), 0);
    in_grave(0, s_card(Q_DARK));
    check("now it can", can_use(Q_BACK3), 1);
    end();
    begin_sequence("the same as a cost");
    for (i = 0; i < 4; i++) { in_grave(0, s_card(i & 1)); }
    play(0, s_card(Q_COST3));
    check("one list", together, 1);
    check("the Deck, without the one that is drawn", duel.players[0].n_d, 2);
    check("the hand", duel.players[0].n_hand, 1);
    end();
    begin_sequence("up to five");
    for (i = 0; i < 4; i++) { in_grave(0, s_card(i & 1)); }
    stop_at = 2;
    play(0, s_card(Q_UP_TO));
    check("one list", together, 1);
    check("two are banished", duel.players[0].n_f, 2);
    end();
    begin_sequence("three monsters, with room for two");
    for (i = 0; i < 4; i++) { in_grave(0, s_card(i & 1)); }
    for (i = 0; i < 3; i++) { on_field(0, i, s_card(Q_DARK)); }
    check("it cannot be used", can_use(Q_COME3), 0);
    duel.players[0].field[2].card.id = 0;
    play(0, s_card(Q_COME3));
    check("with room for three they come", monsters(0), 5);
    check("one list", together, 1);
    end();
    begin_sequence("this card and then that one");
    on_deck(0, Q_DARK);
    check("one is not in the Deck", can_use(Q_BOTH), 0);
    check("nor two of the same", can_use(Q_TWO), 0);
    check("but one that does not need it", can_use(Q_MAYBE), 1);
    on_deck(0, Q_LIGHT);
    check("both are there", can_use(Q_BOTH), 1);
    check("still only one of the same", can_use(Q_TWO), 0);
    on_deck(0, Q_DARK2);
    check("two of the same", can_use(Q_TWO), 1);
    play(0, s_card(Q_TWO));
    check("both in the hand", duel.players[0].n_hand, 2);
    end();
    begin_sequence("the second uses what the first brings");
    on_deck(0, Q_DARK);
    check("it can be used", can_use(Q_BRINGS), 1);
    play(0, s_card(Q_BRINGS));
    check("the monster is there", monsters(0), 1);
    end();
    begin_sequence("the second is about the field");
    on_deck(0, Q_DARK);
    check("no monster of the opponent", can_use(Q_FIELD), 0);
    on_field(1, 1, s_card(Q_LIGHT));
    check("now there is one", can_use(Q_FIELD), 1);
    end();
    begin_sequence("two cards of the hand are discarded, not Tributed");
    in_hand(0, s_card(Q_THROWN)); in_hand(0, s_card(Q_THROWN)); in_hand(0, s_card(Q_LIGHT));
    play(0, s_card(Q_DISCARD2));
    check("one list", together, 1);
    check("each has been discarded", LP(0), 8000 + 2 * 1000 + 100);
    end();
}

/* ---- counters with a name. A file of their own (cards.js FILE j) */
enum { NC_DARK, NC_LIGHT, NC_SHOT, NC_SWAMP, NC_BURN, NC_CLOUD, NC_LORD, NC_ASKS, NC_ALIEN, NC_MOURNS, NC_CYCLONE, NC_SPELLS, NC_KEEPER, NC_PAYS, NC_THREE, NC_TWO, NC_HOLDER };
int host_named_counters(unsigned int p, int z);
int duel_slot_counter_1a90(unsigned int p, int z);
void duel_088CC594(unsigned int p, int z, int n, int id);
static void shot(int at) { choice = at; play(0, s_card(NC_SHOT)); }
static void named(void)
{
    int n;

    begin("two counters on a monster, and what they do");
    on_field(1, 1, s_card(NC_LIGHT)); on_field(1, 2, s_card(NC_DARK)); on_field(0, 7, s_card(NC_SWAMP));
    check("nothing yet", attack_of(1, 1), 1500);
    shot(16 + 1);
    check("two", host_named_counters(1, 1), 2);
    check("500 less for each", attack_of(1, 1), 500);
    check("it needs three to be stopped", host_slot_rule(1, 1, HOST_RULE_CANNOT_ATTACK), 0);
    check("not the other one", attack_of(1, 2) == 1000 && !host_slot_rule(1, 2, HOST_RULE_CANNOT_ATTACK) && host_named_counters(1, 2) == 0, 1);
    shot(16 + 1);
    check("four", host_named_counters(1, 1), 4);
    check("it cannot attack", host_slot_rule(1, 1, HOST_RULE_CANNOT_ATTACK), 1);
    duel.players[1].field[1].faceup = 0;
    check("none on a face-down card", host_named_counters(1, 1), 0);
    end();
    begin("they are removed, and counted");
    on_field(1, 1, s_card(NC_LIGHT)); on_field(1, 2, s_card(NC_DARK));
    check("nothing to choose", can_use(NC_BURN), 0);
    shot(16 + 1); shot(16 + 1);
    choice = 16 + 1;
    play(0, s_card(NC_BURN));
    check("none is left", host_named_counters(1, 1), 0);
    check("700 for each of four", LP(1), 8000 - 4 * 700);
    end();
    begin("one for each monster, two are paid");
    on_field(1, 1, s_card(NC_LIGHT));
    summon(0, 0, s_card(NC_CLOUD));
    check("two monsters", host_named_counters(0, 0), 2);
    duel.players[0].n_hand = 0;
    activate(0, 0);
    check("paid", host_named_counters(0, 0), 0);
    check("a card", duel.players[0].n_hand, 1);
    duel.turn++; duel_effects_tick(); settle();
    check("not without them", duel_0884F30C(3 << 21 | s_card(NC_CLOUD), CARD_UID(duel.players[0].field[0].card), 0), 0);
    end();
    begin("a Summon paid with counters of the whole field");
    on_field(1, 1, s_card(NC_LIGHT)); on_field(1, 2, s_card(NC_DARK));
    summon(0, 0, s_card(NC_CLOUD));                 /* three of another kind */
    shot(16 + 1);
    check("two are not enough", can_come(NC_LORD), 0);
    shot(16 + 2);
    check("four are", can_come(NC_LORD), 1);
    come(NC_LORD);
    check("it is there", where_is(0, s_card(NC_LORD)) >= 0, 1);
    check("one is left", host_named_counters(1, 1) + host_named_counters(1, 2), 1);
    end();
    begin("a Spell Card is paid with counters of the opponent's field");
    on_field(1, 1, s_card(NC_LIGHT)); on_field(1, 2, s_card(NC_DARK)); on_field(0, 1, s_card(NC_DARK));
    summon(0, 0, s_card(NC_CLOUD));
    shot(16 + 1); shot(1); shot(1);
    check("his two are not enough", can_use(NC_PAYS), 0);
    shot(16 + 2);
    check("four are", can_use(NC_PAYS), 1);
    n = host_named_counters(0, 0);
    play(0, s_card(NC_PAYS));
    check("paid", LP(0), 8500);
    check("three less", host_named_counters(1, 1) + host_named_counters(1, 2), 1);
    check("the others are still there", n > 0 && host_named_counters(0, 0) == n && host_named_counters(0, 1) == 4, 1);
    end();
    begin("a condition about all kinds, on one side");
    on_field(0, 0, s_card(NC_ASKS)); on_field(1, 1, s_card(NC_LIGHT));
    shot(16 + 1);
    check("two", duel_0884F30C(3 << 21 | s_card(NC_ASKS), CARD_UID(duel.players[0].field[0].card), 0), 0);
    choice = 16 + 1;
    play(0, s_card(NC_ALIEN));
    check("the game's own counter", duel_slot_counter_1a90(1, 1), 1);
    activate(0, 0);
    check("three", LP(0), 8100);
    end();
    begin("the game's list of effects ends at 512, each A-Counter is one");
    on_field(1, 1, s_card(NC_LIGHT));
    n = duel.turn;
    duel_088CC594(1, 1, 600, 0x1A90); settle();
    check("no more than there is room for", duel_slot_counter_1a90(1, 1) > 400 && duel_slot_counter_1a90(1, 1) <= 512, 1);
    check("what comes after the list is as it was", duel.turn, n);
    end();
    begin("a monster that had counters is destroyed");
    on_field(0, 7, s_card(NC_MOURNS)); on_field(1, 1, s_card(NC_LIGHT)); on_field(1, 2, s_card(NC_DARK));
    duel_088D1438(1, 2, 0, 0); settle();
    check("not this one", LP(0), 8000);
    shot(16 + 1);
    duel.players[0].n_hand = 0;
    choice = 16 + 1;
    play(0, s_card(NC_CYCLONE));
    check("this one", LP(0), 9000);
    check("a card for each counter it had", duel.players[0].n_hand, 2);
    end();
    begin("a card that comes back has none");
    on_field(1, 1, s_card(NC_LIGHT));
    shot(16 + 1);
    duel_088D1438(1, 1, 0, 0); settle();
    duel_0882619C(1, &duel.players[1].grave[duel.players[1].n_grave - 1], 1, 0, 0); settle();
    check("it is there", where_is(1, s_card(NC_LIGHT)) >= 0, 1);
    check("without counters", host_named_counters(1, where_is(1, s_card(NC_LIGHT))), 0);
    end();
    begin("Spell Counters only on cards that can hold them");
    on_field(0, 0, s_card(NC_DARK));
    check("not on this one", can_use(NC_SPELLS), 0);
    on_field(0, 1, s_card(NC_KEEPER));
    check("on this one", can_use(NC_SPELLS), 1);
    choice = 1;
    play(0, s_card(NC_SPELLS));
    check("three", duel_slot_e68a0(0, 1), 3);
    check("100 for each", attack_of(0, 1), 800);
    end();
    begin("a card with room for three counters: the others are not put");
    on_field(1, 1, s_card(NC_THREE));
    shot(16 + 1);
    check("two", host_named_counters(1, 1), 2);
    shot(16 + 1);
    check("two more, of which one fits", host_named_counters(1, 1), 3);
    check("a full card cannot be chosen", can_use(NC_SHOT), 0);
    on_field(1, 2, s_card(NC_DARK));
    check("another one can", can_use(NC_SHOT), 1);
    choice = 16 + 1;
    play(0, s_card(NC_BURN));
    check("without its counters", host_named_counters(1, 1), 0);
    shot(16 + 1);
    check("it has room again", host_named_counters(1, 1), 2);
    end();
    begin("the same of its own effect, and each kind by itself");
    on_field(0, 0, s_card(NC_THREE));
    shot(0); shot(0);
    check("full of one kind", host_named_counters(0, 0), 3);
    activate(0, 0);
    check("another kind has room", host_named_counters(0, 0), 5);
    duel.turn += 2; duel_effects_tick(); settle();
    activate(0, 0);
    check("up to three", host_named_counters(0, 0), 6);
    duel.turn += 2; duel_effects_tick(); settle();
    check("then its effect is not there", duel_0884F30C(3 << 21 | s_card(NC_THREE), CARD_UID(duel.players[0].field[0].card), 0), 0);
    end();
    begin("Spell Counters too: the game knows how many fit");
    on_field(0, 1, s_card(NC_HOLDER));
    check("there is room", can_use(NC_SPELLS), 1);
    choice = 1;
    play(0, s_card(NC_SPELLS));
    check("two of three", duel_slot_e68a0(0, 1), 2);
    check("so 200 more", attack_of(0, 1), 700);
    check("it is full", can_use(NC_SPELLS), 0);
    duel_088CC284(0, 1, 5); settle();
    check("nor can the game's own cards put more", duel_slot_e68a0(0, 1), 2);
    end();
    begin("a counter for each Spell stops at the most it can have");
    on_field(0, 0, s_card(NC_TWO)); on_field(1, 1, s_card(NC_DARK));
    shot(16 + 1);
    check("one", host_named_counters(0, 0), 1);
    shot(16 + 1);
    check("two", host_named_counters(0, 0), 2);
    shot(16 + 1); shot(16 + 1);
    check("not three", host_named_counters(0, 0), 2);
    end();
}

/* ---- Ritual and Fusion Summons in other ways. A file of their own (cards.js FILE k) */
enum { T_FOUR, T_THREE, T_SEVEN, T_KING, T_SAGE, T_RITE, T_DECK, T_TOMB, T_BOTH, T_SELF, T_RAVEN, T_DJINN, T_FUSED, T_SUPER, T_WORLD, T_MELD, T_ABYSS, T_ANY, T_PLAIN, T_ANY_TOMB };
static int deck_of(int p, int id) { DuelCard c = give(p, id); duel.players[p].zone_d[duel.players[p].n_d++] = c; return uid_of(c); }
static void banished_of(int p, int id) { duel.players[p].zone_f[duel.players[p].n_f++] = give(p, id); }
static int there(int k) { return where_is(0, s_card(k)) >= 0; }
static int can_ignite(int k, int z) { return duel_0884F30C(3 << 21 | s_card(k), CARD_UID(duel.players[0].field[z].card), 0); }
static void rites(void)
{
    begin_shows("Normal Monsters of the Deck, exactly the Level", 0);
    in_hand(0, s_card(T_KING)); deck_of(0, s_card(T_FOUR)); deck_of(0, s_card(T_FOUR)); deck_of(0, s_card(T_SELF));
    check("four and four are not seven", can_use(T_DECK), 0);
    duel.players[0].n_d = 0; deck_of(0, s_card(T_SELF)); deck_of(0, s_card(T_THREE));
    check("not with an Effect Monster", can_use(T_DECK), 0);
    duel.players[0].n_d = 0; in_hand(0, s_card(T_FOUR)); in_hand(0, s_card(T_THREE));
    check("nor with cards of the hand", can_use(T_DECK), 0);
    on_field(0, 0, s_card(T_FOUR)); on_field(0, 1, s_card(T_THREE));
    check("nor of the field", can_use(T_DECK), 0);
    duel.players[0].field[0].card.id = duel.players[0].field[1].card.id = 0;
    duel.players[0].n_hand = 0; in_hand(0, s_card(T_SAGE)); deck_of(0, s_card(T_SEVEN));
    check("seven is too much for four", can_use(T_DECK), 0);
    duel.players[0].n_hand = duel.players[0].n_d = 0; in_hand(0, s_card(T_KING)); deck_of(0, s_card(T_FOUR)); deck_of(0, s_card(T_FOUR)); deck_of(0, s_card(T_SELF));
    deck_of(0, s_card(T_THREE)); in_hand(0, s_card(T_KING));
    choice = -1;
    play(0, s_card(T_DECK));
    check("it comes", there(T_KING), 1);
    check("two went to the Graveyard, and the Spell", duel.players[0].n_grave, 3);
    check("the Effect Monster is in the Deck", duel.players[0].zone_d[0].id == s_card(T_SELF) || duel.players[0].zone_d[1].id == s_card(T_SELF), 1);
    check("the others are in the Deck", duel.players[0].n_d, 2);
    end();
    begin_shows("from the Graveyard, with cards of it: only LIGHT ones", 0);
    in_grave(0, s_card(T_SAGE)); in_grave(0, s_card(T_FOUR));
    check("it is DARK", can_use(T_TOMB), 0);
    duel.players[0].grave[0] = give(0, s_card(T_KING));
    check("four are too few", can_use(T_TOMB), 0);
    in_grave(0, s_card(T_THREE));
    play(0, s_card(T_TOMB));
    check("it comes", there(T_KING), 1);
    check("the materials are banished", duel.players[0].n_f, 2);
    end();
    begin_shows("with a monster of the opponent", 0);
    in_hand(0, s_card(T_KING)); on_field(1, 2, s_card(T_SEVEN));
    play(0, s_card(T_BOTH));
    check("it comes", there(T_KING), 1);
    check("his monster is banished", monsters(1) == 0 && duel.players[1].n_f == 1, 1);
    end();
    begin_shows("this card is one of the materials", 0);
    on_field(0, 0, s_card(T_SELF)); on_field(0, 1, s_card(T_SEVEN)); in_hand(0, s_card(T_KING));
    check("seven alone would be enough, but it has to be this one", can_ignite(T_SELF, 0), 0);
    duel.players[0].field[1].card = give(0, s_card(T_THREE));
    check("four and three", can_ignite(T_SELF, 0), 1);
    activate(0, 0);
    check("it comes", there(T_KING), 1);
    check("the next action is for it", attack_of(0, where_is(0, s_card(T_KING))), 2300);
    check("both are gone", monsters(0), 1);
    check("they are in the Graveyard", duel.players[0].n_grave == 2 && duel.players[0].n_f == 0, 1);
    end();
    begin_shows("one card is enough, for a LIGHT one", 0);
    in_hand(0, s_card(T_KING)); in_hand(0, s_card(T_RAVEN));
    duel.players[0].lp = 9000;
    check("not when its condition is not met", can_use(T_RITE), 0);
    duel.players[0].lp = 8000;
    check("the plain Ritual Spell too", can_use(T_RITE), 1);
    play(0, s_card(T_RITE));
    check("it comes", there(T_KING), 1);
    check("the hand is empty", duel.players[0].n_hand, 0);
    end();
    begin_shows("for a DARK one it is worth its Level", 0);
    in_hand(0, s_card(T_ABYSS)); in_hand(0, s_card(T_RAVEN));
    check("four for eight", can_use(T_RITE), 0);
    duel.players[0].n_hand = 0; in_hand(0, s_card(T_KING)); in_hand(0, s_card(T_DJINN));
    check("the one for the Graveyard is not enough alone", can_use(T_RITE), 0);
    duel.players[0].n_hand = 0;
    in_hand(0, s_card(T_SAGE)); in_hand(0, s_card(T_RAVEN));
    play(0, s_card(T_RITE));
    check("its own Level is enough here", there(T_SAGE), 1);
    end();
    begin_shows("one card is banished from the Graveyard for it", 0);
    in_hand(0, s_card(T_KING)); in_hand(0, s_card(T_THREE)); in_grave(0, s_card(T_FOUR));
    check("not with another card of the Graveyard", can_use(T_RITE), 0);
    in_hand(0, s_card(T_KING)); in_hand(0, s_card(T_THREE)); in_grave(0, s_card(T_DJINN));
    check("with this one", can_use(T_RITE), 1);
    play(0, s_card(T_RITE));
    check("it comes", there(T_KING), 1);
    check("banished", duel.players[0].n_f, 1);
    end();
    begin_shows("no card more than needed is given", 0);
    in_hand(0, s_card(T_SAGE)); in_hand(0, s_card(T_FOUR)); in_hand(0, s_card(T_THREE)); in_hand(0, s_card(T_SEVEN)); in_grave(0, s_card(T_DJINN));
    play(0, s_card(T_RITE));
    check("it comes", there(T_SAGE), 1);
    check("one or two cards", duel.players[0].n_hand >= 1, 1);
    end();
    begin("XZ-Tank Cannon with a Spell that can bring any");
    in_extra(0, 0x15F9); in_hand(0, 0x1580); on_field(0, 2, 0x15B3); choice = -1;
    check("a usual one cannot", can_use(T_PLAIN), 0); check("this one can", can_use(T_ANY), 1);
    play(0, s_card(T_ANY));
    check("it is there", where_is(0, 0x15F9) >= 0, 1); check("the hand", duel.players[0].n_hand, 0); check("the materials and the Spell", duel.players[0].n_grave, 3);
    end();
    begin("not with other materials");
    in_extra(0, 0x15F9); in_hand(0, 0x1580); on_field(0, 2, OLD);
    check("no", can_use(T_ANY), 0);
    end();
    begin("from the Graveyard");
    in_extra(0, 0x15F9); in_grave(0, 0x1580); in_grave(0, 0x15B3);
    play(0, s_card(T_ANY_TOMB));
    check("it is there", where_is(0, 0x15F9) >= 0, 1); check("both are banished", duel.players[0].n_f, 2);
    end();
    begin_shows("a Fusion with monsters of both fields", 0);
    in_extra(0, s_card(T_FUSED)); on_field(0, 0, s_card(T_FOUR)); on_field(1, 1, s_card(T_SEVEN));
    play(0, s_card(T_SUPER));
    check("it comes", there(T_FUSED), 1);
    check("his monster is gone", monsters(1) == 0 && duel.players[1].n_grave == 1, 1);
    end();
    begin_shows("a Fusion with banished cards", 0);
    in_extra(0, s_card(T_FUSED)); banished_of(0, s_card(T_FOUR));
    check("one is not enough", can_use(T_WORLD), 0);
    banished_of(0, s_card(T_THREE));
    play(0, s_card(T_WORLD));
    check("it comes", there(T_FUSED), 1);
    check("they are in the Deck", duel.players[0].n_d == 2 && duel.players[0].n_f == 0, 1);
    end();
    begin_shows("a Fusion with itself and a small monster", 0);
    in_extra(0, s_card(T_FUSED)); on_field(0, 0, s_card(T_MELD)); on_field(0, 1, s_card(T_SEVEN));
    check("not with a big one", can_ignite(T_MELD, 0), 0);
    duel.players[0].field[2].card = give(0, s_card(T_THREE)); duel.players[0].field[2].faceup = 1;
    activate(0, 0);
    check("it comes", there(T_FUSED), 1);
    check("the big one stays", where_is(0, s_card(T_SEVEN)) >= 0 && monsters(0) == 2, 1);
    end();
    begin_shows("it is always one of the materials", 0);
    in_extra(0, s_card(T_FUSED)); on_field(0, 1, s_card(T_FOUR)); on_field(0, 2, s_card(T_THREE)); on_field(0, 4, s_card(T_MELD));
    activate(0, 4);
    check("it comes", there(T_FUSED), 1);
    check("and this one went", there(T_MELD), 0);
    end();
}

/* ---- cards that equip themselves, monsters in the Spell and Trap Zone. A file of their own (cards.js FILE l) */
enum { W_DARK, W_LIGHT, W_TRAP, W_SNAKE, W_GHOST, W_CUFFS, W_BEAST, W_BLESSING, W_PROMISE, W_RETURN, W_SIRE };
static void wears(void)
{
    int z;

    begin_shows("a Trap goes on a monster", 0);
    check("not without a monster", can_use(W_TRAP), 0);
    on_field(1, 1, s_card(W_LIGHT)); on_field(1, 2, s_card(W_DARK));
    choice = 16 + 1;
    play(0, s_card(W_TRAP));
    check("500 less", attack_of(1, 1), 1000);
    check("it cannot attack", host_slot_rule(1, 1, HOST_RULE_CANNOT_ATTACK), 1);
    check("not the other one", attack_of(1, 2) == 1000 && !host_slot_rule(1, 2, HOST_RULE_CANNOT_ATTACK), 1);
    z = where_is(0, s_card(W_TRAP));
    check("the Trap stays", z >= 5 && duel.players[0].n_grave == 0, 1);
    duel_088D1438(1, 1, 0, 0); settle();
    check("it goes with the monster", where_is(0, s_card(W_TRAP)) < 0 && duel.players[0].n_grave == 1, 1);
    end();
    begin_shows("the monster is gone when the Trap resolves", 0);
    on_field(1, 1, s_card(W_LIGHT));
    choice = 16 + 1;
    play(0, s_card(W_TRAP));
    duel_088D1438(0, where_is(0, s_card(W_TRAP)), 0, 0); settle();
    check("without the Trap it has its ATK", attack_of(1, 1), 1500);
    end();
    begin_shows("a monster goes on one of the opponent, and comes back", 0);
    on_field(0, 0, s_card(W_SNAKE)); on_field(1, 1, s_card(W_LIGHT));
    choice = 16 + 1;
    activate(0, 0);
    z = where_is(0, s_card(W_SNAKE));
    check("it is in the Spell and Trap Zone", z >= 5 && z <= 9, 1);
    check("800 less", attack_of(1, 1), 700);
    check("no monster is left", monsters(0), 0);
    duel.turn += 2; duel_effects_tick(); settle();
    activate(0, z);
    check("it is a monster again", where_is(0, s_card(W_SNAKE)) >= 0 && where_is(0, s_card(W_SNAKE)) <= 4, 1);
    check("the other one has its ATK", attack_of(1, 1), 1500);
    end();
    begin_shows("from the Graveyard", 0);
    on_field(0, 0, s_card(W_DARK)); in_grave(0, s_card(W_GHOST));
    from_grave(s_card(W_GHOST));
    check("600 more", attack_of(0, 0), 1600);
    check("it left the Graveyard", duel.players[0].n_grave, 0);
    end();
    begin_shows("on the monster that destroyed it", 0);
    on_field(1, 1, s_card(W_LIGHT));
    on_field(0, 2, s_card(W_CUFFS));
    battle(0, 2, 1);
    check("1000 less", attack_of(1, 1), 500);
    end();
    begin_shows("destroyed, it is a Continuous Spell", 0);
    on_field(0, 0, s_card(W_BEAST));
    duel_088D1438(0, 0, 0, 0); settle();
    z = where_is(0, s_card(W_BEAST));
    check("it is there", z >= 5 && z <= 9, 1);
    duel.turn += 2; duel_effects_tick(); settle();
    check("it stays, without its effects", where_is(0, s_card(W_BEAST)) == z && !duel_0884F30C(3 << 21 | z << 16 | s_card(W_BEAST), CARD_UID(duel.players[0].field[z].card), 0), 1);
    end();
    begin_shows("two are placed, and Summoned", 0);
    in_grave(0, s_card(W_DARK)); in_grave(0, s_card(W_LIGHT));
    choice = -1;
    check("none is there yet", can_use(W_PROMISE), 0);
    play(0, s_card(W_BLESSING));
    check("two", (where_is(0, s_card(W_DARK)) >= 5) + (where_is(0, s_card(W_LIGHT)) >= 5), 2);
    play(0, s_card(W_PROMISE));
    check("two monsters", monsters(0), 2);
    end();
    begin_shows("a monster comes back, with the Trap on it", 0);
    banished_of(0, s_card(W_LIGHT));
    choice = -1;
    play(0, s_card(W_RETURN));
    check("it came", monsters(0), 1);
    z = where_is(0, s_card(W_RETURN));
    check("the Trap is on it", z >= 5, 1);
    duel_088D1438(0, z < 0 ? 5 : z, 0, 0); settle();
    check("without the Trap it is destroyed", monsters(0), 0);
    end();
    begin_shows("a monster of the Deck goes on another monster", 0);
    on_field(0, 0, s_card(W_SIRE)); on_field(0, 1, s_card(W_DARK)); deck_of(0, s_card(W_LIGHT));
    choice = 1;
    activate(0, 0);
    check("500 more", attack_of(0, 1), 1500);
    check("not for itself", attack_of(0, 0), 800);
    check("the Deck is empty", duel.players[0].n_d, 0);
    end();
}

/* ---- a throw with an action for each result. A file of their own (cards.js FILE m) */
enum { X_DARK, X_CUP, X_GAMBLER, X_HUNTER, X_HEADS, X_EITHER, X_DID };
static void throw_it(int n, int k) { while (n--) duel_rand(1000); choice = 16 + 1; play(0, s_card(k)); }
static void throws(void)
{
    int n, seen = 0, won, r;

    for (n = 0; n < 40 && seen != 3; n++) {
        begin_shows("heads for me, tails for the other", 0);
        throw_it(n, X_CUP);
        check("one of the two", LP(0) + LP(1), 16200);
        seen |= LP(0) == 8200 ? 1 : LP(1) == 8200 ? 2 : 4;
        end();
    }
    begin_shows("both have happened", 0); check("never something else", seen, 3); end();
    for (n = seen = 0; n < 80 && seen != 15; n++) {
        begin_shows("three coins", 0);
        on_field(1, 1, s_card(X_DARK));
        throw_it(n, X_GAMBLER);
        r = (8000 - LP(1)) / 300;
        check("0 to 3 heads", r >= 0 && r <= 3 && LP(1) == 8000 - 300 * r, 1);
        check("three destroy all", monsters(1), r != 3);
        check("none or two give 500", LP(0), r == 0 || r == 2 ? 8500 : 8000);
        seen |= 1 << r;
        end();
    }
    begin_shows("each number of heads has happened", 0); check("all four", seen, 15); end();
    for (n = seen = 0; n < 80 && seen != 126; n++) {
        begin_shows("a die: the target is destroyed on 2 to 5", 0);
        on_field(1, 1, s_card(X_DARK));
        throw_it(n, X_HUNTER);
        r = (LP(0) - 8000) / 100;
        check("1 to 6", r >= 1 && r <= 6, 1);
        check("destroyed", monsters(1), r == 1 || r == 6);
        seen |= 1 << r;
        end();
    }
    begin_shows("each number has happened", 0); check("all six", seen, 126); end();
    begin_shows("can it be used", 0);
    check("nothing to destroy on heads", can_use(X_HEADS), 0);
    check("but something on tails", can_use(X_EITHER), 1);
    on_field(1, 1, s_card(X_DARK));
    check("now there is", can_use(X_HEADS), 1);
    end();
    for (n = seen = 0; n < 40 && seen != 3; n++) {
        begin_shows("and if you do: of the last action that was done", 0);
        throw_it(n, X_DID);
        won = LP(0) == 9100 && LP(1) == 8000;
        check("both, or the damage", won || (LP(0) == 8100 && LP(1) == 7900), 1);
        seen |= won ? 1 : 2;
        end();
    }
    begin_shows("the two results of it", 0); check("both", seen, 3); end();
}

/* ---- cards with the name of another one. A file of their own (cards.js FILE n) */
enum { Y_IT, Y_QUEEN, Y_WIGHT, Y_ASKS, Y_TAKES, Y_COPY, Y_GIVES, Y_LIGHT, Y_FUSED, Y_POLY, Y_IF, Y_EACH, Y_RED, Y_OLD, Y_SEALED, Y_UNSEALED, Y_CONTACT };
int duel_0882662C(unsigned int p, int id);                       /* monster id can come from the hand by the Tribute of a certain monster */
int duel_0885EBC8(DuelAct *a, unsigned int p, int z);            /* the three "Hex-Sealed Fusion" monsters: this one can be given up */
int duel_088671D0(DuelAct *a);                                   /* and their effect, step by step */
void duel_088BAB94(unsigned int p, int b);                       /* the Fusion Monsters it offers */
extern int duel_w_08914904;
extern int duel_w_08919638, duel_w_08919640, duel_w_08919650, duel_w_08919654;
extern unsigned int duel_w_0891964C;
extern struct { unsigned int n; DuelCard cards[512]; } duel_w_08915258;
#define RED_DARKNESS 0x1894
#define BUSTER_BLADER_TRIBUTE 0x1982                             /* and one that asks for the Dark Magician */
/* The game's own list for the Hex-Sealed monster of player 0 offers monster k. The tables that lead there are on the disc. */
static int hex_offers(int k)
{
    unsigned int i;

    duel_w_08915258.n = 0;
    duel_088BAB94(0, SUBSTITUTE);
    for (i = 0; i < duel_w_08915258.n; i++) if (duel_w_08915258.cards[i].id == s_card(k)) return 1;
    return 0;
}
/* The monster in zone z is given up for it. */
static void given_up(DuelAct *a, int z)
{
    duel_w_08914904 = 4; duel_w_08919638 = 1; duel_w_08919640 = 0xB; duel_w_0891964C = 0; duel_w_08919650 = z; duel_w_08919654 = 0;
    duel_088671D0(a);
}
int duel_count_faceup_name(unsigned int p, int id);
int duel_grave_find_name(unsigned int p, int id);
static void called(void)
{
    begin_shows("its name on the field", 0);
    on_field(0, 0, s_card(Y_LIGHT)); on_field(0, 1, s_card(Y_WIGHT));
    check("not these", can_use(Y_ASKS), 0);
    on_field(0, 2, s_card(Y_QUEEN));
    check("this one", can_use(Y_ASKS), 1);
    check("the game's own question", duel_count_faceup_name(0, s_card(Y_IT)), 1);
    check("not its old name", duel_count_faceup_name(0, s_card(Y_QUEEN)), 0);
    duel.players[0].field[2].faceup = 0;
    check("face-down it has none", duel_count_faceup_name(0, s_card(Y_IT)), 0);
    end();
    begin_shows("its name in the Graveyard", 0);
    in_grave(0, s_card(Y_LIGHT)); in_grave(0, s_card(Y_IF));
    check("not these", can_use(Y_TAKES) || duel_grave_find_name(0, s_card(Y_IT)) >= 0, 0);
    in_grave(0, s_card(Y_WIGHT));
    check("the game's own question", duel_grave_find_name(0, s_card(Y_IT)), 2);
    choice = -1;
    play(0, s_card(Y_TAKES));
    check("this one comes to the hand", duel.players[0].n_hand == 1 && duel.players[0].hand[0].id == s_card(Y_WIGHT), 1);
    end();
    begin_shows("the name of a card of the Graveyard, for this turn", 0);
    on_field(0, 0, s_card(Y_COPY)); in_grave(0, s_card(Y_IT));
    choice = -1;
    activate(0, 0);
    check("it has it", duel_count_faceup_name(0, s_card(Y_IT)), 1);
    duel.turn++; duel_effects_tick(); settle();
    check("and no more", duel_count_faceup_name(0, s_card(Y_IT)) == 0 && duel_count_faceup_name(0, s_card(Y_COPY)) == 1, 1);
    end();
    begin_shows("a name that is given, as long as it is there", 0);
    on_field(1, 1, s_card(Y_LIGHT)); on_field(1, 2, s_card(Y_COPY));
    choice = 16 + 1;
    play(0, s_card(Y_GIVES));
    duel.turn += 3; duel_effects_tick(); settle();
    check("only this one", duel_count_faceup_name(1, s_card(Y_IT)) == 1 && duel_count_faceup_name(1, s_card(Y_LIGHT)) == 0, 1);
    on_field(0, 0, s_card(Y_LIGHT));
    choice = 0;
    play(0, s_card(Y_GIVES));
    check("mine too", can_use(Y_ASKS), 1);
    duel.players[0].field[0].faceup = 0;
    check("not face-down", can_use(Y_ASKS), 0);
    duel_088D1438(1, 1, 0, 0); settle();
    duel_0882619C(1, &duel.players[1].grave[duel.players[1].n_grave - 1], 1, 0, 0); settle();
    check("when it comes back it has its own", duel_count_faceup_name(1, s_card(Y_LIGHT)), 1);
    end();
    begin_shows("Fusion Materials by that name", 0);
    choice = -1;
    in_extra(0, s_card(Y_FUSED)); on_field(0, 0, s_card(Y_LIGHT)); on_field(0, 1, s_card(Y_WIGHT));
    check("not with these", can_use(Y_POLY), 0);
    on_field(0, 2, s_card(Y_QUEEN));
    check("with one of the field", can_use(Y_POLY), 1);
    duel.players[0].field[2].card.id = duel.players[0].field[1].card.id = 0;
    in_grave(0, s_card(Y_WIGHT));
    check("with one of the Graveyard", can_use(Y_POLY), 1);
    play(0, s_card(Y_POLY));
    check("it comes", there(Y_FUSED), 1);
    end();
    begin_shows("a condition", 0);
    on_field(0, 0, s_card(Y_IF));
    check("not yet", duel_count_faceup_name(0, s_card(Y_IT)), 0);
    duel.players[0].lp = 3000;
    check("now", duel_count_faceup_name(0, s_card(Y_IT)), 1);
    end();
    begin_shows("two with one name are one", 0);
    on_field(0, 0, s_card(Y_IT)); on_field(0, 1, s_card(Y_QUEEN)); on_field(0, 2, s_card(Y_LIGHT));
    play(0, s_card(Y_EACH));
    check("two names", LP(0), 8200);
    end();
    begin_shows("a monster of the game that comes by the Tribute of a certain one", 0);
    on_field(0, 0, s_card(Y_LIGHT));
    check("not this one", duel_0882662C(0, RED_DARKNESS), 0);
    on_field(0, 1, s_card(Y_RED));
    check("one with its name", duel_0882662C(0, RED_DARKNESS), 1);
    check("another name is asked for", duel_0882662C(0, BUSTER_BLADER_TRIBUTE), 0);
    duel.players[0].field[1].faceup = 0;
    check("face-down it has its own", duel_0882662C(0, RED_DARKNESS), 0);
    end();
    begin_shows("The Hex-Sealed Fusion monsters and a Fusion Monster of the player", 0);
    in_extra(0, s_card(Y_SEALED)); in_extra(0, s_card(Y_UNSEALED));
    {
        DuelAct a = { 0 };
        int self = on_field(0, 2, SUBSTITUTE);

        a.id = SUBSTITUTE; a.uid = self; a.player = 0; a.zone = 2; a.w[0] = s_card(Y_SEALED);
        on_field(0, 0, s_card(Y_LIGHT));
        check("no material", hex_offers(Y_SEALED), 0);
        on_field(0, 1, s_card(Y_OLD));
        check("one that has the name of a material", hex_offers(Y_SEALED), 1);
        check("not one that takes no substitute", hex_offers(Y_UNSEALED), 0);
        check("this one is given up", duel_0885EBC8(&a, 0, 1), 1);
        check("not these", duel_0885EBC8(&a, 0, 0) || duel_0885EBC8(&a, 0, 2), 0);
        given_up(&a, 1);
        check("that was all", a.w[2] == 1 && duel_w_08914904 == 5, 1);
        settle();
        check("it is gone", FIELD(0, 1), 0);
        on_field(0, 1, OLD + 1);
        check("no more than it needs", duel_0885EBC8(&a, 0, 1), 0);
        check("the other material does too", hex_offers(Y_SEALED), 1);
    }
    end();
    begin_shows("contact fusion with that name", 0);
    {
        int uid = in_extra(0, s_card(Y_CONTACT));

        on_field(0, 0, s_card(Y_LIGHT)); on_field(0, 1, s_card(Y_IT));
        check("not with these", duel_08828740(0, uid), 0);
        on_field(0, 2, s_card(Y_OLD));
        check("with this one", duel_08828740(0, uid) & 4, 4);
    }
    end();
}

/* ---- Gemini monsters. A file of their own (cards.js FILE o) */
enum { G_DARK, G_BLAZE, G_GIANT, G_WAKES, G_COUNTS, G_HIDES };
static void next_turn(void) { duel.turn += 2; duel.players[0].flags &= ~(1u << 17); duel_effects_tick(); duel_0886BCDC(); settle(); }
static int where_in_grave(int id) { int i; for (i = duel.players[0].n_grave - 1; i > 0 && duel.players[0].grave[i].id != id; i--) {} return i; }
static void geminis(void)
{
    begin_shows("a Normal Monster until it is Normal Summoned again", 0);
    summon(0, 0, s_card(G_BLAZE)); duel_0886BCDC(); settle();
    check("no effect", attack_of(0, 0), 1000);
    check("no rule", host_slot_rule(0, 0, HOST_RULE_NOT_TARGETED), 0);
    duel.players[0].flags |= 1u << 17;
    check("the Normal Summon of this turn is used", can_ignite(G_BLAZE, 0), 0);
    next_turn();
    activate(0, 0); duel_0886BCDC(); settle();
    check("the effect", attack_of(0, 0), 1700);
    check("the rule", host_slot_rule(0, 0, HOST_RULE_NOT_TARGETED), 1);
    check("the Normal Summon is used", duel.players[0].flags >> 17 & 1, 1);
    check("no life points for that", LP(0), 8000);
    next_turn();
    activate(0, 0);
    check("its other effect by hand", LP(0), 8200);
    check("not a third time", attack_of(0, 0), 1700);
    end();
    begin_shows("a Spell does it, without a Normal Summon", 0);
    on_field(0, 0, s_card(G_DARK));
    check("not another monster", can_use(G_WAKES), 0);
    on_field(0, 1, s_card(G_BLAZE)); duel.players[0].flags |= 1u << 17;
    choice = 1;
    play(0, s_card(G_WAKES)); duel_0886BCDC(); settle();
    check("the effect", attack_of(0, 1), 1700);
    check("it is awake", can_use(G_WAKES), 0);
    end();
    begin_shows("it counts as a Normal Monster", 0);
    on_field(0, 0, s_card(G_BLAZE)); in_grave(0, s_card(G_GIANT)); in_grave(0, s_card(G_DARK));
    play(0, s_card(G_COUNTS));
    check("three", LP(0), 8300);
    choice = 0;
    play(0, s_card(G_WAKES));
    play(0, s_card(G_COUNTS));
    check("two more", LP(0), 8500);
    end();
    begin_shows("what happens when it is destroyed", 0);
    on_field(0, 0, s_card(G_GIANT));
    duel_088D1438(0, 0, 0, 0); settle();
    check("nothing as a Normal Monster", LP(0), 8000);
    on_field(0, 0, s_card(G_GIANT));
    choice = 0;
    play(0, s_card(G_WAKES));
    duel_088D1438(0, 0, 0, 0); settle();
    check("its effect as an Effect Monster", LP(0), 9000);
    from_grave(s_card(G_GIANT));
    check("in the Graveyard it has none", LP(0), 9000);
    end();
    begin_shows("the same after a battle", 0);
    on_field(0, 0, s_card(G_GIANT)); on_field(1, 1, s_card(G_DARK));
    battle(0, 0, 1);
    check("nothing as a Normal Monster", LP(0) == 8000 && monsters(0) == 0, 1);
    on_field(0, 0, s_card(G_GIANT)); on_field(1, 1, s_card(G_DARK));
    choice = 0;
    play(0, s_card(G_WAKES));
    battle(0, 0, 1);
    check("its effect", LP(0) == 9000 && monsters(0) == 0, 1);
    end();
    begin_shows("it comes back as a Normal Monster", 0);
    on_field(0, 0, s_card(G_BLAZE));
    choice = 0;
    play(0, s_card(G_WAKES));
    duel_088D1438(0, 0, 0, 0); settle();
    duel_0882619C(0, &duel.players[0].grave[where_in_grave(s_card(G_BLAZE))], 1, 0, 0); settle(); duel_0886BCDC(); settle();
    check("no effect", attack_of(0, where_is(0, s_card(G_BLAZE))), 1000);
    duel.players[0].flags |= 1u << 17;
    check("nor by hand", can_ignite(G_BLAZE, where_is(0, s_card(G_BLAZE))), 0);
    end();
    begin_shows("face-down it sleeps again", 0);
    on_field(0, 0, s_card(G_BLAZE));
    choice = 0;
    play(0, s_card(G_WAKES));
    play(0, s_card(G_HIDES));
    duel.players[0].field[0].faceup = 1; duel_0886BCDC(); settle();
    check("no effect", attack_of(0, 0), 1000);
    end();
}

/* ---- zones. A file of their own (cards.js FILE p) */
enum { ZN_DARK, ZN_KNIGHT, ZN_MIST, ZN_STORM, ZN_STAYS, ZN_HIDES };
int duel_count_free_st_zones(unsigned int p);
int duel_count_free_monster_zones(unsigned int p);
int duel_zone_usable(unsigned int p, unsigned int z);
static void zones(void)
{
    int z;

    begin_shows("two Monster Zones of the opponent are closed", 0);
    on_field(1, 4, s_card(ZN_DARK));
    summon(0, 2, s_card(ZN_KNIGHT));
    check("two of four", duel_count_free_monster_zones(1), 2);
    check("one with a monster is not among them", duel_zone_usable(1, 4) != 0 && !duel_zone_usable(1, 0) && !duel_zone_usable(1, 3), 1);
    check("not mine", duel_count_free_monster_zones(0), 4);
    check("nor his Spell and Trap Zones", duel_count_free_st_zones(1), 5);
    duel_088D1438(0, 2, 0, 0); settle();
    check("they are open when it is gone", duel_count_free_monster_zones(1), 4);
    duel_0882619C(0, &duel.players[0].grave[duel.players[0].n_grave - 1], 1, 0, 0); settle();
    check("when it comes back it closes two, not four", duel_count_free_monster_zones(1), 2);
    end();
    begin_shows("all Spell and Trap Zones", 0);
    summon(0, 2, s_card(ZN_MIST));
    check("none is free", duel_count_free_st_zones(0) + duel_count_free_st_zones(1), 0);
    check("the Monster Zones are", duel_count_free_monster_zones(1), 5);
    end();
    begin_shows("face-down it closes nothing", 0);
    summon(0, 2, s_card(ZN_KNIGHT));
    duel.players[0].field[2].faceup = 0;
    check("five", duel_count_free_monster_zones(1), 5);
    end();
    begin_shows("the column of a card, from both sides", 0);
    on_field(0, 1, s_card(ZN_STORM));
    for (z = 0; z < 5; z++) { on_field(1, z, s_card(ZN_DARK)); on_field(1, 5 + z, s_card(ZN_STAYS)); }
    on_field(0, 0, s_card(ZN_DARK)); on_field(0, 6, s_card(ZN_STAYS)); on_field(0, 5, s_card(ZN_STAYS));
    duel.players[1].field[8].faceup = 0;
    check("one monster of his", attack_of(0, 1), 1400);
    activate(0, 1);
    check("his monster and his Set card", duel.players[1].field[3].card.id == 0 && duel.players[1].field[8].card.id == 0, 1);
    check("my card behind it", duel.players[0].field[6].card.id, 0);
    check("no other one", duel.players[0].n_grave == 1 && duel.players[1].n_grave == 2 && monsters(0) == 2, 1);
    check("the ATK is less now", attack_of(0, 1), 900);
    end();
}

/* ---- what players cannot do, and who chooses. A file of their own (cards.js FILE q) */
enum { LM_DARK, LM_LIGHT, LM_BIG_LIGHT, LM_BIG_DARK, LM_WIND, LM_DARK_MACHINE, LM_NO_TRIBUTE, LM_NO_QUICK, LM_NO_DARK_EFFECT, LM_ONE_ATTRIBUTE, LM_ONE_RACE,
       LM_SPELL, LM_QUICK, LM_DARK_USES, LM_LIGHT_USES, LM_GEAR, LM_TRAP, LM_THEY_CHOOSE };
int host_forbids_card(unsigned int p, int id);
int host_forbids_summon(unsigned int p, int id, int what);
static unsigned int comes(int p, int k) { unsigned int r = duel_08827DA4(p, in_hand(p, s_card(k)), 1, 0); duel.players[p].n_hand--; return r; }
static void limits(void)
{
    int n;

    begin_shows("no Tribute Summon but of dark monsters", 0);
    on_field(0, 2, s_card(LM_WIND)); on_field(0, 3, s_card(LM_WIND));
    check("a light one can come before", comes(0, LM_BIG_LIGHT) >> 4 & 1, 1);
    on_field(1, 2, s_card(LM_NO_TRIBUTE));
    check("it can only be Set", comes(0, LM_BIG_LIGHT), 0x40);
    check("a dark one can come", comes(0, LM_BIG_DARK) >> 4 & 1, 1);
    check("and one without Tributes", comes(0, LM_LIGHT) >> 4 & 1, 1);
    end();
    begin_shows("no Quick-Play Spells", 0);
    on_field(0, 2, s_card(LM_NO_QUICK));
    check("not that one", host_forbids_card(1, s_card(LM_QUICK)), 1);
    check("another Spell", host_forbids_card(1, s_card(LM_SPELL)), 0);
    check("nor a Trap", host_forbids_card(1, s_card(LM_TRAP)), 0);
    check("not its own player", host_forbids_card(0, s_card(LM_QUICK)), 0);
    end();
    begin_shows("no effects of dark monsters", 0);
    on_field(1, 2, s_card(LM_NO_DARK_EFFECT));
    on_field(0, 1, s_card(LM_DARK_USES)); on_field(0, 2, s_card(LM_LIGHT_USES));
    check("a dark one", can_ignite(LM_DARK_USES, 1) != 0, 0);
    check("a light one", can_ignite(LM_LIGHT_USES, 2) != 0, 1);
    end();
    begin_shows("one attribute for each player", 0);
    on_field(0, 0, s_card(LM_DARK)); on_field(0, 1, s_card(LM_LIGHT)); on_field(0, 2, s_card(LM_DARK_MACHINE));
    on_field(1, 0, s_card(LM_WIND)); on_field(1, 1, s_card(LM_BIG_DARK)); on_field(1, 2, s_card(LM_WIND)); on_field(1, 3, s_card(LM_WIND));
    duel.players[1].field[2].faceup = duel.players[1].field[3].faceup = 0;
    play(0, s_card(LM_ONE_ATTRIBUTE)); settle();
    check("of mine the dark ones stay, there are more", duel.players[0].field[0].card.id != 0 && duel.players[0].field[1].card.id == 0 && duel.players[0].field[2].card.id != 0, 1);
    check("of his the strongest, and the Set one", duel.players[1].field[0].card.id == 0 && duel.players[1].field[1].card.id != 0 && duel.players[1].field[2].card.id != 0, 1);
    check("they are in the Graveyard", duel.players[0].n_grave == 1 && duel.players[1].n_grave == 1, 1);
    check("no other attribute can come", duel_card_dfac8(0, s_card(LM_LIGHT), 0), 0);
    check("nor with a Normal Summon", comes(0, LM_LIGHT), 0x40);
    check("the same one can", duel_card_dfac8(0, s_card(LM_DARK_MACHINE), 0) != 0 && (comes(0, LM_DARK) >> 4 & 1), 1);
    end();
    begin_shows("one Type for the opponent", 0);
    on_field(0, 0, s_card(LM_DARK)); on_field(0, 1, s_card(LM_WIND)); on_field(1, 0, s_card(LM_DARK)); on_field(1, 1, s_card(LM_WIND)); on_field(1, 2, s_card(LM_LIGHT));
    play(0, s_card(LM_ONE_RACE)); settle();
    check("mine stay, his are two", monsters(0) * 10 + monsters(1), 22);
    check("without monsters any can come", (duel_088D1438(1, 0, 0, 0), duel_088D1438(1, 2, 0, 0), settle(), duel_card_dfac8(1, s_card(LM_WIND), 0) != 0), 1);
    end();
    begin_shows("no Spells and Traps when it attacks", 0);
    on_field(0, 2, s_card(LM_GEAR)); on_field(1, 6, s_card(LM_TRAP)); duel.players[1].field[6].faceup = 0;
    check("before it can", host_forbids_card(1, s_card(LM_TRAP)), 0);
    respond = 6;
    battle(0, 2, -1);
    check("nobody answers", responded, 0);
    check("the damage", LP(1), 8000 - 1900);
    end();
    begin_shows("another one can be answered", 0);
    on_field(0, 2, s_card(LM_GEAR)); on_field(0, 3, s_card(LM_DARK)); on_field(1, 6, s_card(LM_TRAP)); duel.players[1].field[6].faceup = 0;
    respond = 6;
    battle(0, 3, -1);
    check("no damage", LP(1), 8000);
    end();
    for (n = 0; n < 2; n++) {
        begin_shows("the opponent chooses what happens", 0);
        on_field(0, 2, s_card(LM_THEY_CHOOSE));
        answer = n;
        duel_player_type[0] = 1;                   /* the player with the card is the computer: the other one is asked */
        duel_player_type[1] = 0;
        activate(0, 2);
        check("asked", asked, 1);
        check("the first with a yes", LP(1), n ? 7300 : 8000);
        check("the other with a no", LP(0), n ? 8000 : 8900);
        end();
    }
    {
        int seen[2] = { 0, 0 };

        for (n = 0; n < 24; n++) {                 /* one of the two each time; weighed, always the better one for it, else not always the same */
            host_computer_votes = n < 4 ? 3 : 0;
            begin_shows("the computer chooses", 0);
            for (int k = 0; k < n; k++) duel_rand(1000); /* begin() starts the numbers anew */
            on_field(0, 2, s_card(LM_THEY_CHOOSE));
            activate(0, 2);
            check("nobody is asked, one of the two", asked == 0 && (LP(1) == 7300) != (LP(0) == 8900), 1);
            check("the one that is worse for the other player", n >= 4 || LP(0) == 8900, 1);
            seen[LP(0) == 8900]++;
            end();
        }
        host_computer_votes = 3;
        begin_shows("the computer takes any", 0);
        check("both happen", seen[0] > 2 && seen[1] > 2, 1);
        end();
    }
}

/* ---- monsters that copy others. A file of their own (cards.js FILE r) */
enum { CP_PLAIN, CP_BANISH, CP_STAYS, CP_LP, CP_HOLDS, CP_ANSWERS, CP_DIES, CP_BY_NAME, CP_INSTEAD, CP_NEXT };
static void lies(int k) { duel.players[0].grave[duel.players[0].n_grave++] = give(0, s_card(k)); }
static int does(int z) { int i; for (i = 0; i <= CP_NEXT; i++) if (field_get_card(0, z) == s_card(i)) return i; return -1; }
int duel_field_same_name(unsigned int p, int z, int id);
static void copies(void)
{
    begin_shows("it banishes a monster and has its effects in this turn", 0);
    on_field(0, 2, s_card(CP_BANISH)); lies(CP_LP);
    check("itself", does(2), CP_BANISH);
    activate(0, 2);
    check("the other is banished", duel.players[0].n_f, 1);
    check("it is the other", does(2), CP_LP);
    check("the name", duel_field_same_name(0, 2, s_card(CP_LP)) != 0 && !duel_field_same_name(0, 2, s_card(CP_BANISH)), 1);
    check("its own ATK", attack_of(0, 2), 700);
    activate(0, 2);
    check("the effect of the other", LP(0), 8500);
    next_turn();
    check("in the next turn it is itself", does(2), CP_BANISH);
    end();
    begin_shows("without a monster it cannot", 0);
    on_field(0, 2, s_card(CP_BANISH));
    check("no", can_ignite(CP_BANISH, 2) != 0, 0);
    end();
    begin_shows("what holds, for as long as it is on the field", 0);
    on_field(0, 2, s_card(CP_STAYS)); on_field(1, 1, s_card(CP_HOLDS));
    choice = 16 + 1;
    check("before", attack_of(0, 2), 750);
    check("no prohibition from it", host_forbidden(1, HOST_FORBID_TRAPS), 0);
    activate(0, 2);
    check("the ATK of the other effect, not of its own", attack_of(0, 2), 1100);
    check("the rule", host_slot_rule(0, 2, HOST_RULE_DIRECT_ATTACK) != 0, 1);
    check("the prohibition", host_forbidden(1, HOST_FORBID_TRAPS), 1);
    check("the rule of the whole card", host_slot_rule(0, 2, HOST_RULE_PIERCING), 1);
    next_turn();
    check("it stays", does(2), CP_HOLDS);
    duel.players[0].field[2].faceup = 0;
    check("face-down it is itself", does(2), CP_STAYS);
    duel.players[0].field[2].faceup = 1;
    duel.players[0].field[2].flags |= 32;
    check("negated it has nothing", attack_of(0, 2), 700);
    duel.players[0].field[2].flags &= ~32;
    duel_088D1438(0, 2, 0, 0); settle();
    check("it leaves as itself", duel.players[0].grave[0].id, s_card(CP_STAYS));
    check("with its own effect", LP(1), 8000 - 150);
    duel_0882619C(0, &duel.players[0].grave[0], 1, 0, 0); settle();
    check("and comes back as itself", monsters(0) == 1 && (does(0) == CP_STAYS || does(1) == CP_STAYS || does(2) == CP_STAYS || does(3) == CP_STAYS || does(4) == CP_STAYS), 1);
    end();
    begin_shows("a moment of the other", 0);
    on_field(0, 2, s_card(CP_BANISH)); lies(CP_ANSWERS); on_field(1, 3, s_card(CP_PLAIN));
    activate(0, 2);
    duel_088D1438(1, 3, 0, 0); settle();
    check("it answers", LP(0), 8200);
    end();
    begin_shows("what happens to it in the Graveyard is its own", 0);
    on_field(0, 2, s_card(CP_BANISH)); lies(CP_DIES);
    activate(0, 2);
    duel_088D1438(0, 2, 0, 0); settle();
    check("no damage", LP(1), 8000);
    end();
    begin_shows("instead of being destroyed", 0);
    on_field(0, 2, s_card(CP_BANISH)); lies(CP_INSTEAD);
    activate(0, 2);
    duel_088D1438(0, 2, 1, OLD); settle();
    check("it stays", does(2), CP_INSTEAD);
    check("and that happens", LP(0), 8300);
    end();
    begin_shows("effects about a name find it", 0);
    on_field(0, 2, s_card(CP_BANISH)); lies(CP_LP);
    activate(0, 2);
    on_field(1, 1, s_card(CP_BY_NAME));
    check("they find it", (duel.turn_player = 1, duel_0884F30C(1u << 31 | 3 << 21 | 1 << 16 | s_card(CP_BY_NAME), uid_of(duel.players[1].field[1].card), 0)) != 0, 1);
    settle();
    check("it is destroyed", duel.players[0].field[2].card.id, 0);
    end();
    begin_shows("until the end of the next turn", 0);
    on_field(0, 2, s_card(CP_NEXT)); on_field(1, 1, s_card(CP_LP));
    choice = 16 + 1;
    activate(0, 2);
    duel.turn++;
    check("in the turn of the opponent", does(2), CP_LP);
    duel.turn++;
    check("no longer", does(2), CP_NEXT);
    end();
    begin_shows("a card of the game", 0);
    on_field(0, 2, s_card(CP_STAYS)); on_field(1, 1, OLD);
    choice = 16 + 1;
    activate(0, 2);
    check("the game takes it for that one", field_get_card(0, 2), OLD);
    check("nothing of its own", attack_of(0, 2), 700);
    end();
}

/* ---- a throw the card remembers, Set again, damage and life points. A file of their own (cards.js FILE s) */
enum { TH_PLAIN, TH_COIN, TH_DIE, TH_SCARECROW, TH_NURSE, TH_EFFECTS_HEAL, TH_BATTLE_HEALS, TH_NO_GAIN, TH_DOUBLE_GAIN, TH_TAKES_GAIN, TH_GAIN, TH_BURN, TH_SPELL_AGAIN, TH_TURN };
static void singles(void)
{
    int n, seen[2] = { 0, 0 }, high = 0, low = 0;

    for (n = 0; n < 12; n++) {
        begin_shows("a coin when it is Summoned, and what holds goes by it", 0);
        for (int k = 0; k < n; k++) duel_rand(1000);
        summon(0, 2, s_card(TH_COIN));
        check("heads or tails", attack_of(0, 2) == 1500 || attack_of(0, 2) == 700, 1);
        seen[attack_of(0, 2) == 1500]++;
        end();
    }
    for (n = 0; n < 12; n++) {
        begin_shows("a die: 5 or 6", 0);
        for (int k = 0; k < n; k++) duel_rand(1000);
        summon(0, 2, s_card(TH_DIE));
        attack_of(0, 2) == 1500 ? high++ : low++;
        end();
    }
    begin_shows("without a throw neither holds", 0);
    check("both sides have come", seen[0] > 0 && seen[1] > 0, 1);
    check("high and low", high > 0 && low > 0 && low > high, 1);
    on_field(0, 2, s_card(TH_COIN));
    check("not thrown yet", attack_of(0, 2), 1000);
    end();
    begin_shows("a throw is forgotten when it leaves", 0);
    summon(0, 2, s_card(TH_COIN));
    duel_088D1438(0, 2, 0, 0); settle();
    on_field(0, 3, s_card(TH_PLAIN));
    duel.players[0].field[1] = duel.players[0].field[3];
    duel.players[0].field[1].card = duel.players[0].grave[0]; duel.players[0].n_grave = 0;
    check("the same card, without a throw", attack_of(0, 1), 1000);
    end();
    begin_shows("the Trap is Set again", 0);
    on_field(0, 6, s_card(TH_SCARECROW)); duel.players[0].field[6].faceup = 0;
    on_field(1, 2, OLD); on_field(1, 3, OLD);
    duel.turn_player = 1; respond = 6;
    battle(1, 2, -1);
    check("the attack is negated", LP(0), 8000);
    check("it is there, face-down", duel.players[0].field[6].card.id == s_card(TH_SCARECROW) && !duel.players[0].field[6].faceup, 1);
    check("not in the Graveyard", duel.players[0].n_grave, 0);
    check("it is one that was Set in this turn", duel.players[0].field[6].flags >> 20 & 1, 1);
    check("and not a used one", duel.players[0].field[6].flags >> 2 & 1, 0);
    responded = 0; respond = 6;
    battle(1, 3, -1);
    check("not twice in a turn", responded, 0);
    check("damage", LP(0), 6800);
    end();
    begin_shows("and works again in a later turn", 0);
    on_field(0, 6, s_card(TH_SCARECROW)); duel.players[0].field[6].faceup = 0;
    on_field(1, 2, OLD); on_field(1, 3, OLD);
    duel.turn_player = 1; respond = 6;
    battle(1, 2, -1);
    check("the attack is negated", LP(0), 8000);
    check("it is there, face-down", duel.players[0].field[6].card.id == s_card(TH_SCARECROW) && !duel.players[0].field[6].faceup, 1);
    check("not in the Graveyard", duel.players[0].n_grave, 0);
    next_turn(); duel.players[0].field[6].flags &= ~(1u << 20); on_field(1, 4, OLD); responded = 0; respond = 6;
    battle(1, 4, -1);
    check("answered", responded, 1);
    check("but in a later one", LP(0), 8000);
    end();
    begin_shows("a Spell is Set again", 0);
    play(0, s_card(TH_SPELL_AGAIN)); settle();
    check("the effect", LP(0), 8100);
    check("no Graveyard", duel.players[0].n_grave, 0);
    end();
    begin_shows("a gain of the opponent is damage", 0);
    on_field(0, 2, s_card(TH_NURSE));
    duel_088C5424(1, 600); settle();
    check("damage", LP(1), 7400);
    duel_088C5424(0, 600); settle();
    check("not mine", LP(0), 8600);
    play(0, s_card(TH_BURN)); settle();
    check("damage stays damage", LP(1), 7000);
    end();
    begin_shows("effect damage is gained", 0);
    on_field(1, 2, s_card(TH_EFFECTS_HEAL));
    play(0, s_card(TH_BURN)); settle();
    check("gained", LP(1), 8400);
    on_field(0, 1, OLD);
    battle(0, 1, 2);
    check("battle damage is not", LP(1), 8400 - 300);
    end();
    begin_shows("battle damage is gained", 0);
    on_field(1, 2, s_card(TH_BATTLE_HEALS)); on_field(0, 1, OLD);
    battle(0, 1, 2);
    check("once", LP(1), 8300);
    play(0, s_card(TH_BURN)); settle();
    check("effect damage is not", LP(1), 7900);
    end();
    begin_shows("nobody gains", 0);
    on_field(1, 2, s_card(TH_NO_GAIN));
    play(0, s_card(TH_GAIN)); settle();
    check("nothing", LP(0), 8000);
    end();
    begin_shows("gains are doubled", 0);
    on_field(0, 2, s_card(TH_DOUBLE_GAIN));
    play(0, s_card(TH_GAIN)); settle();
    check("doubled", LP(0), 8800);
    end();
    begin_shows("the other one gains it", 0);
    on_field(1, 2, s_card(TH_TAKES_GAIN));
    play(0, s_card(TH_GAIN)); settle();
    check("he does", LP(1) * 10 + LP(0), 84000 + 8000);
    end();
    begin_shows("damage and gain turned at the same time do not go on for ever", 0);
    on_field(1, 2, s_card(TH_EFFECTS_HEAL)); on_field(0, 2, s_card(TH_NURSE));
    play(0, s_card(TH_BURN)); settle();
    check("it ends, turned once", LP(1), 8400);
    duel_088C5424(1, 600); settle();
    check("a gain too", LP(1), 7800);
    end();
    begin_shows("in this turn only", 0);
    play(0, s_card(TH_TURN)); settle();
    duel_088C4730(0, 500, 1, 0); settle();
    check("gained", LP(0), 8500);
    duel_088C5424(0, 100); settle();
    check("a gain stays a gain", LP(0), 8600);
    next_turn();
    duel_088C4730(0, 500, 1, 0); settle();
    check("damage", LP(0), 8100);
    end();
}

/* ---- effects given to monsters. A file of their own (cards.js FILE t) */
enum { GV_PLAIN, GV_DESTROYS, GV_REVIVES, GV_TURN, GV_WATCHES, GV_BATTLES, GV_OWN, GV_AURA };
static void gifts(void)
{
    begin_shows("a monster of the game gets an effect, and the Spell is gone", 0);
    on_field(0, 2, OLD); on_field(1, 1, s_card(GV_PLAIN)); choice = 2;
    play(0, s_card(GV_DESTROYS)); settle();
    check("the Spell is in the Graveyard", duel.players[0].grave[0].id, s_card(GV_DESTROYS));
    battle(0, 2, 1);
    check("the other is destroyed", monsters(1), 0);
    check("the effect", LP(0), 8700);
    end();
    begin_shows("a bonus that goes by a condition", 0);
    lies(GV_PLAIN);
    play(0, s_card(GV_REVIVES)); settle();
    check("it is there", monsters(0), 1);
    {
        int z = duel.players[0].field[2].card.id ? 2 : duel.players[0].field[1].card.id ? 1 : duel.players[0].field[3].card.id ? 3 : duel.players[0].field[0].card.id ? 0 : 4;

        check("not yet", attack_of(0, z), 1000);
        duel.players[0].lp = 1500;
        check("now", attack_of(0, z), 1500);
        check("and the rule", host_slot_rule(0, z, HOST_RULE_PIERCING), 1);
        next_turn();
        check("in a later turn too", attack_of(0, z), 1500);
        duel.players[0].lp = 3000;
        check("not any more", attack_of(0, z) * 10 + host_slot_rule(0, z, HOST_RULE_PIERCING), 10000);
        duel.players[0].lp = 1500;
        duel.players[0].field[z].flags |= 32;
        check("negated it has nothing", attack_of(0, z), 1000);
        duel.players[0].field[z].flags &= ~32;
        duel_088D1438(0, z, 0, 0); settle();
        duel_0882619C(0, &duel.players[0].grave[duel.players[0].n_grave - 1], 1, 0, 0); settle();
        check("when it comes back it is without", monsters(0) == 1 && attack_of(0, 0) != 1500 && attack_of(0, 1) != 1500 && attack_of(0, 2) != 1500, 1);
    }
    end();
    begin_shows("until the end of the turn", 0);
    on_field(0, 2, s_card(GV_PLAIN)); choice = 2;
    play(0, s_card(GV_TURN)); settle();
    check("more", attack_of(0, 2), 1300);
    battle(0, 2, -1);
    check("when it attacks", LP(0), 8100);
    next_turn();
    check("over", attack_of(0, 2), 1000);
    end();
    begin_shows("phases and other cards", 0);
    on_field(0, 2, OLD); on_field(1, 1, OLD); choice = 2;
    play(0, s_card(GV_WATCHES)); settle();
    duel_088D1438(1, 1, 0, 0); settle();
    check("another card is destroyed", LP(0), 8200);
    on_field(1, 3, OLD);
    duel_088D1438(1, 3, 0, 0); settle();
    check("and another one", LP(0), 8400);
    host_given_phase(0, 2); settle();
    check("in the Standby Phase", LP(0), 9000);
    end();
    begin_shows("a prohibition and battle damage", 0);
    on_field(0, 2, OLD); choice = 2;
    play(0, s_card(GV_BATTLES)); settle();
    check("no Traps", host_forbidden(1, HOST_FORBID_TRAPS), 1);
    battle(0, 2, -1);
    check("damage, once", LP(0), 8300);
    end();
    begin_shows("besides its own, once each", 0);
    on_field(0, 2, s_card(GV_OWN)); on_field(1, 1, s_card(GV_PLAIN)); choice = 2;
    play(0, s_card(GV_DESTROYS)); settle();
    battle(0, 2, 1);
    check("both", LP(0), 8800);
    end();
    begin_shows("the same gift twice is one", 0);
    on_field(0, 2, OLD); choice = 2;
    play(0, s_card(GV_TURN)); settle(); choice = 2;
    play(0, s_card(GV_TURN)); settle();
    check("once", attack_of(0, 2), 1500);
    end();
    begin_shows("what it gives reaches others, and is not the giver's", 0);
    on_field(0, 1, s_card(GV_AURA)); on_field(0, 2, OLD); on_field(0, 3, s_card(GV_PLAIN)); choice = 2;
    check("before", attack_of(0, 3), 1000);
    activate(0, 1);
    check("the others", attack_of(0, 3) * 10000 + attack_of(0, 1), 10400940);
    check("not itself", attack_of(0, 2), 1200);
    duel_088D1438(0, 1, 0, 0); settle();
    check("also without the giver", attack_of(0, 3), 1040);
    end();
}

/* ---- what a monster can be Tributed or used for, Tributes of the opponent's field, and effects by hand of a Trap. A file of their own (cards.js FILE u) */
enum { TU_PLAIN, TU_PAYS, TU_PAYS_DARK, TU_TRAP, TU_SPELL, TU_DRAGON_ONLY, TU_NO_COST, TU_HIGH_BEAST, TU_HIGH_DRAGON, TU_RITE_BEAST, TU_RITE_DRAGON, TU_RITE_SPELL, TU_MATERIAL, TU_FUSED_BEAST, TU_FUSED_DRAGON, TU_FUSES,
       TU_LAW, TU_FOR_SPELLS, TU_SPELL_PAYS, TU_RITE_FREE };
void duel_088C87A8(unsigned int p, int z, unsigned short id, unsigned short a, unsigned short b);
int duel_tributable(unsigned int p, unsigned int q, int z);
#define SOUL_EXCHANGE 0x13EB
static void exchanged(int z) { duel_088C87A8(1, z, SOUL_EXCHANGE, 1, 0); settle(); check("the game lets it be Tributed", duel_tributable(0, 1, z) != 0, 1); }
int duel_0886B0E4(unsigned int w, int uid, int x);
static int by_hand(int z, int k) { return duel_0886B0E4(3u << 21 | z << 16 | s_card(k), CARD_UID(duel.players[0].field[z].card), 0) != 0; }
static void uses(void)
{
    int n;

    begin_shows("Soul Exchange: a monster of the opponent pays the cost", 0);
    on_field(0, 0, s_card(TU_PAYS)); on_field(1, 1, s_card(TU_PLAIN)); on_field(1, 2, s_card(TU_PLAIN));
    check("not without it: only itself", duel_tributable(0, 1, 2), 0);
    exchanged(2); choice = 16 + 2;
    activate(0, 0);
    check("paid", LP(0), 8500);
    check("with that monster", FIELD(1, 2) == 0 && FIELD(1, 1) != 0 && monsters(0) == 1, 1);
    check("into its Graveyard", duel.players[1].n_grave, 1);
    end();
    begin_shows("without Soul Exchange the monsters of the opponent cannot pay", 0);
    on_field(0, 0, s_card(TU_PAYS_DARK)); on_field(1, 2, s_card(TU_PLAIN));
    check("no cost", by_hand(0, TU_PAYS_DARK), 0);
    exchanged(2);
    check("now it has one", by_hand(0, TU_PAYS_DARK), 1);
    duel.players[1].field[2].faceup = 0;
    check("nobody knows a face-down one", by_hand(0, TU_PAYS_DARK), 0);
    end();
    begin_shows("the computer pays with it too", 0);
    duel_player_type[0] = 1;
    on_field(0, 0, s_card(TU_PAYS_DARK)); on_field(1, 2, s_card(TU_PLAIN)); exchanged(2);
    activate(0, 0);
    check("paid", LP(0) == 8500 && FIELD(1, 2) == 0, 1);
    duel_player_type[0] = 0;
    end();
    begin_shows("Soul Exchange and a Ritual Summon by an effect of the player's cards", 0);
    in_hand(0, s_card(TU_RITE_BEAST)); on_field(1, 2, s_card(TU_PLAIN));
    check("not without it", can_use(TU_RITE_FREE), 0);
    exchanged(2);
    play(0, s_card(TU_RITE_FREE));
    check("it comes", there(TU_RITE_BEAST) && FIELD(1, 2) == 0, 1);
    end();

    begin_shows("a Continuous Trap and the Main Phase", 0);
    on_field(0, 6, s_card(TU_TRAP)); on_field(0, 7, s_card(TU_SPELL)); respond = -1;
    check("in the own Main Phase", by_hand(6, TU_TRAP) && by_hand(7, TU_SPELL), 1);
    activate(0, 6);
    check("it does it", LP(0), 8200);
    duel_effects_tick(); duel.turn += 2; settle();
    duel.phase = 3;
    check("not in the Battle Phase", by_hand(6, TU_TRAP) || by_hand(7, TU_SPELL), 0);
    duel.phase = 1;
    check("nor in the Standby Phase", by_hand(6, TU_TRAP) || by_hand(7, TU_SPELL), 0);
    duel.phase = 4;
    check("in Main Phase 2", by_hand(6, TU_TRAP) && by_hand(7, TU_SPELL), 1);
    duel.phase = 2; duel.turn_player = 1;
    check("not in the turn of the opponent", by_hand(6, TU_TRAP) || by_hand(7, TU_SPELL), 0);
    duel.turn_player = 0;
    end();

    begin_shows("only for the Tribute Summon of a Dragon, and for nothing else", 0);
    on_field(0, 0, s_card(TU_DRAGON_ONLY)); on_field(0, 1, s_card(TU_PAYS));
    n = in_hand(0, s_card(TU_HIGH_BEAST));
    duel.players[0].field[1].card.id = 0;
    check("not for a Beast", offers(0, n), 0);
    n = in_hand(0, s_card(TU_HIGH_DRAGON));
    check("for a Dragon", offers(0, n), 3);
    on_field(0, 3, s_card(TU_PLAIN));
    n = duel.players[0].hand[0].uid_hi * 2 + duel.players[0].hand[0].owner; choice = -1; answer = 1;
    check("the Beast takes the other one", normal(0, n, 0) && FIELD(0, 0) == s_card(TU_DRAGON_ONLY), 1);
    n = duel.players[0].hand[0].uid_hi * 2 + duel.players[0].hand[0].owner; choice = -1; answer = 1;
    check("the Dragon takes it", normal(0, n, 0) && FIELD(0, 0) != s_card(TU_DRAGON_ONLY), 1);
    end();
    begin_shows("the computer knows it too", 0);
    duel_player_type[0] = 1;
    on_field(0, 0, s_card(TU_DRAGON_ONLY)); on_field(0, 3, s_card(TU_PLAIN));
    n = in_hand(0, s_card(TU_HIGH_BEAST));
    check("the other one", normal(0, n, 0) && FIELD(0, 0) == s_card(TU_DRAGON_ONLY), 1);
    duel_player_type[0] = 0;
    end();
    begin_shows("and it pays no cost, nor is a material", 0);
    on_field(0, 0, s_card(TU_PAYS_DARK)); on_field(0, 1, s_card(TU_DRAGON_ONLY));
    check("no cost", by_hand(0, TU_PAYS_DARK), 0);
    duel.players[0].field[0].card.id = 0;
    in_hand(0, s_card(TU_RITE_DRAGON));
    check("no Ritual Summon", can_use(TU_RITE_SPELL) || can_use(TU_RITE_FREE), 0);
    duel.players[0].n_hand = 0; in_hand(0, s_card(TU_PLAIN)); in_extra(0, s_card(TU_FUSED_DRAGON));
    check("no Fusion Summon", can_use(TU_FUSES), 0);
    duel.players[0].field[1].faceup = 0;
    check("face-down it says nothing", can_use(TU_FUSES), 1);
    end();
    begin_shows("never for a cost, but for the rest", 0);
    on_field(0, 0, s_card(TU_NO_COST)); on_field(0, 1, s_card(TU_PAYS_DARK));
    check("no cost", by_hand(1, TU_PAYS_DARK), 0);
    n = in_hand(0, s_card(TU_HIGH_BEAST)); choice = -1; answer = 1;
    check("a Tribute Summon", normal(0, n, 0) && where_is(0, s_card(TU_NO_COST)) < 0, 1);
    end();
    begin_shows("a material only for Dragons", 0);
    on_field(0, 1, s_card(TU_MATERIAL)); in_hand(0, s_card(TU_RITE_BEAST));
    check("not for a Beast", can_use(TU_RITE_SPELL) || can_use(TU_RITE_FREE), 0);
    in_hand(0, s_card(TU_RITE_DRAGON));
    duel.players[0].hand[0] = duel.players[0].hand[1]; duel.players[0].n_hand = 1;
    check("for a Dragon", can_use(TU_RITE_SPELL) && can_use(TU_RITE_FREE), 1);
    play(0, s_card(TU_RITE_SPELL));
    check("it comes", there(TU_RITE_DRAGON), 1);
    end();
    begin_shows("and a Fusion Material only for Dragons", 0);
    on_field(0, 1, s_card(TU_MATERIAL)); in_hand(0, s_card(TU_PLAIN)); in_extra(0, s_card(TU_FUSED_BEAST));
    check("not for a Beast", can_use(TU_FUSES), 0);
    in_extra(0, s_card(TU_FUSED_DRAGON));
    check("for a Dragon", can_use(TU_FUSES), 1);
    play(0, s_card(TU_FUSES));
    check("the Dragon comes, not the Beast", there(TU_FUSED_DRAGON) && !there(TU_FUSED_BEAST), 1);
    end();
    begin_shows("and it can be Tributed for the rest", 0);
    on_field(0, 0, s_card(TU_PAYS_DARK)); on_field(0, 1, s_card(TU_MATERIAL)); choice = 1;
    check("a cost", by_hand(0, TU_PAYS_DARK), 1);
    end();
    begin_shows("a card says it of the monsters of the field", 0);
    on_field(0, 1, s_card(TU_PLAIN)); on_field(0, 7, s_card(TU_LAW));
    n = in_hand(0, s_card(TU_HIGH_BEAST));
    check("not for a Beast", offers(0, n), 0);
    n = in_hand(0, s_card(TU_HIGH_DRAGON));
    check("for a Dragon", offers(0, n), 3);
    duel.players[0].field[7].faceup = 0;
    check("without the card for both", offers(0, uid_of(duel.players[0].hand[0])), 3);
    end();
    begin_shows("only for the costs of Spells, as long as a condition is met", 0);
    on_field(0, 0, s_card(TU_PAYS_DARK)); on_field(0, 1, s_card(TU_FOR_SPELLS));
    check("not of a monster", by_hand(0, TU_PAYS_DARK), 0);
    duel.players[0].lp = 9500;
    check("the condition", by_hand(0, TU_PAYS_DARK), 1);
    duel.players[0].lp = 8100;
    duel.players[0].field[0].card.id = 0;
    play(0, s_card(TU_SPELL_PAYS));
    check("of a Spell", LP(0) == 8800 && monsters(0) == 0, 1);
    end();
}

/* ---- the computer weighs what the player's own cards do (include/host_computer.h). A file of their own (cards.js FILE v) */
enum { HC_WEAK, HC_STRONG, HC_BOTH, HC_BURN, HC_DRAWS, HC_ONE, HC_DEAR, HC_OPTION, HC_EITHER, HC_STOPS, HC_THROWS_AWAY, HC_HEALS, HC_ALL, HC_NOTHING, HC_FREE, HC_STAYS, HC_JUDGE, HC_WASTE, HC_SMALL };
int duel_0880EA18(unsigned int p);
extern int duel_w_08913EC4;
/* The computer's Main Phase: 1 when it has used something. */
extern int duel_w_08919650, duel_w_08919654;
static int acts(void)
{
    int r, z, i;

    duel_player_type[0] = 1;
    r = host_computer_acts(0);
    z = duel_w_08919650;
    i = duel_w_08919654;
    if (r && z == 0xB) {                           /* what the turn does with the choice */
        int uid = uid_of(duel.players[0].hand[i]), id = duel.players[0].hand[i].id;

        z = duel_088C7548(0, i, 1);
        settle();
        duel_0884F398((unsigned)z << 16 | id, uid);
        settle();
    } else if (r) {
        activate(0, z);
    }
    return r;
}
static int used(int k) { int i; for (i = 0; i < (int)duel.players[0].n_grave; i++) if (duel.players[0].grave[i].id == s_card(k)) return 1; return 0; }
static void weighs(void)
{
    begin_shows("it destroys all monsters when the opponent loses more", 0);
    in_hand(0, s_card(HC_BOTH)); on_field(0, 0, s_card(HC_WEAK)); on_field(1, 1, s_card(HC_STRONG));
    check("used", acts() && used(HC_BOTH) && monsters(1) == 0, 1);
    end();
    begin_shows("not when it loses more itself, nor for nothing", 0);
    in_hand(0, s_card(HC_BOTH)); on_field(0, 0, s_card(HC_STRONG)); on_field(1, 1, s_card(HC_WEAK));
    check("kept", acts(), 0);
    duel.players[0].field[0].card.id = 0; duel.players[1].field[1].card.id = 0; on_field(0, 0, s_card(HC_NOTHING));
    check("still", acts(), 0);
    end();
    begin_shows("it wins when it can", 0);
    in_deck(0, 10); in_hand(0, s_card(HC_DRAWS)); in_hand(0, s_card(HC_BURN)); duel.players[1].lp = 800;
    check("the burn, not the draw", acts() && used(HC_BURN) && !used(HC_DRAWS), 1);
    end();
    begin_shows("otherwise the draw comes first", 0);
    in_deck(0, 10); in_hand(0, s_card(HC_BURN)); in_hand(0, s_card(HC_DRAWS));
    check("the draw", acts() && used(HC_DRAWS) && !used(HC_BURN), 1);
    end();
    begin_shows("not when no card is left to draw", 0);
    duel.players[0].n_d = 1; in_hand(0, s_card(HC_DRAWS));
    check("kept", acts(), 0);
    end();
    begin_shows("the strongest target", 0);
    in_hand(0, s_card(HC_ONE)); on_field(1, 0, s_card(HC_WEAK)); on_field(1, 1, s_card(HC_STRONG)); on_field(1, 3, s_card(HC_WEAK));
    check("used", acts(), 1);
    check("that one", FIELD(1, 1) == 0 && monsters(1) == 2, 1);
    end();
    begin_shows("it does not know a face-down monster", 0);
    in_hand(0, s_card(HC_ONE)); on_field(1, 0, s_card(HC_ALL)); duel.players[1].field[0].faceup = 0; duel.players[1].field[0].pos = 1; on_field(1, 1, s_card(HC_STRONG));
    check("the one it sees", acts() && FIELD(1, 1) == 0 && FIELD(1, 0) != 0, 1);
    end();
    begin_shows("too dear", 0);
    in_hand(0, s_card(HC_DEAR)); duel.players[0].lp = 3000;
    check("kept", acts(), 0);
    duel.players[1].lp = 500;
    check("but not to win", acts() && used(HC_DEAR), 1);
    end();
    begin_shows("a card of the hand for a weak monster is too much", 0);
    on_field(0, 0, s_card(HC_THROWS_AWAY)); in_hand(0, s_card(HC_STRONG)); on_field(1, 0, s_card(HC_NOTHING));
    check("kept", acts(), 0);
    on_field(1, 1, s_card(HC_STRONG));
    check("for a strong one not", acts() && FIELD(1, 1) == 0 && FIELD(1, 0) != 0, 1);
    end();
    begin_shows("the better of two actions", 0);
    in_hand(0, s_card(HC_EITHER));
    check("used", acts() && LP(1) == 6000, 1);
    end();
    begin_shows("you can: only when it is good", 0);
    duel_player_type[0] = 1; on_field(0, 0, s_card(HC_STRONG));
    summon(0, 2, s_card(HC_OPTION));
    check("its own monster stays", monsters(0), 2);
    on_field(1, 0, s_card(HC_STRONG));
    summon(0, 3, s_card(HC_OPTION));
    check("the opponent's does not", monsters(1) == 0 && monsters(0) == 3, 1);
    end();
    begin_shows("a Set Trap is not used in the Main Phase", 0);
    on_field(0, 6, s_card(HC_FREE)); duel.players[0].field[6].faceup = 0; on_field(1, 0, s_card(HC_STRONG));
    check("it waits", acts(), 0);
    end();
    begin_shows("a link is stopped for what it does, not for what it has cost", 0);
    on_field(1, 1, s_card(HC_JUDGE));
    play(0, s_card(HC_BURN));
    check("no damage", LP(1), 8000);
    end();
    begin_shows("a card that harms its own player is not stopped", 0);
    on_field(1, 1, s_card(HC_JUDGE));
    play(0, s_card(HC_WASTE));
    check("damage", LP(0), 7500);
    end();
    begin_shows("also one that does less than it has cost", 0);
    on_field(1, 1, s_card(HC_JUDGE));
    play(0, s_card(HC_SMALL));
    check("no damage", LP(1), 8000);
    end();
    begin_shows("once per turn is once", 0);
    on_field(0, 1, s_card(HC_HEALS));
    check("used", acts() && LP(0) > 8000, 1);
    check("not again", acts(), 0);
    end();
    begin_shows("a monster that attacks every monster: the plan of the attacks ends", 0);
    on_field(0, 0, s_card(HC_ALL)); on_field(0, 1, s_card(HC_ALL)); on_field(1, 0, s_card(HC_STAYS)); on_field(1, 1, s_card(HC_STAYS));
    duel_player_type[0] = 1; duel_w_08913EC4 = 0;
    check("damage", duel_0880EA18(0) > 0, 1);
    end();
}

/* include/host_think.h: no copy of the duel here, so the computer does not try its moves; tests/game-duel/arena.c does */
int host_duel_memory(int i, void **at, unsigned int *size) { return 0; }
void *host_duel_copy(int i, unsigned int size) { return 0; }
unsigned int host_duel_clock(void) { return 0; }
/* ---- monsters that stand for a Fusion Material, as King of the Swamp. A file of their own (cards.js FILE w) */
enum { FS_PLAIN, FS_REPLACED, FS_ONLY, FS_BY_TYPE, FS_FUSES, FS_FROM_GRAVE, FS_THREE };
static void stands(void)
{
    begin_shows("a substitute for one named material", 0);
    in_extra(0, s_card(FS_REPLACED)); in_hand(0, OLD); in_hand(0, SUBSTITUTE);
    check("it can be used", can_use(FS_FUSES), 1);
    choice = -1; play(0, s_card(FS_FUSES));
    check("it comes", there(FS_REPLACED), 1);
    check("both are gone", duel.players[0].n_hand, 0);
    end();
    begin_shows("for either of them, and from the field", 0);
    in_extra(0, s_card(FS_REPLACED)); on_field(0, 1, SUBSTITUTE); in_hand(0, OLD + 1);
    choice = -1; play(0, s_card(FS_FUSES));
    check("it comes", there(FS_REPLACED) && FIELD(0, 1) != SUBSTITUTE, 1);
    end();
    begin_shows("one at most", 0);
    in_extra(0, s_card(FS_REPLACED)); in_hand(0, SUBSTITUTE); in_hand(0, SUBSTITUTE);
    check("not two", can_use(FS_FUSES), 0);
    in_hand(0, s_card(FS_PLAIN));
    check("the other has to be the right one", can_use(FS_FUSES), 0);
    in_hand(0, OLD);
    check("now", can_use(FS_FUSES), 1);
    end();
    begin_shows("not without the choice", 0);
    in_extra(0, s_card(FS_ONLY)); in_hand(0, OLD); in_hand(0, SUBSTITUTE);
    check("no", can_use(FS_FUSES), 0);
    in_hand(0, OLD + 1);
    check("with its own materials", can_use(FS_FUSES), 1);
    end();
    begin_shows("with its own materials it still works", 0);
    in_extra(0, s_card(FS_REPLACED)); in_hand(0, OLD); in_hand(0, OLD + 1);
    choice = -1; play(0, s_card(FS_FUSES));
    check("it comes", there(FS_REPLACED), 1);
    end();
    begin_shows("not for a material asked for by its Type; as itself it can be one", 0);
    in_extra(0, s_card(FS_BY_TYPE)); in_hand(0, s_card(FS_PLAIN)); in_hand(0, SUBSTITUTE);
    check("it stands for nothing", can_use(FS_FUSES), 0);
    end();
    begin_shows("a material that is any monster, and one it stands for", 0);
    in_extra(0, s_card(FS_THREE)); in_hand(0, SUBSTITUTE); in_hand(0, SUBSTITUTE); in_hand(0, OLD);
    check("one as itself, one as a substitute", can_use(FS_FUSES), 1);
    choice = -1; play(0, s_card(FS_FUSES));
    check("it comes", there(FS_THREE) && duel.players[0].n_hand == 0, 1);
    end();
    begin_shows("from the Graveyard, by a Spell that takes them there", 0);
    in_extra(0, s_card(FS_REPLACED)); in_grave(0, OLD); in_grave(0, SUBSTITUTE);
    check("it can be used", can_use(FS_FROM_GRAVE), 1);
    end();
    begin_shows("one whose effects are negated stands for nothing", 0);
    in_extra(0, s_card(FS_REPLACED)); on_field(0, 1, SUBSTITUTE); in_hand(0, OLD);
    duel.players[0].field[1].flags |= 1 << 5;
    check("no", can_use(FS_FUSES), 0);
    end();
}

/* ---- one menu for a choice (include/host_choices.h), and the attacks of the computer (include/host_battle.h). A file of their own (cards.js FILE x) */
enum { BX_COSTS, BX_FIVE, BX_FIFTEEN, BX_STRONG, BX_STRONGEST, BX_GOOD, BX_TINY, BX_PUNISHES, BX_REVENGE, BX_GROWS, BX_ONCE, BX_REMOVES };
#define SKILL_DRAIN 0x166C
#define LILY 0x13A7
int duel_can_attack(unsigned int p, int z, int arg);
int duel_direct_attack_kind(unsigned int p, int z, int arg);
int duel_can_attack_target(unsigned int p, int z, unsigned int q, int i, int arg);
unsigned int duel_zone_faceup(unsigned int p, int z, int i);
int duel_hand_locked(unsigned int p);
extern volatile int host_hands_shown;
#define SANGA 0x1119                                            /* the game knows it by its number; here with its values alone */
extern struct { int direct, ok, z, tz, lost, won, dmg_self, dmg_opp; } duel_w_08913EF0;
int duel_0880EA88(unsigned int p, int mode);
int duel_0880EB64(unsigned int p, int z, int force);
int duel_08805810(unsigned int p, int z);
void duel_088C87A8(unsigned int p, int z, unsigned short id, unsigned short a, unsigned short b);
#include "host_observer.h"
extern int host_battle_thinks;
/* The computer, player 0, looks for its next attack: attacker * 16 + target, 5 for the player himself; -1 it does not attack. */
static int attacks(void)
{
    host_computer_tries = 1;
    duel_player_type[0] = 1; duel.phase = 3;
    if (!duel_0880EA88(0, 0)) return -1;
    { int z = duel_w_08913EF0.z; return duel_0880EB64(0, z, 0) ? z * 16 + duel_w_08913EF0.tz : -2; }
}
static void set_down(int p, int z, int id) { on_field(p, z, id); duel.players[p].field[z].faceup = 0; duel.players[p].field[z].pos = z < 5; }
static void battle_plans(void)
{
    begin_shows("several effects by hand: one menu, those that cannot be used are grey", -1);
    on_field(0, 0, s_card(BX_COSTS)); in_hand(0, OLD);
    menu_takes = 1;
    activate(0, 0);
    check("one menu", menus, 1); check("of three", menu_n, 3); check("not the third", menu_on, 3);
    check("the second", LP(0), 8000 - 500 + 200);
    end();
    begin_shows("only one is possible: no menu", -1);
    on_field(0, 0, s_card(BX_COSTS));
    activate(0, 0);
    check("no menu", menus, 0); check("it is that one", LP(0), 8000 - 500 + 200);
    end();
    begin_shows("five actions, one of them", -1);
    menu_takes = 4;
    play(0, s_card(BX_FIVE));
    check("one menu", menus, 1); check("of five", menu_n, 5); check("nothing to destroy", menu_on, 27);
    check("the last", LP(0), 8500);
    check("the text is no question", host_menu_text[4][0] != 0 && host_menu_text[4][14] != '?', 1);
    end();

    begin_shows("Sanga: not with one stronger monster", -1);
    on_field(1, 2, SANGA); on_field(0, 0, s_card(BX_STRONG)); on_field(0, 1, s_card(BX_FIFTEEN));
    check("no attack", attacks(), -1);
    host_battle_thinks = 0; check("the game alone does", attacks(), 2); host_battle_thinks = 3;
    duel.players[1].field[2].pos = 1;
    check("nor in defense position", attacks(), -1);
    duel.players[1].field[2].pos = 0;
    duel_088C87A8(1, 2, SANGA, 3, 0); settle();
    check("its effect is used up", attacks(), 2);
    end();
    begin_shows("Sanga: with two, and the less valuable first", -1);
    on_field(1, 2, SANGA); on_field(0, 0, s_card(BX_STRONGEST)); on_field(0, 1, s_card(BX_STRONG));
    check("the first", attacks(), 16 + 2);
    LP(0) = 2600;
    check("not when that loses the duel", attacks(), -1);
    LP(0) = 2700;
    check("it does not", attacks(), 16 + 2);
    set_down(1, 7, s_card(BX_FIVE));
    check("a face-down card: not with so few life points", attacks(), -1);
    LP(0) = 8000;
    check("with many", attacks(), 16 + 2);
    set_down(1, 8, s_card(BX_FIVE));
    check("two of them: two monsters are not enough", attacks(), -1);
    on_field(0, 3, s_card(BX_STRONG));
    check("three are", attacks() >= 0, 1);
    end();
    begin_shows("Sanga whose effects are negated", -1);
    on_field(1, 2, SANGA); on_field(0, 0, s_card(BX_STRONG)); duel.players[1].field[2].flags |= 1 << 5;
    check("it is attacked", attacks(), 2);
    end();
    begin_shows("Sanga under a card that negates the effects of all monsters", -1);
    on_field(1, 2, SANGA); on_field(0, 0, s_card(BX_STRONG));
    check("no attack", attacks(), -1);
    on_field(0, 7, SKILL_DRAIN);
    check("it is attacked", attacks(), 2);
    duel.players[0].field[7].faceup = 0;
    check("not while that card is Set", attacks(), -1);
    end();
    begin_shows("a card of a player whose effects are negated", -1);
    on_field(1, 1, s_card(BX_PUNISHES)); on_field(0, 0, s_card(BX_STRONG));
    duel.players[1].field[1].flags |= 1 << 5;
    check("it is attacked", attacks(), 1);
    end();
    begin_shows("Elemental Hero Rampart Blaster in defense position attacks past the monsters", -1);
    on_field(0, 1, 0x1956); on_field(1, 2, s_card(BX_STRONGEST)); duel.players[0].field[1].pos = 1; duel.phase = 3;
    check("it may attack", duel_can_attack(0, 1, 1), 1);
    check("directly", duel_direct_attack_kind(0, 1, 1), 2);
    check("not the monster", duel_can_attack_target(0, 1, 1, 2, 1), 0);
    check("the computer does it", attacks(), 16 + 5);
    duel.players[0].field[1].flags |= 1 << 5;
    check("not while its effect is negated", duel_can_attack(0, 1, 1), 0);
    duel.players[0].field[1].flags &= ~(1 << 5); duel.players[0].field[1].pos = 0;
    check("in attack position it is one like all others", duel_can_attack_target(0, 1, 1, 2, 1) && !duel_direct_attack_kind(0, 1, 1), 1);
    end();
    begin_shows("Injection Fairy Lily is stronger than it looks", -1);
    on_field(1, 2, LILY); on_field(0, 0, s_card(BX_GOOD));
    check("not attacked", attacks(), -1);
    LP(1) = 2000;
    check("without the life points for it", attacks(), 2);
    end();
    begin_shows("the opponent's hand, seen and not known", -1);
    in_hand(1, OLD);
    check("face-down", duel_zone_faceup(1, 0xB, 0), 0);
    host_hands_shown = 1;
    check("seen", duel_zone_faceup(1, 0xB, 0), 1); check("no rule knows it", duel_hand_locked(1), 0);
    host_hands_shown = 0;
    end();
    begin_shows("next to Sanga there is a weak one", -1);
    on_field(1, 2, SANGA); on_field(1, 3, s_card(BX_FIFTEEN)); on_field(0, 0, s_card(BX_STRONG));
    check("that one", attacks(), 3);
    end();

    begin_shows("all together they win", -1);
    LP(1) = 2700; on_field(1, 0, SANGA); on_field(0, 0, s_card(BX_STRONG)); on_field(0, 1, s_card(BX_STRONGEST)); on_field(0, 2, s_card(BX_STRONG));
    check("the first is given up", attacks() % 16, 0);
    end();
    begin_shows("the strong one makes room for the others", -1);
    LP(1) = 3400; on_field(1, 0, s_card(BX_FIFTEEN)); on_field(0, 0, s_card(BX_GOOD)); on_field(0, 1, s_card(BX_STRONG)); on_field(0, 2, s_card(BX_TINY));
    check("400 and 2700 and 400", attacks(), 0);
    LP(1) = 3100 + 401; 
    check("not enough either way: as before", attacks() >= 0, 1);
    end();
    begin_shows("in the Main Phase they turn to attack position for it", -1);
    LP(1) = 1300; duel_player_type[0] = 1;
    on_field(0, 0, s_card(BX_TINY)); on_field(0, 1, s_card(BX_FIFTEEN)); duel.players[0].field[0].pos = 1; duel.players[0].field[1].pos = 1;
    check("the weak one too", duel_08805810(0, 0), 1);
    LP(1) = 8000;
    check("otherwise not for that", host_battle_all_in(0), 0);
    check("nothing has moved", duel.players[0].field[0].pos, 1);
    end();

    begin_shows("a card of a player destroys what attacks it", -1);
    on_field(1, 1, s_card(BX_PUNISHES)); on_field(0, 0, s_card(BX_STRONG));
    check("no attack", attacks(), -1);
    end();
    begin_shows("one that takes the attacker with it", -1);
    on_field(1, 1, s_card(BX_REVENGE)); duel.players[1].field[1].pos = 1; on_field(0, 0, s_card(BX_STRONGEST));
    check("not the strongest", attacks(), -1);
    on_field(0, 2, s_card(BX_FIFTEEN));
    check("nor one that is worth more", attacks(), -1);
    end();
    begin_shows("one that grows when it is attacked", -1);
    on_field(1, 1, s_card(BX_GROWS)); on_field(0, 0, s_card(BX_GOOD));
    check("1900 is not enough", attacks(), -1);
    on_field(0, 1, s_card(BX_STRONG));
    check("2700 is", attacks(), 16 + 1);
    end();

    begin_shows("a face-down monster and the last life points", -1);
    set_down(1, 1, s_card(BX_TINY)); on_field(0, 0, s_card(BX_FIFTEEN));
    check("8000: yes", attacks(), 1);
    LP(0) = 1500;
    check("1500: no", attacks(), -1);
    end();

    begin_shows("an effect takes the one that a battle cannot", -1);
    in_hand(0, s_card(BX_REMOVES)); on_field(0, 0, s_card(BX_STRONGEST)); on_field(1, 0, s_card(BX_STRONG)); on_field(1, 1, SANGA);
    check("used", acts(), 1);
    check("Sanga, not the stronger one", FIELD(1, 1) == 0 && FIELD(1, 0) != 0, 1);
    end();
}

/* ---- what players have reported. A file of their own (cards.js FILE y) */
enum { Y_POT, Y_SPICE_TRAP, Y_SPICE, Y_TRAP, Y_TURNS, Y_FLIPS, Y_ALONE, Y_WEAKENS, Y_SWAPPED, Y_SWAPS, Y_FROM_DEF, Y_KOALA, Y_PAYS, Y_ANY_POT, Y_NOT_YOURS, Y_SWAPS_ONCE, Y_BEAST,
       Y_KILLS, Y_WHEN_YOU, Y_IF_YOU, Y_COMES, Y_CALLS, Y_TRIBUTE, Y_REBORN, Y_TWO_BACK, Y_LATER, Y_ONE_FIGHT, Y_HUSH, Y_BOOST, Y_FLIP_ALL, Y_FLIP_BACK, Y_GOD, Y_APART, Y_OTHER_GOD, Y_LAMP, Y_BLAST, Y_STRONG };
int duel_field_def(unsigned int p, int z);
int duel_field_level(unsigned int p, int z);
int duel_field_atk(unsigned int p, int z);
int duel_088766B0(DuelAct *a);
static void reports(void)
{
    int uid;

    begin("\"when ... you can\" misses its timing when something else happens after it");
    answer = 1; on_field(0, 0, s_card(Y_KILLS)); on_field(0, 1, s_card(Y_WHEN_YOU));
    activate(0, 0);
    check("the draw", duel.players[0].n_hand, 2); check("LP", LP(0), 8000);
    end();
    begin("\"if ... you can\" does not");
    answer = 1; on_field(0, 0, s_card(Y_KILLS)); on_field(0, 1, s_card(Y_IF_YOU));
    activate(0, 0);
    check("the draw", duel.players[0].n_hand, 2); check("asked", asked, 1); check("LP", LP(0), 9000);
    end();
    begin("and it can be refused");
    on_field(0, 0, s_card(Y_KILLS)); on_field(0, 1, s_card(Y_IF_YOU));
    activate(0, 0);
    check("asked", asked, 1); check("LP", LP(0), 8000);
    end();
    begin("nor when it is Special Summoned before something else");
    answer = 1; on_field(0, 0, s_card(Y_CALLS)); in_hand(0, s_card(Y_COMES));
    activate(0, 0);
    check("the draw", duel.players[0].n_hand, 1); check("LP", LP(0), 9000);
    end();

    begin("first the Tribute, then the target");
    on_field(0, 0, s_card(Y_TRIBUTE)); on_field(0, 1, OLD); on_field(1, 2, OLD); choice = -1;
    activate(0, 0);
    check("the last thing to choose from is not the Tribute", offered >> 1 & 1, 0); check("the opponent's can be", offered >> 18 & 1, 1);
    check("the Tribute", FIELD(0, 1), 0);
    end();
    begin("the only monster that fits cannot pay");
    on_field(0, 1, OLD); uid = in_hand(0, s_card(Y_BOOST));
    check("not offered", duel_088C7548(0, 0, 1) >= 0 && duel_0886AE08(0, 5, s_card(Y_BOOST)), 0);
    end();
    begin("one of two pays, the other gains");
    on_field(0, 1, OLD); on_field(0, 2, OLD); choice = -1;
    play(0, s_card(Y_BOOST));
    check("one is left", (FIELD(0, 1) != 0) + (FIELD(0, 2) != 0), 1);
    check("ATK", duel_field_atk(0, FIELD(0, 1) ? 1 : 2), card_get_atk(OLD) + 500);
    end();

    begin("a card of the Graveyard is a target");
    in_grave(1, OLD);
    play(0, s_card(Y_REBORN));
    check("in the chain", aimed, 0xE + 1); check("it comes", where_is(0, OLD) >= 0, 1); check("from there", duel.players[1].n_grave, 0);
    end();
    begin("a target that has left the Graveyard is not replaced");
    in_grave(1, OLD); no_grave = 1;
    play(0, s_card(Y_REBORN)); in_grave(1, OLD);
    check("nothing comes", where_is(0, OLD) >= 0, 0);
    end();
    begin("two targets in the Graveyard, both");
    in_grave(0, OLD); in_grave(0, OLD); in_grave(0, OLD);
    play(0, s_card(Y_TWO_BACK));
    check("the hand", duel.players[0].n_hand, 2); check("one stays", duel.players[0].n_grave, 2 /* and the Spell */);
    end();
    begin("not with one card for two targets");
    in_grave(0, OLD); on_field(0, 5, s_card(Y_TWO_BACK));
    check("not offered", duel_0886AE08(0, 5, s_card(Y_TWO_BACK)), 0);
    end();
    begin("without targeting it is chosen when the effect resolves");
    in_grave(1, OLD);
    play(0, s_card(Y_LATER));
    check("no target", aimed, 0); check("it comes", where_is(0, OLD) >= 0, 1);
    end();
    begin("the computer targets in the Graveyard too");
    in_grave(0, OLD);
    play(1, s_card(Y_REBORN));
    check("in the chain", aimed, 0xE + 1); check("it comes", where_is(1, OLD) >= 0, 1);
    end();

    begin("the red God: the ATK of the hand, and what it does to who comes");
    on_field(0, 0, s_card(Y_GOD)); in_hand(0, OLD); in_hand(0, OLD); in_hand(0, OLD);
    check("ATK", duel_field_atk(0, 0), 3000); check("DEF", duel_field_def(0, 0), 3000);
    duel.turn_player = 1;
    summon(1, 0, s_card(Y_STRONG));
    check("2000 less", FIELD(1, 0) ? duel_field_atk(1, 0) : -1, 1000);
    summon(1, 1, s_card(Y_ONE_FIGHT));
    check("one of 1000 ATK is destroyed", FIELD(1, 1) == 0 && duel.players[1].n_grave == 1, 1);
    check("nothing else happens to the first", FIELD(1, 0) ? duel_field_atk(1, 0) : -1, 1000);
    duel.turn_player = 0;
    summon(0, 1, s_card(Y_STRONG));
    check("not to its own side", duel_field_atk(0, 1), 3000);
    end_phase(0);
    check("it was not Special Summoned: it stays", where_is(0, s_card(Y_GOD)), 0);
    end();
    begin("unaffected by all cards but the Gods");
    on_field(1, 0, s_card(Y_APART)); on_field(1, 1, OLD); on_field(0, 0, s_card(Y_WEAKENS)); on_field(0, 6, s_card(Y_LAMP));
    check("ATK, with a monster and a Spell that weaken all", duel_field_atk(1, 0), 2000);
    play(0, s_card(Y_BLAST));
    check("a Spell destroys the other only", FIELD(1, 0) != 0 && FIELD(1, 1) == 0, 1);
    on_field(0, 1, s_card(Y_OTHER_GOD));
    check("a God weakens it", duel_field_atk(1, 0), 1500);
    activate(0, 1);
    check("and destroys it", FIELD(1, 0), 0);
    end();
    begin("the red God from the Graveyard goes back there");
    in_grave(0, s_card(Y_GOD)); in_hand(0, OLD);
    play(0, s_card(Y_REBORN));
    check("it comes", where_is(0, s_card(Y_GOD)) >= 0, 1);
    end_phase(0);
    check("it goes", where_is(0, s_card(Y_GOD)) < 0, 1);
    end();

    begin("monsters with a Flip effect, those of the game too");
    on_field(1, 0, s_card(Y_FLIPS)); on_field(1, 1, 0xFCE); on_field(1, 2, s_card(Y_ALONE)); on_field(1, 3, OLD); set_down(1, 4, s_card(Y_FLIPS));
    play(0, s_card(Y_FLIP_ALL));
    check("gone", FIELD(1, 0) == 0 && FIELD(1, 1) == 0, 1); check("the others stay", FIELD(1, 2) != 0 && FIELD(1, 3) != 0, 1);
    check("what is face-down is not known", FIELD(1, 4) != 0, 1);
    in_grave(0, OLD); in_grave(0, s_card(Y_ALONE));
    check("none to take back", can_use(Y_FLIP_BACK), 0);
    in_grave(0, s_card(Y_FLIPS));
    play(0, s_card(Y_FLIP_BACK));
    check("it is in the hand", duel.players[0].n_hand == 1 && duel.players[0].hand[0].id == s_card(Y_FLIPS), 1);
    end();

    begin("until the end of the Damage Step");
    on_field(0, 0, s_card(Y_ONE_FIGHT)); on_field(1, 0, s_card(Y_FLIPS)); duel.players[1].field[0].pos = 1;
    duel.turn_player = 0; activate(0, 0);
    duel_effects_end_turn();
    check("still there when the Battle Phase begins", duel_field_atk(0, 0), 1700); check("and the rule", host_slot_rule(0, 0, HOST_RULE_PIERCING), 1);
    battle(0, 0, 0);
    check("it counted", LP(1), 8000 - 700);
    duel_effects_end_turn();
    check("then not any more", duel_field_atk(0, 0), 1000); check("nor the rule", host_slot_rule(0, 0, HOST_RULE_PIERCING), 0);
    end();
    begin("at the latest until the end of the turn");
    on_field(0, 0, s_card(Y_ONE_FIGHT)); activate(0, 0);
    duel_effects_tick();
    check("ATK", duel_field_atk(0, 0), 1000); check("the rule", host_slot_rule(0, 0, HOST_RULE_PIERCING), 0);
    end();
    begin("Spells and Traps are negated, and Traps forbidden, for one battle");
    on_field(0, 0, s_card(Y_HUSH)); on_field(1, 0, OLD); on_field(1, 6, s_card(Y_TRAP));
    activate(0, 0);
    check("Traps", host_forbidden(1, HOST_FORBID_TRAPS), 1); check("the card", SLOT_ACTIVE(&duel.players[1].field[6]) != 0, 0);
    battle(0, 0, 0); duel_effects_end_turn();
    check("Traps again", host_forbidden(1, HOST_FORBID_TRAPS), 0); check("the card again", SLOT_ACTIVE(&duel.players[1].field[6]) != 0, 1);
    end();

    begin("the cards of an archetype are counted, a Trap too");
    on_field(0, 6, s_card(Y_POT));
    play(0, s_card(Y_SPICE)); check("a Spell", host_named_counters(0, 6), 1);
    play(0, s_card(Y_SPICE_TRAP)); check("a Trap", host_named_counters(0, 6), 2);
    play(0, s_card(Y_TRAP)); check("not another Trap", host_named_counters(0, 6), 2);
    end();
    begin("where no card is named only Spells are counted");
    on_field(0, 6, s_card(Y_ANY_POT));
    play(0, s_card(Y_SPICE)); play(0, s_card(Y_SPICE_TRAP));
    check("one", host_named_counters(0, 6), 1);
    end();

    begin("turned face-up by an effect, its Flip effect happens");
    on_field(0, 0, s_card(Y_TURNS)); set_down(1, 1, s_card(Y_FLIPS));
    activate(0, 0);
    check("face-up", duel.players[1].field[1].faceup, 1);
    check("the effect", LP(1), 8100);
    end();
    begin("turned the other way nothing happens");
    on_field(0, 0, s_card(Y_TURNS)); on_field(1, 1, s_card(Y_FLIPS));
    activate(0, 0);
    check("nothing", LP(1), 8000);
    end();

    begin("unaffected by other monsters, also by what they do all the time");
    on_field(0, 0, s_card(Y_ALONE)); on_field(0, 1, OLD); on_field(1, 0, s_card(Y_WEAKENS)); on_field(1, 1, s_card(Y_SWAPS)); on_field(0, 2, s_card(Y_NOT_YOURS));
    check("ATK", duel_field_atk(0, 0), 1000);
    check("Level", duel_field_level(0, 0), 4);
    check("another one is weaker", duel_field_level(0, 1) == card_get_level(OLD) + 2, 1);
    check("the opponent's do not reach this one", duel_field_level(0, 2), 4);
    on_field(0, 3, s_card(Y_WEAKENS));
    check("its own side's do", duel_field_level(0, 2), 6);
    check("but not the first", duel_field_level(0, 0), 4);
    end();

    begin("ATK and DEF are swapped as long as a card says so");
    on_field(0, 0, s_card(Y_SWAPPED));
    check("ATK", duel_field_atk(0, 0), 2500); check("DEF", duel_field_def(0, 0), 1000);
    on_field(1, 0, s_card(Y_SWAPS));
    check("twice is not at all", duel_field_atk(0, 0), 1000);
    end();
    begin("swapped once, by hand");
    on_field(0, 0, s_card(Y_SWAPS_ONCE)); activate(0, 0);
    check("ATK", duel_field_atk(0, 0), 900); check("DEF", duel_field_def(0, 0), 300);
    end();
    begin("ATK as much as the DEF");
    on_field(0, 0, s_card(Y_FROM_DEF));
    check("1000 and 700", duel_field_atk(0, 0), 1700);
    end();
    begin("a card that names itself");
    on_field(0, 0, s_card(Y_KOALA)); in_grave(0, s_card(Y_KOALA)); in_grave(0, OLD); in_grave(0, s_card(Y_KOALA));
    check("two in the Graveyard", duel_field_atk(0, 0), 1600);
    end();

    begin("one card from the hand, one from the Graveyard and one from the field");
    uid = in_hand(0, s_card(Y_PAYS)); in_hand(0, OLD); in_grave(0, OLD);
    check("not without the one of the field", duel_08828740(0, uid) & 4, 0);
    on_field(0, 0, OLD); choice = -1;
    own_way(0, uid); settle();
    check("it comes", where_is(0, s_card(Y_PAYS)) >= 0, 1);
    check("three are banished", duel.players[0].n_f, 3);
    check("none is left", duel.players[0].n_hand + duel.players[0].n_grave, 0);
    end();

    begin("Manticore of Darkness comes back with empty zones on the field");
    {
        DuelAct a = { 0 };

        a.id = 0x16F9;
        in_grave(0, 0x16F9);
        a.uid = uid_of(duel.players[0].grave[0]);
        in_hand(0, OLD);
        check("nothing to send", duel_088766B0(&a), 0);
        in_hand(0, s_card(Y_BEAST));
        check("a Beast of the hand", duel_088766B0(&a), 1);
        duel.players[0].n_hand = 0;
        on_field(0, 3, s_card(Y_BEAST));
        check("or of the fourth zone", duel_088766B0(&a), 1);
    }
    end();
}

/* ---- effects that are one choice, and more than four of them (cards.js FILE z) */
enum { G_ONE, G_MORE, G_WHEN_ONE, G_WHEN_MORE, G_EIGHT, G_NAME, G_SPELL, G_PAID, G_SELF, G_SIX, G_WAYS };
static int refused(int p, int z)
{
    DuelCard c = duel.players[p].field[z].card;
    int no = duel_0884F30C((unsigned)p << 31 | 3 << 21 | z << 16 | field_get_card(p, z), uid_of(c), 0) == 0;

    if (no) settle();
    return no;
}
static void groups(void)
{
    begin("one of two effects, each with its own cost");
    on_field(0, 0, s_card(G_ONE)); on_field(0, 1, OLD); on_field(1, 0, OLD); choice = 1; menu_takes = 0;
    activate(0, 0);
    check("one menu", menus, 1); check("of three", menu_n, 3);
    check("the Tribute", FIELD(0, 1), 0); check("two cards", duel.players[0].n_hand, 2); check("nothing else is paid", LP(0), 8000); check("nor done", FIELD(1, 0), OLD);
    menu_takes = -1; menus = 0; choice = 16;
    activate(0, 0);
    check("the other one of the group is used too: no menu", menus, 0); check("only the one outside of it", LP(0), 8100); check("nothing destroyed", FIELD(1, 0), OLD);
    check("then nothing is left", refused(0, 0), 1);
    duel_effects_tick(); LP(0) = 8000; menu_takes = 1;
    activate(0, 0);
    check("next turn the second", FIELD(1, 0), 0); check("its cost", LP(0), 7500);
    end();
    begin("a menu says what cannot be paid");
    on_field(0, 0, s_card(G_ONE)); on_field(1, 0, OLD); menu_takes = 2;
    activate(0, 0);
    check("no monster to Tribute", menu_on, 6);
    end();

    begin("two of three effects in one activation");
    on_field(0, 0, s_card(G_MORE)); on_field(0, 1, OLD); on_field(1, 2, OLD); in_hand(0, OLD); choice = -1; menu_says[0] = 1; menu_says[1] = 1; menu_says[2] = 2;
    activate(0, 0);
    check("a menu each time", menus, 3); check("the last has what is left, and no", menu_n, 2);
    check("the Tribute", FIELD(0, 1), 0); check("the life points", LP(0), 7500); check("drawn", duel.players[0].n_hand, 3); check("destroyed", FIELD(1, 2), 0);
    check("once in the turn", refused(0, 0), 1);
    end();
    begin("all three");
    on_field(0, 0, s_card(G_MORE)); on_field(0, 1, OLD); on_field(1, 2, OLD); in_hand(0, OLD); choice = -1; menu_says[0] = 2; menu_says[1] = 2; menu_says[2] = 1;
    activate(0, 0);
    check("LP", LP(0), 8500); check("destroyed", FIELD(1, 2), 0); check("one goes, two come", duel.players[0].n_hand, 2);
    end();
    begin("only one, although more could be");
    on_field(0, 0, s_card(G_MORE)); on_field(0, 1, OLD); on_field(1, 2, OLD); in_hand(0, OLD); choice = -1; menu_says[0] = 2; menu_says[1] = 3;
    activate(0, 0);
    check("menus", menus, 2); check("destroyed", FIELD(1, 2), 0); check("the monster stays", FIELD(0, 1), OLD); check("the hand", duel.players[0].n_hand, 1); check("LP", LP(0), 7500);
    check("the others are used", refused(0, 0), 1);
    end();
    begin("the cards that paid are those of each effect");
    on_field(0, 0, s_card(G_PAID)); on_field(0, 1, OLD); on_field(0, 2, s_card(G_ONE)); choice = -1; menu_says[0] = 1; menu_says[1] = 1;
    activate(0, 0);
    check("both monsters", monsters(0), 1); check("one gives life", LP(0) - LP(1), card_get_atk(OLD) + 1000); check("not both", LP(0) - 8000 == card_get_atk(OLD) || LP(0) - 8000 == 1000, 1);
    end();
    begin("the card pays with itself, and still does the other");
    on_field(0, 0, s_card(G_SELF)); menu_says[0] = 1; menu_says[1] = 1;
    activate(0, 0);
    check("gone", FIELD(0, 0), 0); check("LP", LP(0), 8300);
    end();
    begin("a Spell with two effects");
    on_field(1, 2, OLD); choice = -1; menu_says[0] = 1; menu_says[1] = 1;
    play(0, s_card(G_SPELL));
    check("LP", LP(0), 7600); check("destroyed", FIELD(1, 2), 0); check("it is in the Graveyard", duel.players[0].n_grave, 1);
    end();

    begin("when it is Summoned: one of them");
    menu_takes = 1;
    summon(0, 0, s_card(G_WHEN_ONE));
    check("one menu", menus, 1); check("not the first", LP(0), 8000); check("the second", LP(1), 7600);
    end();
    begin("when it is Summoned: both, and then its other effect");
    on_field(1, 2, OLD); choice = -1; menu_says[0] = 1; menu_says[1] = 1;
    summon(0, 0, s_card(G_WHEN_MORE));
    check("LP", LP(0), 8400); check("destroyed", FIELD(1, 2), 0);
    end();

    begin("a limit for all copies is one for the group");
    on_field(0, 0, s_card(G_NAME)); on_field(0, 1, s_card(G_NAME)); menu_takes = 0;
    activate(0, 0);
    check("the first", LP(0), 8100); check("not with the other copy", refused(0, 1), 1);
    end();
    begin("eight effects for one moment");
    on_field(0, 0, s_card(G_EIGHT));
    duel_088D1AC8(0, 0); settle();
    check("each of them", LP(0), 8000 + 3600);
    end();
    begin("six effects by hand, each once per turn");
    on_field(0, 0, s_card(G_SIX)); menu_takes = 5;
    activate(0, 0);
    check("of six", menu_n, 6); check("the last", LP(0), 8600);
    menu_takes = 4; activate(0, 0); check("the one before", LP(0), 9100); check("five were left", menu_on, 31);
    end();

    begin("three ways to Summon it: a menu, with those that are open");
    {
        int uid = in_hand(0, s_card(G_WAYS));

        in_hand(0, OLD); menu_takes = 1;      /* the cursor is on the monster itself: it cannot pay for its own Summon */
        own_way(0, uid); settle();
        check("one menu", menus, 1); check("of three", menu_n, 3); check("nothing to Tribute", menu_on, 3);
        check("it comes", where_is(0, s_card(G_WAYS)) >= 0, 1); check("the hand paid", duel.players[0].n_hand, 0); check("not the life points", LP(0), 8000);
    }
    end();
    begin("only one way is open: no menu");
    {
        int uid = in_hand(0, s_card(G_WAYS));

        own_way(0, uid); settle();
        check("no menu", menus, 0); check("it comes", where_is(0, s_card(G_WAYS)) >= 0, 1); check("LP", LP(0), 7000);
    }
    end();
    begin("the computer uses one, or more");
    on_field(1, 0, s_card(G_ONE)); on_field(0, 2, OLD);
    activate(1, 0);
    check("one of them", (duel.players[1].n_hand == 2) + (FIELD(0, 2) == 0) + (LP(1) == 8100), 1);
    end();
    begin("the computer, one or more");
    on_field(1, 0, s_card(G_MORE)); on_field(0, 2, OLD);
    activate(1, 0);
    check("it does something", FIELD(0, 2) == 0 || LP(1) != 8000, 1);
    end();
}

void start(int *stack)
{
    int i;

    cards_path = (char *)stack[2];
    talk = stack[0] > 3;
    duel_host_cb_set(host);
    disc();
    for (i = 0; i < 5; i++) duel_zone_order[i] = duel_zone_order_st[i] = i;
    if (stack[0] > 2) { if (((char *)stack[3])[0] == 'z') groups(); else if (((char *)stack[3])[0] == '3') scripts(); else if (((char *)stack[3])[0] == '6') exclusive(); else if (((char *)stack[3])[0] == '7') several(); else if (((char *)stack[3])[0] == '8') equips(); else if (((char *)stack[3])[0] == '9') battles(); else if (((char *)stack[3])[0] == 'a') answers(); else if (((char *)stack[3])[0] == 'b') phases(); else if (((char *)stack[3])[0] == 'c') tributes(); else if (((char *)stack[3])[0] == 'd') numbers(); else if (((char *)stack[3])[0] == 'e') fights(); else if (((char *)stack[3])[0] == 'f') ways(); else if (((char *)stack[3])[0] == 'g') links(); else if (((char *)stack[3])[0] == 'h') shows(); else if (((char *)stack[3])[0] == 'i') sequences(); else if (((char *)stack[3])[0] == 'j') named(); else if (((char *)stack[3])[0] == 'k') rites(); else if (((char *)stack[3])[0] == 'l') wears(); else if (((char *)stack[3])[0] == 'm') throws(); else if (((char *)stack[3])[0] == 'n') called(); else if (((char *)stack[3])[0] == 'o') geminis(); else if (((char *)stack[3])[0] == 'p') zones(); else if (((char *)stack[3])[0] == 'q') limits(); else if (((char *)stack[3])[0] == 'r') copies(); else if (((char *)stack[3])[0] == 's') singles(); else if (((char *)stack[3])[0] == 't') gifts(); else if (((char *)stack[3])[0] == 'u') uses(); else if (((char *)stack[3])[0] == 'v') weighs(); else if (((char *)stack[3])[0] == 'w') stands(); else if (((char *)stack[3])[0] == 'x') battle_plans(); else if (((char *)stack[3])[0] == 'y') reports(); else if (((char *)stack[3])[0] == '4') { second = 1; conditions(); } else if (((char *)stack[3])[0] == '5') { second = 1; history(); } else { second = 1; primitives(); piles(); tokens(); saved(); amounts(); } } else tests(); /* duel_test FILE 2 to 9, a */
    sys(1, failed != 0, 0, 0);
}
__asm__(".globl _start\n_start: mov %esp, %eax\n push %eax\n call start\n");
