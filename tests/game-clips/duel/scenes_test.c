/* The videos of the player's cards in a duel: the game's own duel engine (tests/game-duel) and its own queue of scenes (src/libduel_mgr/dmgr_event.c),
   with a list of what is shown in place of the player.   scenes_test CARDS_FILE         the moments, cards of cards.js
                                                          scenes_test CARDS_FILE all     the duels of tests/game-duel/duel_test.c, each card with every video */
#define start start_of_the_duel_tests
#include "../../game-duel/duel_test.c"
#undef start
#include "scenes.h"

static void host_with_scenes(void)
{
    int a[4];

    draw();                                                               /* what the step before has put there is shown before this one goes on */
    host();
    duel_host_args_get(a);
    if (a[0] == 0x40) note("S");
    if (a[0] == 0xB && a[3] >= 0) note("A");
    if (talk) { say(where); say(" "); number(a[0]); say(" "); number(a[1]); say(" "); number(a[2]); say(" "); number(a[3]); say("\n"); }
    dmgr_event_dispatch();
}
/* The turn of p begins, as the engine says it. */
static void turn(int p)
{
    duel.turn_player = dmgr.seq.turn_player = dmgr.seq.act_player = p;
    header.slot[duel_tag_slot(0)].type = 1;                               /* the person */
    header.slot[duel_tag_slot(1)].type = 5;                               /* a character of the story, who speaks before an attack */
    duel_host_call(5, 1 - p, 0, 0);
    draw();
    shown[0] = 0;
}
/* The attack is declared as the game does when its target is chosen (duel_ai_atk_update), then the battle of duel_test.c. */
void duel_cmd(unsigned short id, unsigned short arg, unsigned short loc, unsigned short w);

static void declare(int p, int z, int tz) { duel_cmd((p ? 0x8000 : 0) | (tz < 0 ? 0x1A : 0x19), z, tz < 0 ? 1 : tz, tz < 0 ? 0 : 1 - p); }
static void attack(int p, int z, int tz) { declare(p, z, tz); settle(); battle(p, z, tz); }
static void saw(const char *want)
{
    settle();
    draw();
    if (strcmp(shown, want) != 0) { failed++; say("FAIL "); say(where); say(": \""); say(shown); say("\", not \""); say(want); say("\"\n"); }
    shown[0] = 0;
}

enum { TWO_EFFECTS, NO_EFFECT, A_SPELL, A_TRAP, A_FUSION, A_FUSION_SPELL, REVIVES, A_FLIP };
static int own(int slot) { return host_card_number(slot); }

/* One call of the engine for player 1, as it comes. */
static void test_scene(int call, int card, const char *want)
{
    shown[0] = 0;
    if (call == 0x49) scenes &= ~(1 << HOST_SCENE_DAMAGE);
    duel_host_call(call, 1, call == 0x49 ? (unsigned int)-500 : (unsigned int)card, 0);
    draw();
    saw(want);
}

