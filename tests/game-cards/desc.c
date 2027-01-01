/* Synthetic effect tables for src/libduel_eng/card_desc.c in the test: the four tables the game has (sorted by card number), here with the
   numbers 4000, 4003, 4006 ... and one handler that records the number of the action it was given. Not the game's data. */
#include "duel.h"

typedef struct DuelCardDesc {
    unsigned int id;
    int (*resolve)(DuelAct *a, int b);
    int (*target)(DuelAct *a, unsigned int p, int z);
    int (*cond)(DuelAct *a, int b);
    int (*fn10)(DuelAct *a, int b);
    int (*fn14)(DuelAct *a, int b);
} DuelCardDesc;

DuelCardDesc duel_desc_main[0x2FC], duel_desc_1[0x1C6], duel_desc_2[0xAF], duel_desc_3[0xD5];
/* include/host_think.h: no copy of the duel here, so the computer does not try its moves; tests/game-duel/arena.c does */
int host_duel_memory(int i, void **at, unsigned int *size) { return 0; }
void *host_duel_copy(int i, unsigned int size) { return 0; }
unsigned int host_duel_clock(void) { return 0; }
Duel duel;                              /* read by include/host_effects.h */
int duel_step, duel_w_08914908, duel_w_089149E8, duel_w_089149F0, duel_w_089149F4, duel_w_089149FC;            /* the same */
unsigned int duel_w_089149F8;
__typeof__(duel_chain) duel_chain;
unsigned int duel_w_089147E0;
int duel_w_089148E8, duel_w_089148F0;                       /* no chain */
const unsigned char *host_script_program(int slot, int i) { return 0; } /* tests/game-duel runs the scripts */
void host_script_forget(void) {}
const unsigned char *host_script_load(int slot, int i, const unsigned char *blob, int extra) { return 0; }
int duel_player_type[2], duel_w_08919624, duel_w_0891963C, duel_w_08919650, duel_w_08919654, duel_atk_direct, duel_atk_tz;
unsigned int duel_ai_player, duel_w_0891964C;                   /* the same */
DuelSummon duel_summon;
__typeof__(duel_special) duel_special;
int duel_targeting_off;
DuelAct *duel_w_089147DC;
int duel_w_089195EC, duel_w_08917DC4, duel_host_args[4], duel_ai_phase, duel_ai_main_step;
unsigned int duel_089195C8;
void (*duel_host_cb)(void);
unsigned int probe_seen;
int number_in_duel(int uid) { return duel.list[uid].id; }
int number_in_deck(int p, int i) { return duel.players[p].zone_d[i].id; }

static int probe_cond(DuelAct *a, int b)
{
    probe_seen = a->id;
    return 7 + b;
}

void desc_init(void)
{
    int i;

    for (i = 0; i < 0x2FC; i++) { duel_desc_main[i].id = 4000 + 3 * i; duel_desc_main[i].cond = probe_cond; }
    for (i = 0; i < 0x1C6; i++) { duel_desc_1[i].id = 4000 + 3 * i; duel_desc_1[i].cond = probe_cond; }
    for (i = 0; i < 0xAF; i++) { duel_desc_2[i].id = 4000 + 3 * i; duel_desc_2[i].cond = probe_cond; }
    for (i = 0; i < 0xD5; i++) { duel_desc_3[i].id = 4000 + 3 * i; duel_desc_3[i].cond = probe_cond; }
}

unsigned int duel_view_player;      /* include/host_effects.h, host_duel_skin */
