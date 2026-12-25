/* The speed of the duel's animations (docs/features/F482) in the game's own code, without the game: see test_speed.py.
   speed_test NUMBER...   for each number of the option (0 is Extreme): the values of the functions that read it, then each effect from its start
   to its end with its pictures and sounds. No memory outside of an effect may change. Undefined functions of the game do nothing. */
#include "tiny.h"

static int option;
unsigned int cfg_get_bits_1_3_4(void) { return option; }
float sinf(float x) { __asm__("fsin" : "+t"(x)); return x; }
float cosf(float x) { __asm__("fcos" : "+t"(x)); return x; }
float roundf_vfpu(float x) { return (int)(x + (x < 0 ? -0.5f : 0.5f)); }
int int_abs(int x) { return x < 0 ? -x : x; }
int rand3_slot;
struct { unsigned int lcg, b, c; } rand3_seeds[4];

static int sounds;
int se_play(int id) { sounds++; return 1; }
int se_play_at(int id, int pan) { sounds++; return 1; }
/* a model with an animation of 60 pictures */
static float model_at;
void model_update(void *m, float *dt) { model_at += dt[0]; }
int model_anim_play(void *m, int n, unsigned int flags) { model_at = 0; return 1; }
float model_anim_frame(void *m) { return model_at; }
int model_anim_frame_count(void *m) { return 60; }

/* ---- one effect at a time, with 0x5A before and after its memory */
#define GUARD 4096
static char block[GUARD + 0x10000 + GUARD];
static int size;
static int (*update)(int, void *);
int dd_task_create(void *f, void *term, void *arg, int bytes) { update = f; size = bytes; memset(block, 0x5A, sizeof block); memset(block + GUARD, 0, bytes); return 0; }
void *dd_task_mem(int id) { return block + GUARD; }
static int damaged(void)
{
    int i;
    for (i = 0; i < GUARD; i++) if (block[i] != 0x5A) return 1;
    for (i = GUARD + size; i < (int)sizeof block; i++) if (block[i] != 0x5A) return 1;
    return 0;
}

static int failed;
int dd_ring_done(int task);
/* The full ring stays until whoever has started it sees that it is done. */
#define OVER(name) (name[0] == 'r' && name[1] == 'i' ? dd_ring_done(0) : state == 4)
static void run(const char *name)
{
    int state = 1, n;

    sounds = 0;
    rand3_seeds[0].lcg = 1;
    for (n = 0; n < 5000 && !(n && OVER(name)); n++) state = update(state, block + GUARD);
    say(name); say(" "); number(n); say(" "); number(sounds); say("\n");
    if (n == 5000) { say("FAIL "); say(name); say(" does not end\n"); failed = 1; }
    if (damaged()) { say("FAIL "); say(name); say(" writes outside of its memory\n"); failed = 1; }
}

typedef struct { float x, y; } Pos;
float dd_anim_speed(void), dd_speed_get(void), dd_move_time(void);
int dd_anim_step(void), dd_cutin_speed(void);
int dd_fx_fusion_start(int, int *, int, void *, void *), dd_fx_summon_start(float, int, float *, void *, void *), dd_fx_spiral_start(float, int, float *, void *, void *),
    dd_fx_twist_start(float, int, float *, float *, void *, void *), dd_fx_orb_start(float *, float *, void *, void *), dd_ring_start(int, int, int), dd_orbs_start(int, int, int, int),
    dd_fx_shatter_start(float, int, float *, float *, void *, void *), dd_fx_rays_start(float, int, float *, void *, void *), dd_fx_swirl_start(int, void *, void *), dd_fx_black_start(int, void *, void *),
    dd_fx_throb_start(float *, int, int, void *, void *), dd_fx_blink_start(float *, int, int, void *, void *), dd_fx_tally_start(int, float *, int, int, void *, void *), dd_fx_counter_start(float *, int, int, void *, void *),
    dd_fx_cardaura_start(int, Pos *, void *, void *), dd_fx_noise_start(Pos *, void *, void *), dd_fx_flipup_start(int, Pos *, void *, void *),
    dd_fx_lpjump_start(Pos *, int, unsigned, unsigned, unsigned, unsigned, void *, void *), dd_fx_coinfly_start(int, int, void *, void *), dd_fx_coin_start(int, int *, void *, void *), dd_fx_die_start(int, int *, int, void *, void *);

void start(int *stack)
{
    static float at[4], to[4] = { 100, 100, 0 };
    static int cards[8] = { 4007, 4008, 4009 }, coins[2] = { 1, 1 };
    static Pos pos;
    int i;

    for (i = 2; i <= stack[0]; i++) {
        option = ((char *)stack[i])[0] - '0';
        say("option "); number(option); say("\nvalues ");
        number(dd_speed_get() * 1000); say(" "); number(dd_move_time() * 1000); say(" "); number(dd_anim_speed() * 1000); say(" "); number(dd_anim_step()); say(" "); number(dd_cutin_speed()); say("\n");
        dd_fx_fusion_start(3, cards, 4010, 0, 0); run("fusion");
        dd_fx_summon_start(0, 4007, at, 0, 0); run("summon");
        dd_fx_spiral_start(0, 4007, at, 0, 0); run("spiral");
        dd_fx_twist_start(1, 4007, at, at, 0, 0); run("twist");
        dd_fx_orb_start(at, to, 0, 0); run("orb");
        dd_ring_start(20, 0, 0); run("ring");
        dd_ring_start(3, 0, 0); run("flames");
        dd_orbs_start(5, 0, 0, 0); run("orbs");
        dd_fx_shatter_start(1, 4007, at, at, 0, 0); run("shatter");
        dd_fx_rays_start(0, 4007, at, 0, 0); run("rays");
        dd_fx_swirl_start(0, 0, 0); run("swirl");
        dd_fx_swirl_start(1, 0, 0); run("swirl-out");
        dd_fx_black_start(0, 0, 0); run("black");
        dd_fx_throb_start(at, 1, 3, 0, 0); run("throb");
        dd_fx_blink_start(at, 1, 3, 0, 0); run("blink");
        dd_fx_tally_start(1, at, 0, 3, 0, 0); run("tally");
        dd_fx_counter_start(at, 0, 3, 0, 0); run("counter");
        dd_fx_cardaura_start(4007, &pos, 0, 0); run("cardaura");
        dd_fx_noise_start(&pos, 0, 0); run("noise");
        dd_fx_lpjump_start(&pos, 1000, 255, 0, 0, 255, 0, 0); run("lpjump");
        dd_fx_coinfly_start(1, 30, 0, 0); run("coinfly");
        dd_fx_coin_start(2, coins, 0, 0); run("coin");
        dd_fx_die_start(2, coins, 0, 0, 0); run("die");
    }
    sys(1, failed, 0, 0);
}