static void moments(void)
{
    int p, z;

    for (p = 0; p < 2; p++) {
        begin(p ? "Normal Summon, the computer" : "Normal Summon, the person");
        turn(p);
        summon(p, 0, own(NO_EFFECT));
        saw(p ? "Sv[100]" : "S[100]");
        end();

        begin("a Set is no Summon");
        turn(p);
        duel_08825DE0(p, in_hand(p, own(NO_EFFECT)), 0, 0, 0);
        settle();
        check("it is there", FIELD(p, 0), own(NO_EFFECT));
        check("face-down", duel.players[p].field[0].faceup, 0);
        saw(p ? "v" : "");
        end();

        begin("an attack at the player and at a monster");
        turn(p);
        on_field(p, 0, own(NO_EFFECT));
        attack(p, 0, -1);
        saw(p ? "Av[110]" : "A[110]v");                                   /* v: the character speaks, here because of the damage */
        duel.players[p].field[0].flags = 0;
        on_field(1 - p, 1, own(NO_EFFECT));
        attack(p, 0, 1);
        saw(p ? "Av[110]" : "A[110]");
        end();
    }

    begin("a Flip Summon");
    turn(0);
    on_field(0, 0, own(A_FLIP));
    duel.players[0].field[0].faceup = 0;
    duel.players[0].field[0].pos = 1;
    duel_08826000(0, 0);
    saw("S[700][740]");
    end();

    begin("the second effect of the game, which is the third file");
    turn(0);
    answer = 1;
    summon(0, 0, own(TWO_EFFECTS));
    saw("S[0][41]");
    check("it resolved", duel.players[0].n_hand, 1);
    end();

    begin("an effect that the player activates");
    turn(0);
    on_field(0, 0, own(TWO_EFFECTS));
    activate(0, 0);
    saw("[40]");
    end();

    begin("an effect without a video");
    turn(0);
    none = 1 << HOST_CLIP_EFFECT;
    on_field(0, 0, own(TWO_EFFECTS));
    activate(0, 0);
    saw("");
    none = 0;
    end();

    begin("a Spell");
    turn(0);
    play(0, own(A_SPELL));
    saw("[240]");
    check("it resolved", duel.players[0].n_hand, 1);
    end();

    begin("a Fusion Summon: the Spell, then the monster");
    turn(0);
    in_extra(0, own(A_FUSION));
    in_hand(0, OLD); in_hand(0, OLD);
    play(0, own(A_FUSION_SPELL));
    check("it is there", where_is(0, own(A_FUSION)) >= 0, 1);
    saw("[540]S[400]");
    end();

    begin("a monster that comes back");
    turn(0);
    answer = 1;
    in_grave(0, own(NO_EFFECT));
    summon(0, 0, own(REVIVES));
    for (z = 0; z < 5 && FIELD(0, z) != own(NO_EFFECT); z++) ;
    check("it is there", z < 5, 1);
    saw("S[600][640]S[100]");
    end();

    begin("a Trap in an attack");
    turn(1);
    on_field(1, 0, own(NO_EFFECT));
    on_field(0, 5, own(A_TRAP));
    duel.players[0].field[5].faceup = 0;
    respond = 5;
    attack(1, 0, -1);
    saw("Av[110][340]v");
    end();

    begin("the target changes, and another attack");
    turn(0);
    on_field(0, 0, own(NO_EFFECT));
    on_field(1, 0, OLD);
    on_field(1, 1, OLD);
    duel_host_call(0xB, 0, 1, -1);                                        /* the person has chosen who attacks, not yet whom */
    saw("");
    declare(0, 0, 0);
    saw("A[110]");
    declare(0, 0, 1);
    saw("A");
    battle(0, 0, 1);
    saw("v");
    declare(0, 0, 0);
    saw("A[110]");
    end();

    begin("an attack that was stopped, and the next turn");
    turn(0);
    on_field(0, 0, own(NO_EFFECT));
    declare(0, 0, -1);
    saw("A[110]");
    declare(0, 0, -1);
    saw("A");
    turn(0);
    declare(0, 0, -1);
    saw("A[110]");
    end();

    begin("cards of the game");
    turn(0);
    summon(0, 0, OLD);
    attack(0, 0, -1);
    saw("SAv");
    end();

    begin("a movie of the game: whoever has the card, once");
    turn(0);
    duel_host_call(0x40, 0, 0x18C8, 0); draw(); saw("SGAME");
    duel_host_call(0x40, 0, OLD, 0); draw(); saw("S");
    turn(1);
    duel_host_call(0x40, 1, 0x18C8, 0); draw(); saw("SvGAME");
    header.slot[duel_tag_slot(1)].type = 2;        /* its own character shows it himself */
    duel_host_call(0x40, 1, 0x18C8, 0); draw(); saw("SvGAME");
    end();

    begin("a character of the player: his videos in place of his scenes");
    turn(1);
    header.slot[duel_tag_slot(1)].type = 47;
    scenes = 0;
    summon(1, 0, own(NO_EFFECT));
    saw("Sv[100]");
    scenes = 1 << HOST_SCENE_SUMMON | 1 << HOST_SCENE_ATTACK;
    summon(1, 1, OLD);
    saw("S[1002]");
    summon(1, 2, own(NO_EFFECT));
    saw("S[1002][100]");
    attack(1, 1, -1);
    saw("A[1004]");
    dmgr.seq.n_monsters[duel_tag_slot(1)] = 0;
    test_scene(0x44, OLD, "v");                    /* his first Set has none */
    scenes |= 1 << HOST_SCENE_OTHER;
    dmgr.seq.n_monsters[duel_tag_slot(1)] = 0;
    test_scene(0x44, OLD, "[1008]");
    test_scene(5, 0, "[1008]");                    /* his turn: from the queue */
    scenes |= 1 << HOST_SCENE_DRAW;
    test_scene(5, 0, "[1001]");
    test_scene(0x49, 0, "[1008]");
    end();

    begin("switched off, and while others watch");
    for (z = 0; z < 4; z++) {
        begin("switched off, and while others watch");
        turn(0);
        option = z != 0;
        watched = z == 1;
        header.kind = z == 2 ? 2 : z == 3 ? 3 : 5;
        summon(0, 0, own(NO_EFFECT));
        saw("S");
    }
    option = 1;
    watched = 0;
    header.kind = 5;
    end();
    check("the picture of the game was finished before each video", frames, plays);
}

void start(int *stack)
{
    int i;

    cards_path = (char *)stack[2];
    header.kind = 5;
    header.partner_mode = 1;
    duel_host_cb_set(host_with_scenes);
    disc();
    for (i = 0; i < 5; i++) duel_zone_order[i] = duel_zone_order_st[i] = i;
    talk = stack[0] > 3;
    if (stack[0] > 2 && ((char *)stack[3])[0] == 'a') {   /* no rule changes: the same results as without videos */
        tests();
        draw();
        check("there were videos", plays > 100, 1);
        number(plays);
        say(" videos\n");
    } else {
        moments();
    }
    sys(1, failed != 0, 0, 0);
}
